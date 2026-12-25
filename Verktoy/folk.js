// Folkene på gården: spilleren, hjelperen og den som har boden. Samme mål og stillinger som i byspillet, men egne figurer
// _1 og _2 går, _b blunker, _m snakker, _f arm fram, _o arm opp. _n er sett bakfra, også _n_1 og _n_2
'use strict';
const { K, S, E, P, F, ny, form } = require('./kunst.js'), { HAAR, T, HATT, tegn, omriss } = require('./figurer.js');
const FOLK = {
  spiller: { kvinne: 1, hud: 'hudA', harf: 'kastanje', bak: 'bob', har: 'bob', hatt: 'straa', hattf: 'rod', topp: 'lin', monster: 'stripe', plagg: 'overall', lag: 'gront', bukse: 'gront', sko: 'laer', skjerf: 'rod', iris: '#4a7a3a', fregner: 1 },
  wren: { kvinne: 1, hud: 'hudE', harf: 'svart', bak: 'krull', har: 'krull', blomst: 'gul', topp: 'sennep', kort: 1, plagg: 'overall', lag: 'marine', bukse: 'marine', sko: 'rod', tenner: 1, iris: '#5a3018', orering: 1 },
  marlow: { hud: 'hudD', harf: 'hvit', har: 'krans', skjegg: 'stort', hatt: 'lue', hattf: 'vin', bred: 1.14, topp: 'bla', monster: 'strikk', plagg: 'forkle', lag: 'laer', bukse: 'bark', sko: 'svart', iris: '#3f86c0' },
};
const STILLING = { '': {}, _1: { gang: 1 }, _2: { gang: 2 }, _b: { lukk: 1 }, _m: { snakk: 1 }, _f: { arm: 'frem' }, _o: { arm: 'opp' } };
const nakke = (x, y) => Math.sin(x * 1.1 + Math.sin(y * 0.45) * 1.8) > 0.5 ? -0.15 : 0;
function bakfra(o, st) {
  const { hatt, skjerf, brille, blomst, ...uten } = o, u = tegn({ ...uten, plagg: undefined, har: 'snau' }, st), L = T[o.lag], r = HAAR[o.harf];
  form(u, P([[23, 44], [37, 44], [38.5, 53], [21.5, 53]]), L, { rund: 4 }); for (const [a, b] of [[24, 36], [36, 24]]) { u.strek([[a, 35], [b, 45]], L[3]); u.strek([[a + 1, 35], [b + 1, 45]], L[2]); }
  if (skjerf) form(u, S([[23, 32.4, 2.4], [30, 33.8, 2.6], [37, 32.4, 2.4]]), T[skjerf], { rund: 3 });
  form(u, o.bak === 'krull' ? [E(30, 15, 14, 13), E(18, 21, 5, 7), E(42, 21, 5, 7), E(30, 26, 11, 6)] : K([[19, 12], [30, 4], [41, 12], [43, 24], [40.5, 30.5], [30, 32], [19.5, 30.5], [17, 24]]), r, { rund: 7, tekst: nakke }); if (hatt) HATT[hatt](u, T[o.hattf]); omriss(u); return u;
}
function folk(legg) { for (const [n, o] of Object.entries(FOLK)) { for (const [e, s] of Object.entries(STILLING)) legg(n + e, tegn(o, s), o.fx || 30, 72); if (o.plagg === 'overall') for (const [e, s] of Object.entries({ _n: {}, _n_1: { gang: 1 }, _n_2: { gang: 2 }, _n_f: { arm: 'frem' } })) legg(n + e, bakfra(o, s), 30, 72); } }
module.exports = { folk };
