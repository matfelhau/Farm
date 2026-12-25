// Baker alt som tegnes, til Data/: ark.bin (alle figurene), by.bin og hjem.bin. Kjør: node Verktoy/bak.js [ark|by|hjem]
'use strict';
const fs = require('fs'), path = require('path'), zlib = require('zlib'), os = require('os'), crypto = require('crypto'), { Bilde } = require('./kunst.js');
const UT = path.join(__dirname, '..', 'Data'), alle = new Map(), les = f => fs.readFileSync(path.join(__dirname, f));
const legg = (n, u, fx, fy) => alle.set(n, { u, fx, fy }); require('./byting.js').ting(legg);
{ // folkene tar tid å tegne, så de huskes til tegningene endres
  const nokkel = crypto.createHash('md5').update(Buffer.concat(['byfolk.js', 'figurer.js', 'kunst.js', 'tegn.js'].map(les))).digest('hex'), f = path.join(os.tmpdir(), 'folk_' + nokkel + '.json');
  if (!fs.existsSync(f)) { // hver person tegnes i sin egen prosess, noen om gangen
    const { spawnSync } = require('child_process'), hvem = Object.keys(require('./byfolk.js').HVEM), del = n => f + '.' + n, en = "const fs=require('fs'),l=[];require(process.argv[1]).folk((n,u,x,y)=>l.push([n,u.b,u.h,Buffer.from(u.d).toString('base64'),x,y]),process.argv[2]);fs.writeFileSync(process.argv[3],JSON.stringify(l))";
    const svar = spawnSync('xargs', ['-P', String(Math.max(1, os.cpus().length)), '-n', '3', process.execPath, '-e', en], { input: hvem.map(n => [path.join(__dirname, 'byfolk.js'), n, del(n)].map(q => `"${q}"`).join(' ')).join('\n'), stdio: ['pipe', 'inherit', 'inherit'] }); if (svar.status) throw Error('folkene ble ikke tegnet');
    fs.writeFileSync(f, JSON.stringify(hvem.flatMap(n => { const l = JSON.parse(fs.readFileSync(del(n))); fs.unlinkSync(del(n)); return l; }))); }
  for (const [n, b, h, d, fx, fy] of JSON.parse(fs.readFileSync(f))) { const u = new Bilde(b, h); u.d.set(Buffer.from(d, 'base64')); legg(n, u, fx, fy); }
}
const bilde = (til, n, x, y, speil) => { const a = alle.get(n); if (!a) throw Error('mangler ' + n); let { u, fx } = a; if (speil) { u = require('./kunst.js').speil(u); fx = u.b - fx; } til.legg(u, x - fx, y - a.fy); };
module.exports = { bilde, alle };
if (require.main === module) { const hva = process.argv[2]; fs.mkdirSync(UT, { recursive: true });
  if (!hva || hva === 'ark') { // hvert bilde klippes til det som er tegnet og lagres etter hverandre: navn b h fx fy
    const l = [], d = []; for (const [n, { u, fx, fy }] of alle) { let x0 = u.b, y0 = u.h, x1 = -1, y1 = -1; for (let y = 0; y < u.h; y++) for (let x = 0; x < u.b; x++) if (u.a(x, y)) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); } const b = x1 - x0 + 1, h = y1 - y0 + 1, q = Buffer.alloc(b * h * 4); for (let y = 0; y < h; y++) for (let x = 0; x < b; x++) { const i = ((y + y0) * u.b + x + x0) * 4, k = (y * b + x) * 4; q[k] = u.d[i + 2]; q[k + 1] = u.d[i + 1]; q[k + 2] = u.d[i]; q[k + 3] = u.d[i + 3]; } l.push([n, b, h, fx - x0, fy - y0].join(' ')); d.push(q); }
    const { SK, FOT } = require('./byting.js'), s = SK(), bits = Buffer.alloc(16 * 192); for (let y = 0; y < 192; y++) for (let x = 0; x < 128; x++) if (s.a(x, y) > 127) bits[y * 16 + (x >> 3)] |= 128 >> (x & 7); for (const [n, f] of Object.entries(FOT)) l.push(['F', n, ...f].join(' ')); const t = Buffer.from(l.join('\n') + '\n'), hode = Buffer.alloc(4); hode.writeUInt32LE(t.length); const z = Buffer.concat([hode, t, bits, ...d]); skriv('ark.bin', z); }
  const by = require('./by.js'); if (!hva || hva === 'by') skriv('by.bin', by.bydel().fil()); if (!hva || hva === 'hjem') skriv('hjem.bin', by.skjulested().fil()); }
function skriv(n, d) { const h = Buffer.alloc(4); h.writeUInt32LE(d.length); const z = Buffer.concat([h, zlib.deflateSync(d, { level: 9 })]); fs.writeFileSync(path.join(UT, n), z); console.log(n, d.length, z.length); }
