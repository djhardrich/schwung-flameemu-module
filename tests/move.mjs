import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { readFileSync, writeFileSync, readSync, writeSync } from 'node:fs';
import { runInNewContext } from 'node:vm';
import { resolve } from 'node:path';
const { loadUiModule } = await import(resolve(process.env.SCHWUNG, 'src/shared/ui_module_load.mjs'));

const source = readFileSync('dist/flameemu/ui.js', 'utf8');
const files = new Map();
const midi = [], internal = [], clocks = [], leds = new Map();
const pixels = new Uint8Array(128 * 64);
let ui, child, now = 1000;

// Synchronous pipes model the blocking host parameter bridge, one audio
// callback per request. All instrument output comes from the real ARM DSO.
function request(command) {
    writeSync(child.stdin._handle.fd, command + '\n');
    let reply = '';
    const b = Buffer.alloc(65536);
    while (!reply.endsWith('ok\n')) {
        const n = readSync(child.stdout._handle.fd, b);
        assert(n, 'DSP host exited during ' + command.slice(0, 30));
        reply += b.toString('ascii', 0, n);
    }
    let result = true;
    for (const line of reply.split('\n')) {
        if (line.startsWith('midi ')) midi.push(line.slice(5).split(' ').map(Number));
        if (line.startsWith('move ')) internal.push(line.slice(5).split(' ').map(Number));
        if (line.startsWith('clock ')) clocks.push(Number(line.slice(6)));
        if (line.startsWith('data ')) result = line.slice(5);
    }
    return result;
}
function boot(...options) {
    child = spawn('qemu-aarch64', ['-L', '/usr/aarch64-linux-gnu', 'build/host', ...options], {stdio: ['pipe','pipe','inherit']});
    child.stdin._handle.setBlocking(true);
    child.stdout._handle.setBlocking(true);
    const globals = {
        tick: () => assert.fail('tool called the host tick'),
        Date: {now: () => now},
        host_module_get_param: request,
        host_module_set_param_blocking: (k,v) => request(k + ' ' + v),
        host_read_file: k => files.get(k),
        host_write_file: (k,v) => { files.set(k,v); return true; },
        host_suspend_overtake: () => { ui.overtakeParked = true; },
        clear_screen: () => pixels.fill(0),
        set_pixel: (x,y,v) => { pixels[x + y*128] = v; },
        print: (x,y,text) => assert.fail(text),
        move_midi_internal_send: ([,type,key,val]) => { leds.set(type * 256 + key, val); return true; }
    };
    const loaded = loadUiModule(() => { runInNewContext(source, globals); return true; }, 'ui.js', globals);
    ui = loaded.callbacks;
    Object.defineProperty(ui, 'overtakeParked', {
        get: () => globals.overtakeParked, set: v => { globals.overtakeParked = v; }
    });
    ui.init();
}
function close() {
    ui.onUnload();
    child.stdin.end('exit\n');
}
function advance(blocks = 15) {
    request('audio ' + blocks);
    now += Math.ceil(blocks * 128000 / 44100);
    ui.tick();
}
function snapshot(name) {
    writeFileSync(`build/${name}.pbm`, 'P1\n128 64\n' + Array.from(pixels, v => 1-v).join(' ') + '\n');
}
const cc = (key, value = 127) => ui.onMidiMessageInternal([0xb0, key, value]);
const tap = key => { cc(key); cc(key,0); };
const note = (n,v) => ui.onMidiMessageInternal([v ? 0x90 : 0x80, n, v]);
const hit = n => { note(n,100); note(n,0); };
const lit = n => leds.get(0x9000+n) > 0;
const shift = fn => { cc(49); fn(); cc(49,0); };
const kick = () => midi.some(([s,n,v]) => s === 144 && n === 36 && v > 0);

