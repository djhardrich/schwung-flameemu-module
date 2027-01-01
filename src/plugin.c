#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "host/plugin_api_v1.h"
static int first_col, focus_row;
#include "flame.inc"
#include "surface.h"

/* The overtake slot owns one loaded image of the firmware. Schwung unloads
 * the DSO on exit. A suspension keeps that same image and clock running. */
static bool loaded, running, closing;
static unsigned fraction;
static uint8_t screen[FB_W * FB_H / 8];

bool oled_busy(void) { return false; }
bool oled_flush(void)
{
    memcpy(screen, fb, sizeof screen);
    return true;
}

static void *create(const char *dir, const char *defaults)
{
    (void)dir; (void)defaults;
    if (loaded || !host->midi_send_external) return NULL;
    loaded = true;
    memset(area, 0xff, sizeof area);
    return &loaded;
}

static void shutdown_flame(void)
{
    if (closing || !running) return;
    closing = true;
    release_surface();
    stop(true);
    if (uni_ed || uni_copy_src >= 0) uni_edit_end();
    if (!save_run && (!G.autosave_off || save_force)) saver_start();
    drain_midi();
}

static void destroy(void *instance)
{
    (void)instance;
    shutdown_flame();
    running = false;
}

static void audio(void *instance, int16_t *out, int frames)
{
    (void)instance;
    if (out) memset(out, 0, frames * 2 * sizeof(*out));
    if (!running) return;
    if (closing) {
        /* Finish pending flash records in bounded slices while the UI drains. */
        for (int i = 0; i < 128 && save_run; ++i) saver_poll(true);
    } else {
        fraction += frames * 1000u;
        while (fraction >= host->sample_rate) {
            fraction -= host->sample_rate;
            clock_us += 1000;
            ++ms_ticks;
            if (repeat_delta && (int32_t)(ms_ticks - repeat_at) >= 0) {
                scroll_tracks(repeat_delta);
                repeat_at = ms_ticks + 100;
            }
            flame_pass();
        }
    }
    drain_midi();
    if (overflow && queued - sent <= 512 - 16) {
        overflow = false;
        for (int ch = 0; ch < 16; ++ch) midi_send3(0xb0 | ch, 123, 0);
        status_brief("MIDI full");
    }
}

static void midi(void *instance, const uint8_t *msg, int len, int source)
{
    (void)instance;
    /* The DSP also sees mirrored pad notes without the CC modifiers and
     * Move's channel echoes. Only consume its sample-clocked transport here.
     * The UI supplies the ordered controls and genuine external input. */
    if (running && !closing && source == MOVE_MIDI_SOURCE_EXTERNAL && len == 1 && msg[0] >= 0xf8)
        midi_in_byte(msg[0], us_now());
}

static const char hex[] = "0123456789abcdef";
static char *encode(char *dst, const uint8_t *bytes, unsigned n)
{
    for (unsigned i = 0; i < n; ++i) {
        *dst++ = hex[bytes[i] >> 4];
        *dst++ = hex[bytes[i] & 15];
    }
    *dst = 0;
    return dst;
}

static int digit(char ch)
{
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    return -1;
}

static bool decode(uint8_t *dst, const char *src, unsigned n)
{
    for (unsigned i = 0; i < n; ++i) {
        int a = digit(*src++);
        if (a < 0) return false;
        int b = digit(*src++);
        if (b < 0) return false;
        dst[i] = a * 16 + b;
    }
    return !*src;
}

/* ASCII chunks fit the SHM parameter slot. No filesystem calls, locks or
 * allocations on the audio thread; ui.js owns both generations on disk. */
#define CHUNK 16384u
static int flash_index(const char *key)
{
    if (strncmp(key, "flash", 5) || key[5] < '0' || key[5] > '7' || key[6]) return -1;
    return key[5] - '0';
}

static void set(void *instance, const char *key, const char *value)
{
    (void)instance;
    if (!running) {
        int i = flash_index(key);
        if (i >= 0) decode((uint8_t *)area + i * CHUNK, value, CHUNK);
        if (!strcmp(key, "boot")) {
            ms_ticks = 1;
            clock_us = 1000;
            flame_boot();
            if (!host->midi_inject_to_move) G.midi_to_move = 0;
            flame_pass();
            running = true;
        }
        return;
    }
    if (closing) return;
    if (!strcmp(key, "event") || !strcmp(key, "external")) {
        uint8_t m[3];
        if (!decode(m, value, 3) || m[1] > 127 || m[2] > 127) return;
        int type = m[0] & 0xf0;
        if (!strcmp(key, "event")) {
            if (type == 0x80 || type == 0x90 || type == 0xb0) surface_event(type, m[1], m[2]);
        } else if (type == 0xb0) fader_follow(m[0], m[1], m[2]);
        else if (type == 0x90 && m[2]) record_in(m[0] & 15, m[1], m[2], us_now());
        else if (type == 0x80 || type == 0x90) rec_release(REC_KEY_MIDI(m[0] & 15, m[1]), us_now());
    } else if (!strcmp(key, "release")) release_surface();
    else if (!strcmp(key, "close")) shutdown_flame();
}

static int get(void *instance, const char *key, char *buf, int len)
{
    (void)instance;
    if (!running || len < 2) return -1;
    if (!strcmp(key, "frame")) {
        uint8_t leds[67];
        if (len < 2 * (sizeof leds + sizeof screen) + 9) return -1;
        lights(leds);
        snprintf(buf, 9, "%08x", save_run || store2_busy() ? 0 : saves);
        char *p = encode(buf+8, leds, sizeof leds);
        return encode(p, screen, sizeof screen) - buf;
    }
    if (!strcmp(key, "back")) return snprintf(buf, len, "%d", menu_on || paintm || song_edit);
    if (!strcmp(key, "save")) {
        if (save_run || store2_busy() || (closing && sent != queued)) return snprintf(buf, len, "busy");
        unsigned used = sizeof area - store2_free_bytes();
        return snprintf(buf, len, "%u:%u", saves, (used + CHUNK - 1) / CHUNK);
    }
    int i = flash_index(key);
    if (i >= 0 && len > CHUNK * 2) return encode(buf, (uint8_t *)area + i * CHUNK, CHUNK) - buf;
    return -1;
}

static int error(void *instance, char *buf, int len)
{
    (void)instance;
    if (len > 0) buf[0] = 0;
    return 0;
}

__attribute__((visibility("default")))
plugin_api_v2_t *move_plugin_init_v2(const host_api_v1_t *api)
{
    static plugin_api_v2_t plugin = {
        .api_version = MOVE_PLUGIN_API_VERSION_2,
        .create_instance = create, .destroy_instance = destroy,
        .on_midi = midi, .render_block = audio, .set_param = set, .get_param = get, .get_error = error
    };
    host = api;
    return &plugin;
}
