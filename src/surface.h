/* Included after FLAME so that controls can use the same actions as its menu. */
enum {
    JOG_PUSH = 3, JOG = 14, STEP1 = 16, TRACK4 = 40, TRACK1 = 43,
    SHIFT = 49, SESSION = 50, BACK = 51, CAPTURE = 52, DOWN = 54, UP = 55,
    UNDO = 56, LOOP = 58, COPY = 60, LEFT = 62, RIGHT = 63, PAD1 = 68,
    KNOB1 = 71, PLAY = 85, RECORD = 86, MUTE = 88, SAMPLE = 118, DELETE = 119
};
/* A pad can also be held via the 16-step strip. Resolve once on press,
 * release the original input even after scrolling or releasing Shift first. */
static uint8_t binding[256], holders[IN_COUNT];
static bool deleting;
static int repeat_delta;
static uint32_t repeat_at;

static void dispatch(void)
{
    if (paintm) paintm_events();
    else handle_events(us_now());
}

static void press(int physical, int input)
{
    binding[physical] = input + 1;
    if (holders[input]++ == 0) {
        emu_key(input, 1);
        dispatch();
    }
}

static void release(int physical)
{
    int input = binding[physical] - 1;
    binding[physical] = 0;
    if (input >= 0 && --holders[input] == 0) {
        emu_key(input, 0);
        dispatch();
    }
}

static void release_live(void)
{
    for (int i = 0; i < 64; ++i) {
        if (roll_pads >> i & 1) roll_release(i);
        live_release(i);
    }
    up_wait = 0;
    for (int r = 0; r < VIEW_ROWS; ++r) if (ubr[r].on) uni_btn_off(r);
    uni_latch_off(-1);
}

static void release_surface(void)
{
    repeat_delta = 0;
    deleting = false;
    for (int i = 0; i < 256; ++i) if (binding[i]) release(i);
    release_live();
}

static void select_output(bool move)
{
    if (move == G.midi_to_move) return;
    if (move && !host->midi_inject_to_move) {
        if (menu_on) menu_toast_set("USB only");
        else status_brief("USB only");
        return;
    }
    release_live();
    all_notes_off();
    G.midi_to_move = move;
    edited_global();
    if (!menu_on) status_brief(move ? "Output: Move" : "Output: USB");
}

static void open_menu(int group, int selection, bool edit)
{
    if (paintm) { paintm_leave(); return; }
    if (!menu_on) overlay_event(IN_BROWSER, -1);
    menu_grp = group;
    menu_sel = selection;
    menu_edit = edit;
    dirty = true;
}

static void shortcut(int step)
{
    switch (step) {
    case 1: press(STEP1, IN_PATSONG); break;
    case 2: press(STEP1+1, IN_BROWSER); break;
    case 3: open_menu(5, 0, false); break;
    case 4: select_output(!G.midi_to_move); break;
    case 5: open_menu(2, 0, true); break;
    case 6: clock_out_toggle(); break;
    case 7: open_menu(2, 1, true); break;
    case 8: case 11: press(STEP1+step-1, IN_KNOBMODE); break;
    case 9: press(STEP1+8, IN_NOTE); break;
    case 10: press(STEP1+9, IN_STEP); break;
    case 12: case 13: case 14: case 15: focus_row = step - 12; dirty = true; break;
    case 16:
        G.rec_loose ^= 1;
        edited_global();
        status_brief(G.rec_loose ? "quantize off" : "quantize on");
        break;
    }
}

static void move_pad(int note, int velocity)
{
    int column;
    if (note >= PAD1 && note < PAD1 + 32) {
        focus_row = 3 - (note - PAD1) / 8;
        column = first_col + (note - PAD1) % 8;
    } else if (note >= STEP1 && note < STEP1 + 16) {
        if (fire_held(IN_SHIFT)) { shortcut(note - STEP1 + 1); return; }
        column = note - STEP1;
    } else return;
    if (deleting && !menu_on && !paintm && mode == MODE_STEP && !song_edit && !trkvol) {
        int t = vtrack(view_top + focus_row), s = page * PAGE + column;
        if (steps_get(CURPAT, t, s) & 3) {
            undo_begin(CURPAT, false);
            steps_set(CURPAT, t, s, 0, 0);
            edited_pattern(CURPAT);
            dirty = true;
        }
        return;
    }
    move_velocity = note >= PAD1 ? velocity : 0;
    press(note, in_pad(focus_row, column));
    move_velocity = 0;
}

static void navigate(int cc)
{
    int d = (cc == UP || cc == LEFT) ? -1 : 1;
    bool shift = fire_held(IN_SHIFT);
    if (menu_on) {
        if (cc == LEFT || cc == RIGHT) press(128+cc, cc == LEFT ? IN_BROWSER : IN_SELECT);
        else { menu_turn(d); dirty = true; }
    } else if (cc == UP || cc == DOWN) {
        if (song_edit || picker_on() || mode == MODE_MUTE || (mode == MODE_CHORD && !pick_on && !fire_held(IN_ALT))) {
            if (focus_row + d >= 0 && focus_row + d < VIEW_ROWS) focus_row += d;
            dirty = true;
        } else if (!paintm && (mode == MODE_NOTE || mode == MODE_DRUM || mode == MODE_UNI || mode == MODE_CHORD)) {
            press(128+cc, cc == UP ? IN_GRID_R : IN_GRID_L);
        } else if (mode == MODE_STEP || mode == MODE_FADER) {
            repeat_delta = d * (shift ? VIEW_ROWS : 1);
            repeat_at = ms_ticks + 400;
            scroll_tracks(repeat_delta);
        }
    } else if (step_mod() && !shift) {
        step_used = true;
        press(128+cc, d > 0 ? IN_PAT_UP : IN_PAT_DN);
    } else if (shift) {
        press(128+cc, d > 0 ? IN_GRID_R : IN_GRID_L);
    } else {
        first_col = d > 0 ? 8 : 0;
        dirty = true;
    }
}

