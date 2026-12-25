// Lager gården: Content/Bilder/bakke.png (hele kartet i ett bilde) og kart.txt, som reglene leser. Kjør: node Verktoy/kart.js
// kart.txt: bredde og høyde, så én rad med tegn for hver rad på kartet, så stedene (@navn x y), og til slutt pynten: navn og føttene i ruter
//   . gress  : sti (kan ikke hakkes)  # sperret  ~ vann  h hønsegården  w høyt gress  s stein  t stubbe  c gammel gulrot som er moden
'use strict';
const fs = require('fs'), path = require('path'), { Bilde, bland, rampe, stoy, mykstoy } = require('./kunst.js');
const B = 48, H = 36, R = 32, UT = path.join(__dirname, '..', 'Content', 'Bilder');
const fbm = (x, y, s) => mykstoy(x, y, s) * 0.55 + mykstoy(x * 2.1, y * 2.1, s + 1) * 0.3 + mykstoy(x * 4.3, y * 4.3, s + 2) * 0.15;
const STED = { hus: [12.5, 11], dor: [13.56, 11.35], bronn: [20.5, 11], bod: [28, 11], marlow: [30.8, 11.25], kasse: [24, 11.05], hons: [34, 19], trau: [40, 17.3] }, GAARD = { x0: 29, y0: 15, x1: 41, y1: 23, grind: 38 }, DAM = [35, 28.4, 6, 3.4];
const dam = (x, y) => 1 - Math.hypot((x - DAM[0]) / DAM[2], (y - DAM[1]) / DAM[3]) + (fbm(x / 2, y / 2, 40) - 0.5) * 0.5;
// stiene: midtlinjer med bredde. Verdien er 0 midt i og 1 ytterst
const STI = [[[13.56, 11], [13.8, 12], [18, 12.5], [25, 12.2], [32, 12.7], [40, 12.1], [49, 12.6]], [[38.5, 12.4], [38.6, 15.4]], [[16, 12.5], [15.6, 14.2]]], BR = [1.05, 0.7, 0.6];
const sti = (x, y) => { let m = 9; const X = x + (fbm(x / 1.6, y / 1.6, 60) - 0.5) * 0.9, Y = y + (fbm(x / 1.6, y / 1.6, 63) - 0.5) * 0.9; STI.forEach((q, n) => { for (let i = 0; i + 1 < q.length; i++) { const [a, b] = q[i], [c, d] = q[i + 1], l = (c - a) ** 2 + (d - b) ** 2, t = Math.max(0, Math.min(1, ((X - a) * (c - a) + (Y - b) * (d - b)) / l)); m = Math.min(m, Math.hypot(X - a - (c - a) * t, Y - b - (d - b) * t) / BR[n]); } }); return m; };
const gaard = (x, y) => x >= GAARD.x0 && x <= GAARD.x1 && y >= GAARD.y0 && y <= GAARD.y1;

