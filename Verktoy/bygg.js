// Bygningene og trærne i gårdens egne mål. Ruten er 32 piksler og figuren er litt over to ruter høy.
// Hus: 9 ruter bredt, hønsehus: 6, brønn: 3, bod: 4, trær: omtrent 4 brede og 6 høye. En dør er høyere enn figuren.
'use strict';
const { E, P, K, S, F, PI, INK, W, rampe, stoy, mykstoy, ny, form, kontur, planke, lov, tone } = require('./kunst.js'), { fra } = require('./kilde.js'), { tak, vegg, TAK, BARK, STEIN, EIK, LILLA } = require('./husdeler.js');
const KANT = '#0a0a1e', ROD = rampe('#3a1024', '#8a2a34', '#cc4a44', '#f0907c'), KREM = rampe('#6a5a54', '#b8a488', '#ecdcb8', '#fffaea');
const flis = (u, q, r, fro) => { u.mal(q, INK); tak(u, u.maske(q), r, fro); };
// gjør en flate lysere eller mørkere, for skygger og for tak som vender ulikt
const toning = (u, q, f) => { const m = u.maske(q); for (let i = 0; i < m.length; i++) if (m[i] && u.d[i * 4 + 3]) for (let e = 0; e < 3; e++) u.d[i * 4 + e] = Math.min(255, u.d[i * 4 + e] * (e === 2 && f < 1 ? f + 0.08 : f)); };
// stående bord i en flate
const bord = (u, x, y, b, h, r, w = 10) => form(u, P([[x, y], [x + b, y], [x + b, y + h], [x, y + h]]), r, { rund: 2, tekst: (a, c) => { const k = Math.floor((a - x) / w), j = Math.floor(a - x) % w; return (j === 0 ? -0.42 : j === 1 ? 0.12 : 0) + (stoy(k, 3, 7) - 0.5) * 0.16 + (stoy(Math.floor(a), Math.floor(c) >> 3, 5) > 0.86 ? -0.12 : 0); } });
const grunn = (u, x, b, G) => { for (let i = 0; i * 12 < b - 6; i++) form(u, E(x + 7 + i * 12, G - 6 + (i % 2), 7.4, 6), STEIN, { rund: 5, lys: (stoy(i, 4) - 0.5) * 0.24 }); };
function vindu(u, x, y, b, h, kasse) { // x, y er øvre venstre hjørne av glasset
  u.flate(x - 5, y - 5, b + 10, h + 10, INK); planke(u, x - 5, y - 5, b + 10, 5, F.tre, 3, { lys: 0.12 }); planke(u, x - 5, y + h, b + 10, 5, F.tre, 5); u.flate(x - 4, y, 4, h, F.tre[4]); u.flate(x + b, y, 4, h, F.tre[3]);
  for (let j = 0; j < h; j++) for (let i = 0; i < b; i++) u.p(x + i, y + j, tone(F.vann, 0.24 + (h - j) * 0.006 + ((i + j) % 25 < 5 ? 0.24 : (i + j) % 25 === 8 ? 0.18 : 0), i, j));
  for (let j = 0; j < h; j++) { const w = 3 + Math.round(6 * (1 - j / h) + Math.sin(j / 4)); u.flate(x, y + j, w, 1, KREM[j % 5 ? 5 : 4]); u.flate(x + b - w, y + j, w, 1, KREM[j % 5 ? 4 : 3]); }
  u.flate(x + (b >> 1) - 1, y, 3, h, BARK[3]); u.flate(x, y + (h >> 1) - 1, b, 3, BARK[3]);
  if (kasse) { planke(u, x - 6, y + h + 5, b + 12, 8, F.tre, 6, { lys: 0.1 }); lov(u, Array.from({ length: Math.ceil(b / 9) }, (_, i) => [x + 2 + i * 9, y + h + 3 - i % 2, 7, 5]), EIK, 27, { prikk: [8, kasse] }); } }
