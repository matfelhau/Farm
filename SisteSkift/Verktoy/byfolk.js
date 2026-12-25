// Folkene i byen: raneren, vaktene, politiet og de som bare er på feil sted. Kroppene kommer fra figurer.js i byspillet, klærne er nye.
// Overkropp og bein er hver sin figur, så folk kan gå én vei og se en annen. Navn på overkroppen: <hvem>_k<n bakfra>, så ingenting i ro, s0-s4 armene svinger sett fra siden,
// v0-v4 svinger sett forfra, u uten armer (spillet tegner armene som holder våpenet). Bein: <hvem>_b<h på huk><s fra siden eller v forfra><0-7>, eller i for i ro.
// Hele figurer: <hvem>_h hendene opp, <hvem>_d ligger, raner_r ruller
'use strict';
const { K, S, E, P, F, W, INK, ny, form, bland, rampe, Bilde } = require('./kunst.js'), { HAAR, T, HATT, tegn, omriss, FOLD } = require('./figurer.js');
Object.assign(T, { natt: rampe('#0d0f1c', '#1d2338', '#333c58', '#67749a'), politi: rampe('#0f1634', '#1f2f66', '#35509a', '#86a8dc'), skjorte: rampe('#5a6484', '#98a6c4', '#d2dcec', '#ffffff'), denim: rampe('#141d3a', '#2b426c', '#4a6a98', '#93b4d2'), graa: rampe('#24262f', '#474b58', '#747a88', '#b8bdc6') });
const merke = (u, x, y) => { u.flate(x, y, 3, 3, F.messing[5]); u.p(x + 1, y + 3, F.messing[4]); u.p(x, y, F.messing[6]); };
HATT.caps = (u, f) => { form(u, K([[19, 12.5], [20.4, 5], [26, 2], [34, 2], [39.6, 5], [41, 12.5], [30, 10]]), f, { rund: 6 }); form(u, K([[24, 11.6], [32, 9.4], [42, 10.4], [48, 13.4], [42, 14.6], [32, 13]]), f, { rund: 3, lys: 0.1 }); };
HATT.skilt = (u, f) => { form(u, K([[16.6, 6.6], [22, 1.6], [30, 0.4], [38, 1.6], [43.4, 6.6], [40, 10], [30, 8.4], [20, 10]]), f, { rund: 5 }); form(u, K([[19.6, 12.6], [20, 8.6], [30, 7], [40, 8.6], [40.4, 12.6], [30, 10.8]]), T.natt, { rund: 2 }); form(u, K([[21, 13.4], [30, 10.8], [40, 12.8], [43, 15.4], [36, 14.6], [30, 13.8], [24, 14.8]]), F.svart, { rund: 3, lys: 0.1 }); merke(u, 29, 4); };
HATT.stridshjelm = (u, f) => { form(u, K([[17, 20], [17, 10], [21, 3], [30, 0.6], [39, 3], [43, 10], [43, 20], [40, 21], [39, 13], [30, 11.4], [21, 13], [20, 21]]), f, { rund: 7 }); form(u, K([[20.6, 14.4], [30, 12.4], [39.8, 14.4], [40.4, 21], [35, 23.6], [30, 22.6], [25, 23.6], [20, 21]]), rampe('#0c1a2c', '#17405c', '#2f86a6', '#c2f2f6'), { rund: 4, tekst: (x, y) => (x + y) % 13 < 3 ? 0.3 : 0 }); };
const mork = (x, y) => Math.sin(x * 0.8 + y * 0.5) > 0.6 ? -0.12 : 0;
const EKSTRA = { // tegnes over kroppen, forfra
  raner: u => { form(u, K([[21, 21.4], [25.6, 23.4], [31, 22.4], [36, 23.4], [39.4, 21.4], [38.6, 27.5], [34, 32], [30, 35.6], [26, 32], [21.8, 27.5]]), F.rod, { rund: 4, tekst: mork }); [[25, 26], [29, 28], [33, 26], [36, 25], [31, 31]].forEach(([x, y]) => u.p(x, y, F.gul[5])); u.strek([[24, 34], [36, 47]], F.bark[1]); u.strek([[25, 34], [37, 47]], F.bark[4]); },
  vakt: u => { form(u, P([[29, 35], [32, 35], [33, 45], [30.5, 48], [28, 45]]), T.natt, { rund: 2 }); merke(u, 35, 38); [21.5, 36.5].forEach(x => u.flate(x, 34, 3, 1, F.messing[5])); },
  politi: u => { merke(u, 35, 38); u.strek([[30, 36], [30, 50]], T.politi[1]); [40, 44, 48].forEach(y => u.p(31, y, F.messing[5])); form(u, P([[21, 50], [39, 50], [39, 53], [21, 53]]), F.svart, { rund: 2 }); u.flate(29, 50, 3, 3, F.messing[5]); form(u, P([[37, 51], [41, 51], [41, 57], [37, 57]]), F.svart, { rund: 2, lys: 0.1 }); u.flate(23, 36, 3, 4, F.svart[2]); u.p(24, 35, F.jern[5]); },
  swat: u => { form(u, K([[21.5, 35], [26, 34], [34, 34], [38.5, 35], [39, 50], [30, 51.5], [21, 50]]), T.graa, { rund: 5, lys: -0.2 }); [24, 29, 34].forEach(x => form(u, P([[x - 1, 43], [x + 3, 43], [x + 3, 49], [x - 1, 49]]), T.graa, { rund: 2, lys: -0.05 })); u.flate(25, 37, 10, 4, W); u.flate(26, 38, 8, 2, F.svart[2]); },
};
const BAKSTRA = {
  raner: u => { form(u, K([[21.5, 36], [30, 34.4], [38.5, 36], [40, 47], [37, 54], [23, 54], [20, 47]]), F.gronn, { rund: 6, lys: -0.08, tekst: FOLD }); form(u, K([[21.5, 36], [30, 34.4], [38.5, 36], [38, 43], [30, 44.6], [22, 43]]), F.gronn, { rund: 4 }); u.flate(29, 43, 2, 4, F.messing[5]); form(u, S([[22, 29.6, 2.2], [30, 31.4, 2.6], [38, 29.6, 2.2]]), F.rod, { rund: 3 }); form(u, [P([[29, 31], [35, 37], [31, 38]])], F.rod, { rund: 2 }); },
  vakt: u => { u.flate(24, 38, 12, 5, T.natt[1]); u.flate(26, 40, 8, 1, T.natt[5]); }, politi: u => { u.flate(23, 38, 14, 5, T.politi[1]); for (let x = 24; x < 36; x += 2) u.flate(x, 39, 1, 3, F.hvit[5]); form(u, P([[21, 50], [39, 50], [39, 53], [21, 53]]), F.svart, { rund: 2 }); },
  swat: u => { form(u, K([[21.5, 35], [30, 33.6], [38.5, 35], [39, 50], [30, 51.5], [21, 50]]), T.graa, { rund: 5, lys: -0.2 }); u.flate(23, 39, 14, 5, W); u.flate(24, 40, 12, 3, F.svart[2]); },
};
const HVEM = {
  raner: { vaapen: 1, hud: 'hudD', harf: 'brun', har: 'kort', hatt: 'lue', hattf: 'natt', topp: 'graa', plagg: 'jakke', lag: 'laer', bukse: 'denim', sko: 'hvit', iris: '#4a7a3a' },
  vakt: { vaapen: 1, hud: 'hudC', harf: 'svart', har: 'kort', skjegg: 'bart', hatt: 'caps', hattf: 'natt', bred: 1.06, topp: 'skjorte', krage: 'skjorte', bukse: 'natt', belte: 'svart', sko: 'svart', iris: '#5a3a1c' },
  politi: { vaapen: 1, hud: 'hudA', harf: 'brun', har: 'kort', hatt: 'skilt', hattf: 'politi', topp: 'politi', krage: 'skjorte', bukse: 'natt', sko: 'svart', iris: '#3f6a9a' },
  politib: { ekstra: 'politi', vaapen: 1, kvinne: 1, hud: 'hudE', harf: 'svart', bak: 'knute', har: 'stramt', hatt: 'skilt', hattf: 'politi', topp: 'politi', krage: 'skjorte', bukse: 'natt', sko: 'svart', iris: '#5a3018' },
  swat: { vaapen: 1, hud: 'hudB', harf: 'svart', har: 'snau', hatt: 'stridshjelm', hattf: 'graa', bred: 1.12, topp: 'natt', bukse: 'natt', sko: 'svart', iris: '#4a2a18' },
  eier: { vaapen: 1, hud: 'hudD', harf: 'hvit', har: 'bakover', skjegg: 'stort', bred: 1.14, topp: 'sennep', monster: 'rute', plagg: 'vest', lag: 'gronn', bukse: 'denim', belte: 'laer', sko: 'bark', iris: '#3f86c0' },
  k0: { hud: 'hudE', harf: 'svart', har: 'smaakrull', topp: 'gronn', plagg: 'forkle', lag: 'oransje', bukse: 'denim', sko: 'hvit', iris: '#5a3018' },
  k1: { kvinne: 1, hud: 'hudC', harf: 'svart', bak: 'langt', har: 'langt', topp: 'hvit', plagg: 'vest', lag: 'vin', bukse: 'natt', sko: 'svart', iris: '#5a3a1c', leppe: '#b83248' },
  k2: { hud: 'hudA', harf: 'blond', har: 'sidesveis', topp: 'skjorte', krage: 'skjorte', plagg: 'jakke', lag: 'graa', bukse: 'graa', sko: 'laer', brille: '#1d1220', iris: '#3f86c0' },
  k3: { kvinne: 1, hud: 'hudB', harf: 'svart', bak: 'afro', har: 'afro', topp: 'korall', kort: 1, krage: 'v', bukse: 'denim', sko: 'gul', orering: 1, iris: '#6a3a1c' },
  k4: { hud: 'hudC', harf: 'svart', har: 'bustete', topp: 'gront', monster: 'stripe', bukse: 'graatre', sko: 'rod', iris: '#3a2418' },
  k5: { kvinne: 1, hud: 'hudA', harf: 'rod', bak: 'bob', har: 'bob', topp: 'lilla', plagg: 'jakke', lag: 'sennep', bukse: 'natt', sko: 'laer', fregner: 1, iris: '#2f8a5a' },
};
const nakke = (x, y) => Math.sin(x * 1.1 + Math.sin(y * 0.45) * 1.8) > 0.5 ? -0.15 : 0;
function forfra(n, o, st) { const { hatt, ...r } = o, u = tegn({ ...r }, st); (EKSTRA[o.ekstra || n] || (() => 0))(u); if (hatt) HATT[hatt](u, T[o.hattf]); omriss(u); return u; }
function bakfra(n, o, st) {
  const { hatt, brille, skjegg, krage, ...r } = o, u = tegn({ ...r, har: 'snau', plagg: o.plagg === 'jakke' ? 'jakke' : undefined, topp: o.plagg === 'jakke' ? o.lag : o.topp }, st), h = HAAR[o.harf]; (BAKSTRA[o.ekstra || n] || (() => 0))(u);
  form(u, o.bak === 'afro' ? [E(30, 15, 16, 14), E(18, 21, 6, 7), E(42, 21, 6, 7)] : o.bak === 'langt' ? K([[19, 12], [30, 4], [41, 12], [43, 26], [42, 42], [30, 45], [18, 42], [17, 26]]) : K([[19.4, 12], [30, 4], [40.6, 12], [41.6, 22], [38, 28.5], [30, 30], [22, 28.5], [18.4, 22]]), h, { rund: 7, tekst: nakke });
  if (hatt === 'skilt') { form(u, K([[16.6, 6.6], [22, 1.6], [30, 0.4], [38, 1.6], [43.4, 6.6], [40, 13], [30, 14.6], [20, 13]]), T[o.hattf], { rund: 5 }); u.strek([[20, 13], [25, 15], [35, 15], [40, 13]], T.natt[1]); }
  else if (hatt === 'stridshjelm') form(u, K([[17, 20], [17, 10], [21, 3], [30, 0.6], [39, 3], [43, 10], [43, 20], [38, 26], [30, 27.6], [22, 26]]), T[o.hattf], { rund: 8 });
  else if (hatt === 'caps') form(u, K([[18.6, 14], [20.4, 5], [26, 2], [34, 2], [39.6, 5], [41.4, 14], [30, 16]]), T[o.hattf], { rund: 6 }); else if (hatt) { form(u, K([[18.5, 16], [20, 5], [26, 1.6], [34, 1.6], [40, 5], [41.5, 16], [30, 18]]), T[o.hattf], { rund: 7, tekst: x => x % 3 === 0 ? -0.14 : 0 }); }
  omriss(u); return u;
}
// ---------------------------------------------------------------- bein. Et skritt er åtte bilder: foten står i fire og følger bakken bakover, og løftes fram i fire
const LEGG = 9.8; // lengden på lår og legg
function kne(hx, hy, ax, ay, v) { const d = Math.min(LEGG * 2 - 0.1, Math.max(3, Math.hypot(ax - hx, ay - hy))), m = Math.sqrt(LEGG * LEGG - d * d / 4), ux = (ax - hx) / d, uy = (ay - hy) / d; return [hx + ux * d / 2 + uy * m * v, hy + uy * d / 2 - ux * m * v]; }
// skoen er festet i ankelen og dreies: vri over 0 peker tåa ned. lang er hvor langt fram tåa går
function sko(u, x, y, f, vri, lang, lys) { const c = Math.cos(vri), s = Math.sin(vri); form(u, K([[-2.8, -1.4], [2.6, -1.4], [3.2, 1.6], [3 + lang, 3], [3 + lang, 5], [-3.2, 5], [-3.2, 1.6]].map(([a, b]) => [x + a * c - b * s, y + a * s + b * c])), f, { rund: 3, lys }); }
function bein(o, hvor, n, huk) {
  const b = T[o.bukse], s = T[o.sko], w = o.kvinne ? 3.3 : 3.9 * (o.bred ? 1.04 : 1), H = huk ? 56.5 : 50.5, u = ny(60, 76, () => 0), ro = n < 0;
  const lem = (h, k, a, vri, lang, lys) => { form(u, S([[...h, w], [...k, w * 0.94], [a[0], a[1] - 0.5, w * 0.74]]), b, { rund: 4, lys, tekst: FOLD }); sko(u, a[0], a[1], s, vri, lang, lys); };
  if (hvor === 'i' && !huk) { const d = o.kvinne ? 3.7 : 4.6 * (o.bred ? 1.1 : 1); [1, -1].forEach(v => lem([30 + v * d * 0.9, H], [30 + v * (d + 0.5), 58], [30 + v * (d + 0.4), 65.2], 0, v > 0 ? 2.4 : 0.6, v > 0 ? -0.08 : 0)); }
  else if (hvor === 'i') { // på huk i ro: det ene kneet i bakken, det andre oppe
    lem([27, H], [22.5, 65], [15.5, 66], 0.9, 1.2, -0.12); lem([32.5, H], [41, 58.5], [38, 65.2], 0, 2.6, 0.03); }
  else [1, 0].forEach(nr => { // det bakerste beinet først
    const f = ((n + nr * 4) % 8) / 8, staar = f < 0.5, q = staar ? 1 - f * 4 : -Math.cos((f - 0.5) * 2 * Math.PI), loft = staar ? 0 : Math.sin((f - 0.5) * 2 * Math.PI), lys = nr ? -0.15 : 0.02;
    if (hvor === 's') { const A = huk ? 10 : 11.5, hx = 30 + (nr ? 1.4 : -1.4), ax = 30 + q * A + (staar ? 0 : 1.5 * loft), hael = staar && f > 0.36 ? 2 : 0, ay = 65.2 - loft * (huk ? 4 : 8.5) - hael, vri = staar ? (f < 0.08 ? -0.25 : hael ? 0.4 : 0) : f < 0.72 ? 0.95 : f < 0.85 ? 0.3 : -0.2; const [kx, ky] = kne(hx, H, ax, ay, 1); lem([hx, H], [kx, Math.min(ky, 65)], [ax, ay], vri, 2.8, lys); }
    else { const v = nr ? 1 : -1, d = (o.kvinne ? 3.6 : 4.4) + (huk ? 2.6 : 0), y = 65.4 + q * 2.6 - loft * (huk ? 4 : 7.5); lem([30 + v * d * 0.85, H], [30 + v * (d + 0.9 + loft * 1.1 + (huk ? 2.4 : 0)), Math.min(y - 3.4, (H + y) / 2 + loft * 3.4)], [30 + v * (d - loft * 0.8), y], 0, v > 0 ? 1.4 : 0.2, lys + loft * 0.08); }
  });
  if (o.plagg === 'forkle') { const v = ro ? 0 : Math.sin(n / 8 * 2 * Math.PI) * 1.4; form(u, P([[24, H - 2], [36, H - 2], [37 + v, H + 9], [23 + v, H + 9]]), T[o.lag], { rund: 4, tekst: FOLD }); }
  omriss(u); return u;
}
// armene når noen går. a er fra -1 til 1, og armene svinger motsatt av beina
function armer(o, hvor, a, bak) {
  const q = o.kvinne ? 0 : o.bred ? 3.4 : 2, L = 22.5 - q, R = 37.5 + q;
  if (hvor === 's') { const sv = (x, t) => [[x, 37], [x - 2.2 + t * 5.5, 43.2 - Math.abs(t) * 0.4], [x + 1.5 + t * 11.5, 47.6 - (t > 0 ? t * 6.4 : -t * 1.6)]]; const n = sv(L + 1, -a), f = sv(R - 1, a); return bak ? { bak: [n], foran: [f] } : { bak: [f], foran: [n] }; }
  const ned = (x, v, t) => [[x, 37], [x + v * (2.8 + Math.max(0, t) * 0.8), 43 - Math.max(0, t) * 0.8], [x + v * (1.6 - Math.max(0, t) * 3.8), 48.6 - Math.max(0, t) * 5 - Math.max(0, -t) * 0.8]]; const alle = [ned(L, -1, -a), ned(R, 1, a)]; return bak ? { bak: alle.filter((_, i) => (i ? a : -a) > 0.2), foran: alle.filter((_, i) => (i ? a : -a) <= 0.2) } : { bak: [], foran: alle };
}
// raneren som en ball i en rull. Dreies av spillet
const ball = o => ny(44, 44, u => { form(u, E(22, 23, 14.5, 13.5), T[o.lag], { rund: 9, tekst: FOLD }); form(u, S([[14, 30, 5], [27, 33, 5], [33, 26, 4.4]]), T[o.bukse], { rund: 5 }); form(u, E(35.5, 21.5, 4, 5), T[o.sko], { rund: 3 }); form(u, K([[8, 14], [16, 10], [22, 16], [20, 27], [12, 28], [7, 22]]), F.gronn, { rund: 5 }); form(u, E(27, 12.5, 8, 7.4), T[o.hattf], { rund: 6, tekst: x => x % 3 === 0 ? -0.14 : 0 }); form(u, K([[23, 17], [33, 14], [35, 18], [29, 22], [23, 21]]), F.rod, { rund: 3 }); omriss(u); });
const legg_ned = u => ny(76, 60, v => { for (let y = 0; y < 76; y++) for (let x = 0; x < 60; x++) { const q = (y * 60 + x) * 4; if (u.d[q + 3]) v.d.set(u.d.subarray(q, q + 4), ((59 - x) * 76 + y) * 4); } });
function folk(legg, bare) { // bare: tegn bare denne ene
  for (const [n, o] of Object.entries(HVEM)) if (!bare || n === bare) {
    for (const [v, tegner] of [['', forfra], ['n', bakfra]]) { legg(n + '_k' + v, tegner(n, o, { kropp: 1 }), 30, 71); if (o.vaapen) legg(n + '_k' + v + 'u', tegner(n, o, { kropp: 1, utenarm: 1 }), 30, 71); for (const h of ['s', 'v']) for (let i = 0; i < 5; i++) legg(n + '_k' + v + h + i, tegner(n, o, { kropp: 1, armer: armer(o, h, i / 2 - 1, v) }), 30, 71); }
    for (const huk of ['', 'h']) { legg(n + '_b' + huk + 'i', bein(o, 'i', -1, huk), 30, 71); for (const h of ['s', 'v']) for (let i = 0; i < 8; i++) legg(n + '_b' + huk + h + i, bein(o, h, i, huk), 30, 71); }
    if (!o.vaapen) legg(n + '_h', forfra(n, o, { arm: 'opp', skvett: 1, snakk: 1 }), 30, 71);
    legg(n + '_d', legg_ned(forfra(n, o, { lukk: 1 })), 38, 42);
  }
  if (!bare || bare === 'raner') legg('raner_r', ball(HVEM.raner), 22, 22);
}
module.exports = { folk, HVEM, T };
