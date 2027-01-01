import { execFileSync, spawn } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { gunzipSync } from 'node:zlib';

const root = fileURLToPath(new URL('..', import.meta.url));
const at = (...p) => path.join(root, ...p);
let failed = 0;
const check = (what, good, more = '') => {
  if (!good) failed++;
  console.log(good ? 'ok  ' : 'FAIL', what, good ? '' : more);
};

const files = fs.readdirSync(at('site'), { recursive: true, withFileTypes: true }).filter((f) => f.isFile()).map((f) => path.join(f.parentPath, f.name));
const scripts = files.filter((f) => f.endsWith('.js') && !f.includes(`${path.sep}see${path.sep}`));

const tools = ['serve.mjs', 'tools/addons.mjs', 'tools/cloth.mjs', 'addons/web/crayon.mjs', 'addons/web/crayon-character.js', 'addons/rig/crayon-rig.mjs'].map((f) => at(f));
const broken = [], queue = [...scripts, ...tools];
const readable = (f) => new Promise((done) => { const p = spawn(process.execPath, ['--input-type=module', '--check'], { stdio: ['pipe', 'ignore', 'ignore'] }); p.on('exit', (code) => { if (code) broken.push(f); done(); }); p.stdin.on('error', () => {}); p.stdin.end(fs.readFileSync(f)); });
await Promise.all(Array.from({ length: 6 }, async () => { while (queue.length) await readable(queue.shift()); }));
check(`${scripts.length + tools.length} scripts can be read`, !broken.length, broken.join(', '));

