// Plays the built firmware (build/fm1.wasm) without a browser: node test/run.js
// Copyright (C) 2026 OLXR2+boris contributors, SPDX-License-Identifier: GPL-3.0-only
const fs = require('fs'), path = require('path'), assert = require('assert');
const at = (f) => path.join(__dirname, '..', f);
const Machine = new Function(fs.readFileSync(at('web/machine.js'), 'utf8') + ';return Machine')();
const P = require('../web/projects.js');
const wasm = fs.readFileSync(at('build/fm1.wasm'));
const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26], BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25];
const B = { OSC: 0, AEG: 1, FILTER: 4, SAVE: 5, VOICE: 6, PERF: 7, LFO: 8, MIX: 9, PLAY: 10, SHIFT: 12, COPY: 13, LOAD: 31, PUSH: 39 };
const step = (n) => 14 + WHITE[n - 1], voice = (n) => 14 + BLACK[n - 1];
const SELECT = 0, ALGORITHM = 1, PRESETS = 2, KNOB1 = 3;

const waves = fs.readdirSync(at('waves')).filter((f) => f.endsWith('.WAV')).sort().map((f) => [f, new Uint8Array(fs.readFileSync(at('waves/' + f)))]);

const machine = (sectors) => setUp(new Machine(wasm), sectors);
function setUp(m, sectors) {
  assert.equal(m.boot(sectors, 1, waves), 0, 'boot');
  const l = new Float32Array(441), r = new Float32Array(441);
  m.run = (seconds) => {
    let peak = 0;
    for (let i = 0; i < seconds * 100; i++) {
      m.render(l, r);
      for (let k = 0; k < 441; k++) peak = Math.max(peak, Math.abs(l[k]), Math.abs(r[k]));
    }
    return peak;
  };
  m.tap = (b) => { m.x.button(b, 1); m.run(0.03); m.x.button(b, 0); m.run(0.05); };
  m.with = (held, b) => { m.x.button(held, 1); m.run(0.03); m.tap(b); m.x.button(held, 0); m.run(0.05); };
  m.turn = (e, n) => { m.x.encoder(e, n); m.run(0.05); };
  m.top = () => m.lcd()[0];
  m.bottom = () => m.lcd()[1];
  m.run(0.1);
  return m;
}
const tests = {
  'silent until played, the kick on 4 steps is heard'() {
    const m = machine();
    assert(m.run(0.5) < 0.001);
    for (const s of [1, 5, 9, 13]) m.tap(step(s));
    assert.equal(m.x.light(step(5)), 1);
    m.tap(B.PLAY);
    assert(m.run(1) > 0.1);
    assert.equal(m.x.light(B.PLAY), 1);
  },
  'OSC goes through its screens and CLICK, then starts over'() {
    const m = machine();
    const first = m.top(), seen = [first];
    for (let i = 0; i < 3; i++) { m.tap(B.OSC); seen.push(m.top()); }
    assert.equal(new Set(seen.slice(0, 3)).size, 3);
    assert.equal(seen[3], first);
    assert.match(seen[2], /vol/i);
    assert.equal(m.x.light(B.OSC), 1);
  },
  'LOAD + 8 opens the kit list, PRESETS turns through it, SAVE + 8 saves'() {
    let m = machine();
    m.with(B.LOAD, step(8));
    assert.match(m.top(), /^Load: ?Kit/);
    const before = m.bottom();
    m.turn(PRESETS, 1);
    assert.notEqual(m.bottom(), before);
    m = machine();
    m.with(B.SAVE, step(8));
    assert.match(m.top(), /^Save: ?Kit/);
  },
  'PRESETS turns the selected value'() {
    const m = machine();
    m.turn(SELECT, 1);
    const before = m.bottom();
    m.turn(PRESETS, 1);
    assert.equal(m.bottom().slice(0, 4), before.slice(0, 4));
    assert.notEqual(m.bottom().slice(4, 8), before.slice(4, 8));
  },
  'ALGORITHM chooses the voice, on PERF it leaves the mutes alone'() {
    const m = machine();
    m.turn(ALGORITHM, 1);
    assert.equal(m.x.light(voice(2)), 1);
    assert.equal(m.x.light(voice(1)), 0);
    m.tap(B.PERF);
    const lights = [1, 2, 3, 4, 5, 6, 7].map((v) => m.x.light(voice(v))).join('');
    m.turn(ALGORITHM, 1);
    assert.equal([1, 2, 3, 4, 5, 6, 7].map((v) => m.x.light(voice(v))).join(''), lights);
  },
  'knobs change their rows, PUSH shows the full name'() {
    const m = machine();
    const before = m.bottom();
    m.turn(KNOB1, 1);
    assert.notEqual(m.bottom().slice(0, 4), before.slice(0, 4));
    assert.equal(m.bottom().slice(4, 15), before.slice(4, 15));
    m.tap(B.PUSH);
    assert.match(m.top(), /Coarse/);
  },
  'the selected knob follows the menu, in lists it is the encoder'() {
    const m = machine(), SELECTED = 7;
    m.turn(SELECT, 1); m.turn(SELECT, 1);
    const before = m.bottom();
    m.turn(SELECTED, 1);
    assert.equal(m.bottom().slice(0, 8), before.slice(0, 8));
    assert.notEqual(m.bottom().slice(8, 11), before.slice(8, 11));
    m.tap(B.PUSH);
    const value = m.bottom();
    m.turn(SELECTED, 1);
    assert.notEqual(m.bottom(), value);
    m.with(B.LOAD, step(8));
    const kit = m.bottom();
    m.turn(SELECTED, 1);
    assert.notEqual(m.bottom(), kit);
  },
  'SELECT goes round all screens, forwards and backwards'() {
    const m = machine();
    const round = (name, least, limit = 60) => {
      const seen = [m.top()], header = () => m.top().toLowerCase();
      for (let i = 0; i < limit; i++) { m.turn(SELECT, 1); if (m.top() === seen[0]) break; seen.push(m.top()); }
      assert.equal(m.top(), seen[0], name + ' does not come back');
      const screens = new Set(seen.map((t) => t.toLowerCase())).size;
      assert(screens >= least, name + ': only ' + screens + ' screens');
      const back = [m.top()];
      for (let i = 1; i < seen.length; i++) { m.turn(SELECT, -1); back.push(m.top()); }
      assert.deepEqual(back.slice(1).reverse(), seen.slice(1), name + ' backwards');
      console.log('    ' + name.padEnd(12) + screens + ' screens, ' + seen.length + ' settings');
    };
    round('OSC', 3);
    m.tap(B.AEG); round('AEG', 1);
    m.tap(B.MIX); round('MIX', 3);
    m.tap(B.PERF); round('PERF', 3);
    m.with(B.SHIFT, B.PERF); round('TRACK', 3);
    m.with(B.SHIFT, step(15)); round('EFFECT', 5);
    m.with(B.SHIFT, step(12)); round('CONFIG', 5);
    for (let v = 4; v <= 7; v++) { m.tap(B.VOICE); m.tap(voice(v)); m.tap(B.OSC); round('OSC voice ' + v, 2); }
    // the arrow keys: left and right are SELECT, up raises the value also after PUSH
    const first = m.top();
    m.turn(SELECT, 1); assert.notEqual(m.top(), first); m.turn(SELECT, -1); assert.equal(m.top(), first);
    m.turn(KNOB1, 1);
    m.tap(B.PUSH);
    const value = () => parseInt(m.bottom(), 10), start = value();
    m.turn(7, 1); assert.equal(value(), start + 1);
  },
  'every engine plays'() {
    // stream needs files, midi has no sound of its own
    const names = new Set();
    for (let n = 0; n < 13; n++) {
      const m = machine();
      m.with(B.SHIFT, step(8));
      for (let i = 0; i < 15; i++) m.turn(SELECT, -1);
      for (let i = 0; i < n; i++) m.turn(SELECT, 1);
      const name = /\[(.+)\]/.exec(m.bottom())[1];
      names.add(name);
      m.tap(B.PUSH);
      m.run(0.1);
      for (const s of [1, 5, 9, 13]) m.tap(step(s));
      m.tap(B.PLAY);
      const peak = m.run(1);
      console.log('    ' + name.padEnd(10) + peak.toFixed(3));
      if (!['stream', 'midi'].includes(name)) assert(peak > 0.01, name + ' is silent');
    }
    assert.equal(names.size, 13);
  },
  'the engine stream plays WAV files of a card, whatever is turned on it'() {
    const wav = (frames, channels) => {
      const b = Buffer.alloc(44 + frames * channels * 2);
      b.write('RIFF', 0); b.writeUInt32LE(b.length - 8, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20);
      b.writeUInt16LE(channels, 22); b.writeUInt32LE(44100, 24); b.writeUInt32LE(88200 * channels, 28); b.writeUInt16LE(2 * channels, 32);
      b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(b.length - 44, 40);
      for (let i = 0; i < frames * channels; i++) b.writeInt16LE(Math.round(12000 * Math.sin(i / channels / 12)), 44 + i * 2);
      return new Uint8Array(b);
    };
    const files = [[['01-LONG.WAV', wav(88200, 1)], ['02-SHORT.WAV', wav(700, 2)], ['03-TINY.WAV', wav(5, 1)]], [['01-TINY.WAV', wav(1, 1)]]];
    for (const [n, list] of files.entries()) {
      const m = new Machine(wasm);
      m.format(); m.mkdir('/streams');
      for (const [name, data] of list) assert.equal(m.addFile('/streams/' + name, data), 0);
      setUp(m, null);
      m.with(B.SHIFT, step(8));
      for (let i = 0; i < 15; i++) m.turn(SELECT, -1);
      for (let i = 0; i < 13 && !m.bottom().includes('[stream]'); i++) m.turn(SELECT, 1);
      m.tap(B.PUSH);
      m.run(0.3);
      for (const s of [1, 5, 9, 13]) m.tap(step(s));
      m.tap(B.PLAY);
      if (n === 0) assert(m.run(1) > 0.05, 'stream is silent');
      m.tap(B.OSC);
      let r = 7;
      const random = (k) => (r = (r * 48271) % 2147483647) % k;
      for (let i = 0; i < 250; i++) {
        m.turn(KNOB1 + random(4), random(41) - 20);
        if (random(12) === 0) m.tap([B.OSC, B.PLAY, voice(1)][random(3)]);
        m.run(0.05);
      }
    }
  },
  'a held step gets its own value, also with an LFO on the same setting'() {
    // VA comes with an LFO on its filter
    for (const engine of ['', 'VA']) {
      const m = machine();
      m.tap(voice(3));
      if (engine) {
        m.with(B.SHIFT, step(8));
        for (let i = 0; i < 15; i++) m.turn(SELECT, -1);
        for (let i = 0; i < 13 && !m.bottom().includes('[' + engine + ']'); i++) m.turn(SELECT, 1);
        m.tap(B.PUSH);
      }
      for (const s of [1, 5, 9, 13]) m.tap(step(s));
      m.tap(B.FILTER);
      assert.match(m.top(), /^frq/i);
      const value = m.bottom();
      m.tap(B.PLAY);
      m.run(2);
      // a dark hit is the one of step 5: once in 4, whether the button is held or not
      const dark = () => {
        const hits = [];
        for (let i = 0; i < 8; i++) {
          let energy = 0, change = 0, last = 0;
          const l = new Float32Array(441), r = new Float32Array(441);
          for (let k = 0; k < 50; k++) {
            m.render(l, r);
            for (const v of l) { energy += v * v; change += (v - last) ** 2; last = v; }
          }
          hits.push(Math.sqrt(change / energy));
        }
        const usual = hits.slice().sort()[4];
        return hits.filter((h) => h < 0.6 * usual).length;
      };
      m.x.button(step(5), 1);
      m.run(1);
      m.turn(KNOB1, -100);
      m.run(1.95);
      assert.equal(dark(), 2, engine + ', held');
      m.x.button(step(5), 0);
      m.run(2);
      assert.equal(m.bottom(), value);
      assert.equal(dark(), 2, engine + ', released');
    }
  },
  'SHIFT + PERF: held steps play alone, knob 4 rotates a track'() {
    const m = machine();
    let now = 0;
    // the times of the hits in 1/16 (bpm 120), by the jumps of the loudness
    const hits = (bars) => {
      const l = new Float32Array(221), r = new Float32Array(221), out = [];
      let before = 1, last = -9;
      for (let i = 0; i < bars * 400; i++, now += 221 / 44100) {
        m.render(l, r);
        const e = Math.max(...l.map(Math.abs));
        if (e > 0.01 && e > 3 * before && now - last > 0.06) out.push((last = now) * 8);
        before = e;
      }
      return out;
    };
    const wait = (s) => { m.run(s); now += s; };
    const gaps = (h) => h.slice(1).map((t, i) => Math.round(t - h[i])).join();
    m.tap(voice(6));
    m.tap(step(1));
    m.with(B.SHIFT, B.PERF);
    assert.match(m.top(), /^len stp rot mov/i);
    m.tap(B.PLAY);
    now = 0;
    const plain = hits(4);
    assert.equal(gaps(plain), '16,16,16');
    for (const s of [1, 5, 7]) { m.x.button(step(s), 1); wait(0.03); }
    wait(0.5);
    assert.match(gaps(hits(1)), /^3,3,3,3/);
    m.x.button(step(5), 0); wait(0.5);
    assert.match(gaps(hits(1)), /^2,2,2,2/);
    m.x.button(step(7), 0); wait(0.5);
    assert.match(gaps(hits(1)), /^1,1,1,1,1,1/);
    m.x.button(step(1), 0); wait(0.5);
    // back where it would have been
    const phase = (h) => Math.round(((h - plain[0]) % 16 + 16) % 16) % 16;
    const after = hits(3);
    assert.equal(gaps(after).split(',')[0], '16');
    assert.equal(phase(after[0]), 0);
    const turn = (n) => { m.x.encoder(KNOB1 + 3, n); wait(2.1); };
    turn(1); assert.match(m.bottom(), / 0 *$/, 'the first click away from 0');
    turn(3); assert.match(m.bottom(), / 3 *$/);
    assert.equal(phase(hits(2)[0]), 3);
    turn(-20); assert.match(m.bottom(), / 0 *$/, 'a fast turn stops at 0');
    turn(-20);
    assert.match(m.bottom(), /-16 *$/);
    assert.equal(phase(hits(2)[0]), 0);
    turn(14); assert.match(m.bottom(), /- ?2 *$/);
    assert.equal(phase(hits(2)[0]), 14);
    m.with(B.SHIFT, step(13));
    wait(2.1);
    assert.match(m.bottom(), / 0 *$/, 'RELOAD');
  },
  'mov moves the steps and their lights, SAVE keeps them'() {
    const m = machine();
    const lit = () => [...Array(16).keys()].filter((i) => m.x.light(step(i + 1)) === 1).map((i) => i + 1).join();
    const mov = (n) => { m.turn(KNOB1 + 3, n); m.run(0.2); };
    for (const s of [1, 5, 15]) m.tap(step(s));
    m.tap(voice(2));
    m.tap(step(3));
    m.tap(voice(1));
    m.with(B.SHIFT, B.PERF);
    assert.equal(lit(), '1,5,15');
    mov(4);
    assert.match(m.bottom(), / 3 *$/);
    assert.equal(lit(), '2,4,8');
    m.tap(voice(2));
    assert.match(m.bottom(), / 0 *$/, 'the other track');
    assert.equal(lit(), '3');
    m.tap(voice(1));
    assert.match(m.bottom(), / 3 *$/);
    mov(-3);
    assert.equal(lit(), '1,5,15', 'back at 0');
    mov(-2);
    assert.match(m.bottom(), /- ?1 *$/);
    assert.equal(lit(), '4,14,16');
    m.with(B.SAVE, step(16));
    assert.match(m.top(), /^Save Pattern/);
    for (let i = 0; i < 15; i++) m.tap(B.PUSH);	// goes through the name to OK
    m.run(0.5);
    m.with(B.SHIFT, B.PERF);
    assert.match(m.bottom(), / 0 *$/, 'saved: that is 0 now');
    assert.equal(lit(), '4,14,16');
  },
  'the spiral delay sounds, holds with fbk at the end and starts empty'() {
    const m = machine();
    m.tap(step(1));
    m.tap(B.MIX); m.tap(B.MIX); m.tap(B.MIX);
    assert.match(m.top(), /^fx +rev/i);
    m.turn(KNOB1, 127);
    m.with(B.SHIFT, step(15));
    assert.match(m.top(), /^typ/i);
    const type = (knob, name) => { for (let i = 0; i < 9 && !m.bottom().includes(name); i++) m.turn(knob, 1); assert(m.bottom().includes(name), m.bottom()); };
    m.turn(KNOB1, -9);
    type(KNOB1, 'tap');
    assert.match(m.bottom(), /Fre/);
    type(KNOB1, 'spi');
    assert.match(m.bottom(), /Spi/);
    for (let i = 0; i < 9 && !/^frq/i.test(m.top()); i++) m.turn(SELECT, 1);
    assert.match(m.top(), /^frq tim sid fbk/i);
    m.turn(KNOB1 + 3, 127);
    m.tap(B.PLAY); m.run(1); m.tap(B.PLAY);
    m.run(5);
    const held = m.run(1);
    assert(held > 0.01 && held <= 1, 'holds: ' + held);
    for (const sid of [-127, 63, 127]) for (const frq of [-127, 127]) { m.turn(KNOB1 + 2, sid); m.turn(KNOB1, frq); const p = m.run(1); assert(p <= 1, 'peak ' + p); }
    m.turn(KNOB1 + 3, -127); m.run(3);
    assert(m.run(1) < 0.001, 'ends without feedback');
  },
  'control all: PERF, then SHIFT, changes all voices until PERF is let go'() {
    const m = machine();
    // (back on the PERF page, a voice button would mute)
    const values = () => m.tap(B.FILTER) || [1, 2, 3, 4, 5, 6].map((v) => { m.tap(voice(v)); m.run(0.1); return m.bottom().slice(0, 4).trim(); }).join();
    const first = () => { for (let i = 0; i < 6 && !/^frq|^fil/i.test(m.top()); i++) m.turn(SELECT, -1); };
    m.tap(B.FILTER); first();
    const before = values();
    for (const turned of [() => m.turn(KNOB1, -5), () => m.turn(PRESETS, -5)]) {
      m.x.button(B.PERF, 1); m.run(0.03);
      m.with(B.SHIFT, B.FILTER);
      assert.equal(m.x.light(B.SHIFT), 1, 'its light stays on');
      turned(); m.run(0.2);
      const now = values(), old = before.split(',');
      now.split(',').forEach((v, i) => assert(v !== old[i], 'voice ' + (i + 1) + ': ' + before + ' / ' + now));
      m.x.button(B.PERF, 0); m.run(0.3);
      assert.equal(m.x.light(B.SHIFT), 0);
      assert.equal(values(), before);
    }
    // the other way round: the page of SHIFT + PERF
    m.with(B.SHIFT, B.PERF);
    assert.match(m.top(), /^len stp rot mov/i);
  },
  'the wavetables that come with it are loaded and sound at every pos'() {
    assert.equal(waves.length, 5);
    const m = machine();
    m.with(B.SHIFT, step(8));
    for (let i = 0; i < 15; i++) m.turn(SELECT, -1);
    for (let i = 0; i < 13 && !m.bottom().includes('[wavetable]'); i++) m.turn(SELECT, 1);
    m.tap(B.PUSH);
    m.run(0.1);
    for (const s of [1, 5, 9, 13]) m.tap(step(s));
    m.tap(B.PLAY);
    assert.match(m.top(), /^pos sub swv wav/i);
    const seen = new Set();
    m.turn(KNOB1 + 3, -20);
    for (let w = 0; w < 5; w++) {
      m.turn(KNOB1, -127);
      const peaks = [];
      for (let p = 0; p < 5; p++) { peaks.push(m.run(1).toFixed(3)); m.turn(KNOB1, 31); }
      console.log('    ' + waves[w][0].padEnd(14) + peaks.join(' '));
      // some cycles of the crackle are nearly empty on purpose
      assert(peaks.every((x) => x > (waves[w][0].includes('CRACK') ? 0.005 : 0.05)) && Math.max(...peaks) > 0.05, waves[w][0]);
      seen.add(m.bottom().slice(12));
      m.turn(KNOB1 + 3, 1);
    }
    assert.equal(seen.size, 5);
  },
  'a wavetable folder of your own stays as it is'() {
    const own = new Machine(wasm);
    own.format();
    own.mkdir('/WAVETA~1');
    own.addFile('/WAVETA~1/MINE.WAV', waves[0][1]);
    assert.equal(own.x.disk_lacksWaves(), 0);
    assert.equal(own.boot(null, 1, waves), 0);
    own.path('/WAVETA~1/' + waves[1][0]);
    assert.notEqual(own.x.transfer_exists(), 1);
  },
  'the organ of 0.8 is replaced on a card that has it'() {
    const old = new Machine(wasm);
    old.format();
    old.mkdir('/WAVETA~1');
    for (const [name, data] of waves) if (name !== '02-CRACK.WAV') old.addFile('/WAVETA~1/' + name, data);
    old.addFile('/WAVETA~1/02-ORGAN.WAV', new Uint8Array(42674));
    assert.equal(old.boot(null, 1, waves), 0);
    const has = (name) => { old.path('/WAVETA~1/' + name); return old.x.transfer_exists(); };
    assert.equal(has('02-ORGAN.WAV'), 0);
    assert(waves.every(([name]) => has(name)));
  },
  'the panel of the LXR: faders, OSC and CLICK have buttons of their own'() {
    const m = machine(), OSC = 41, CLICK = 42;
    m.tap(CLICK);
    assert(m.x.light(CLICK) && !m.x.light(OSC), 'CLICK is on');
    m.tap(OSC);
    assert(m.x.light(OSC) && !m.x.light(CLICK), 'OSC is on');
    m.tap(step(1));
    m.tap(B.PLAY);
    m.run(1);
    assert(m.run(2.1) > 0.01);
    m.x.fader(0, 0);
    m.run(1);
    assert(m.run(2.1) < 0.001, 'fader 1 down');
    m.x.fader(0, 1);
    assert(m.run(2.1) > 0.01, 'and up');
  },
  async 'a project goes out as ZIP and comes back, on another place, with everything in it'() {
    const m = machine(), p = new P.Projects(async (d) => m.files(d));
    assert.equal((await p.names())[0], 'Init');
    for (const s of [1, 4, 7]) m.tap(step(s));
    m.tap(B.FILTER); m.turn(KNOB1, -30);
    const sound = m.bottom();
    assert.notEqual(m.x.project_open(9), 0);	// nothing there: a new one
    assert.notEqual(m.bottom(), sound);
    assert.equal(m.x.light(step(4)), 0);
    // as an LXR-02 saves it: all 64 of each
    const files = await p.read(0);
    assert.equal(files.length, 2 + 3 * 64);
    const found = P.findProjects(await P.unzip(P.zip(files.map(([n, d]) => ['card/PROJ05/' + n.toLowerCase(), d]))));
    assert.equal(found.length, 1);
    assert.equal(found[0].folder, 'PROJ05');
    assert.deepEqual(new Map(found[0].files), new Map(files));
    await p.write(4, found[0].files);
    assert.deepEqual(new Map(await p.read(4)), new Map(files));
    assert.equal((await p.names())[4], 'Init');
    // writing it again replaces it
    const less = P.projectFor(files, 32);
    assert.equal(less.files.length, 2 + 3 * 32);
    assert.equal(less.left, 0);
    await p.write(4, less.files);
    assert.equal((await p.read(4)).length, 98);
    // opened: the places without files are filled
    assert.equal(m.x.project_open(4), 0);
    assert.equal((await p.read(4)).length, 194);
    m.run(0.2);
    // nothing leads out of the folder, and a damaged file is not written
    await assert.rejects(p.call(P.FILES.READ, 4, [0, 0, 0, 0], [...'../proj00/x.x'].slice(0, 12).map((c) => c.charCodeAt(0))));
    await assert.rejects(p.call(P.FILES.NAME, 64));
    await p.call(P.FILES.BEGIN, 5);
    await assert.rejects(p.call(P.FILES.WRITE, 5, [8, 0, 0, 0], [1, 2, 3, 4], [...'PRJ.NFO'.padEnd(12, '\0')].map((c) => c.charCodeAt(0))), /damaged/);
    assert.equal((await p.names())[5], null);
  },
  async 'what is saved in a project is there after ZIP and opening'() {
    const m = machine(), p = new P.Projects(async (d) => m.files(d));
    for (const s of [1, 4, 7]) m.tap(step(s));
    m.tap(B.FILTER); m.turn(KNOB1, -30);
    const sound = m.bottom();
    m.with(B.SAVE, step(11));
    assert.match(m.top() + m.bottom(), /Project/i);
    m.tap(B.PUSH);
    assert.match(m.bottom(), /Edit Name/);
    m.tap(B.PUSH); m.run(0.3);
    const files = await p.read(0);
    m.x.project_open(20);
    await p.write(7, files);
    assert.equal(m.x.project_open(7), 0);
    m.run(0.2);
    m.tap(B.VOICE); m.tap(B.FILTER);
    assert.equal(m.bottom(), sound);
    assert.deepEqual([1, 2, 4, 7].map((s) => m.x.light(step(s))), [1, 0, 1, 1]);
  },
  'messages for USB MIDI: 7 bits, and damage is seen'() {
    const bytes = Uint8Array.from({ length: 540 }, (_, i) => i * 37 & 255), packed = P.filesPack(bytes);
    assert(packed.every((b) => b < 128));
    assert(packed.length < 636);				// the most that the FM-1 takes: 640
    assert.deepEqual(P.filesUnpack(packed), bytes);
    packed[99] ^= 4;
    assert.equal(P.filesUnpack(packed), null);
  },
  'MIDI in plays the selected voice, or the voices with the channel'() {
    const m = machine();
    const heard = (...message) => { m.run(1.5); m.x.midi_in(...message); return m.run(0.5) > 0.01; };
    assert(heard(0x93, 60, 100, 1), 'any channel, selected voice');
    assert(!heard(0x83, 60, 0, 1), 'note off');
    assert(!heard(0x93, 60, 100, 0), 'no voice has channel 4');
    assert(heard(0x90, 48, 100, 0), 'channel 1, the note set as nte');
    assert(!heard(0x90, 60, 100, 0), 'another note than nte');
    m.midiOut();
    m.x.midi_in(0x95, 64, 90, 1);	// one voice only: one note goes on to the output
    assert.deepEqual(m.midiOut().filter((x) => x[0] >> 4 === 9).map((x) => x[1]), [64]);
    m.x.midi_in(0xB0, 1, 20, 1);	// the DJ filter
    m.run(0.5);
  },
  'MIDI out sends notes and clock at the right time'() {
    const m = machine();
    for (const s of [1, 5, 9, 13]) m.tap(step(s));
    m.tap(B.PLAY);
    m.midiOut();
    const notes = [], clocks = [], l = new Float32Array(441), r = new Float32Array(441);
    for (let i = 0; i < 400; i++) m.render(l, r, (frame, messages) => {
      for (const x of messages) if (x[0] === 0xF8) clocks.push(i * 441 + frame); else if (x[0] >> 4 === 9) { assert.equal(x.length, 3); notes.push(i * 441 + frame); }
    });
    // 120 bpm: a quarter is 22050 frames, 24 clocks
    for (const [list, gap] of [[notes, 22050], [clocks, 22050 / 24]]) {
      assert(list.length > 5);
      for (let i = 1; i < list.length; i++) assert(Math.abs(list[i] - list[i - 1] - gap) < 200, gap + ': ' + (list[i] - list[i - 1]));
    }
  },
  'the card keeps pattern and kit'() {
    const m = machine();
    const card = new Map(m.takeChanges());
    m.tap(step(3)); m.turn(KNOB1, 5);
    const value = m.bottom();
    m.run(6);
    for (const [n, d] of m.takeChanges()) card.set(n, d);
    const again = machine([...card]);
    assert.equal(again.x.light(step(3)), 1);
    assert.equal(again.bottom(), value);
  },
  'a file with a short name can be put on an empty card'() {
    const m = new Machine(wasm);
    assert.equal(m.format(), 0);
    assert.equal(m.mkdir('/WAVETA~1'), 0);
    assert.equal(m.addFile('/WAVETA~1/A.WAV', new Uint8Array(100000)), 0);
    assert.equal(m.boot(null, 1), 0);
  },
  'random playing does not stop it'() {
    for (let seed = 1; seed <= 4; seed++) {
      const m = machine();
      let r = seed * 7919;
      const random = (n) => { r = (r * 1103515245 + 12345) & 0x7fffffff; return (r >> 8) % n; };
      const log = [];
      try {
        for (let i = 0; i < 1500; i++) {
          if (random(3)) { const b = random(41), on = random(2); log.push([b, on]); m.x.button(b, on); }
          else { const e = random(7), s = random(9) - 4; log.push(['enc', e, s]); m.x.encoder(e, s); }
          m.run(0.02);
          m.view();
        }
      } catch (e) { console.log('seed', seed, JSON.stringify(log.slice(-15)), m.lcd()); throw e; }
    }
  },
};
// node test/run.js, or with a part of the names: only these
(async () => {
  let failed = 0;
  for (const [name, test] of Object.entries(tests)) {
    if (process.argv[2] && !name.includes(process.argv[2])) continue;
    try { await test(); console.log('ok   ' + name); } catch (e) { failed++; console.log('FAIL ' + name + '\n' + e.stack.split('\n').slice(0, 8).join('\n')); }
  }
  process.exit(failed ? 1 : 0);
})();