const rute = Array.from({ length: H }, () => Array(B).fill('.')), pynt = [], sett = (x, y, b, h, t) => { for (let j = y; j < y + h; j++) for (let i = x; i < x + b; i++) rute[j][i] = t; };
for (let y = 0; y < H; y++) for (let x = 0; x < B; x++) { if (dam(x + 0.5, y + 0.5) > 0) rute[y][x] = '~'; else if (sti(x + 0.5, y + 0.5) < 0.85) rute[y][x] = ':'; }
for (let y = GAARD.y0; y <= GAARD.y1; y++) for (let x = GAARD.x0; x <= GAARD.x1; x++) rute[y][x] = x === GAARD.x0 || x === GAARD.x1 || y === GAARD.y1 || (y === GAARD.y0 && x !== GAARD.grind) ? '#' : 'h';
sett(8, 6, 9, 5, '#'); sett(19, 9, 3, 2, '#'); sett(26, 9, 4, 2, '#'); sett(23, 10, 2, 1, '#'); sett(31, 16, 6, 3, '#'); sett(39, 16, 2, 1, '#');
// alt som er i veien for ting som står fast: rundt huset, boden og stien
const holdt = (x, y) => y < 13 || rute[y][x] !== '.' || gaard(x, y);
// trær i en ujevn kant, og noen få inne på jordet i sør
const traer = []; const plant = (x, y, s) => { if (rute[y][x] !== '.' || traer.some(([a, b]) => Math.hypot(a - x, (b - y) * 1.2) < 2.7)) return; traer.push([x, y]); rute[y][x] = '#'; const n = s || ['eik', 'bok', 'lind', 'bok', 'eik', 'rosa', 'lind', 'eik'][stoy(x, y, 9) * 8 | 0], i = stoy(x, y, 10) * (n === 'gull' ? 1 : n === 'rosa' ? 2 : 3) | 0; pynt.push([`tre_${n}${i}`, x + 0.5, y + 0.85]); };
plant(5, 10, 'rosa'); plant(22, 7, 'lind'); plant(32, 8, 'gull'); plant(43, 21, 'rosa'); plant(3, 21, 'bok');
for (let y = 2; y < H; y++) for (let x = 0; x < B; x++) { const k = Math.min(x + 0.5, (y - 1.5) * 1.2, B - x - 0.5, H - y - 0.2), v = fbm(x / 4, y / 4, 70), tett = k < 2 + v * 2.8; if ((y < 9 && x > 6 && x < 19) || (y > 10 && y < 14 && x > 41)) continue; if (tett && stoy(x, y, 71) < 0.85) plant(x, y); }
for (let x = 0; x < B; x++) for (let y = 0; y < H; y++) if ((x < 1 || y < 3 || x > B - 2 || y > H - 2)) rute[y][x] = '#';
// det gjengrodde jordet
const jorde = (x, y) => x >= 3 && x <= 28 && y >= 14 && y <= 31;
for (let y = 13; y < H - 1; y++) for (let x = 1; x < B - 1; x++) { if (holdt(x, y)) continue; const v = stoy(x, y, 80), g = fbm(x / 3, y / 3, 81), aapen = Math.hypot((x - 15) / 3.8, (y - 15.5) / 2.3) < 1; if (!jorde(x, y)) { if (v < 0.24 && g > 0.42) rute[y][x] = 'w'; continue; } if (aapen) { if (v < 0.2) rute[y][x] = 'w'; } else if (v < 0.075) rute[y][x] = 's'; else if (v < 0.115 && y > 17) rute[y][x] = 't'; else if (v < 0.42 + (g - 0.4) * 1.5) rute[y][x] = 'w'; }
for (const [x, y] of [[11, 17], [19, 15], [20, 18]]) rute[y][x] = 'c';
// pynt uten regler: blomster, busker ved huset, siv og vannliljer
const p = (n, x, y) => pynt.push([n, x, y]);
p('u_krukker', 11.6, 11.45); p('u_bed', 9.1, 11.45); p('u_hoggestabbe', 6.4, 12.1); p('u_vedstabel', 7.1, 10.4); p('tonne', 17.6, 10.9); p('plass_lykt', 18.3, 11.5); p('veiskilt', 43.3, 11.4); p('handkjerre', 33.4, 11.2); p('rosenbusk', 18.4, 8.9); p('hassel', 36.6, 10.2); p('nype', 4.2, 13.2);
for (const [x, y] of [[6, 11], [7, 10], [6, 10], [17, 10], [18, 11], [43, 11], [32, 10], [33, 10], [34, 10], [36, 9], [18, 8], [36, 10]]) if (rute[y] && rute[y][x] === '.') rute[y][x] = '#';
for (let i = 0; i < 26; i++) { const a = i / 26 * 6.283, r = 1.06 + stoy(i, 3) * 0.1, x = DAM[0] + Math.cos(a) * DAM[2] * r, y = DAM[1] + Math.sin(a) * DAM[3] * r; if (stoy(i, 4) < 0.45 && dam(x, y) < 0.05) p('siv', x, y + 0.2); else if (stoy(i, 4) < 0.62) p('elvestein' + (i % 3), x, y + 0.1); }
p('vannlilje0', 32.6, 27.4); p('vannlilje1', 37.4, 27.2); p('vannlilje2', 35.2, 26.6); p('vannlilje1', 32.4, 29.7);
for (let y = 3; y < H - 1; y++) for (let x = 1; x < B - 1; x++) { if (rute[y][x] !== '.' || stoy(x, y, 90) > 0.3) continue; const e = fbm(x / 3, y / 3, 91), s = e > 0.56 ? ['v_valmue', 'v_prestekrage', 'v_kornblomst'][stoy(x >> 2, y >> 2, 92) * 3 | 0] + (x % 2) : stoy(x, y, 93) < 0.5 ? 'gress' + (stoy(x, y, 94) * 4 | 0) : 'blom' + (stoy(x, y, 94) * 3 | 0); p('/' + s, x + 0.2 + stoy(x, y, 95) * 0.6, y + 0.6 + stoy(x, y, 96) * 0.3); } // / foran: forsvinner når ruten hakkes