function dor(u, x, G, b, h, r, rund) { // midt på terskelen
  u.flate(x - b / 2 - 6, G - h - 6, b + 12, h + 6, INK); const n = 5; for (let i = 0; i < n; i++) form(u, P([[x - b / 2 + i * b / n, G - h], [x - b / 2 + (i + 1) * b / n, G - h], [x - b / 2 + (i + 1) * b / n, G], [x - b / 2 + i * b / n, G]]), r, { rund: 2, lys: (stoy(i, 9) - 0.5) * 0.12 });
  if (rund) { u.flate(x - 9, G - h + 9, 18, 18, INK); u.flate(x - 7, G - h + 11, 14, 14, '#f6c860'); u.flate(x - 7, G - h + 11, 6, 6, '#fff0b0'); u.flate(x - 1, G - h + 11, 2, 14, BARK[2]); u.flate(x - 7, G - h + 17, 14, 2, BARK[2]); }
  for (const y of [G - h + (rund ? 32 : 10), G - 16]) { u.flate(x - b / 2, y, b * 0.7, 4, F.jern[2]); u.flate(x - b / 2, y, b * 0.7, 1, F.jern[5]); } form(u, E(x + b / 2 - 7, G - h * 0.42, 3.2, 3.2), F.messing, { rund: 2, lys: 0.2 });
  planke(u, x - b / 2 - 8, G - h - 8, b + 16, 7, F.tre, 9, { lys: 0.12 }); planke(u, x - b / 2 - 6, G - h - 2, 6, h + 2, F.tre, 4, { lys: 0.06 }); planke(u, x + b / 2, G - h - 2, 6, h + 2, F.tre, 6); }

