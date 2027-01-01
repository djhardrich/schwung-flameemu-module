// The audio callback owns the firmware. This side owns Move's screen,
// LED queue and disk. Each frame is generation + LEDs + SSD1306 pages.
const buttons = [43, 42, 41, 40, 49, 50, 52, 54, 55, 56, 58, 60, 62, 63, 85, 86, 88, 118, 119];
const colors = new Int16Array(48 + buttons.length);
const screenStart = 8 + colors.length * 2;
const path = '/data/UserData/schwung/flameemu-';
const chunk = 32768; // hex characters per flash transfer
let screen = '', nextFrame = 0, saved = 0, generation = 0, active = false;
let saveError = false;

function write(key, value) {
    return host_module_set_param_blocking(key, value, 150);
}

function loadSlot(slot) {
    const file = host_read_file(path + slot + '.flash');
    if (!file) return null;
    const end = file.indexOf('\n');
    if (end < 1) return null;
    const [seq, count] = file.slice(0, end).split(':').map(Number);
    const data = file.slice(end + 1);
    if (!Number.isSafeInteger(seq) || seq < 1 || (seq & 1) !== slot ||
        count < 1 || count > 8 || !Number.isInteger(count) || data.length !== count * chunk || /[^0-9a-f]/.test(data)) return null;
    return { seq, data };
}

function restore() {
    const a = loadSlot(0), b = loadSlot(1);
    const latest = a && (!b || a.seq > b.seq) ? a : b;
    if (latest) {
        generation = latest.seq;
        for (let pos = 0; pos < latest.data.length; pos += chunk) {
            if (!write('flash' + pos / chunk, latest.data.slice(pos, pos + chunk))) return false;
        }
    }
    return write('boot', '1');
}

// Alternating files keep the previous complete generation if power is lost
// during a write. Never commit a mixture of two firmware save passes.
function persist(closing) {
    let info = host_module_get_param('save');
    if (closing) {
        const deadline = Date.now() + 400;
        while (info === 'busy' && Date.now() < deadline) info = host_module_get_param('save');
    }
    if (!info || info === 'busy') return false;
    const [rev, count] = info.split(':').map(Number);
    if (rev === saved) return true;
    if (!rev || !count || count > 8) return false;
    const seq = generation + 1;
    let data = seq + ':' + count + '\n';
    for (let i = 0; i < count; ++i) {
        const part = host_module_get_param('flash' + i);
        if (!part || part.length !== chunk) return false;
        data += part;
    }
    if (info !== host_module_get_param('save')) return false;
    if (!host_write_file(path + (seq & 1) + '.flash', data)) return false;
    generation = seq;
    saved = rev;
    return true;
}

function paintFrame(frame) {
    for (let i = 0; i < colors.length; ++i) {
        const color = parseInt(frame.slice(8 + i * 2, 10 + i * 2), 16);
        if (color === colors[i]) continue;
        const accepted = i < 48
            ? move_midi_internal_send([9, 0x90, i < 32 ? 68 + i : i - 16, color])
            : move_midi_internal_send([11, 0xb0, buttons[i - 48], color]);
        if (accepted) colors[i] = color;
    }
    const pixels = frame.slice(screenStart);
    if (pixels === screen) return;
    screen = pixels;
    clear_screen();
    for (let i = 0; i < 1024; ++i) {
        if (pixels[i*2] === '0' && pixels[i*2+1] === '0') continue;
        let bits = parseInt(pixels.slice(i*2, i*2+2), 16);
        for (let y = (i >> 7) * 8; bits; ++y, bits >>= 1) {
            if (bits & 1) set_pixel(i & 127, y, 1);
        }
    }
}

function message(text) {
    screen = '';
    clear_screen();
    print(0, 4, 'FLAME', 2);
    print(0, 32, text, 1);
}

globalThis.init = function() {
    active = restore();
    if (!active) { message('Load failed'); return; }
    colors.fill(-1);
    refresh();
};

function refresh() {
    const now = Date.now();
    if (!active || now < nextFrame) return;
    const parked = globalThis.overtakeParked;
    nextFrame = now + (parked ? 500 : 33);
    const frame = host_module_get_param('frame');
    if (!frame || frame.length !== screenStart + 2048) return;
    const rev = parseInt(frame.slice(0, 8), 16);
    if (rev && rev !== saved) {
        saveError = !persist(false);
        if (saveError) nextFrame = now + 500;
    }
    if (parked) return;
    if (saveError) message('Save failed');
    else paintFrame(frame);
}
globalThis.tick = refresh;

function send(key, status, id, val) {
    const packed = (status << 16) | (id << 8) | val;
    write(key, packed.toString(16));
}

globalThis.onMidiMessageInternal = function(data) {
    const [status, id, val] = data;
    const type = status & 0xf0;
    if (type === 0xb0) {
        if (id === 51 && val && (!active || host_module_get_param('back') === '0')) {
            if (active) write('release', '1');
            host_suspend_overtake();
            return;
        }
        if (id === 79 || id === 114 || id === 115) return;
    } else if ((type !== 0x90 && type !== 0x80) || id < 16) return;
    if (active) send('event', status, id, val);
};

globalThis.onMidiMessageExternal = function(data) {
    const type = data[0] & 0xf0;
    if (active && data.length >= 3 && (type === 0x80 || type === 0x90 || type === 0xb0))
        send('external', data[0], data[1], data[2]);
};

globalThis.onResume = function() {
    colors.fill(-1);
    screen = '';
    nextFrame = 0;
};

globalThis.onUnload = function() {
    if (!active) return;
    write('close', '1');
    persist(true);
    active = false;
};
