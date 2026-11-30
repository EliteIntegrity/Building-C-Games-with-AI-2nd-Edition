// A small static web server for trying the web build: serves one folder on
// 127.0.0.1, with the right types, compressing as the browser asks (Brotli
// or gzip, at their best settings, as a web server's precompressed files
// would be), and logs each response's path, raw size and size sent.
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
  '.data': 'application/octet-stream',
  '.png': 'image/png',
  '.ico': 'image/x-icon',
};
const compressible = new Set(['.html', '.js', '.wasm', '.data']);

function log(line) {
  fs.appendFileSync(logFile, line + '\n');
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
  if (compressible.has(ext) && /\bbr\b/.test(accept)) {
    body = zlib.brotliCompressSync(body, {
      params: {
        [zlib.constants.BROTLI_PARAM_QUALITY]: 11,
        [zlib.constants.BROTLI_PARAM_SIZE_HINT]: raw,
      },
    });
    encoding = 'br';
  } else if (compressible.has(ext) && /\bgzip\b/.test(accept)) {
    body = zlib.gzipSync(body, { level: 9 });
    encoding = 'gzip';
  }
  if (encoding !== 'identity') headers['Content-Encoding'] = encoding;
  headers['Content-Length'] = body.length;
  res.writeHead(200, headers);
  res.end(body);
  log(`200 ${name} raw=${raw} sent=${body.length} encoding=${encoding}`);
}).listen(Number(port), '127.0.0.1', () => {
  log(`serving ${path.resolve(root)} on http://127.0.0.1:${port}/`);
});
