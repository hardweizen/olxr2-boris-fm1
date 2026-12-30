// Projects of the LXR: folders of small files. Lists, reads and writes them in the page's memory or in an FM-1 over USB MIDI, both through
// src/fm1_files.c. Used by the page and by the tests.
// Copyright (C) 2026 OLXR2+boris contributors, SPDX-License-Identifier: GPL-3.0-only
const FILES = { HELLO: 0, NAME: 1, LIST: 2, READ: 3, BEGIN: 4, PUT: 5, WRITE: 6, END: 7, PART: 512, LARGEST: 5120 };
const FILES_ERRORS = ['', 'it could not be read or written', 'the sequencer runs, stop it first', 'its memory is full', 'a file arrived damaged'];

const crcTable = Array.from({ length: 256 }, (_, n) => { for (let i = 0; i < 8; i++) n = n & 1 ? n >>> 1 ^ 0xEDB88320 : n >>> 1; return n >>> 0; });
function crc32(data) {
  let c = 0xFFFFFFFF;
  for (const b of data) c = crcTable[(c ^ b) & 255] ^ c >>> 8;
  return ~c >>> 0;
}
const le = (value, bytes = 4) => Array.from({ length: bytes }, (_, i) => value >>> 8 * i & 255);
const toNumber = (d, at, bytes = 4) => { let n = 0; for (let i = bytes - 1; i >= 0; i--) n = n * 256 + d[at + i]; return n; };
const toText = (d) => { let s = ''; for (const c of d) { if (!c) break; s += String.fromCharCode(c); } return s; };
const toName = (name) => Uint8Array.from({ length: 12 }, (_, i) => name.charCodeAt(i) || 0);

// the messages of USB MIDI: a sum behind the bytes, then 7 bytes in 8 of 7 bits
function filesPack(bytes) {
  const all = [...bytes, ...le(crc32(bytes))], out = [];
  for (let i = 0; i < all.length; i += 7) {
    const seven = all.slice(i, i + 7);
    out.push(seven.reduce((high, b, k) => high | b >> 7 << k, 0), ...seven.map((b) => b & 127));
  }
  return out;
}
function filesUnpack(data) {	// null: damaged
  const out = [];
  for (let i = 0; i < data.length; i++) if (i % 8) out.push(data[i] | (data[i - i % 8] >> (i % 8 - 1) & 1) << 7);
  const end = out.length - 4;
  return end > 0 && toNumber(out, end) === crc32(out.slice(0, end)) ? Uint8Array.from(out.slice(0, end)) : null;
}

class Projects {
  constructor(ask) { this.ask = ask; }	// ask(bytes): a promise of the answer
  async call(kind, project, ...parts) {
    const answer = await this.ask(Uint8Array.from([kind, project, ...parts.flatMap((p) => [...p])]));
    if (answer[0]) { const e = new Error(FILES_ERRORS[answer[0]] || 'unknown answer'); e.code = answer[0]; throw e; }
    return answer.subarray(1);
  }
  async hello() {
    const [version, projects, patterns, used] = await this.call(FILES.HELLO, 0);
    if (version !== 1) throw new Error('page and FM-1 have different versions');
    return { projects, patterns, used };
  }
  // [name or null if there is none]
  async names() {
    const { projects } = await this.hello(), out = [];
    for (let p = 0; p < projects; p++) {
      const d = await this.call(FILES.NAME, p);
      out.push(d[0] ? toText(d.subarray(1, 9)).trim() || 'no name' : null);
    }
    return out;
  }
  // [name, bytes] of all its files
  async read(project, progress = () => {}) {
    const list = [];
    for (let d; (d = await this.call(FILES.LIST, project, le(list.length, 2))).length;)
      for (let i = 0; i < d.length; i += 16) list.push([toText(d.subarray(i + 4, i + 16)), toNumber(d, i)]);
    const files = [], total = list.reduce((n, [, size]) => n + size, 0);
    let done = 0;
    for (const [name, size] of list) {
      const data = new Uint8Array(size);
      for (let at = 0; at < size;) {
        const part = await this.call(FILES.READ, project, le(at), toName(name));
        if (!part.length) throw new Error('a file is shorter than expected');
        data.set(part, at);
        at += part.length;
        done += part.length;
        progress(done / total);
      }
      files.push([name, data]);
    }
    return files;
  }
  // the old project stays until everything is written
  async write(project, files, progress = () => {}) {
    const total = files.reduce((n, [, data]) => n + data.length, 0);
    let done = 0;
    await this.call(FILES.BEGIN, project);
    for (const [name, data] of files) {
      for (let tries = 0; ; tries++) {
        for (let at = 0; at < data.length; at += FILES.PART) await this.call(FILES.PUT, project, [at / FILES.PART], data.subarray(at, at + FILES.PART));
        try { await this.call(FILES.WRITE, project, le(data.length), le(crc32(data)), toName(name)); break; } catch (e) { if (e.code !== 4 || tries > 2) throw e; }
      }
      done += data.length;
      progress(done / total);
    }
    await this.call(FILES.END, project);
  }
}