const hus = () => ny(328, 262, u => { const X = 164, G = 252, L = X - 144, H = X + 144;
  // pipa står bak mønet
  form(u, P([[H - 74, 10], [H - 42, 10], [H - 42, 66], [H - 74, 66]]), STEIN, { rund: 4, tekst: (x, y) => (y % 9 === 0 || (x + (Math.floor(y / 9) % 2) * 6) % 13 < 1 ? -0.3 : 0) }); planke(u, H - 79, 6, 42, 8, STEIN, 2, { lys: 0.12 });
  // hoveddelen
  vegg(u, L + 8, G - 104, 272, 92, 'tommer'); grunn(u, L + 4, 282, G);
  flis(u, P([[L + 34, 34], [H - 34, 34], [H + 8, G - 98], [L - 8, G - 98]]), TAK.rod, 3); planke(u, L + 30, 29, 228, 10, F.tre, 2, { lys: 0.12 }); u.flate(L - 6, G - 99, 300, 2, BARK[4]); u.flate(L - 6, G - 97, 300, 2, BARK[1]);
  for (let y = G - 97; y < G - 88; y++) for (let x = L + 8; x < H - 8; x++) { const q = (y * u.b + x) * 4; if (u.d[q + 3]) for (let e = 0; e < 3; e++) u.d[q + e] *= 0.62; }
  // verandaen: gulv, dør, vindu, stolper og et lite tak
  dor(u, X + 34, G - 14, 40, 80, F.irr, 1); vindu(u, X + 86, G - 78, 40, 36, LILLA);
  for (let i = 0; i < 2; i++) planke(u, X - 6, G - 15 + i * 7, 148, 7, F.tre, 12 + i, { lys: 0.12 - i * 0.08, spiker: 1 }); planke(u, X + 6, G - 5, 56, 8, STEIN, 5, { lys: 0.1 });
  for (const x of [X - 4, X + 65, X + 134]) { planke(u, x, G - 100, 7, 88, F.tre, x, { lys: 0.1 }); if (x > X) planke(u, x - 9, G - 100, 25, 5, F.tre, x + 1); }
  planke(u, X + 72, G - 40, 62, 5, F.tre, 21, { lys: 0.1 }); for (let i = 0; i < 6; i++) u.flate(X + 77 + i * 10, G - 35, 3, 20, F.tre[4]), u.flate(X + 80 + i * 10, G - 35, 1, 20, F.tre[1]);
  toning(u, P([[X - 8, G - 138], [H - 8, G - 138], [H - 4, G - 128], [X - 8, G - 128]]), 0.66);
  flis(u, P([[X - 2, G - 128], [H - 4, G - 128], [H + 4, G - 96], [X - 10, G - 96]]), TAK.rod, 9); toning(u, P([[X - 2, G - 128], [H - 4, G - 128], [H + 4, G - 96], [X - 10, G - 96]]), 1.14); planke(u, X - 6, G - 131, 146, 5, F.tre, 31, { lys: 0.1 }); u.flate(X - 9, G - 98, 162, 2, BARK[4]); u.flate(X - 9, G - 96, 162, 2, BARK[1]);
  // gavlen mot oss
  const a = L + 12, b = 112, c = a + b / 2, t = 74; u.mal(P([[c, t + 14], [a + b, G - 100], [a + b, G - 90], [a, G - 90], [a, G - 100]]), INK);
  form(u, P([[c, t + 14], [a + b, G - 98], [a, G - 98]]), KREM, { rund: 2, tekst: (x, y) => (Math.floor(x - a) % 10 === 0 ? -0.34 : 0) + (stoy(Math.floor((x - a) / 10), 2) - 0.5) * 0.12 }); vegg(u, a + 2, G - 98, b - 4, 88, 'tommer'); planke(u, a - 4, G - 102, b + 8, 8, F.tre, 5, { lys: 0.1, spiker: 1 }); grunn(u, a - 2, b + 4, G + 1);
  toning(u, P([[c, t - 40], [c + 14, t - 26], [a + b + 28, G - 108], [a + b + 28, G - 92], [a + b + 10, G - 92], [c, t]]), 0.6); toning(u, P([[c, t - 34], [a - 20, G - 108], [a - 14, G - 100], [c, t]]), 0.74);
  flis(u, P([[c, t - 26], [a + b + 14, G - 106], [a + b + 14, G - 90], [c, t + 18], [a - 14, G - 90], [a - 14, G - 106]]), TAK.rod, 13);
  toning(u, P([[c, t - 26], [c, t + 18], [a - 14, G - 90], [a - 14, G - 106]]), 1.2); toning(u, P([[c, t - 26], [c, t + 18], [a + b + 14, G - 90], [a + b + 14, G - 106]]), 0.84); for (const s of [-1, 1]) u.strek([[c, t - 27], [c + s * (b / 2 + 15), G - 107]], INK);
  for (const s of [-1, 1]) form(u, P([[c, t + 14], [c + s * (b / 2 + 14), G - 93], [c + s * (b / 2 + 14), G - 86], [c, t + 22]]), F.tre, { rund: 2, lys: s < 0 ? 0.14 : 0 }); form(u, P([[c - 5, t - 28], [c + 5, t - 28], [c + 5, t + 22], [c - 5, t + 22]]), F.tre, { rund: 3, lys: 0.1 });
  form(u, E(c, G - 122, 13, 13), F.tre, { rund: 3, lys: 0.1 }); u.mal(E(c, G - 122, 9, 9), F.vann[2]); u.mal(E(c - 3, G - 125, 3.4, 3.4), F.vann[5]); u.flate(c - 1, G - 131, 2, 18, BARK[2]); u.flate(c - 9, G - 123, 18, 2, BARK[2]);
  vindu(u, c - 26, G - 78, 52, 40, F.rod);
  lov(u, [[a - 6, G - 14, 9, 12], [a - 7, G - 38, 9, 14], [a - 4, G - 62, 10, 13], [a - 8, G - 86, 13, 9], [a + 10, G - 96, 12, 7]], EIK, 8, { prikk: [22, F.rod] }); lov(u, [[H - 52, 42, 15, 6], [H - 34, 48, 11, 6], [H - 6, G - 102, 14, 6], [X + 16, G - 99, 12, 5]], EIK, 5);
  u.kontur(KANT); });

