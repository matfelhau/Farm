// Det som er nytt for gården: trærne satt sammen av kroner, ugress, vannsprederen, den falleferdige hønsegården, hakka, kassen, frøposene og merkene på skjermen
'use strict';
const { Bilde, E, P, K, S, F, PI, INK, W, rampe, stoy, ny, form, kontur, planke, lov } = require('./kunst.js'), { fra } = require('./kilde.js'), bygg = require('./bygg.js');
const GRESS = rampe('#0e2c36', '#1a5444', '#3a8a48', '#94cc4c', '#eef48c'), HALM = rampe('#4a3a24', '#94783c', '#d8b858', '#fbeca8'), BARK = rampe('#160f24', '#3c2434', '#74493c', '#b88452'), MESS = F.messing, KANT = '#0a0a1e';
const kopi = u => { const v = new Bilde(u.b, u.h); v.d.set(u.d); return v; };

// høyt gress som ljåen tar: tette strå med noen gule aks og en blomst her og der
const ugress = fro => ny(40, 40, u => { for (let i = 0; i < 26; i++) { const d = i / 26, x = 4 + stoy(i, fro, 1) * 32, y = 22 + d * 14, l = 13 + stoy(i, fro, 2) * 11, h = (stoy(i, fro, 3) - 0.5) * 12, gul = stoy(i, fro, 4) > 0.8, r = gul ? HALM : GRESS; for (let j = 0; j < l; j++) { const t = j / l; u.flate(Math.round(x + h * t * t), Math.round(y - j), t < 0.55 ? 2 : 1, 1, r[Math.min(6, 1 + Math.round(t * 3.6 + d * 1.2))]); } if (gul) for (let j = 0; j < 4; j++) u.flate(Math.round(x + h) - (j % 2), Math.round(y - l + j - 1), 2, 1, HALM[6 - (j >> 1)]); }
  if (fro % 3 === 1) for (const [x, y] of [[12, 14], [27, 19]]) { u.flate(x - 1, y - 1, 3, 3, W); u.flate(x, y - 2, 1, 5, W); u.flate(x - 2, y, 5, 1, W); u.p(x, y, '#ffc83d'); } u.kontur('#0e2430'); });

// vannsprederen: fire armer som går rundt på en messingfot. steg er 0 til 3
const spreder = steg => ny(36, 46, u => { u.mal(E(18, 40, 12, 4.4), '#1a1430'); form(u, [E(18, 38, 9, 4.6), P([[12, 32], [24, 32], [26, 38], [10, 38]])], F.stein, { rund: 5, tekst: (x, y) => (stoy(x >> 2, y >> 1, 4) - 0.5) * 0.4 }); form(u, P([[15.5, 16], [20.5, 16], [22, 34], [14, 34]]), F.irr, { rund: 3 }); for (const y of [21, 28]) form(u, P([[13.5, y], [22.5, y], [22.5, y + 3], [13.5, y + 3]]), MESS, { rund: 2 });
  const a = steg * PI / 8; for (let i = 0; i < 4; i++) { const v = a + i * PI / 2, x = 18 + Math.cos(v) * 13, y = 13 + Math.sin(v) * 5.4; form(u, S([[18, 13, 1.9], [x, y, 1.6]]), MESS, { rund: 2, lys: 0.05 }); form(u, E(x, y, 2.8, 2.5), F.kobber, { rund: 2 }); } form(u, E(18, 11.6, 5, 4.4), MESS, { rund: 4, lys: 0.1 }); u.flate(16, 9, 2, 2, W); kontur(u); });

// hakka, med hånden på 9, 34
const hakke = () => ny(40, 46, u => { form(u, S([[8, 40, 2], [27, 9, 2]]), F.tre, { rund: 2 }); form(u, K([[23, 5], [29, 4], [37, 12], [38, 20], [34, 19], [31, 14], [25, 11]]), F.jern, { rund: 3, lys: 0.08 }); u.strek([[35, 11], [37, 18]], W); kontur(u); });
const trau = n => ny(52, 32, u => { u.flate(5, 9, 42, 9, INK); if (n) { form(u, K([[6, 16], [10, 14 - n * 3], [26, 12 - n * 3], [42, 14 - n * 3], [46, 16], [44, 20], [8, 20]]), HALM, { rund: 5, tekst: (x, y) => stoy(x, y >> 1, 3) > 0.6 ? -0.24 : 0.04 }); } planke(u, 3, 16, 46, 9, F.tre, 4, { lys: 0.1 }); for (const x of [6, 40]) planke(u, x, 23, 6, 7, BARK, x); kontur(u); });

