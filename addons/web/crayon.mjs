#!/usr/bin/env node
import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path'; import { fileURLToPath } from 'node:url'; import { createInterface } from 'node:readline/promises';
const HELP = `Crayon Rig for code projects. Put this file into your project.
  node crayon.mjs watch [--to public/characters] [--from Downloads folder]   asks about every character sent to Three.js, and puts it into your project
  node crayon.mjs bring FILE.zip [--to public/characters]                     one file, for scripts and agents. Without FILE: the newest one`;
const [cmd, ...rest] = process.argv.slice(2), opt = k => { const i = rest.indexOf('--' + k); return i < 0 ? null : rest.splice(i, 2)[1]; };
const to = path.resolve(opt('to') || (fs.existsSync('public') ? 'public/characters' : 'characters')), from = path.resolve(opt('from') || path.join(os.homedir(), 'Downloads')), done = path.join(os.homedir(), '.crayon', 'done');
function unzip(file) { const d = fs.readFileSync(file), out = Object.create(null); let at = 0; if (d.length < 22 || d.readUInt32LE(d.length - 22) !== 0x06054b50) throw new Error('This zip was not made by Crayon Humans, or it is not finished'); while (at + 30 <= d.length && d.readUInt32LE(at) === 0x04034b50) { const size = d.readUInt32LE(at + 18), n = d.readUInt16LE(at + 26), start = at + 30 + n + d.readUInt16LE(at + 28); if (d.readUInt16LE(at + 8) || start + size > d.length) throw new Error('This zip was not made by Crayon Humans, or it is not finished'); out[d.toString('utf8', at + 30, at + 30 + n)] = d.subarray(start, start + size); at = start + size; } return out; }
const here = path.dirname(fileURLToPath(import.meta.url)), SCRIPTS = ['crayon-character.js', 'example.html', 'rig/crayon-rig.mjs', 'rig/crayon-rig.js', 'rig/RIG.md', 'rig/LICENSE'];
const note = z => { try { const j = JSON.parse(z['crayon.json']); return j.crayon && Array.isArray(j.files) && j.files.length && j.files.every(f => typeof f === 'string' && /^[^/\\:]+\.glb$/i.test(f) && f in z) ? j : null; } catch { return null; } };
const called = info => String(info.name || 'Character').replace(/[^\w-]/g, '_').slice(0, 80), said = s => String(s).replace(/[\u0000-\u001f\u007f-\u009f\u2028-\u202e]/g, ' ');
function bring(file) {
  const z = unzip(file), info = note(z); if (!info) throw new Error('This zip was not made by Crayon Humans'); const name = called(info), dir = path.join(to, name); fs.mkdirSync(dir, { recursive: true });
  for (const f in z) { const p = path.resolve(dir, f); if (p.startsWith(dir + path.sep) && (/\.(glb|gltf|bin|jpg|png)$/i.test(p) || ['crayon.json', 'rig/rig.json', 'README.txt'].includes(f))) { fs.mkdirSync(path.dirname(p), { recursive: true }); fs.writeFileSync(p, z[f]); } }
  const missing = []; for (const f of SCRIPTS) if (f in z) { const own = path.join(here, f.replace(/^rig\//, 'crayon-rig/')), p = path.join(dir, f); if (!fs.existsSync(own)) { missing.push(f); continue; } fs.mkdirSync(path.dirname(p), { recursive: true }); fs.writeFileSync(p, f === 'example.html' ? fs.readFileSync(own, 'utf8').replaceAll('CHARACTER', name) : fs.readFileSync(own)); }
  if (missing.length) console.log(`Not copied: ${missing.join(', ')}. Scripts come from the folder of this helper, not from the download. Save the helper again and keep its files together.`);
  console.log(`${name} is ready in ${path.relative(process.cwd(), dir) || dir}. Animations: ${(Array.isArray(info.clips) ? info.clips : []).map(c => said(c?.name).replace(/_loop$/, '')).join(', ') || 'none'}`); return dir;
}
const list = () => fs.existsSync(from) ? fs.readdirSync(from).filter(f => /^crayon_.*\.zip$/i.test(f)).map(f => path.join(from, f)).flatMap(f => { try { return [[f, fs.statSync(f).mtimeMs]]; } catch { return []; } }) : [];
const ask = async (f, i) => {
  const name = called(i), old = fs.existsSync(path.join(to, name)) ? ` It replaces ${path.relative(process.cwd(), path.join(to, name))}.` : '', later = `node crayon.mjs bring ${JSON.stringify(said(f))}`;
  if (!process.stdin.isTTY) { console.log(`${name} is in ${from}.${old} To bring it in, run: ${later}`); return; }
  const r = createInterface({ input: process.stdin, output: process.stdout }); r.on('SIGINT', () => process.exit(0)); const a = await r.question(`${name} is in ${from}.${old} Bring it in? Say yes only if you just sent it from Crayon Humans. (y/N) `); r.close(); if (/^y(es)?$/i.test(a.trim())) bring(f); else console.log(`Not brought in. This does it later: ${later}`);
};
const mine = f => { try { const i = note(unzip(f)); return i?.for === 'web' ? i : null; } catch { return null; } };
const claim = id => { fs.mkdirSync(done, { recursive: true }); try { fs.closeSync(fs.openSync(path.join(done, `${String(id).replace(/\W/g, '_')}_web`), 'wx')); return true; } catch { return false; } };
if (cmd === 'watch') {
  const seen = new Map(), since = Date.now() - 3600e3; console.log(`Waiting for characters in ${from}. They go to ${to}. Stop with Ctrl+C.`);
  let busy = false; const look = async () => { if (busy) return; busy = true; for (const [f, at] of list()) { if (at < since || seen.get(f) === at || Date.now() - at < 700) continue; seen.set(f, at); try { const i = mine(f); if (i && claim(i.id)) await ask(f, i); } catch (e) { console.error(said(e.message)); } } busy = false; }; look(); setInterval(look, 1000);
} else if (cmd === 'bring') { const f = rest[0] || list().sort((a, b) => b[1] - a[1]).map(x => x[0]).find(mine); if (!f) { console.error(`There is no character for Three.js in ${from}`); process.exit(1); } bring(f); }
else { console.log(HELP); process.exit(cmd ? 1 : 0); }