const honsehus = () => ny(224, 196, u => { const X = 112, G = 186, L = X - 94, H = X + 94;
  bord(u, L + 4, G - 92, 180, 84, ROD); grunn(u, L, 190, G); for (const x of [L + 1, H - 9]) planke(u, x, G - 92, 8, 84, KREM, x, { lys: 0.08 }); planke(u, L, G - 16, 188, 6, KREM, 2);
  // høyre: døra for folk. venstre: luka med stige for hønene
  dor(u, X + 54, G - 6, 36, 76, F.irr); for (const s of [0, 1]) form(u, P(s ? [[X + 36, G - 58], [X + 40, G - 58], [X + 72, G - 30], [X + 72, G - 24], [X + 68, G - 24], [X + 36, G - 52]] : [[X + 72, G - 58], [X + 68, G - 58], [X + 36, G - 30], [X + 36, G - 24], [X + 40, G - 24], [X + 72, G - 52]]), KREM, { rund: 2 });
  const l = X - 60; u.flate(l - 17, G - 58, 34, 44, INK); u.mal(E(l, G - 40, 13, 15), '#1c1020'); u.flate(l - 13, G - 40, 26, 24, '#1c1020'); planke(u, l - 18, G - 62, 36, 6, KREM, 4, { lys: 0.1 }); planke(u, l - 18, G - 57, 5, 42, KREM, 5); planke(u, l + 13, G - 57, 5, 42, KREM, 6);
  form(u, P([[l - 11, G - 17], [l + 11, G - 17], [l + 15, G + 6], [l - 15, G + 6]]), F.tre, { rund: 2, lys: 0.1 }); for (let i = 0; i < 4; i++) { u.flate(l - 12 - i, G - 14 + i * 5, 24 + i * 2, 2, F.tre[5]); u.flate(l - 12 - i, G - 12 + i * 5, 24 + i * 2, 1, F.tre[1]); }
  { const x = X - 27, y = G - 66; u.flate(x - 5, y - 5, 54, 38, INK); u.flate(x, y, 44, 28, '#241628'); u.flate(x, y + 19, 44, 9, F.messing[4]); for (let i = 0; i < 44; i += 3) u.flate(x + i, y + 17 + (i % 2), 2, 4, F.messing[5]); for (let i = 0; i <= 44; i += 6) u.flate(x + i, y, 1, 28, F.jern[4]); for (let j = 0; j < 28; j += 6) u.flate(x, y + j, 44, 1, F.jern[4]); planke(u, x - 5, y - 5, 54, 5, KREM, 3, { lys: 0.1 }); planke(u, x - 5, y + 28, 54, 6, KREM, 7); u.flate(x - 5, y, 5, 28, KREM[5]); u.flate(x + 44, y, 5, 28, KREM[4]); }
  flis(u, P([[L + 22, 34], [H - 22, 34], [H + 12, G - 84], [L - 12, G - 84]]), TAK.gronn, 5); planke(u, L + 18, 29, 152, 9, F.tre, 2, { lys: 0.12 }); u.flate(L - 10, G - 86, 208, 2, BARK[4]); u.flate(L - 10, G - 84, 208, 2, BARK[1]);
  // luka til høyloftet, og hanen på mønet
  form(u, P([[X - 22, 68], [X, 50], [X + 22, 68], [X + 22, 96], [X - 22, 96]]), ROD, { rund: 2 }); u.flate(X - 13, 70, 26, 24, INK); lov(u, [[X, 90, 11, 7]], F.messing, 4); flis(u, P([[X, 38], [X + 32, 64], [X + 32, 72], [X, 50], [X - 32, 72], [X - 32, 64]]), TAK.gronn, 8);
  u.flate(X - 1, 12, 3, 20, F.jern[3]); u.flate(X - 10, 20, 21, 2, F.jern[4]); form(u, [E(X, 11, 7, 4.6), P([[X - 5, 12], [X - 13, 3], [X - 9, 14]]), P([[X - 3, 9], [X - 9, 1], [X - 6, 12]]), P([[X + 2, 11], [X + 5, 3], [X + 10, 3], [X + 8, 11]]), P([[X + 9, 3], [X + 14, 5], [X + 9, 7]])], F.messing, { rund: 3, lys: 0.12 }); u.flate(X + 5, 1, 2, 2, F.rod[4]); u.flate(X + 8, 0, 2, 3, F.rod[4]); u.flate(X + 9, 7, 2, 3, F.rod[4]);
  lov(u, [[L + 2, G - 12, 9, 9], [L + 1, G - 30, 7, 10], [H - 22, 40, 13, 5], [L - 2, G - 87, 13, 6]], EIK, 5); u.kontur(KANT); });