// hønsehuset slik det var da gården ble forlatt: hull i taket, planker over døra og eføy
function ruin(h) { const u = kopi(h); for (let i = 0; i < u.d.length; i += 4) if (u.d[i + 3]) { const g = u.d[i] * 0.35 + u.d[i + 1] * 0.45 + u.d[i + 2] * 0.2; for (const [e, m] of [[0, 0.86], [1, 0.84], [2, 0.92]]) u.d[i + e] = Math.round((u.d[i + e] * 0.38 + g * 0.62) * m); }
  for (const q of [[[62, 48], [80, 44], [90, 56], [84, 76], [66, 80], [56, 66]], [[146, 62], [160, 56], [174, 68], [170, 88], [152, 90]]]) u.mal(K(q), '#120c1c'); for (const [a, b] of [[[56, 58], [90, 68]], [[74, 42], [72, 82]], [[146, 74], [174, 78]]]) for (let d = 0; d < 4; d++) u.strek([[a[0], a[1] + d], [b[0], b[1] + d]], BARK[d ? 3 - (d >> 1) : 5]);
  for (const [x, y, b, d] of [[144, 126, 46, 7], [144, 152, 46, -6], [80, 124, 60, 5]]) form(u, P([[x, y], [x + b, y + d], [x + b, y + d + 7], [x, y + 7]]), F.graatre, { rund: 2 });
  lov(u, [[20, 176, 13], [36, 168, 9], [16, 150, 9], [22, 128, 8], [204, 178, 13], [200, 158, 9], [120, 182, 10], [96, 40, 10], [130, 100, 12], [40, 92, 12]].map(([x, y, r]) => [x, y, r, r * 0.8]), F.lov); return u; }

// frøposer med bilde av det som kommer opp, og ikonene som mangler
const pose = (navn, r) => ny(30, 36, u => { form(u, K([[4, 6], [26, 6], [27, 32], [3, 32]]), F.papir || r, { rund: 3 }); u.flate(4, 5, 23, 5, r[3]); u.flate(4, 5, 23, 1, r[5]); u.flate(4, 9, 23, 1, r[1]); for (let x = 4; x < 27; x += 3) u.blott(x, 5); const a = fra(navn).u, s = 19 / Math.max(a.b, a.h); for (let y = 0; y < a.h * s; y++) for (let x = 0; x < a.b * s; x++) { const q = (Math.min(a.h - 1, Math.floor((y + 0.5) / s)) * a.b + Math.min(a.b - 1, Math.floor((x + 0.5) / s))) * 4; if (a.d[q + 3] > 127) u.p(15 - a.b * s / 2 + x, 21 - a.h * s / 2 + y, '#' + [0, 1, 2].map(e => a.d[q + e].toString(16).padStart(2, '0')).join('')); } kontur(u); });
const mynt = () => ny(18, 18, u => { form(u, E(9, 9, 7, 7), MESS, { rund: 3, lys: 0.12 }); u.mal(E(9, 9, 4.6, 4.6), MESS[3]); u.flate(8, 6, 2, 6, MESS[6]); u.flate(10, 6, 1, 6, MESS[1]); kontur(u); });
const hjerte = () => ny(16, 16, u => { form(u, K([[8, 5], [11, 2], [14, 5], [13, 9], [8, 14], [3, 9], [2, 5], [5, 2]]), F.rod, { rund: 4, lys: 0.1 }); u.flate(4, 4, 2, 2, '#ffd0c8'); kontur(u); });
const sol = () => ny(24, 24, u => { for (let i = 0; i < 8; i++) { const v = i * PI / 4; u.mal(S([[12 + Math.cos(v) * 7, 12 + Math.sin(v) * 7, 1.5], [12 + Math.cos(v) * 10, 12 + Math.sin(v) * 10, 0.8]]), MESS[4]); } form(u, E(12, 12, 6, 6), MESS, { rund: 5, lys: 0.16 }); kontur(u); });
const maane = () => ny(24, 24, u => { form(u, (x, y) => (x - 12) ** 2 + (y - 12) ** 2 < 81 && (x - 16) ** 2 + (y - 9) ** 2 > 56, F.jern, { rund: 4, lys: 0.2 }); kontur(u); });
const laas = () => ny(16, 18, u => { u.mal((x, y) => { const d = Math.hypot(x - 8, y - 7); return d < 5 && d > 2.6 && y < 9; }, F.jern[5]); form(u, P([[2, 8], [14, 8], [14, 16], [2, 16]]), MESS, { rund: 3 }); u.flate(7, 11, 2, 3, INK); kontur(u); });
const boble = f => ny(26, 28, u => { form(u, [E(13, 12, 10.4, 10), P([[8, 19], [18, 19], [13, 26]])], rampe('#b8a890', '#ece0c8', '#fffaea', '#ffffff'), { rund: 4 }); f(u); kontur(u); });