// ---------------------------------------------------------------- what belongs to a project
// the place of a kit, pattern or song: 05-NAME.SND, of old versions P005.SND
const projectPlace = (name) => { const m = /^(?:(\d\d)-.*|P(\d\d\d))\.(SND|PAT|SNG)$/i.exec(name); return m ? Number(m[1] || m[2]) : -1; };
const isProjectFile = (name) => /^(GLO\.CFG|PRJ\.NFO)$/i.test(name) || projectPlace(name) >= 0;
// for a device with fewer patterns. left: how many patterns that are not empty stay behind
function projectFor(files, patterns) {
  const fit = files.filter(([name, data]) => isProjectFile(name) && projectPlace(name) < patterns && data.length <= FILES.LARGEST);
  // the empty ones are all alike. (The first 8 bytes are the name)
  const content = files.filter(([name]) => /\.PAT$/i.test(name)).map(([name, data]) => [projectPlace(name), crc32(data.subarray(8))]);
  const count = new Map();
  for (const [, sum] of content) count.set(sum, (count.get(sum) || 0) + 1);
  const empty = [...count].filter(([, n]) => n > 1).sort((a, b) => b[1] - a[1])[0];
  return { files: fit, left: content.filter(([place, sum]) => place >= patterns && !(empty && sum === empty[0])).length };
}
const projectName = (files) => { const f = files.find(([name]) => /^PRJ\.NFO$/i.test(name)); return f ? toText(f[1].subarray(0, 8)).trim() || 'no name' : 'no name'; };