const missing = scripts.flatMap((f) => [...fs.readFileSync(f, 'utf8').matchAll(/(?:from|import)\s*\(?\s*['"](\.{1,2}\/[\w./-]+\.js)['"]/g)]
  .map(([, name]) => path.resolve(path.dirname(f), name)).filter((name) => !fs.existsSync(name) && name !== at('site/crayon-character.js')).map((name) => `${path.relative(root, f)} needs ${path.relative(root, name)}`));
check('every imported script is there', !missing.length, missing.join(', '));

const limits = [...fs.readFileSync(at('site/limits.js'), 'utf8').matchAll(/^export (?:const|function) (\w+)/gm)].map(([, n]) => n).filter((n) => n !== 'line');
const lacking = scripts.filter((f) => !f.endsWith('limits.js')).flatMap((f) => { const text = fs.readFileSync(f, 'utf8'); return limits.filter((n) => new RegExp(`(?<![\\w.'])${n}(?![\\w':])`).test(text) && !new RegExp(`(?:import|export) \\{[^}]*\\b${n}\\b|const ${n}\\b`).test(text)).map((n) => `${path.basename(f)} ${n}`); });
check('every script imports the limits it uses', !lacking.length, lacking.join(', '));

const damaged = files.filter((f) => f.endsWith('.json') && !f.includes(`${path.sep}see${path.sep}`)).filter((f) => { try { JSON.parse(fs.readFileSync(f)); return false; } catch { return true; } });
check('every data file can be read', !damaged.length, damaged.join(', '));

const solver = [...fs.readFileSync(at('source/cloth.c'), 'utf8').matchAll(/(?<!#define )\bEX [\w ]*?\**(\w+)\(/g)].map((m) => m[1]).sort().join();
const exported = (list) => list.filter((x) => x.kind === 'function').map((x) => x.name).sort().join();
const { make } = await import(new URL('../site/cloth-plain.js', import.meta.url)), spare = make();
check('the cloth solver matches source/cloth.c', solver.length > 0 && solver === exported(WebAssembly.Module.exports(new WebAssembly.Module(fs.readFileSync(at('site/cloth.wasm'))))) && solver.split(',').every((n) => typeof spare[n] === 'function'), 'Run: npm run cloth');
check('the notices of MediaPipe are there', ['LICENSE.txt', 'NOTICE.txt'].every((f) => fs.existsSync(at('site/see', f))));

const packed = at('site/addons.json');
const list = at('site/sizes.js');
const inside = () => { const o = JSON.parse(fs.readFileSync(packed)); o.unity = gunzipSync(Buffer.from(o.unity['CrayonRig.unitypackage'].base64, 'base64')).toString('base64'); return JSON.stringify(o); };
const kept = [packed, list].map((f) => fs.readFileSync(f)), before = inside();
execFileSync(process.execPath, ['tools/addons.mjs'], { cwd: root, stdio: 'ignore' });
check('site/addons.json matches addons/', before === inside(), 'Run: npm run addons');
const plain = (text) => text.replace(/"addons\.json":\d+/, '');
check('site/sizes.js matches the files', plain(kept[1].toString()) === plain(fs.readFileSync(list, 'utf8')), 'Run: npm run addons');
[packed, list].forEach((f, i) => fs.writeFileSync(f, kept[i]));

const port = 20000 + process.pid % 20000;
const server = spawn(process.execPath, ['serve.mjs'], { cwd: root, env: { ...process.env, PORT: port } });
await new Promise((done, bad) => { server.stdout.once('data', done); server.once('exit', () => bad(new Error('The server did not start'))); });
const ask = (where, host = 'localhost') => new Promise((done, bad) => http.get({ host: '127.0.0.1', port, path: where, headers: { host } }, (r) => { r.resume(); done(r); }).on('error', bad));
const page = await ask('/');
check('the page is served', page.statusCode === 200);
check('the page may only talk to itself', /connect-src 'self' data: blob:;/.test(page.headers['content-security-policy']));
check('the page keeps that rule on any other server', fs.readFileSync(at('site', 'index.html'), 'utf8').includes("connect-src 'self' data: blob:;"));
check('no other page may show it in a frame', /frame-ancestors 'none'/.test(page.headers['content-security-policy']) && page.headers['x-frame-options'] === 'DENY');
check('other host names are refused', (await ask('/', 'example.com')).statusCode === 403);
for (const where of ['/../package.json', '/..%2fpackage.json', '/%2e%2e/serve.mjs', '//etc/passwd', '/%00', '/%']) check(`nothing outside site/ is served: ${where}`, [400, 404].includes((await ask(where)).statusCode));
server.kill();

const { read } = await import('../site/motion.js');
const bvh = 'HIERARCHY\nROOT Hips\n{\nOFFSET 0 0 0\nCHANNELS 3 Zrotation Xrotation Yrotation\nEnd Site\n{\nOFFSET 0 1 0\n}\n}\nMOTION\nFrames: 2\nFrame Time: .03\n0 0 0\n1 1 1\n';
check('an animation file is read', read('a.bvh', new TextEncoder().encode(bvh)).takes.length === 1);
let said = '';
try { read('a.fbx', new TextEncoder().encode('hello')); } catch (e) { said = e.message; }
check('a damaged animation file is refused', !!said);
const loop = Buffer.alloc(200);
loop.write('Kaydara FBX Binary  ', 0);
loop.writeUInt32LE(7400, 23);
loop.writeUInt32LE(27, 27);
said = '';
try { read('a.fbx', new Uint8Array(loop)); } catch (e) { said = e.message; }
check('an animation file that points back into itself is refused', /damaged/.test(said), said);

const bytes = (text) => new TextEncoder().encode(text);
const refused = (what, run) => {
  const before = process.memoryUsage().arrayBuffers;
  let why = '';
  try { run(); } catch (e) { why = e.message; }
  check(`${what} is refused before memory is taken`, /damaged|cut off|50 minutes/.test(why) && process.memoryUsage().arrayBuffers - before < 2e7, why);
};
const moving = (more) => bytes(JSON.stringify({ nodes: [{}], animations: [{ channels: [{ target: { node: 0, path: 'rotation' }, sampler: 0 }], samplers: [{ input: 0, output: 0 }] }], ...more }));
refused('a tiny glTF with a huge animation', () => read('a.gltf', moving({ accessors: [{ componentType: 5126, type: 'SCALAR', count: 8e7 }] })));
refused('a tiny packed glTF with a huge animation', () => read('a.gltf', moving({ buffers: [{ uri: 'data:;base64,oAAAAAAA' }], bufferViews: [{ buffer: 0, byteLength: 6, extensions: { EXT_meshopt_compression: { buffer: 0, byteLength: 6, byteStride: 16, count: 5e7, mode: 'ATTRIBUTES' } } }], accessors: [{ bufferView: 0, componentType: 5126, type: 'SCALAR', count: 2 }] })));
const huge = Buffer.alloc(120);
huge.write('Kaydara FBX Binary  ', 0);
huge.writeUInt32LE(7400, 23);
huge.writeUInt32LE(110, 27);
huge.writeUInt32LE(1, 31);
huge[39] = 7;
huge.write('KeyTimel', 40);
huge.writeUInt32LE(3e7, 48);
huge.writeUInt32LE(8, 56);
refused('a tiny FBX with a huge animation', () => read('a.fbx', new Uint8Array(huge)));
refused('a BVH with far more joints than numbers', () => read('a.bvh', bytes(`HIERARCHY\nROOT a\n{\nCHANNELS 1 Xrotation\n${'JOINT b\n{\n'.repeat(1000)}${'}\n'.repeat(1001)}MOTION\nFrames: 20000\nFrame Time: .03\n${'0\n'.repeat(20000)}`)));
refused('an animation without end', () => read('a.bvh', bytes(bvh.replace('.03', '1e9'))));
const { openPack } = await import('../site/store.js');
const pack = (at, len) => { const head = bytes(JSON.stringify({ kind: 'rigged-human-moves', version: 1, clips: at.map((a, i) => ({ id: `c${i}`, name: 'A', n: 2, dur: 1, at: a, len })) })), b = Buffer.alloc(8 + head.length + 10); b.write('RHM1'); b.writeUInt32LE(head.length, 4); b.set(head, 8); return new Uint8Array(b); };
check('a pack of animations is read', openPack(pack([0], 10)).length === 1);
refused('a pack that reaches past its end', () => openPack(pack([0], 1e9)));
refused('a pack that uses the same bytes twice', () => openPack(pack([0, 0], 10)));

const { safeLook } = await import('../site/safe.js');
const { NUM } = await import('../site/limits.js');
const dressed = safeLook({ make: { parts: [{ id: 'a', kind: 'cape', wide: 20000, long: 'x', name: 'A\nB', paint: [[0, 1, 0, 0.1, 1], [0, null, 0, 0.1, 1]] }, { id: 'b', kind: 'horn', thick: 12 }, { id: 'c', kind: 'tail', thick: 24 }, { id: 'd', kind: 'panel', wide: 44 }, { id: '__proto__', kind: 'cape' }, ...Array.from({ length: 500 }, (_, i) => ({ id: `x${i}`, kind: 'belt' }))], weights: Array(9000).fill(['pelvis', 0, 1, 0, 0.05, 1]) } }, {}, {}).make;
check('numbers in a character file stay inside the ranges of the sliders', dressed.parts[0].wide === NUM.wide[2] && !('long' in dressed.parts[0]) && dressed.parts[0].paint.length === 1 && dressed.parts[0].name === 'A B' && dressed.parts.length === 200 && dressed.weights.length === 5000);
check('thick horns, tails and wide panels keep their size', dressed.parts[1].thick === 12 && dressed.parts[2].thick === 24 && dressed.parts[3].wide === 44);
const face = safeLook({ own: { sheet: 'data:image/png;base64,AA" onload="x', clear: 'data:image/png;base64,AAAA' } }, {}, {}).own;
check('a picture in a character file holds only a picture', !('sheet' in face) && 'clear' in face);
const look = safeLook({ own: { tint: { brown: 5 } }, paint: { skin: 7, lip_color: 'red', brow_thick: 'x', lid_line: 0.5, 'bad name': 1, constructor: 1 } }, {}, {});
check('damaged values in a character file are left out', !look.own.tint && JSON.stringify(look.paint) === '{"lid_line":0.5}');

function zip(entries) {
  return Buffer.concat(Object.entries(entries).flatMap(([name, text]) => {
    const head = Buffer.alloc(30), n = Buffer.from(name), data = Buffer.from(text);
    head.writeUInt32LE(0x04034b50, 0);
    head.writeUInt32LE(data.length, 18);
    head.writeUInt32LE(data.length, 22);
    head.writeUInt16LE(n.length, 26);
    return [head, n, data];
  }).concat(Buffer.from([0x50, 0x4b, 5, 6, ...Array(18).fill(0)])));
}
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'crayon-humans-'));
try {
  fs.cpSync(at('addons/web'), dir, { recursive: true });
  fs.mkdirSync(path.join(dir, 'crayon-rig'));
  for (const f of ['addons/rig/crayon-rig.mjs', 'addons/rig/RIG.md', 'site/crayon-rig.js']) fs.copyFileSync(at(f), path.join(dir, 'crayon-rig', path.basename(f)));
  const bad = 'NOT FROM US', info = { crayon: 1, for: 'web', id: 'test', name: '../Fake', files: ['Fake.glb'], clips: [] };
  const file = path.join(dir, 'crayon_Fake_web.zip');
  fs.writeFileSync(file, zip({ 'crayon.json': JSON.stringify(info), 'Fake.glb': 'model', 'evil.js': bad, '../evil.js': bad, 'rig/crayon-rig.mjs': bad, 'crayon-character.js': bad, 'example.html': bad, 'CLAUDE.md': bad, 'AGENTS.md': bad, 'package.json': bad, '.claude/settings.json': bad, 'rig/RIG.md': bad }));
  execFileSync(process.execPath, ['crayon.mjs', 'bring', file, '--to', 'out'], { cwd: dir, stdio: 'ignore' });
  const got = fs.readdirSync(dir, { recursive: true, withFileTypes: true }).filter((f) => f.isFile() && f.name !== path.basename(file)).map((f) => path.join(f.parentPath, f.name));
  const pushy = path.join(dir, 'pushy.zip');
  fs.writeFileSync(pushy, zip({ 'crayon.json': JSON.stringify({ ...info, name: 'Pushy', files: ['Fake.glb', 'evil.js'] }), 'Fake.glb': 'model', 'evil.js': bad }));
  let no = false;
  try { execFileSync(process.execPath, ['crayon.mjs', 'bring', pushy, '--to', 'out'], { cwd: dir, stdio: 'ignore' }); } catch { no = true; }
  check('the web add-on refuses a zip that lists a script as a model', no && !fs.existsSync(path.join(dir, 'out', 'Pushy')));
  fs.rmSync(pushy);
  const heard = await new Promise((done) => {
    let text = '';
    const w = spawn(process.execPath, ['crayon.mjs', 'watch', '--to', 'watched', '--from', dir], { cwd: dir, env: { ...process.env, HOME: dir, USERPROFILE: dir }, stdio: ['ignore', 'pipe', 'pipe'] });
    const stop = setTimeout(() => w.kill(), 8000);
    w.stdout.on('data', (d) => { text += d; if (/To bring it in/.test(text)) { clearTimeout(stop); w.kill(); } });
    w.on('exit', () => done(text));
  });
  check('the web add-on brings nothing in without a yes', /To bring it in, run/.test(heard) && !fs.existsSync(path.join(dir, 'watched')), heard);
  check('the web add-on brings the model in', got.some((f) => f.endsWith('Fake.glb')));
  check('the web add-on takes no script, settings or instructions from a zip', !got.some((f) => fs.readFileSync(f, 'utf8').includes(bad)));
  check('the web add-on uses its own scripts', got.some((f) => f.endsWith(path.join('out', '___Fake', 'rig', 'crayon-rig.mjs'))));
} finally { fs.rmSync(dir, { recursive: true, force: true }); }

const unity = fs.readFileSync(at('addons/unity/CrayonRig/Editor/CrayonRig.cs'), 'utf8'), godot = fs.readFileSync(at('addons/godot/addons/crayon_rig/crayon.gd'), 'utf8');
const asks = { Blender: ['addons/blender/crayon_rig/__init__.py', /claim\(f"[^\n]+\n\s+ask\(path, info\)/], Unity: ['addons/unity/CrayonRig/Editor/CrayonRig.cs', /if \(Asked\(info\)\) Bring\(path\)/], Godot: ['addons/godot/addons/crayon_rig/plugin.gd', /"_godot"\): _ask\(path, info\)/], Unreal: ['addons/unreal/CrayonRig/Content/Python/crayon_rig.py', /if _asked\(info\):\n\s+bring\(path\)/] };
for (const [name, [file, ask]] of Object.entries(asks)) check(`the ${name} add-on asks before it brings something in from Downloads`, ask.test(fs.readFileSync(at(file), 'utf8')));
check('the Unity add-on takes only FBX models', unity.includes('!info.files.All(IsModel)'));
check('the Godot add-on takes only GLB models', godot.includes('not j.files.all(_is_model)'));
for (const [name, file] of [['Blender', 'addons/blender/crayon_rig/__init__.py'], ['Unreal', 'addons/unreal/CrayonRig/Content/Python/crayon_rig.py']]) check(`the ${name} add-on refuses packed zips and paths outside them`, /compress_type[\s\S]*re\.fullmatch\(r"\[\^\/\\\\:\]\+/.test(fs.readFileSync(at(file), 'utf8')));

const edit = fs.readFileSync(at('site/editor.js'), 'utf8'), host = fs.readFileSync(at('site/app.js'), 'utf8');
const given = host.slice(host.indexOf('makeEditor({'), host.indexOf('async function editor('));
const unmet = [...new Set([...edit.matchAll(/\bapp\.([A-Za-z_]\w*)/g)].map(([, n]) => n))].filter((n) => !new RegExp(`\\b${n}\\b`).test(given));
check('the animation editor gets everything it asks the page for', given.length > 500 && !unmet.length, unmet.join(', '));

const docs = ['README.md', 'AGENTS.md', 'addons/rig/RIG.md', 'CONTRIBUTING.md', 'CREDITS.md', 'SECURITY.md', ...fs.readdirSync(at('docs')).filter((f) => f.endsWith('.md')).map((f) => `docs/${f}`)];
const anchors = (file) => [...fs.readFileSync(file, 'utf8').matchAll(/^#+ (.+)$/gm)].map(([, t]) => t.toLowerCase().replace(/[^\w\s-]/g, '').trim().replace(/\s/g, '-'));
const lost = docs.flatMap((doc) => [...fs.readFileSync(at(doc), 'utf8').matchAll(/\]\((?!https?:)([^)#\s]*)(?:#([^)\s]+))?\)/g)].filter(([, name, anchor]) => {
  const file = name ? path.resolve(path.dirname(at(doc)), name) : at(doc);
  return !fs.existsSync(file) || (anchor && !anchors(file).includes(anchor));
}).map(([link]) => `${doc} ${link}`));
check('every link in the docs leads somewhere', !lost.length, lost.join(', '));
const named = [...fs.readFileSync(at('docs/how-it-works.md'), 'utf8').matchAll(/`((?:ui\/)?[\w-]+\.(?:js|wasm))`/g)].map(([, f]) => f).filter((f) => !fs.existsSync(at('site', f)));
check('every file named in the docs is there', !named.length, named.join(', '));

console.log(failed ? `${failed} failed` : 'All checks passed');
process.exit(failed ? 1 : 0);
