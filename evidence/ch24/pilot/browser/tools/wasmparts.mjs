// Breaks a WebAssembly file built with --profiling-funcs down by what
// makes it up: each section's size, and the code's size by the library
// each function came from, found by the symbols each library defines.
//
//   node wasmparts.mjs <wasm> <nm> <name=library.a>...
import fs from 'node:fs';
import { execFileSync } from 'node:child_process';

const [wasmPath, nm, ...libs] = process.argv.slice(2);
const bytes = fs.readFileSync(wasmPath);
let at = 8;
const uleb = () => {
  let v = 0, shift = 0, b;
  do { b = bytes[at++]; v += (b & 0x7f) * 2 ** shift; shift += 7; }
  while (b & 0x80);
  return v;
};
const sectionNames = ['custom', 'type', 'import', 'function', 'table',
  'memory', 'global', 'export', 'start', 'element', 'code', 'data',
  'datacount', 'tag'];
const sections = [];
let imports = 0;
let bodies = [];
const names = new Map();
while (at < bytes.length) {
  const id = bytes[at++];
  const size = uleb();
  const start = at;
  let label = sectionNames[id] || `#${id}`;
  if (id === 0) {
    const n = uleb();
    label = 'custom:' + bytes.subarray(at, at + n).toString();
    at += n;
    if (label === 'custom:name') {
      while (at < start + size) {
        const sub = bytes[at++];
        const subSize = uleb();
        const subEnd = at + subSize;
        if (sub === 1) {
          const count = uleb();
          for (let i = 0; i < count; ++i) {
            const index = uleb();
            const len = uleb();
            names.set(index, bytes.subarray(at, at + len).toString());
            at += len;
          }
        }
        at = subEnd;
      }
    }
  } else if (id === 2) {
    const count = uleb();
    for (let i = 0; i < count; ++i) {
      for (let j = 0; j < 2; ++j) { const n = uleb(); at += n; }
      const kind = bytes[at++];
      if (kind === 0) { uleb(); imports++; }
      else if (kind === 1) { at++; const f = uleb(); uleb(); if (f & 1) uleb(); }
      else if (kind === 2) { const f = uleb(); uleb(); if (f & 1) uleb(); }
      else if (kind === 3) { at += 2; }
      else if (kind === 4) { at++; uleb(); }
    }
  } else if (id === 10) {
    const count = uleb();
    for (let i = 0; i < count; ++i) {
      const s = uleb();
      bodies.push(s);
      at += s;
    }
  }
  sections.push([label, size]);
  at = start + size;
}

// Which library defines each symbol.
const owner = new Map();
for (const pair of libs) {
  const [part, lib] = pair.split('=');
  const out = execFileSync(nm, ['--defined-only', '-j', '-C', lib],
    { encoding: 'utf8', maxBuffer: 1 << 28 });
  for (const line of out.split(/\r?\n/)) {
    if (line && !owner.has(line)) owner.set(line, part);
  }
}
const byPart = new Map();
const unknown = [];
bodies.forEach((size, i) => {
  const name = names.get(imports + i) || '';
  let part = owner.get(name);
  if (!part) {
    part = 'other';
    unknown.push([size, name]);
  }
  byPart.set(part, (byPart.get(part) || 0) + size);
});
console.log('sections:');
for (const [label, size] of sections) console.log(`  ${label} ${size}`);
console.log(`functions: ${bodies.length}, imports: ${imports}`);
console.log('code by part:');
for (const [part, size] of [...byPart].sort((a, b) => b[1] - a[1])) {
  console.log(`  ${part} ${size}`);
}
unknown.sort((a, b) => b[0] - a[0]);
console.log('largest not found:', unknown.slice(0, 12).map(
  ([s, n]) => `${n}:${s}`).join(', '));
