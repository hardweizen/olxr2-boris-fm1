// The FM-1's side of "Load from FM-1" and "Save to FM-1", in the simulator: node device/test/projects.js HOST_PROGRAM OUTPUT_DIR
// The requests of web/projects.js become a script, its answers are compared with the files. Copyright (C) 2026 OLXR2+boris contributors, GPL-3.0-only
const fs = require('fs'), path = require('path'), assert = require('assert'), { execFileSync } = require('child_process');
const P = require('../../web/projects.js');
const Machine = new Function(fs.readFileSync(path.join(__dirname, '../../web/machine.js'), 'utf8') + ';return Machine')();
const [host, dir] = process.argv.slice(2).map((p) => path.resolve(p));
const flash = path.join(dir, 'flash.bin'), log = path.join(dir, 'sysex.bin'), script = path.join(dir, 'script.txt');
let last = 0;
function run(requests, before = '') {	// the answers
  const lines = requests.map((r, i) => 'sysex ' + [0xF0, 0x7D, 0x4F, 0x58, i & 127, ...P.filesPack(Uint8Array.from(r)), 0xF7].map((b) => b.toString(16).padStart(2, '0')).join('') + '\nwait 20');
  fs.writeFileSync(script, `wait 2500\n${before}\nsysex_log ${log}\n${lines.join('\n')}\nwait 300\nflash_dump ${flash}\n`);
  fs.rmSync(log, { force: true });
  const env = { ...process.env, ASAN_OPTIONS: 'detect_leaks=0' };
  if (last++) env.FM1B_FLASH = flash;
  fs.writeFileSync(path.join(dir, 'host.log'), execFileSync(host, [script, dir], { env, maxBuffer: 1 << 28 }));
  const d = fs.readFileSync(log), out = [];
  for (let at = 0, end; at < d.length; at = end + 1) {
    end = d.indexOf(0xF7, at);
    assert.deepEqual([...d.subarray(at, at + 5)], [0xF0, 0x7D, 0x4F, 0x59, out.length & 127]);
    out.push(P.filesUnpack(d.subarray(at + 5, end)));
    assert(out[out.length - 1], 'damaged answer');
  }
  assert.equal(out.length, requests.length, 'answers');
  return out;
}
(async () => {
  // a project of 64 patterns, some of them with random notes
  const m = new Machine(fs.readFileSync(path.join(__dirname, '../../build/fm1.wasm')));
  m.boot(null, 1, []);
  const page = new P.Projects(async (d) => m.files(d)), all = await page.read(0);
  let seed = 1;
  const random = () => (seed = seed * 48271 % 2147483647) / 2147483647;
  for (const [name, data] of all) if (/^(0[1-9]|4\d)-.*PAT$/.test(name)) for (let i = 14; i < 3500; i += 8) if (random() < 0.3) for (const k of [0, 1, 2]) data[i + k] = random() * 128;
  const { files, left } = P.projectFor(all, 32);
  assert.equal(left, 10);
  assert.equal(files.length, 98);

  const requests = [], record = new P.Projects(async (d) => { requests.push([...d]); return Uint8Array.of(0); });
  await record.write(5, files);
  requests.push([...requests[requests.length - 1]]);	// repeated, as if the answer was lost
  let a = run([[0, 0], [1, 0], [1, 5], ...requests, [1, 5], [0, 0]]);
  assert.deepEqual([...a[0]].slice(0, 4), [0, 1, 32, 32]);
  assert.equal(a[1][1], 1);
  assert.equal(a[2][1], 0);
  assert(a.every((x) => x[0] === 0), 'an error: ' + a.findIndex((x) => x[0]));
  assert.equal(String.fromCharCode(...a[a.length - 2].subarray(1, 6)), '\x01Init');
  console.log(`written: ${requests.length} messages, memory ${a[0][4]} % -> ${a[a.length - 1][4]} %`);

  // after switching off and on: the same files
  const reads = files.flatMap(([name, data]) => Array.from({ length: Math.ceil(data.length / 512) }, (_, i) => [3, 5, i * 512 & 255, i * 2, 0, 0, ...Array.from({ length: 12 }, (_, k) => name.charCodeAt(k) || 0)]));
  a = run([...[0, 31, 62, 93, 124].map((n) => [2, 5, n, 0]), ...reads]);
  const names = a.slice(0, 5).flatMap((x) => Array.from({ length: (x.length - 1) / 16 }, (_, i) => String.fromCharCode(...x.subarray(5 + i * 16, 17 + i * 16)).replace(/\0+$/, '')));
  assert.deepEqual([...new Set(names)].sort(), files.map(([n]) => n).sort());
  let at = 5;
  for (const [name, data] of files) {
    const parts = [];
    for (let i = 0; i < data.length; i += 512) { assert.equal(a[at][0], 0); parts.push(...a[at++].subarray(1)); }
    assert.deepEqual(Uint8Array.from(parts), data, name);
  }
  console.log(`read after a restart: ${files.length} files, the same`);

  // nothing while the sequencer runs; damaged messages get no answer; a full memory keeps the old project
  a = run([[0, 0], [4, 6]], 'tap PLAY\nwait 300');
  assert(a.every((x) => x[0] === 2), 'locked');
  const noise = files.map(([name, data]) => [name, data.map(() => random() * 256)]);
  const full = [], sender = new P.Projects(async (d) => { full.push([...d]); return Uint8Array.of(0); });
  for (let p = 6; p < 8; p++) await sender.write(p, noise);
  a = run([...full, [1, 5], [1, 7], [0, 0], reads[0]]);
  assert(a.some((x) => x[0] === 3), 'full');
  const [five, , used, first] = a.slice(-4);
  assert.equal(five[1], 1);
  assert.deepEqual(first.subarray(1), files[0][1].subarray(0, 512));
  // the page stops at the first error: what was written of the new project makes room again
  const end = a.findIndex((x) => x[0]) + 1;
  a = run([[0, 0], ...full.slice(full.findIndex((x) => x[1] === 7)), [0, 0], [1, 7]]);
  const stop = a.findIndex((x) => x[0]);
  if (stop > 0) a = run([...full.slice(full.findIndex((x) => x[1] === 7)).slice(0, stop), [0, 0], [1, 7], [1, 5]]);
  assert.equal(a[a.length - 2][1], 0, 'no half project');
  assert.equal(a[a.length - 1][1], 1);
  console.log(`after it: memory ${a[a.length - 3][4]} %`);
  console.log(`full: refused at message ${end} of ${full.length}, memory ${used[4]} %, the other project is still there`);
})().catch((e) => { console.log('FAIL ' + e.stack); process.exit(1); });