static void encoder(int cc, int value)
{
    int delta = value < 64 ? value : value == 64 ? 0 : value - 128;
    if (!delta) return;
    if (cc == JOG) emu_turn(4, delta);
    else {
        int k = cc - KNOB1;
        if (held_t >= 0 && held_row < 0 && mode == MODE_STEP) knob_page = k / 4;
        else if (uni_ed == 1) uni_ed_kpage = k / 4;
        emu_turn(k % 4, delta);
    }
    dispatch();
}

static void surface_event(int status, int key, int value)
{
    bool cc = status == 0xb0;
    if (cc && (key == JOG || (key >= KNOB1 && key < KNOB1 + 8))) {
        encoder(key, value);
        return;
    }
    int physical = key + (cc ? 128 : 0);
    if (!value || status == 0x80) {
        if (cc && key == DELETE) deleting = false;
        if (cc && (key == UP || key == DOWN)) repeat_delta = 0;
        release(physical);
        return;
    }
    if (binding[physical]) return;
    if (!cc) { move_pad(key, value); return; }
    bool shift = fire_held(IN_SHIFT);
    if (key >= TRACK4 && key <= TRACK1) {
        focus_row = TRACK1 - key;
        if (deleting && mode == MODE_STEP && !menu_on && !song_edit && !paintm)
            row_clear(CURPAT, vtrack(view_top + focus_row));
        else press(physical, IN_ROWBTN[focus_row]);
        return;
    }
    switch (key) {
    case JOG_PUSH: press(physical, IN_SELECT); break;
    case SHIFT: press(physical, IN_SHIFT); break;
    case SESSION: press(physical, shift ? IN_BROWSER : IN_NOTE); break;
    case BACK:
        if (paintm) paintm_leave();
        else if (menu_on) { menu_back(); dirty = true; }
        else if (song_edit) go_back();
        break;
    case CAPTURE: press(physical, IN_PATSONG); break;
    case DOWN: case UP: case LEFT: case RIGHT: navigate(key); break;
    case UNDO: if (!menu_on && !paintm) undo_do(); break;
    case LOOP: press(physical, IN_STEP); break;
    case COPY: press(physical, IN_ALT); break;
    case PLAY:
        if (shift && paintm) stop(true); /* Fire Shift+Stop would erase the canvas. */
        else press(physical, shift ? IN_STOP : IN_PLAY);
        break;
    case RECORD: press(physical, IN_REC); break;
    case MUTE: press(physical, IN_PERFORM); break;
    case SAMPLE: press(physical, IN_DRUM); break;
    case DELETE:
        if (paintm && shift) { press(physical, IN_STOP); break; }
        deleting = true;
        if (row_clear_ok() && !menu_on && !paintm) {
            row_clear(CURPAT, held_row_t);
            held_row_turned = true;
        }
        break;
    }
}

static uint8_t color_at(int r, int c)
{
    unsigned index = 0;
    for (int j = 0; j < 3; ++j) index = index * 8 + led_level[led_pad(r,c,j)] / 3;
    return palette[index];
}

/* Frame order matches the note and CC arrays in ui.js. */
static void lights(uint8_t *p)
{
    for (int i = 0; i < 32; ++i) *p++ = color_at(3-i/8, first_col+i%8);
    bool shift = fire_held(IN_SHIFT);
    for (int i = 0; i < 16; ++i) {
        uint8_t color = color_at(focus_row, i);
        if (shift) {
            color = i == 3 ? 0 : 118;
            if (i >= 11 && i < 15) color = i-11 == focus_row ? 16 : 95;
            if ((i == 5 && G.clock_out) || (i == 9 && accent_on) || (i == 15 && !G.rec_loose)) color = 13;
        }
        *p++ = color;
    }
    for (int r = 0; r < 4; ++r)
        *p++ = led_level[LED_ROWSIDE_R[r]] ? 1 : led_level[LED_ROW_G[r]] || led_level[LED_ROWSIDE_G[r]] ? (focus_row == r ? 13 : 14) : (focus_row == r ? 16 : 0);
    *p++ = shift ? 127 : 12;
    *p++ = menu_on ? 127 : led_level[LED_NOTE_Y] * 6;
    *p++ = song_edit || G.song_on ? 127 : 15;
    *p++ = 30; *p++ = 30;
    *p++ = undo_pat >= 0 ? 80 : 12;
    *p++ = led_level[LED_STEP_Y] * 6;
    *p++ = led_level[LED_ALT_Y] * 6;
    *p++ = first_col == 0 ? 127 : 15;
    *p++ = first_col == 8 ? 127 : 15;
    *p++ = shift ? 8 : playing || ext_playing ? 13 : 14;
    *p++ = rec_arm ? 1 : 65;
    *p++ = led_level[LED_PERFORM_Y] * 6;
    *p++ = mode == MODE_DRUM ? 3 : mode == MODE_UNI ? 23 : 69;
    *p++ = deleting ? 127 : 15;
}