const ENG = rampe('#1c4a3a', '#357440', '#64a03e', '#a6c84c', '#e8f090'), MOSE = rampe('#12404a', '#1f6a50', '#4a9448', '#8cc050', '#d8ec84'), JO = rampe('#5a3428', '#94613c', '#c8945c', '#ecc890', '#fff0cc'), VANN = rampe('#123064', '#1c5c9c', '#3494c8', '#84d4e4', '#f0ffff'), SAND = rampe('#7c5438', '#b88c58', '#e4c488', '#fbecbc');
const jevn = (r, L) => { L = Math.max(0, Math.min(1, L)) * 6; const a = Math.min(5, Math.floor(L)); return bland(r[a], r[a + 1], L - a); };
function mal() {
  const u = new Bilde(B * R, H * R);
  for (let j = 0; j < H * R; j += 2) for (let i = 0; i < B * R; i += 2) {
    const x = i / R, y = j / R, f = fbm(x / 2.4, y / 2.4, 1), t = f < 0.42 ? -1 : f > 0.57 ? 1 : 0, m = fbm(x / 6 + (f - 0.5) * 0.5, y / 6, 5), a = i >> 4, b = j >> 4, k = stoy(a, b, 3), px = ((i >> 1) & 7) - 1 - (stoy(a, b, 4) * 5 | 0), py = ((j >> 1) & 7) - 1 - (stoy(a, b, 6) * 5 | 0), tust = k < 0.55 && ((px === 0 && py === 0) || (px === 1 && py === 1) || (px === 2 && py === 0)) ? 1 : k > 0.82 && px >= 0 && px < 2 && py === 0 ? -1 : 0;
    const d = dam(x, y), s = sti(x, y), korn = stoy(i >> 1, j >> 1, 13); let c;
    if (d > 0) { const bo = Math.sin(y * 7 + fbm(x, y, 44) * 6) > 0.9 && stoy(i >> 5, j >> 2, 9) > 0.3; c = d < 0.035 ? jevn(VANN, 0.9) : jevn(VANN, (d < 0.12 ? 0.6 : d < 0.32 ? 0.48 : 0.36) + (bo ? 0.16 : 0) + t * 0.02); }
    else if (d > -0.1) c = jevn(SAND, (d > -0.03 ? 0.3 : 0.55) + (korn - 0.5) * 0.12);
    else if (s < 1) { const stein = stoy(i >> 2, j >> 2, 17) > 0.975; c = stein ? '#d8ccb8' : jevn(JO, 0.52 + t * 0.03 + (korn - 0.5) * 0.1 - (s > 0.82 ? 0.12 : 0) + (Math.abs(s - 0.45) < 0.1 ? -0.05 : 0)); }
    else if (s < 1.14) c = jevn(ENG, 0.26 + (korn - 0.5) * 0.1);
    else c = gaard(x, y) && x > GAARD.x0 + 0.5 && x < GAARD.x1 + 0.5 && y > GAARD.y0 + 0.5 ? (fbm(x / 1.4, y / 1.4, 22) > 0.55 ? jevn(JO, 0.5 + (korn - 0.5) * 0.12) : jevn(ENG, 0.5 + t * 0.04 + tust * 0.12)) : jevn(m > 0.56 ? MOSE : ENG, (m > 0.56 && m < 0.572 ? 0.4 : 0.47) + t * 0.042 + tust * 0.13);
    u.flate(i, j, 2, 2, c);
  }
  return u;
}
if (require.main === module) { fs.writeFileSync(path.join(UT, 'bakke.png'), mal().png()); }
fs.writeFileSync(path.join(UT, 'kart.txt'), [`${B} ${H}`, ...rute.map(r => r.join('')), ...Object.entries(STED).map(([n, [x, y]]) => `@${n} ${x} ${y}`), `@gaard ${GAARD.x0} ${GAARD.y0}`, `@gaard2 ${GAARD.x1} ${GAARD.y1}`, `@grind ${GAARD.grind} ${GAARD.y0}`, ...pynt.map(([n, x, y]) => `${n} ${x.toFixed(2)} ${y.toFixed(2)}`)].join('\n') + '\n');
module.exports = { B, H, R, rute, pynt, STED, GAARD, mal };