const bronn = () => ny(108, 128, u => { const X = 54, G = 120; for (const x of [X - 33, X + 26]) planke(u, x, 40, 8, 58, F.tre, x, { lys: 0.1 }); u.mal(E(X, G - 32, 38, 13), INK); u.mal(E(X, G - 31, 33, 10), F.vann[1]); u.mal(E(X, G - 28, 29, 7), F.vann[3]); u.flate(X - 16, G - 29, 12, 1, F.vann[5]); u.flate(X + 4, G - 26, 10, 1, F.vann[5]);
  form(u, S([[X - 28, 58, 3.4], [X + 28, 58, 3.4]]), F.tre, { rund: 3, lys: 0.1 }); for (let i = 0; i < 6; i++) u.flate(X - 8 + i * 3, 54, 2, 9, KREM[4 - i % 2]); u.flate(X, 62, 2, 14, KREM[4]); form(u, P([[X - 9, 74], [X + 11, 74], [X + 8, 90], [X - 6, 90]]), F.tre, { rund: 3, lys: 0.08 }); u.flate(X - 8, 79, 18, 2, F.jern[4]);
  form(u, (x, y) => Math.abs(x - X) < 40 && y > G - 30 + Math.sqrt(Math.max(0, 1 - ((x - X) / 40) ** 2)) * 11 && y < G - 10 + Math.sqrt(Math.max(0, 1 - ((x - X) / 40) ** 2)) * 11, F.stein, { rund: 5, tekst: (x, y) => { const v = y - Math.sqrt(Math.max(0, 1 - ((x - X) / 40) ** 2)) * 11, r = Math.floor((v - G + 30) / 8), k = x + (r % 2) * 8; return ((v - G + 30) % 8 < 1.2 || Math.floor(k) % 15 === 0 ? -0.34 : 0) + (stoy(Math.floor(k / 15), r, 6) - 0.5) * 0.24; } });
  flis(u, P([[X - 22, 8], [X + 22, 8], [X + 46, 42], [X - 46, 42]]), TAK.rod, 4); planke(u, X - 25, 4, 50, 7, F.tre, 2, { lys: 0.12 }); u.flate(X - 45, 41, 90, 2, BARK[4]); lov(u, [[X - 38, G - 4, 9, 6], [X + 36, G - 2, 10, 6], [X + 32, 38, 10, 5]], EIK, 6, { prikk: [14, LILLA] }); u.kontur(KANT); });

const bod = () => ny(148, 128, u => { const X = 74, G = 120, L = X - 62; bord(u, L + 6, 40, 112, 50, BARK, 14); for (const x of [L, X + 55]) planke(u, x, 30, 8, 88, F.tre, x, { lys: 0.1 });
  planke(u, L + 8, 66, 108, 5, F.tre, 3, { lys: 0.1 }); [[0, F.rod], [1, F.gul], [2, F.gronn], [3, F.bla], [4, F.oransje], [5, F.rod]].forEach(([i, r]) => { form(u, E(L + 19 + i * 17, 60, 5.6, 6), r, { rund: 4, lys: 0.06 }); u.flate(L + 17 + i * 17, 52, 5, 3, F.tre[4]); });
  bord(u, L + 2, G - 34, 120, 34, F.tre, 15); planke(u, L - 4, G - 42, 132, 9, F.tre, 8, { lys: 0.16, spiker: 1 });
  for (const [i, n] of [[0, 'v_gulrot'], [1, 'v_kal'], [2, 'v_potet']]) { const x = L + 6 + i * 40; u.flate(x + 2, G - 54, 32, 10, INK); const a = fra(n).u; for (const d of [-2, 9]) u.legg(a, x + 12 + d - (a.b >> 1) + 2, G - 60 - (a.h >> 1)); planke(u, x, G - 55, 36, 13, BARK, i + 3, { lys: 0.16 }); }
  // seilet: striper med bølget kant
  for (let y = 6; y < 48; y++) { const t = (y - 6) / 42, a = X - 54 - t * 16, w = 108 + t * 32; for (let i = 0; i < w; i++) { const q = i / w * 9, k = Math.floor(q), r = k % 2 ? KREM : F.rod, n = y > 38 ? Math.hypot((q - k - 0.5) * 2, (y - 38) / 10) : 0; if (n < 1) u.p(a + i, y, tone(r, 0.8 - t * 0.24 + (q - k < 0.12 ? -0.16 : 0) - (y > 37 && y < 40 ? 0.2 : 0), i, y)); } }
  planke(u, X - 57, 3, 114, 6, F.tre, 2, { lys: 0.14 }); u.kontur(KANT); });

