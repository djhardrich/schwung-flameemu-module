/* Capture the route at enqueue time: a delayed note-off must still reach
 * its original instrument after the player switches outputs. */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "host/plugin_api_v1.h"
static const host_api_v1_t *host;
static uint8_t move_velocity;
static void select_output(bool move);
typedef struct {
    uint8_t bytes[4];
    bool move;
} midi_packet_t;
static midi_packet_t outbox[512];
static unsigned sent, queued;
static bool overflow;

static void drain_midi(void)
{
    while (sent != queued) {
        const midi_packet_t *packet = &outbox[sent % 512];
        int (*send)(const uint8_t *, int) = packet->move ? host->midi_inject_to_move : host->midi_send_external;
        if (send(packet->bytes, 4) != 4) break;
        ++sent;
    }
}

static bool tud_midi_mounted(void) { return true; }

static bool tud_midi_packet_write(const uint8_t p[4])
{
    if ((p[0] >> 4) || p[1] == 0xf0) return false;
    if (queued - sent == 512) {
        overflow = true;
        return false;
    }
    midi_packet_t *packet = &outbox[queued++ % 512];
    packet->move = G.midi_to_move && p[1] < 0xf0;  /* never feed clock back to Move */
    packet->bytes[0] = 0x20 | p[0];
    memcpy(packet->bytes + 1, p + 1, 3);
    return true;
}

static uint32_t tud_midi_stream_write(uint8_t port, const uint8_t *data, uint32_t n)
{
    uint32_t i = 0;
    while (i < n && !port) {
        uint8_t type = data[i] >> 4;
        unsigned len = type == 12 || type == 13 ? 2 : 3;
        if (type < 8 || type > 14 || n - i < len) break;
        uint8_t p[] = {type, data[i], data[i+1], len == 3 ? data[i+2] : 0};
        if (!tud_midi_packet_write(p)) break;
        i += len;
    }
    return i;
}
