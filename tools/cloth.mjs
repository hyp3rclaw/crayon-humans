import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('..', import.meta.url));
const clang = process.env.CLANG || 'clang', wasm2js = process.env.WASM2JS || 'wasm2js';
const source = path.join(root, 'source/cloth.c');
const folder = fs.mkdtempSync(path.join(os.tmpdir(), 'cloth-'));
const at = (name) => path.join(folder, name);
const shared = ['--target=wasm32', '-ffast-math', '-nostdlib', '-fvisibility=hidden', '-Wl,--no-entry', '-Wl,--export-dynamic', '-Wl,--initial-memory=8388608', '-Wl,-z,stack-size=65536'];
const run = (program, args) => {
  try { execFileSync(program, args, { stdio: 'inherit' }); } catch (e) {
    fs.rmSync(folder, { recursive: true, force: true });
    console.error(e.code === 'ENOENT' ? `${program} is missing. You need clang with WebAssembly support and wasm2js from Binaryen.` : `${program} stopped with an error. Clang needs WebAssembly support, which the one from Apple does not have.`);
    process.exit(1);
  }
};

run(clang, [...shared, '-O3', '-msimd128', '-o', at('cloth.wasm'), source]);
run(clang, [...shared, '-Os', '-fno-inline-functions', '-mno-bulk-memory', '-mno-sign-ext', '-mno-nontrapping-fptoint', '-o', at('plain.wasm'), source]);
run(wasm2js, ['-O', '--one-caller-inline-max-function-size=400', at('plain.wasm'), '-o', at('plain.js')]);

const text = fs.readFileSync(at('plain.js'), 'utf8');
const body = text.slice(0, text.indexOf('var retasmFunc')).replace(/^import.*$/gm, '');
fs.copyFileSync(at('cloth.wasm'), path.join(root, 'site/cloth.wasm'));
fs.chmodSync(path.join(root, 'site/cloth.wasm'), 0o644);
fs.writeFileSync(path.join(root, 'site/cloth-plain.js'), `${body}\nexport const make = () => { const e = asmFunc({}); return e; };\n`);
fs.rmSync(folder, { recursive: true, force: true });
execFileSync(process.execPath, [path.join(root, 'tools/addons.mjs')], { cwd: root, stdio: 'ignore' });
console.log('site/cloth.wasm and site/cloth-plain.js are new. Try some clothes in the editor before you commit them.');
