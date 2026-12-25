// Legger alle bildene på ett ark: Content/Bilder/ark.png og ark.txt (navn x y b h fotx foty, og det som er klippet bort). Kjør: node Verktoy/ark.js [prøveark.png]
'use strict';
const fs = require('fs'), path = require('path'), { Bilde } = require('./kunst.js'), { alle, lesPng } = require('./kilde.js'), pakking = require('./pakking.js'), { folk } = require('./folk.js'), { ting } = require('./ting.js'), { husdyr } = require('./husdyr.js');
const UT = path.join(__dirname, '..', 'Content', 'Bilder'), ark = [], legg = (navn, u, fx, fy) => ark.push({ navn, u, fx, fy });
alle().filter(a => !/^(hus|bronn|plass_bod|stamme|skogvokterhytte)$/.test(a.navn)).forEach(a => legg(a.navn, a.u, a.fx, a.fy)); folk(legg); ting(legg);
husdyr((n, u, fx, fy) => { if (!n.endsWith('_v') && /^(hone_|hane|kylling|rede|gjerde_|r_ljaa|korntonne)/.test(n)) legg(n, u, fx, fy); });
const NR = new Map(ark.map(a => [a.navn, a])), skrift = lesPng(path.join(__dirname, 'skrift.png'));
if (require.main === module) {
  const skr = { navn: '#', u: skrift, fx: 0, fy: 0 }; ark.push(skr); const AB = 2048, h = pakking.legg(ark, AB, new Set(['#', 'hvit', 'panel'])), A = new Bilde(AB, h), l = [];
  for (const s of ark) for (let y = 0; y < s.k.h; y++) for (let x = 0; x < s.k.b; x++) { const q = ((s.k.y + y) * s.u.b + s.k.x + x) * 4, k = ((s.sted.y + y) * AB + s.sted.x + x) * 4; for (let e = 0; e < 4; e++) A.d[k + e] = s.u.d[q + e]; }
  for (const { navn, u, fx, fy, k, sted } of ark) if (navn !== '#') l.push([navn, sted.x, sted.y, k.b, k.h, fx - k.x, fy - k.y, ...(k.b < u.b || k.h < u.h ? [k.x, k.y, u.b, u.h] : [])].join(' '));
  for (let c = 33; c < 256; c++) { let w = 0; for (let y = 0; y < 12; y++) for (let x = 0; x < 8; x++) if (skrift.a((c % 16) * 8 + x, (c >> 4) * 12 + y) > 127) w = Math.max(w, x + 1); if (w) l.push(`#${c} ${skr.sted.x + (c % 16) * 8} ${skr.sted.y + (c >> 4) * 12} ${w} 12 0 0`); }
  fs.mkdirSync(UT, { recursive: true }); fs.writeFileSync(path.join(UT, 'ark.png'), A.png()); fs.writeFileSync(path.join(UT, 'ark.txt'), l.join('\n') + '\n'); console.log('ark', AB, h, ark.length);
  if (process.argv[2]) { const c = new Bilde(960, 900); c.flate(0, 0, 960, 900, '#74a83c'); let x = 4, y = 4, r = 0; for (const a of ark.filter(a => /^(spiller|wren|marlow|tre_|ugress|spreder|hakke|kasse|trau|honsehus|fro_|mynt|hjerte|sol|maane|laas|b_|ramme|hone_|gjerde)/.test(a.navn))) { if (x + a.u.b > 956) { x = 4; y += r + 4; r = 0; } c.legg(a.u, x, y); x += a.u.b + 4; r = Math.max(r, a.u.h); } fs.writeFileSync(process.argv[2], c.skala(2).png()); }
}
module.exports = { ark, skrift, bilde: n => { const a = NR.get(n); if (!a) throw Error('mangler ' + n); return a; } };
