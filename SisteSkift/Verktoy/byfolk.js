// Folkene i byen: raneren, vaktene, politiet og de som bare er på feil sted. Kroppene kommer fra figurer.js i byspillet, klærne er nye.
// Navn: <hvem><u uten armer><n sett bakfra><_1 _2 går>, <hvem>_h hendene opp, <hvem>_d ligger. Den som har våpen, får armene tegnet av spillet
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
const legg_ned = u => ny(76, 60, v => { for (let y = 0; y < 76; y++) for (let x = 0; x < 60; x++) { const q = (y * 60 + x) * 4; if (u.d[q + 3]) v.d.set(u.d.subarray(q, q + 4), ((59 - x) * 76 + y) * 4); } });
function folk(legg) {
  for (const [n, o] of Object.entries(HVEM)) {
    for (const u of o.vaapen ? ['', 'u'] : ['']) for (const [e, s] of [['', {}], ['_1', { gang: 1 }], ['_2', { gang: 2 }]]) { const st = { ...s, utenarm: u === 'u' }; legg(n + u + e, forfra(n, o, st), 30, 71); legg(n + u + 'n' + e, bakfra(n, o, st), 30, 71); }
    if (!o.vaapen) legg(n + '_h', forfra(n, o, { arm: 'opp', skvett: 1, snakk: 1 }), 30, 71);
    legg(n + '_d', legg_ned(forfra(n, o, { lukk: 1 })), 38, 42);
  }
}
module.exports = { folk, HVEM, T };