// the LXR's file system has short names (8.3) only
function shortName(name, used) {
  const dot = name.lastIndexOf('.');
  let base = (dot > 0 ? name.slice(0, dot) : name).toUpperCase(), end = dot > 0 ? name.slice(dot + 1).toUpperCase().slice(0, 3) : '';
  const clean = base.replace(/[^A-Z0-9_\-!#$%&'()@^`{}~]/g, '');
  const make = (b) => end ? b + '.' + end : b;
  let out = make(clean);
  if (clean !== base || clean.length > 8)
    for (let i = 1; used.has(out = make(clean.slice(0, i > 9 ? 5 : 6) + '~' + i)); i++);
  used.add(out);
  return out;
}
// from [path, bytes] of a folder or a ZIP: { folder, files } of each project in there
function findProjects(list) {
  const folders = new Map();
  for (const [path, data] of list) {
    const parts = path.split('/'), name = parts.pop(), folder = parts.join('/');
    if (name.startsWith('.') || parts.some((p) => p.startsWith('.') || p === '__MACOSX') || !isProjectFile(name) || data.length > FILES.LARGEST) continue;
    if (!folders.has(folder)) folders.set(folder, { folder: parts.pop() || '', files: [], used: new Set() });
    const f = folders.get(folder);
    f.files.push([shortName(name, f.used), data]);
  }
  return [...folders.values()].filter((f) => f.files.some(([name]) => /\.(SND|PAT)$/.test(name))).sort((a, b) => a.folder < b.folder ? -1 : 1);
}

// ---------------------------------------------------------------- ZIP
function zip(files) {	// [path, bytes], not compressed
  const parts = [], directory = [];
  let at = 0;
  for (const [path, data] of files) {
    const name = [...path].map((c) => c.charCodeAt(0) & 127);
    // version, flags, method, time, date (1 January 2026), sum, sizes, length of the name
    const head = [...le(20, 2), ...le(0, 2), ...le(0, 2), ...le(0, 2), ...le(46 << 9 | 1 << 5 | 1, 2), ...le(crc32(data)), ...le(data.length), ...le(data.length), ...le(name.length, 2), 0, 0];
    parts.push(Uint8Array.from([0x50, 0x4B, 3, 4, ...head, ...name]), data);
    directory.push(0x50, 0x4B, 1, 2, ...le(20, 2), ...head, ...le(0, 2), ...le(0, 2), ...le(0, 2), ...le(0), ...le(at), ...name);
    at += 30 + name.length + data.length;
  }
  parts.push(Uint8Array.from([...directory, 0x50, 0x4B, 5, 6, 0, 0, 0, 0, ...le(files.length, 2), ...le(files.length, 2), ...le(directory.length), ...le(at), 0, 0]));
  const out = new Uint8Array(parts.reduce((n, p) => n + p.length, 0));
  at = 0;
  for (const p of parts) { out.set(p, at); at += p.length; }
  return out;
}
async function unzip(d) {	// [path, bytes] of the files that can belong to a project
  let end = d.length - 22;
  while (end >= 0 && toNumber(d, end) !== 0x06054B50) end--;
  if (end < 0) throw new Error('this is not a ZIP file');
  const out = [];
  for (let n = toNumber(d, end + 10, 2), at = toNumber(d, end + 16); n--;) {
    if (toNumber(d, at) !== 0x02014B50) throw new Error('the ZIP file is damaged');
    const method = toNumber(d, at + 10, 2), sum = toNumber(d, at + 16), packed = toNumber(d, at + 20), size = toNumber(d, at + 24), length = toNumber(d, at + 28, 2), from = toNumber(d, at + 42);
    const path = toText(d.subarray(at + 46, at + 46 + length));
    at += 46 + length + toNumber(d, at + 30, 2) + toNumber(d, at + 32, 2);
    if (!isProjectFile(path.split('/').pop()) || size > FILES.LARGEST) continue;
    const start = from + 30 + toNumber(d, from + 26, 2) + toNumber(d, from + 28, 2);
    let data = d.slice(start, start + packed);
    if (method === 8) data = new Uint8Array(await new Response(new Blob([data]).stream().pipeThrough(new DecompressionStream('deflate-raw'))).arrayBuffer());
    if (data.length !== size || crc32(data) !== sum) throw new Error('the ZIP file is damaged');
    out.push([path, data]);
  }
  return out;
}

// ---------------------------------------------------------------- an FM-1 on a cable
// frames: F0 7D 4F 58 number ... F7, answered with F0 7D 4F 59 number ... F7
async function findFm1(midi, wait = 700) {
  const inputs = [...midi.inputs.values()];
  let number = 0, waiting = null;
  const heard = (e) => {
    const d = e.data;
    if (waiting && d[0] === 0xF0 && d[1] === 0x7D && d[2] === 0x4F && d[3] === 0x59 && d[4] === waiting.number) {
      const answer = filesUnpack(d.subarray(5, d.length - 1));
      if (answer) waiting.done(answer);
    }
  };
  for (const i of inputs) i.addEventListener('midimessage', heard);
  await Promise.all(inputs.map((i) => i.open().catch(() => {})));	// one that another program uses
  const send = (outputs, bytes, time) => new Promise((done, fail) => {
    const mine = waiting = { number: number = number + 1 & 127, done: (a) => { clearTimeout(timer); done(a); } };
    const frame = [0xF0, 0x7D, 0x4F, 0x58, mine.number, ...filesPack(bytes), 0xF7];
    const timer = setTimeout(() => fail(new Error('the FM-1 does not answer')), time);
    for (const o of outputs) try { o.send(frame); } catch (e) { /* the next one */ }
  });
  const close = () => { for (const i of inputs) { i.removeEventListener('midimessage', heard); i.close().catch(() => {}); } };
  // likely names first. Under Linux the name can be anything
  const all = [...midi.outputs.values()].filter((o) => o.state === 'connected'), likely = all.filter((o) => /FM-?1|OLXR|pid\.codes/i.test(o.name || ''));
  for (const output of [...likely, ...all.filter((o) => !likely.includes(o))]) {
    try { await send([output], [FILES.HELLO, 0], wait); } catch (e) { continue; }
    const projects = new Projects(async (bytes) => {
      for (let tries = 0; ; tries++) try { return await send([output], bytes, 8000); } catch (e) { if (tries === 2) throw e; }
    });
    projects.close = close;
    return projects;
  }
  close();
  return null;
}
if (typeof module !== 'undefined') module.exports = { FILES, Projects, projectFor, projectName, findProjects, shortName, zip, unzip, filesPack, filesUnpack, findFm1, crc32 };
