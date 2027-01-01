"""Build a cooperative FLAME core from the pinned sources, without editing them."""
from pathlib import Path
import re
import sys

flame, schwung, output = map(Path, sys.argv[1:])
main = (flame / 'fw/fireseq/main.c').read_text()
emu = (flame / 'emulator/src/emu.c').read_text()


def section(text, start, end):
    begin = text.index(start)
    return text[begin:text.index(end, begin + len(start))]


def replace(old, new):
    global main
    if main.count(old) != 1:
        raise ValueError(f'Expected one firmware anchor: {old[:60]}')
    main = main.replace(old, new)


# No MCU startup, fault handlers, debug memory access, DFU or USB identities.
replace('#include "stm32f4xx.h"\n#include "tusb.h"', '')
# Reuse a zero-filled reserved byte so existing FLAME saves keep their layout.
replace('clock_out, reserved0;', 'clock_out, midi_to_move;')
replace('static global_t G;', 'static global_t G;\n#include "midi.h"')
replace(section(main, 'void SysTick_Handler(void)', '/* ---------- tracks, patterns'),
        'static uint32_t clock_us;\nstatic inline uint32_t us_now(void) { return clock_us; }\n')
replace(section(main, 'static void crash_load(', 'static void __attribute__((noinline)) midi_in_byte'), '')
replace(section(main, '    if (flm && (hm_byte(b)', '/* ---------- the DAW port'), '}\n\n')
replace(section(main, 'static void __attribute__((noinline)) midi_task(', '/* ---------- save / load'), '')
replace('static bool dirty = true, dfu_requested;', 'static bool dirty = true;')
replace(section(main, 'static uint8_t start_as_boot;', 'static void menu_back('), '')
replace(section(main, 'static void menu_edit_done(const mitem_t *m);', 'static int menu_knob;'), '')
replace('if (!menu_edit) menu_edit_done(m);', '')
replace('menu_edit_done(menu_it(menu_sel));', '')
replace('static const mitem_t MENU[] = {', '''static const char *const OUTPUTS[] = {"USB", "Move"};
static const mitem_t MENU[] = {
    {"Output", 0, MK_ENUM, 2, &G.midi_to_move, .names = OUTPUTS},''')
replace('    *m->v = (uint8_t)v;', '''    if (m->v == &G.midi_to_move) { select_output(v); return; }
    *m->v = (uint8_t)v;''')
for name in ('Host mode', 'MCU/HUI/DAW', 'DAW protocol', 'Start as'):
    replace(section(main, '    {"' + name + '"', '\n'), '')
replace(section(main, '    {"Crash",    17', '\n};'), '')
replace(section(main, 'static const char *const help_pages[]', 'static const char *help_page('),
        '#include "help.h"\n')
replace('"Hold a mute btn"', '"Hold a track"')
replace('"PAT/SONG", 5', '"Capture", 5')

# The stock OLED has the same resolution. Keep its layout and replace Fire
# legends, including the two banks of four step-edit encoders.
labels = {
    'BRW=back': 'Back: up', 'SEL=set': 'Push=set', 'ALT': 'Copy',
    'SEL/GRID, push=ok': 'Wheel+arrows, push', 'ALT+pad: pick': 'Copy+pad: pick',
    'PAT/SONG+pat: chain': 'Capture+pat: chain', 'ALT+track: in/out': 'Copy+track: in/out',
    'ALT+SELECT: group': 'Copy+wheel: group', 'push SELECT = song': 'Push wheel = song',
    'set up on the ORC': 'Copy + pad: edit', 'or ALT + tap a pad': 'Copy + knob: map',
    'GRID < > = page': 'Up/down = page', 'key: NOTE x2 piano': 'Session: chord keys',
    'SEL/1A ch ': 'Wheel/K1 ch ', 'push SEL: done': 'Push wheel: done',
    'SH+BRW=out': 'Back: exit', 'SHIFT+STOP = clear': 'Sh+Delete = clear',
    'PAT/SONG = drawing': 'Capture = drawing',
}
for old, new in labels.items():
    if f'"{old}"' not in main:
        raise ValueError(f'Missing OLED label: {old}')
    main = main.replace(f'"{old}"', f'"{new}"')