const kasse = full => ny(76, 52, u => { u.flate(6, 16, 64, 14, INK); if (full) [[13, 18, F.oransje], [24, 14, F.gronn], [35, 17, F.oransje], [46, 13, F.rod], [58, 17, F.gul], [18, 23, F.gronn], [30, 23, F.gul], [42, 23, F.oransje], [54, 23, F.gronn]].forEach(([x, y, r]) => form(u, E(x, y, 6.4, 6), r, { rund: 4, lys: 0.05 })); for (let i = 0; i < 3; i++) planke(u, 4, 25 + i * 8, 68, 8, F.tre, i + 5, { lys: 0.1, spiker: 1 }); for (const x of [3, 35, 67]) planke(u, x, 20, 6, 29, BARK, x, { lys: 0.14 }); u.kontur(KANT); });

// et helt tre: stamme med røtter og greiner, og kroner i tre lag der de bakerste er mørkest. Foten er 80, 206
function tre(slag, fro) {
  return ny(160, 214, u => { const v = (i, n) => Math.round((stoy(i, fro, 7) - 0.5) * n), k = (i, x, y, t) => { const a = fra(slag + (i + fro) % 3); u.legg(a.u, Math.round(x - a.fx), Math.round(y - a.fy), t ? { tone: t } : {}); };
    form(u, [K([[69, 206], [73, 176], [72, 130], [88, 130], [87, 176], [91, 206], [80, 203]]), S([[72, 196, 6], [56, 207, 2.4]]), S([[88, 196, 6], [104, 206, 2.4]]), S([[78, 150, 6], [48, 116, 3]]), S([[83, 146, 6], [114, 112, 3]])], BARK, { rund: 7, lys: 0.06, tekst: (x, y) => (mykstoy(x / 2.2, y / 13, 4) - 0.5) * 0.7 });
    lov(u, [[62, 206, 7, 4], [97, 205, 8, 4]], F.lov, fro + 3);
    const m = '#7c84a8', n = '#a8b0c8', l = '#d4d8e4'; k(0, 80 + v(1, 8), 44, m); k(1, 42 + v(2, 6), 74, m); k(2, 118 + v(3, 6), 72, m); k(2, 54, 54 + v(4, 5), n); k(0, 106, 52 + v(5, 5), n); k(1, 32 + v(6, 4), 104, n); k(0, 128 + v(7, 4), 102, n); k(2, 80, 100, n); k(0, 60, 112, n); k(1, 100, 112, n); k(1, 80, 76 + v(8, 5), l); k(0, 54 + v(9, 5), 92, l); k(2, 106 + v(10, 5), 92, l); k(0, 42 + v(11, 4), 124, l); k(2, 118 + v(12, 4), 124, l); k(1, 80 + v(13, 6), 122 + v(14, 4)); });
}
module.exports = { hus, honsehus, bronn, bod, kasse, tre };
if (require.main === module) { const { Bilde } = require('./kunst.js'), c = new Bilde(1180, 290); c.flate(0, 0, 1180, 290, '#5a9440'); let x = 6; for (const u of [hus(), honsehus(), bronn(), bod(), kasse(1), tre('eik', 0), tre('rosa', 1)]) { c.legg(u, x, 282 - u.h); x += u.b + 2; } const { bilde } = require('./ark.js'); const a = bilde('spiller'); c.legg(a.u, 225 - a.fx, 290 - a.fy); c.legg(a.u, 420 - a.fx, 290 - a.fy); require('fs').writeFileSync(process.argv[2], c.skala(2).png()); }
