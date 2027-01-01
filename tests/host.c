/* Line protocol for exercising the packaged DSP and UI together under QEMU. */
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include "host/plugin_api_v1.h"

static int refuse_next;
static int external(const uint8_t *p, int n)
{
    assert(n == 4 && p[0] == (0x20 | p[1] >> 4));
    if (refuse_next) { refuse_next = 0; return 0; }
    if (p[1] >= 0xf8) printf("clock %d\n", p[1]);
    else printf("midi %d %d %d\n", p[1], p[2], p[3]);
    return n;
}
static int inject(const uint8_t *p, int n)
{
    assert(n == 4 && p[1] < 0xf0 && p[0] == (0x20 | p[1] >> 4));
    if (refuse_next) { refuse_next = 0; return 0; }
    printf("move %d %d %d\n", p[1], p[2], p[3]);
    return n;
}
int main(int argc, char **argv)
{
    host_api_v1_t host = {.api_version = 1, .sample_rate = 44100, .frames_per_block = 128,
        .midi_send_external = external,
        .midi_inject_to_move = argc > 1 && !strcmp(argv[1], "--usb-only") ? NULL : inject};
    void *lib = dlopen("dist/flameemu/dsp.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    move_plugin_init_v2_fn init = dlsym(lib, MOVE_PLUGIN_INIT_V2_SYMBOL);
    assert(init);
    plugin_api_v2_t *api = init(&host);
    assert(api->api_version == 2);
    void *inst = api->create_instance("dist/flameemu", "{}");
    assert(inst);
    static char cmd[131072], buf[131072];
    while (fgets(cmd, sizeof cmd, stdin)) {
        char *key = strtok(cmd, " \n"), *val = strtok(NULL, " \n");
        if (!strcmp(key, "exit")) break;
        int blocks = 1;
        if (!strcmp(key, "audio")) sscanf(val, "%d", &blocks);
        else if (!strcmp(key, "busy")) refuse_next = 1;
        else if (!strcmp(key, "clock")) {
            unsigned byte;
            sscanf(val, "%u", &byte);
            uint8_t clock = byte;
            api->on_midi(inst, &clock, 1, MOVE_MIDI_SOURCE_EXTERNAL);
        } else if (val) api->set_param(inst, key, val);
        else {
            int n = api->get_param(inst, key, buf, sizeof buf);
            assert(n >= 0 && n == (int)strlen(buf));
            printf("data %s\n", buf);
        }
        for (int b = 0; b < blocks; ++b) {
            int16_t out[256];
            memset(out, 1, sizeof out);
            api->render_block(inst, out, 128);
            for (int i = 0; i < 256; ++i) assert(!out[i]);
        }
        puts("ok"); fflush(stdout);
    }
    api->destroy_instance(inst);
    dlclose(lib);
}
