// The compiled firmware with its disk. Runs in the audio worklet, in the page if there is no worklet, and in the tests.
// Copyright (C) 2026 OLXR2+boris contributors, SPDX-License-Identifier: GPL-3.0-only
class Machine {
  constructor(wasm) {
    const none = new Proxy({}, { get: () => () => 0 });
    const module = new WebAssembly.Module(wasm);
    this.x = new WebAssembly.Instance(module, { env: none, wasi_snapshot_preview1: none }).exports;
    this.x.__wasm_call_ctors();
    this.block = this.x.block_size();
    this.at = this.block;
    this.volume = 1;
  }
  bytes(address, length) { return new Uint8Array(this.x.memory.buffer, address, length); }

  // sectors: Map of number -> 512 bytes, as saved by takeChanges(). waves: [name, bytes] of the wavetables that
  // come with it, for a card without a folder of its own
  boot(sectors, seed, waves) {
    if (sectors) for (const [n, data] of sectors) this.bytes(this.x.disk_data() + n * 512, 512).set(data);
    if (waves && waves.length) {
      let add = this.x.disk_lacksWaves();
      if (add) this.mkdir('/WAVETA~1');
      // 0.8 came with an organ in place of the crackle
      this.path('/WAVETA~1/02-ORGAN.WAV');
      if (this.x.transfer_remove(42674)) add = 1;
      for (const [name, data] of add ? waves : []) {
        this.path('/WAVETA~1/' + name);
        if (!this.x.transfer_exists()) this.addFile('/WAVETA~1/' + name, data);
      }
    }
    return this.x.boot(seed >>> 0);
  }
  format() { return this.x.disk_format(); }
  path(path) {
    const text = path.slice(0, 120), out = this.bytes(this.x.transfer_path(), 128);
    for (let i = 0; i < text.length; i++) out[i] = text.charCodeAt(i) & 127;
    out[text.length] = 0;
  }
  mkdir(path) { this.path(path); return this.x.transfer_mkdir(); }
  addFile(path, data) {
    this.path(path);
    let error = this.x.transfer_open();
    if (error) return error;
    for (let i = 0; i < data.length && !error; i += 65536) {
      const part = data.subarray(i, i + 65536);
      this.bytes(this.x.transfer_data(), part.length).set(part);
      error = this.x.transfer_write(part.length);
    }
    return this.x.transfer_close() || error;
  }
  // a request for the projects: web/projects.js, src/fm1_files.c
  files(bytes) {
    this.bytes(this.x.files_request(), bytes.length).set(bytes);
    return this.bytes(this.x.files_answer(), this.x.files(bytes.length)).slice();
  }
  takeChanges() {
    const changes = [];
    for (let n = -1; (n = this.x.disk_nextChanged(n + 1)) >= 0;)
      changes.push([n, this.bytes(this.x.disk_data() + n * 512, 512).slice()]);
    return changes;
  }

  // sent(frame, messages): MIDI that belongs to this frame
  render(left, right, sent) {
    for (let i = 0; i < left.length; i++) {
      if (this.at >= this.block) {
        this.pcm = new Int16Array(this.x.memory.buffer, this.x.render(), this.block * 2);
        if (sent) { const messages = this.midiOut(); if (messages.length) sent(i, messages); }
        this.at = 0;
      }
      left[i] = this.pcm[this.at * 2] / 32768 * this.volume;
      right[i] = this.pcm[this.at * 2 + 1] / 32768 * this.volume;
      this.at++;
    }
  }
  // MIDI messages of the firmware since the last call, each an array of bytes
  midiOut() {
    const num = this.x.midi_outCount(), out = [];
    if (num) {
      const b = this.bytes(this.x.midi_out(), num * 4);
      for (let i = 0; i < num * 4; i += 4) out.push(Array.from(b.subarray(i + 1, i + 1 + b[i])));
    }
    return out;
  }
  // the picture if it has changed, and the lights if they have
  view() {
    const out = {};
    if (this.x.screen_update()) out.screen = this.bytes(this.x.screen_data(), 240 * 240 * 4).slice();
    let lights = '';
    for (let i = 0; i < 43; i++) lights += this.x.light(i);
    if (lights !== this.lights) out.lights = this.lights = lights;
    // the LXR's own display: 2 x 16 characters, then the cursor
    const cursor = this.x.lcd_state();
    if (cursor >= 0) {
      const text = [...this.bytes(this.x.lcd_text(), 32), cursor], key = text.join();
      if (key !== this.text) { this.text = key; out.lcd = text; }
    }
    return out.screen || out.lights || out.lcd ? out : null;
  }
  lcd() {
    const text = String.fromCharCode(...this.bytes(this.x.lcd_text(), 32));
    return [text.slice(0, 16), text.slice(16)];
  }
}

// what the page and the machine send each other
class Host {
  constructor(options, post) {
    this.post = post;
    this.count = 0;
    this.idle = 0;
    this.pending = [];
    try {
      this.m = new Machine(options.wasm);
      let error = 0;
      if (options.files) {
        error = this.m.format();
        const failed = [];
        for (const dir of options.files.dirs) this.m.mkdir(dir);
        for (const [path, data] of options.files.files) if (this.m.addFile(path, data)) failed.push(path);
        if (failed.length) post({ failed });
      }
      error = error || this.m.boot(options.files ? null : options.sectors, options.seed, options.waves);
      if (error) throw new Error('disk error ' + error);
      this.m.volume = options.volume;
      post({ ready: true, font: this.m.bytes(this.m.x.font(), 256 * 5).slice() });
    } catch (e) { this.m = null; post({ error: String(e) }); }
  }
  receive(d) {
    if (!this.m) return;
    if (d.button !== undefined) this.m.x.button(d.button, d.pressed ? 1 : 0);
    else if (d.encoder !== undefined) this.m.x.encoder(d.encoder, d.steps);
    else if (d.midi) this.m.x.midi_in(d.midi[0], d.midi[1] || 0, d.midi[2] || 0, d.toSelected ? 1 : 0);
    else if (d.fader !== undefined) this.m.x.fader(d.fader, d.value);
    else if (d.files) this.post({ files: this.m.files(d.files), number: d.number });
    else if (d.open !== undefined) this.post({ files: [this.m.x.project_open(d.open) ? 1 : 0], number: d.number });
    else if (d.volume !== undefined) this.m.volume = d.volume;
  }
  process(left, right, time) {	// time: of the first frame, in seconds
    if (!this.m) return;
    try { this.m.render(left, right, (frame, midi) => this.post({ midi, time: time + frame / 44100 })); } catch (e) { this.m = null; this.post({ error: String(e) }); return; }
    this.count += left.length;
    if (this.count < 1024) return;
    this.count = 0;
    const view = this.m.view();
    if (view) this.post(view);
    if (++this.idle >= 20) {	// twice a second
      this.idle = 0;
      const sectors = this.m.takeChanges();
      if (sectors.length) this.post({ sectors });
    }
  }
}