function ting(legg) {
  for (const [s, n] of [['eik', 3], ['bok', 3], ['lind', 3], ['rosa', 2], ['gull', 1]]) for (let i = 0; i < n; i++) legg('tre_' + s + i, bygg.tre(s, i), 80, 205);
  { const h = bygg.honsehus(); legg('hus', bygg.hus(), 164, 253); legg('honsehus', h, 112, 188); legg('honsehus_ruin', ruin(h), 112, 188); legg('bronn', bygg.bronn(), 54, 120); legg('plass_bod', bygg.bod(), 74, 120); }
  for (let i = 0; i < 6; i++) legg('ugress' + i, ugress(i), 20, 34); for (let i = 0; i < 4; i++) legg('spreder' + i, spreder(i), 18, 40);
  legg('hakke', hakke(), 9, 36); legg('kasse', bygg.kasse(0), 38, 49); legg('kasse_full', bygg.kasse(1), 38, 49); for (let i = 0; i < 3; i++) legg('trau' + i, trau(i), 26, 29);
  legg('fro_gulrot', pose('v_gulrot', F.oransje), 15, 18); legg('fro_potet', pose('v_potet', F.jord), 15, 18); legg('fro_kaal', pose('v_kal', F.gronn), 15, 18);
  legg('mynt', mynt(), 9, 9); legg('hjerte', hjerte(), 8, 8); legg('sol', sol(), 12, 12); legg('maane', maane(), 12, 12); legg('laas', laas(), 8, 9);
  legg('b_vann', boble(u => { form(u, K([[13, 5], [17, 11], [17, 15], [13, 18], [9, 15], [9, 11]]), F.bla, { rund: 4, lys: 0.1 }); u.flate(11, 12, 1, 3, W); }), 13, 26); legg('b_hjerte', boble(u => { const h = hjerte(); u.legg(h, 5, 5); }), 13, 26); legg('b_mat', boble(u => { const h = fra('i_hoy').u; u.legg(h, 13 - (h.b >> 1), 12 - (h.h >> 1)); }), 13, 26); legg('b_sov', boble(u => { for (const [x, y, s] of [[7, 11, 5], [13, 5, 6]]) { u.flate(x, y, s, 2, '#3a4f86'); u.flate(x, y + s, s, 2, '#3a4f86'); u.strek([[x + s - 1, y + 1], [x, y + s]], '#3a4f86'); } }), 13, 26);
  legg('hvit', ny(4, 4, u => u.flate(0, 0, 4, 4, W)), 0, 0); legg('prikk', ny(3, 3, u => u.flate(0, 0, 3, 3, W)), 1.5, 1.5); legg('flis', ny(6, 6, u => u.mal(P([[0, 3], [3, 0], [6, 2], [4, 6]]), W)), 3, 3); legg('straa', ny(3, 9, u => { u.flate(1, 0, 1, 9, W); u.flate(0, 4, 1, 4, W); }), 1.5, 4.5);
  legg('ramme', ny(34, 34, u => { for (const [x, y] of [[0, 0], [1, 0], [0, 1], [1, 1]]) { const X = x ? 33 : 0, Y = y ? 33 : 0, a = x ? -1 : 1, b = y ? -1 : 1; for (let i = 0; i < 8; i++) for (let d = 0; d < 2; d++) { u.p(X + a * i, Y + b * d, W); u.p(X + a * d, Y + b * i, W); } } }), 17, 17);
  legg('panel', ny(24, 24, u => { for (let y = 0; y < 24; y++) for (let x = 0; x < 24; x++) { const a = Math.min(x, 23 - x), b = Math.min(y, 23 - y); if (a + b >= 4 && !(a === 0 && b < 5) && !(b === 0 && a < 5)) u.p(x, y, W); } }), 0, 0);
}
module.exports = { ting };
