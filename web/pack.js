// Puts page, program and firmware into one HTML file.
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const read = (f) => fs.readFileSync(path.join(__dirname, f), 'utf8');
const put = (page, mark, text) => {
  if (page.split(mark).length !== 2) throw new Error(mark);
  return page.split(mark).join(text);
};
const root = path.join(__dirname, '..');
const wasm = zlib.gzipSync(fs.readFileSync(path.join(root, 'build/fm1.wasm')), { level: 9 }).toString('base64');
// the wavetables that come with it
const waves = fs.readdirSync(path.join(root, 'waves')).filter((f) => f.endsWith('.WAV')).sort()
  .map((f) => [f, zlib.gzipSync(fs.readFileSync(path.join(root, 'waves', f)), { level: 9 }).toString('base64')]);
const machine = read('machine.js');
let page = read('page.html');
page = put(page, '/*MACHINE*/', machine);
page = put(page, '/*PROJECTS*/', read('projects.js'));
page = put(page, '/*WORKLET*/', JSON.stringify(Buffer.from(machine + read('worklet.js')).toString('base64')));
page = put(page, '/*FONTS*/', read('fonts.css').trim());
page = put(page, '/*TAPE*/', JSON.stringify(read('tape.svg').trim()));
page = put(page, '/*WASM*/', JSON.stringify(wasm));
page = put(page, '/*WAVES*/', JSON.stringify(waves));
page = put(page, '%VERSION%', fs.readFileSync(path.join(root, 'VERSION'), 'utf8').trim());
const out = path.join(root, 'build/olxr2-boris-fm1.html');
fs.writeFileSync(out, page);
console.log(out, Math.round(page.length / 1024) + ' KB');