def knob_labels(code):
    for i, name in enumerate(('1A', '1B', '1C', '1D', '2A', '2B', '2C', '2D'), 1):
        code = code.replace('"' + name + ' ', f'"K{i} ')
    return code


main = knob_labels(main)
output.with_name('screens.c').write_text(knob_labels((flame / 'fw/fireseq/screens.c').read_text()))
replace('        scr_tracks(names, lv, mu, hd);', '''        scr_tracks(names, lv, mu, hd);
        draw_invert(0, SCR_BODY_Y + focus_row * SCR_ROW_H - 1,
                    17, SCR_BODY_Y + focus_row * SCR_ROW_H + 7);
        draw_hline(20 + first_col * 6, 66 + first_col * 6, 20);
        if (fire_held(IN_SHIFT) && !stat[0] && G.swing == 50 && !G.clock_out && !ext_clock)
            draw_text(40, 10, "2:Menu 3:Help", 1);''')
# Start on MIDI channel 1; each four-group drum page uses channels 1–4.
replace('    G.bpm = 120; G.swing = 50;', '''    G.bpm = 120; G.swing = 50;
    for (int t = 0; t < TRACKS; ++t) if (!is_mel(t)) set_tchan(t, 1);
    for (int g = 0; g < 8; ++g) *grid_chan_p(g) = 1 + g % 4;
    G.pad_hold_v28 = 1;''')
replace('#define LIVE_VEL pad_velocity()', '#define LIVE_VEL (move_velocity ? move_velocity : pad_velocity())')
replace('record_step(kb_track(), note, vel == LIVE_ACCENT ? LV_ACCENT : LV_NORMAL, 0, now,',
        'record_step(kb_track(), note, vel == LIVE_ACCENT ? LV_ACCENT : LV_NORMAL, vel, now,')
replace('grid_lvl(g) ? vel : 0, now);', 'vel, now);')

# Keep the original event, transport, saver and display scheduling. One pass
# returns to Schwung instead of spinning forever feeding the Fire watchdog.
main, entry = main.split('int main(void)')
boot = section(entry, '    hm_init(fb, led_level', '    {   /* v0.39f: which identity')
boot += section(entry, '    daw_init(G.daw_proto % 3);', '    crash_load(&crash_boot);')
loop = section(entry, '        if (ext_clock && ms_ticks - ext_last_ms', '        crash_stage(ST_TAIL);')
loop = re.sub(r'^ +crash_stage\(.*?\);\n', '', loop, flags=re.M)
main += '''
static void flame_boot(void) {
''' + boot + '''}
static void flame_pass(void) {
    static uint32_t next_knobs, next_draw, next_anim;
    uint32_t now = us_now();
''' + loop + '}\n'

# Use the project's own emulator for switch state, encoders and RAM flash.
hw = section(emu, 'volatile uint8_t led_level', 'static uint8_t led_out')
hw += section(emu, 'static uint32_t area[', 'EMSCRIPTEN_KEEPALIVE uint8_t *emu_flash_area')
hw = hw.replace('EMSCRIPTEN_KEEPALIVE void', 'static void').replace('static int saves;', 'static unsigned saves;')

# Fire has 8 levels per primary. Precompute the nearest Move palette entry
# once at build time, including dim variants, from Schwung's hardware chart.
chart = (schwung / 'src/shared/constants.mjs').read_text().split('*/')[0]
palette = {int(i): bytes.fromhex(rgb) for i, rgb in re.findall(r'(\d+)\s*:?[ ]*#([0-9a-fA-F]{6})', chart)}
assert len(palette) == 128
colors = []
for color in range(512):
    target = [round((color >> shift & 7) * 255 / 7) for shift in (6, 3, 0)]
    colors.append(min(palette, key=lambda i: sum((a-b)**2 for a, b in zip(target, palette[i]))))
output.write_text(main + hw + '\nstatic const uint8_t palette[512] = {' + ','.join(map(str, colors)) + '};\n')
