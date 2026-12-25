// Henter bildene gården trenger fra en kopi av byspillet, og lagrer dem i fra_town.png og fra_town.txt. Trengs bare når utvalget skal endres.
// Kjør: node Verktoy/hent.js <mappen til Town>
'use strict';
const fs = require('fs'), path = require('path'), T = path.resolve(process.argv[2]), { ark } = require(T + '/Verktoy/arkles.js'), { Bilde } = require('./kunst.js'), pakking = require('./pakking.js');
const n = [], rekke = (f, a) => { for (let i = 0; i < a; i++) n.push(f(i)); };
n.push(...'hus skogvokterhytte bronn plass_bod veiskilt handkjerre handkjerre_full tonne u_tonne stamme stubbe vindfall busk hassel nype rosenbusk elvestein0 elvestein1 elvestein2 u_bed u_krukker u_vedstabel u_hoggestabbe plass_lykt skygge draape glod poff katt_rod_s katt_rod_l fugl_spurv fugl_spurv_b fugl_meis fugl_meis_b siv klokker r_kanne r_kurv i_egg i_hoy v_gulrot v_kal v_potet v_rug lager_1 plass_tavle pinnsvin and_brun and_gronn ildflue'.split(' '));
for (const s of ['eik', 'bok', 'lind', 'rosa', 'kirse', 'gull']) rekke(i => s + i, 3);
rekke(i => 'gress' + i, 4); rekke(i => 'blom' + i, 3); rekke(i => 'vannlilje' + i, 3); rekke(i => 'vannsiv' + i, 3); rekke(i => 'piperoyk' + i, 6);
for (const b of 'valmue prestekrage solhatt kornblomst lavendel'.split(' ')) rekke(i => `v_${b}${i}`, 2);
for (const t of ['t', 'v']) { rekke(i => `jord_${t}${i}`, 8); rekke(i => `jordhj_${t}${i}`, 4); for (const s of 'ns') rekke(i => `jordkant_${t}${s}${i}`, 4); for (const s of 'vo') rekke(i => `jordkant_${t}${s}${i}`, 2); }
for (const s of 'nsvo') rekke(i => `jordover_v${s}${i}`, 8);
for (const a of ['gulrot', 'potet', 'kaal']) for (let t = 1; t < 6; t++) rekke(v => `${a}${t}_${v}`, 3);
const liste = []; for (const navn of n) { const a = ark(navn); if (a) liste.push({ navn, ...a }); else console.log('finnes ikke', navn); }
const B = 1024, h = pakking.legg(liste, B, new Set(n)), A = new Bilde(B, h), l = [];
for (const s of liste) { for (let y = 0; y < s.u.h; y++) for (let x = 0; x < s.u.b; x++) for (let e = 0; e < 4; e++) A.d[((s.sted.y + y) * B + s.sted.x + x) * 4 + e] = s.u.d[(y * s.u.b + x) * 4 + e]; l.push([s.navn, s.sted.x, s.sted.y, s.u.b, s.u.h, s.fx, s.fy].join(' ')); }
fs.writeFileSync(path.join(__dirname, 'fra_town.png'), A.png()); fs.writeFileSync(path.join(__dirname, 'fra_town.txt'), l.join('\n') + '\n'); console.log(liste.length, 'bilder', B, h);