try {
    boot();
    snapshot('steps');
    assert(lit(92) && lit(16) && !lit(93) && !lit(68));
    cc(49); advance(); snapshot('shift'); cc(49,0);
    hit(93); advance(); assert(lit(93) && lit(17));
    tap(63); advance(); assert(!lit(93) && lit(17)); // 9-16, strip still shows 1-16
    assert(!pixels[20*128+20] && pixels[20*128+68]);
    hit(93); advance(); assert(lit(25));
    tap(62); advance(); assert(lit(93));
    tap(54); advance(); assert(!lit(93) && lit(96));
    tap(55); advance(); assert(lit(93));
    tap(55); advance(); assert(lit(93)); // clamp
    shift(() => tap(54)); advance(); assert(!lit(93));
    shift(() => tap(55)); advance(); assert(lit(93));
    cc(119); hit(93); cc(119,0); advance(); assert(!lit(93));
    tap(56); advance(); assert(lit(93));
    shift(() => hit(17)); advance(); snapshot('menu');
    assert.equal(request('back'), '1');
    tap(51); assert(!ui.overtakeParked);
    shift(() => hit(18)); tap(3); advance(); snapshot('shortcuts');
    tap(51); tap(51); tap(51); assert.equal(request('back'), '0');
    shift(() => hit(29)); advance(); assert(lit(18) && !lit(16)); // T3 focus
    shift(() => hit(27)); advance(); assert(lit(16)); // T1 focus
    cc(58); tap(63); cc(58,0); advance(); assert(!lit(92)); // next pattern
    cc(58); tap(62); cc(58,0); advance(); assert(lit(92));
    cc(49); tap(63); cc(49,0); advance(); assert(!lit(92)); // step page 2
    shift(() => tap(62)); advance(); assert(lit(92));
    note(92,100); cc(78,127); advance(); snapshot('edit');
    note(92,0); advance(); assert(lit(92)); // hold+encoder must not delete
    tap(50); midi.length = 0; hit(68); advance();
    assert.equal(midi[0][0], 144); assert.equal(midi[1][0], 128);
    tap(50); midi.length = 0; hit(68); advance(); // chord mode
    assert.equal(midi.filter(([s]) => (s & 240) === 144).length, 3);
    tap(58);
    shift(() => hit(21)); // enable clock output
    midi.length = clocks.length = 0;
    tap(85); advance(60); assert(kick() && clocks.includes(0xfa));
    cc(49); cc(85); cc(49,0); cc(85,0); // release Shift before Play
    assert.equal(clocks.at(-1), 0xfc);
    midi.length = 0; advance(90); assert(!kick());
    tap(85); advance(); assert(kick() && clocks.includes(0xf8));
    assert.equal(clocks.filter(b => b === 0xfa).length, 2); // rewind, not continue
    tap(85); tap(85); assert(clocks.includes(0xfb)); // ordinary pause / resume
    shift(() => tap(85));
    tap(88); tap(88); midi.length = 0; // Faders: first row, ch 1, CC 7
    hit(92); assert.deepEqual(midi, [[176,7,0]]);
    tap(118); midi.length = 0;
    note(68,77); tap(63); request('busy'); note(68,0);
    assert.deepEqual(midi, [[144,36,77]]);
    advance(); // a full external queue must delay rather than lose note-off
    assert.deepEqual(midi, [[144,36,77],[128,36,0]]); // release follows original pad
    tap(62); note(68,88); tap(51); assert(ui.overtakeParked);
    assert.deepEqual(midi.at(-1), [128,36,0]);
    ui.overtakeParked = false; ui.onResume();
    assert.deepEqual(internal, []);
    midi.length = 0;
    note(68,81); cc(49); request('busy'); hit(19); cc(49,0); // switch while note-off is blocked
    note(68,0); hit(69); advance();
    assert.deepEqual(midi, [[144,36,81],[128,36,0]]);
    assert.deepEqual(internal, [[144,37,100],[128,37,0]]);
    tap(58); advance();
    shift(() => hit(17)); advance(); snapshot('output');
    tap(3); tap(55); tap(3); tap(51); // Output -> USB
    tap(88); midi.length = 0; // Mute recalls the last view (Faders)
    hit(93); assert.deepEqual(midi, [[176,7,8]]);
    shift(() => hit(19)); hit(94);
    assert.deepEqual(internal.at(-1), [176,7,17]);
    tap(58); advance();
    advance(1200); assert(files.size > 0);
    hit(94); close(); // exit before autosave delay
    boot(); advance(); assert(lit(93) && lit(94));
    midi.length = internal.length = clocks.length = 0;
    tap(85); advance(60);
    assert(internal.some(([s,n,v]) => s === 144 && n === 36 && v > 0));
    assert(clocks.includes(0xf8) && midi.length === 0);
    shift(() => tap(85));
    close();
    boot('--usb-only'); advance();
    shift(() => hit(19)); // no injection callback: stay on USB even with a saved Move route
    midi.length = 0;
    request('clock 250'); request('clock 248'); assert(kick()); request('clock 252');
    close();
    console.log('PASS: ARM64 DSP + UI, USB/Move notes and CC, clock isolation, route switching, note-off retry, USB-only host, silent audio, navigation, editing, menu, transport, suspend and persistence');
} finally {
    if (child && !child.stdin.writableEnded) child.stdin.end('exit\n');
}
