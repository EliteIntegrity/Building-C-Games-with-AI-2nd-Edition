// A small static web server for trying Wickdown's page: serves one folder
// on 127.0.0.1, with the right types, compressing with gzip at level 6
// what a server would (not pictures or sounds, which don't shrink), and
// logs each response's time, path, raw size and size sent.
//
//   node serve.mjs <folder> <port> <log file>
import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import zlib from 'node:zlib';

const [root, port, logFile] = process.argv.slice(2);
const types = {
  '.html': 'text/html; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.wasm': 'application/wasm',
  '.json': 'application/json',
  '.ttf': 'font/ttf',
  '.webp': 'image/webp',
  '.png': 'image/png',
  '.jpg': 'image/jpeg',
  '.ogg': 'audio/ogg',
  '.wav': 'audio/wav',
};
const compressible = new Set(['.html', '.js', '.wasm', '.json', '.ttf',
  '.wav']);
const started = Date.now();
function log(line) {
  fs.appendFileSync(logFile, `${Date.now() - started} ${line}\n`);
}

http.createServer((req, res) => {
  const url = new URL(req.url, 'http://x');
  let name = decodeURIComponent(url.pathname);
  if (name.endsWith('/')) name += 'index.html';
  const file = path.join(root, path.normalize(name));
  if (!file.startsWith(path.resolve(root)) || !fs.existsSync(file) ||
      fs.statSync(file).isDirectory()) {
    res.writeHead(404);
    res.end();
    log(`404 ${name}`);
    return;
  }
  const ext = path.extname(file);
  let body = fs.readFileSync(file);
  const raw = body.length;
  const accept = req.headers['accept-encoding'] || '';
  const headers = {
    'Content-Type': types[ext] || 'application/octet-stream',
    'Cache-Control': 'no-store',
  };
  let encoding = 'identity';
  if (compressible.has(ext) && /\bgzip\b/.test(accept)) {
    const gz = zlib.gzipSync(body, { level: 6 });
    if (gz.length < raw) {
      body = gz;
      encoding = 'gzip';
    }
  }
  if (encoding !== 'identity') headers['Content-Encoding'] = encoding;
  headers['Content-Length'] = body.length;
  res.writeHead(200, headers);
  res.end(body);
  log(`200 ${name} raw=${raw} sent=${body.length} encoding=${encoding}`);
}).listen(Number(port), '127.0.0.1', () => {
  log(`serving ${path.resolve(root)} on http://127.0.0.1:${port}/`);
});
