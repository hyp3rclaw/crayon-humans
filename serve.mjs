import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';
import { pipeline } from 'node:stream';
import { fileURLToPath } from 'node:url';

const at = d => fileURLToPath(new URL(d, import.meta.url)), roots = [at('./site/')], isFile = f => fs.existsSync(f) && fs.statSync(f).isFile();
const port = Number(process.env.PORT) || 8080;
const types = { html: 'text/html; charset=utf-8', js: 'text/javascript', css: 'text/css; charset=utf-8', json: 'application/json', jpg: 'image/jpeg', png: 'image/png', webp: 'image/webp', wasm: 'application/wasm', woff2: 'font/woff2', md: 'text/markdown; charset=utf-8' };

const policy = ["default-src 'self'", "script-src 'self' 'unsafe-inline' 'wasm-unsafe-eval' blob:", "style-src 'self' 'unsafe-inline'", "font-src 'self'", "img-src 'self' data: blob:", "media-src 'self' data: blob:", "connect-src 'self' data: blob:", "worker-src 'self' blob:", "object-src 'none'", "base-uri 'none'", "form-action 'none'", "frame-ancestors 'none'"].join('; ');
const safe = { 'content-security-policy': policy, 'x-content-type-options': 'nosniff', 'referrer-policy': 'no-referrer', 'x-frame-options': 'DENY', 'cross-origin-resource-policy': 'same-origin' };

http.createServer((req, res) => {
  if (!/^(localhost|127\.0\.0\.1|\[::1\])(:\d+)?$/.test(req.headers.host || '')) { res.writeHead(403).end(); return; }
  let name;
  try { name = decodeURIComponent(req.url.split('?')[0]); } catch { res.writeHead(400).end(); return; }
  if (name.includes('\0')) { res.writeHead(404).end('Not found'); return; }
  const [file] = roots.map(root => [root, path.join(root, name.endsWith('/') ? name + 'index.html' : name)]).filter(([root, f]) => f.startsWith(root) && isFile(f)).map(x => x[1]);
  if (!file) { res.writeHead(404).end('Not found'); return; }
  res.writeHead(200, { 'content-type': types[path.extname(file).slice(1)] || 'application/octet-stream', 'content-length': fs.statSync(file).size, 'cache-control': 'no-cache', ...safe });
  pipeline(fs.createReadStream(file), res, () => {});
}).listen(port, '127.0.0.1', () => console.log(`Open http://localhost:${port}`));
