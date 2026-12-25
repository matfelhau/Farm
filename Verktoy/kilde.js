// Leser png-filer laget av tegn.js, og henter ett og ett bilde fra utvalget fra byspillet: fra('hus') gir { u, fx, fy }
'use strict';
const fs = require('fs'), path = require('path'), zlib = require('zlib'), { Bilde } = require('./tegn.js');
function lesPng(fil) {
  const d = fs.readFileSync(fil), b = d.readUInt32BE(16), h = d.readUInt32BE(20), k = d[25] === 6 ? 4 : 3, z = [], u = new Bilde(b, h); for (let i = 8; i < d.length;) { const n = d.readUInt32BE(i); if (d.toString('latin1', i + 4, i + 8) === 'IDAT') z.push(d.subarray(i + 8, i + 8 + n)); i += n + 12; }
  const r = zlib.inflateSync(Buffer.concat(z)), l = b * k, q = Buffer.alloc(l * h);
  for (let y = 0; y < h; y++) { const t = r[y * (l + 1)]; for (let x = 0; x < l; x++) { const a = x >= k ? q[y * l + x - k] : 0, o = y ? q[(y - 1) * l + x] : 0, e = y && x >= k ? q[(y - 1) * l + x - k] : 0; let v = 0; if (t === 1) v = a; else if (t === 2) v = o; else if (t === 3) v = (a + o) >> 1; else if (t === 4) { const p = a + o - e, A = Math.abs(p - a), O = Math.abs(p - o), C = Math.abs(p - e); v = A <= O && A <= C ? a : O <= C ? o : e; } q[y * l + x] = r[y * (l + 1) + 1 + x] + v; } }
  for (let i = 0; i < b * h; i++) for (let e = 0; e < 4; e++) u.d[i * 4 + e] = e < k ? q[i * k + e] : 255; return u;
}
let A, R; const ut = (X, Y, b, h) => { const u = new Bilde(b, h); for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) for (let e = 0; e < 4; e++) u.d[(y * b + x) * 4 + e] = A.d[((Y + y) * A.b + X + x) * 4 + e]; return u; };
function start() { if (!A) { A = lesPng(path.join(__dirname, 'fra_town.png')); R = new Map(fs.readFileSync(path.join(__dirname, 'fra_town.txt'), 'utf8').trim().split('\n').map(s => s.split(' ')).map(([n, ...t]) => [n, t.map(Number)])); } }
const fra = n => { start(); const q = R.get(n); if (!q) throw Error('mangler ' + n); return { navn: n, u: ut(...q.slice(0, 4)), fx: q[4], fy: q[5] }; }, alle = () => { start(); return [...R.keys()].map(fra); };
module.exports = { lesPng, fra, alle };
