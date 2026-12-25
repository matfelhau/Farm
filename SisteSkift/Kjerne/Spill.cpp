#include "Spill.h"

#include <algorithm>
#include <cmath>
#include <thread>

namespace skift
{
namespace
{
constexpr int STRAALER = 1440; enum Id { START = 1, NYTT, AVSLUTT, FORTSETT, GIOPP, LYD, SKJERM, LUKK, VIDERE, KJOP = 100, VELG = 200 }; constexpr int KJ_VEST = 50;
std::string Kr(int n) { std::string s = std::to_string(n); for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<size_t>(i), ","); return "$" + s; }
double Vinkel(double a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
}
bool Spill::Les(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, const std::vector<uint8_t>& h) { if (!LesArk(a) || !by.Les(b) || !hjem.Les(h)) return false; v.Start(hjem, l, 1, true); return true; }
void Spill::Hjem() { modus = Modus::Hjemme; panel = -1; pause = vedKart = false; v.Start(hjem, l, ++fro, true); ny = true; vilLagre = true; }
void Spill::Tur() { modus = Modus::Tur; panel = -1; pause = vedKart = false; ++l.turer; v.Start(by, l, ++fro, false); ny = true; std::fill(std::begin(romt), std::end(romt), 0.0); vilLagre = true; const std::string m = MaalDef(l.maal).tekst; v.Meld(m, 3, 5); }

// ---------------------------------------------------------------- styring
void Spill::Slipp() { for (bool& n : nede) n = false; venstre = trykk = false; }
void Spill::Hjul(int d) { if (modus != Modus::Tur) return; int n = 0, naa = 0; for (int w = 0; w < RIFLE; ++w) if (v.med[w]) { if (w == v.Jeg().vp) naa = n; ++n; } velg = (naa + (d > 0 ? n - 1 : 1)) % n; }
void Spill::Taste(Tast t, bool ned)
{
	nede[static_cast<int>(t)] = ned; if (!ned) return;
	if (t == Tast::Esc) { if (panel >= 0) panel = -1; else if (vedKart) vedKart = false; else if (modus == Modus::Tur || modus == Modus::Hjemme) pause = !pause; return; } if (modus == Modus::Slutt) { if ((t == Tast::Bruk || t == Tast::Rull) && sluttT > 0.6) Hjem(); return; } if (pause) return;
	if (t == Tast::Kart && modus == Modus::Tur) vedKart = !vedKart; if (t == Tast::Bruk && modus == Modus::Hjemme) { if (panel >= 0) { panel = -1; return; } const int s = v.Stasjon(); if (s == 3) Tur(); else if (s >= 0) { panel = s; lyder.push_back({Lyd::Klikk, 0.6}); } }
	if (modus == Modus::Tur) switch (t) { case Tast::Rull: rulla = true; break; case Tast::Rop: rop = true; break; case Tast::Lad: lad = true; break; case Tast::Bandasje: band = true; break; case Tast::Hylster: hylster = true; break; case Tast::En: velg = 0; break; case Tast::To: velg = 1; break; case Tast::Tre: velg = 2; break; default: break; }
}
void Spill::Knapp(int k, bool ned)
{
	if (k == 1) { nede[static_cast<int>(Tast::Huk)] = ned; if (ned && panel >= 0) panel = -1; return; } if (k) return; venstre = ned; if (!ned) return; int id = 0; for (const Felt& f : felt) if (Over(f.x, f.y, f.b, f.h)) { id = f.paa ? f.id : -1; }
	if (id == -1) { lyder.push_back({Lyd::Feil, 0.5}); return; } if (!id) { if (modus == Modus::Tur && !pause && !vedKart) trykk = true; return; } venstre = false; if (id < KJOP) lyder.push_back({Lyd::Klikk, 0.6});
	switch (id) { case START: if (modus == Modus::Tittel) Hjem(); else Tur(); break; case NYTT: { const bool ly = lydPaa; l = Lagret(); lydPaa = ly; Hjem(); break; } case AVSLUTT: vilAvslutte = true; break; case FORTSETT: pause = false; break; case GIOPP: pause = false; if (modus == Modus::Tur) { v.Jeg().hp = 0; v.dod = true; v.ut = 1.4; } else { modus = Modus::Tittel; vilLagre = true; } break; case LYD: lydPaa = !lydPaa; vilLagre = true; break; case SKJERM: vilSkjerm = true; break; case LUKK: panel = -1; break; case VIDERE: if (sluttT > 0.4) Hjem(); break; default: if (id >= VELG) { l.vaapen = id - VELG; vilLagre = true; lyder.push_back({Lyd::Klikk, 0.6}); } else Kjop(id - KJOP); }
}
void Spill::Kjop(int h)
{
	int pris = 0; if (h < 10) pris = Def(h).pris; else if (h == KJ_VEST) pris = 350; else pris = OppDef(h - 10).pris; if (l.penger < pris) { lyder.push_back({Lyd::Feil, 0.6}); return; } l.penger -= pris; if (h < 10) { l.eier[h] = true; l.vaapen = h; if (l.maal == 1) { ++l.maal; nyttMaal = MaalDef(l.maal).tekst; } } else if (h == KJ_VEST) l.vest = true; else l.opp[h - 10] = true; lyder.push_back({Lyd::Kjop, 0.8}); vilLagre = true;
}
void Spill::Tikk(double dt)
{
	klokke += dt; sluttT += dt; if (modus == Modus::Tittel || modus == Modus::Slutt || pause || vedKart || panel >= 0) { trykk = rulla = rop = lad = band = hylster = false; velg = -1; return; }
	Inn i; const auto N = [&](Tast t) { return nede[static_cast<int>(t)]; }; i.dx = N(Tast::Hoyre) - N(Tast::Venstre); i.dy = N(Tast::Ned) - N(Tast::Opp); i.sx = mx + kx; i.sy = my + ky; i.skyt = venstre; i.trykk = trykk; i.huk = N(Tast::Huk); i.rull = rulla; i.bruk = N(Tast::Bruk); i.rop = rop; i.lad = lad; i.bandasje = band; i.hylster = hylster; i.velg = velg; trykk = rulla = rop = lad = band = hylster = false; velg = -1;
	v.Tikk(dt, i); for (const Lydhendelse& q : v.lyder) lyder.push_back(q); v.lyder.clear(); for (int r = 1; r < 256; ++r) if (v.sett[r]) romt[r] = std::min(1.0, romt[r] + dt * 3.5);
	if (modus == Modus::Tur && ((v.ferdig && v.ut > 0.5) || (v.dod && v.ut > 1.7)))
	{
		klarte = v.ferdig; utbytte = v.Verdi(); tatt = v.sekk; std::stable_sort(tatt.begin(), tatt.end(), [](const Vare& a, const Vare& b) { return a.verdi > b.verdi; }); bonus = 0; nyttMaal.clear(); tapt.clear(); modus = Modus::Slutt; sluttT = 0;
		if (klarte) { l.penger += utbytte; l.totalt += utbytte; l.best = std::max(l.best, utbytte); ++l.hjem; const bool naadd = l.maal == 0 ? utbytte >= 300 : l.maal == 2 ? utbytte >= 1500 : l.maal == 3 ? v.hvelvAapent : l.maal == 4 ? utbytte >= 5000 : l.maal == 5 ? std::any_of(tatt.begin(), tatt.end(), [](const Vare& q) { return q.navn == "The Blue Star"; }) : false; if (naadd) { bonus = MaalDef(l.maal).bonus; l.penger += bonus; nyttMaal = MaalDef(l.maal).tekst; ++l.maal; if (l.maal == 1 && (l.eier[HAGLE] || l.eier[SMG])) ++l.maal; if (l.maal == MAAL_ANTALL) l.slutt = true; } if (v.panser <= 0) l.vest = false; }
		else { if (l.vaapen != PISTOL && !l.opp[SKAP]) { tapt = Def(l.vaapen).navn; l.eier[l.vaapen] = false; l.vaapen = PISTOL; } l.vest = false; } vilLagre = true;
	}
}

// ---------------------------------------------------------------- verden
void Spill::Person_(const Person& q)
{
	const bool jeg = q.slag == Folk::Spiller; if (!jeg && q.vis <= 0.02) return; const uint8_t mk = static_cast<uint8_t>(jeg ? 255 : std::max(1.0, q.vis * 255)); const float dek = static_cast<float>(jeg ? 1 : q.vis); int x = static_cast<int>(std::floor(q.x - kx)), y = static_cast<int>(std::floor(q.y - ky));
	const auto Skygge = [&](int b) { for (int j = -4; j <= 4; ++j) for (int i = -b; i <= b; ++i) if (i * i * 16 + j * j * b * b <= 16 * b * b) u.P(x + i, y - 1 + j, 0x0a0818, 0.35f * dek); };
	if (q.sinn == Sinn::Nede) { Skygge(26); u.Tegn(Fig(q.bilde + "_d"), x, y, std::cos(q.sikt) < 0, mk, dek); return; } Skygge(12);
	const bool bak = std::sin(q.sikt) < -0.35, venstre_ = std::cos(q.sikt) < 0, gaar = std::hypot(q.vx, q.vy) > 8, vaapen = q.framme && q.vp >= 0; const int fase = static_cast<int>(q.gang / 11) % 4, kutt = q.huk && !(jeg && v.oppe > 0) ? 11 : 0; if (gaar && fase % 2) --y; const uint32_t blink = q.blunk > 0 || (jeg && v.skadet > 0.33) ? 0xffffff : 0; const float bk = blink ? 0.7f : 0;
	if (jeg && v.rull > 0) { const Figur& f = Fig("raner_d"); u.Dreid(f, x, y - 18, (0.32 - v.rull) / 0.32 * 6.28 * (v.rullx < 0 ? -1 : 1), v.rullx < 0, mk); return; }
	if (q.sinn == Sinn::Redd) { u.Tegn(Fig(q.bilde + "_h"), x, y, venstre_, mk, dek, 0, blink, bk); return; }
	const auto Vaapnet = [&] {
		const double c = std::cos(q.sikt), s = std::sin(q.sikt), rek = jeg ? std::max(0.0, q.nesteSkudd - Def(q.vp).takt + 0.08) * 40 : 0, lad = (jeg ? v.laderT > 0 : q.lader > 0) ? 0.7 * (c < 0 ? -1 : 1) : 0; const double sy = y - 32 + kutt * 0.8, hx = x + c * (12 - rek), hy = sy + s * 9 + 2; const uint32_t f = q.bilde == "raner" ? 0x7d4a30 : q.bilde == "vakt" ? 0xc0cde0 : q.bilde == "swat" ? 0x2a3350 : q.bilde == "eier" ? 0xc98f30 : 0x2c4486, haand = q.bilde == "raner" || q.bilde == "swat" ? 0x3a3440 : q.bilde == "politib" ? 0x7f4c36 : 0xe2a67c;
		const double nx = -s, ny_ = c; const double lg = q.vp == PISTOL ? 3 : 14; for (int n : {-1, 1}) { const double ax = x + nx * 7 * n + (n * (bak ? -1 : 1)) * 2, ay = sy + std::abs(ny_) * 2, bx = hx + c * (n > 0 ? lg : 0), by_ = hy + s * (n > 0 ? lg : 0) + 2; const int k = static_cast<int>(std::hypot(bx - ax, by_ - ay)) + 1; for (int lag = 0; lag < 2; ++lag) for (int i = 0; i <= k; ++i) { const int X = static_cast<int>(ax + (bx - ax) * i / k), Y = static_cast<int>(ay + (by_ - ay) * i / k), r = lag ? 2 : 3; for (int b = -r; b <= r; ++b) for (int a = -r; a <= r; ++a) if (a * a + b * b <= r * r + 1 && X + a >= 0 && Y + b >= 0 && X + a < u.b && Y + b < u.h) { const size_t w = static_cast<size_t>(Y + b) * u.b + static_cast<size_t>(X + a); u.d[w] = Bland(u.d[w], lag ? (i > k - 4 ? haand : a + b < -1 ? Bland(f, 0xffffff, 0.2f) : f) : BLEKK, std::min(0.99f, dek)); u.m[w] = mk; } } }
		u.Dreid(Fig(Def(q.vp).bilde), hx, hy, q.sikt + lad, c < 0, mk, dek); };
	if (vaapen && bak) Vaapnet(); const std::string n = q.bilde + (vaapen ? "u" : "") + (bak ? "n" : "") + (gaar ? (fase == 0 ? "_1" : fase == 2 ? "_2" : "") : ""); u.Tegn(Fig(n), x, y, venstre_ != false, mk, dek, kutt, blink, bk); if (vaapen && !bak) Vaapnet();
}
void Spill::TegnVerden()
{
	const Kart& k = v.k; const Person& s = v.Jeg(); const int B = u.b, H = u.h; if (static_cast<int>(straaler.size()) != STRAALER) straaler.resize(STRAALER);
	double mxv = 0, myv = 0; if (modus == Modus::Tur && !vedKart && !pause) { mxv = std::clamp((mx - B / 2.0) * 0.36, -B * 0.2, B * 0.2); myv = std::clamp((my - H / 2.0) * 0.42, -H * 0.24, H * 0.24); } double tx = s.x + mxv - B / 2.0, ty = s.y - 20 + myv - H / 2.0; const auto Kant = [](double t, double inn, double hele) { return inn >= hele ? (hele - inn) / 2 : std::clamp(t, 0.0, hele - inn); }; tx = Kant(tx, B, k.B()); ty = Kant(ty, H, k.H()); if (ny) { kx = tx; ky = ty; ny = false; } else { kx += (tx - kx) * 0.16; ky += (ty - ky) * 0.16; } const double ekx = kx, eky = ky; if (v.rist > 0.3) { kx += std::sin(klokke * 91) * v.rist; ky += std::cos(klokke * 77) * v.rist; } kx = std::floor(kx); ky = std::floor(ky);
	// hva som ses akkurat nå: et vifte av stråler. Rommene de treffer, er sett
	for (int i = 0; i < STRAALER; ++i) { const double a = i * 2 * PI / STRAALER, c = std::cos(a), n = std::sin(a); const double r = k.Straale(s.x, s.y - 4, c, n, 760); straaler[static_cast<size_t>(i)] = static_cast<float>(r); if (std::abs(Vinkel(a - s.sikt)) < v.siktSving || r < 76) for (double t = 0; t < std::min(r, 700.0); t += 12) { const int rm = k.RomVed(s.x + c * t, s.y - 4 + n * t); if (rm && k.SlagVed(s.x + c * t, s.y - 4 + n * t) != GLASS) v.sett[rm] = true; } }
	const bool h = v.hjemme; const int X0 = static_cast<int>(kx), Y0 = static_cast<int>(ky); std::fill(u.m.begin(), u.m.end(), uint8_t(0));
	for (int y = 0; y < H; ++y) { uint32_t* r = &u.d[static_cast<size_t>(y) * B]; const int Y = y + Y0; if (Y < 0 || Y >= k.H()) { std::fill(r, r + B, 0x0b0a12u); continue; } const uint32_t *b = &(*k.bakke)[static_cast<size_t>(Y) * k.B()], *t = &(*k.tak)[static_cast<size_t>(Y) * k.B()]; const uint8_t* rm = &k.rom[static_cast<size_t>(Y / CELLE) * k.cb]; for (int x = 0; x < B; ++x) { const int X = x + X0; if (X < 0 || X >= k.B()) { r[x] = 0x0b0a12; continue; } const int n = rm[X / CELLE]; if (!n || h || romt[n] >= 1) r[x] = b[X]; else r[x] = romt[n] <= 0 ? t[X] : Bland(t[X], b[X], static_cast<float>(romt[n])); } }
	for (const Merke& q : v.merker) { const int x = static_cast<int>(q.x) - X0, y = static_cast<int>(q.y) - Y0; u.Flate(x, y, q.slag ? 3 : 2, 1, q.slag ? 0xc04f36 : 0xe8b840); u.P(x, y + 1, 0x5a3a18, 0.6f); }
	// alt som står, bakerst først
	struct Lag { double y; int slag; size_t i; }; std::vector<Lag> L; const auto Romvis = [&](double x, double y) { const int n = k.RomVed(x, y - 6); return h || !n ? 1.0 : romt[n]; };
	for (size_t i = 0; i < k.ting.size(); ++i) { const Ting& t = k.ting[i]; if (t.x > kx - 150 && t.x < kx + B + 150 && t.y > ky - 20 && t.y < ky + H + 130) L.push_back({t.navn == "kumlokk" ? 0 : t.navn.rfind("skilt_", 0) == 0 ? t.y + 66 : t.y, 0, i}); } for (size_t i = 0; i < k.dorer.size(); ++i) L.push_back({k.dorer[i].y - 1, 1, i}); for (size_t i = 0; i < v.p.size(); ++i) if (!v.p[i].borte) L.push_back({v.p[i].Lever() ? v.p[i].y : v.p[i].y - 8, 2, i}); for (size_t i = 0; i < v.biler.size(); ++i) L.push_back({v.biler[i].y, 3, i}); for (size_t i = 0; i < v.slippt.size(); ++i) L.push_back({v.slippt[i].y - 12, 4, i});
	std::stable_sort(L.begin(), L.end(), [](const Lag& a, const Lag& b) { return a.y < b.y; });
	for (const Lag& q : L)
	{
		if (q.slag == 0) { const Ting& t = k.ting[q.i]; const float a = static_cast<float>(Romvis(t.x, t.y)); if (a > 0.02f) u.Tegn(Fig(t.navn), static_cast<int>(t.x) - X0, static_cast<int>(t.y) - Y0, t.speil, 0, a); if (h && t.navn == "vaapenstativ") for (int w = 0; w < RIFLE; ++w) if (l.eier[w]) u.Midt(Fig(Def(w).bilde), static_cast<int>(t.x) - X0 + (w == PISTOL ? -28 : 6), static_cast<int>(t.y) - Y0 - 56 + (w == HAGLE ? 0 : w == SMG ? 22 : 36)); }
		else if (q.slag == 1) { const Dor& d = k.dorer[q.i]; const float a = static_cast<float>(Romvis(d.x, d.y)); const int x = static_cast<int>(d.x) - X0, y = static_cast<int>(d.y) - Y0; if (a <= 0.02f || x < -80 || x > B + 80 || y < -20 || y > H + 90) continue; if (d.slag == "hvelv") { u.Tegn(Fig(d.aapen ? "hvelvdor_t" : "hvelvdor"), x, y, false, 0, a); if (v.drill > 0) { u.Tegn(Fig("drill"), x + static_cast<int>(std::sin(klokke * 60)), y + 6, false, 0, a); } } else if (!d.aapen) { u.Tegn(Fig(d.slag == "glassdor" ? d.b > 70 ? "glassdor3" : "glassdor2" : "dor2"), x, y, false, 0, a); if (d.laas) { u.Flate(x - 5, y - 48, 10, 12, BLEKK, a); u.Flate(x - 4, y - 47, 8, 10, 0x3a4a78, a); u.Flate(x - 2, y - 45, 4, 3, d.laas == 2 ? 0xf4554a : 0xffc83d, a); } } }
		else if (q.slag == 2) Person_(v.p[q.i]);
		else if (q.slag == 3) { const Bil& b = v.biler[q.i]; const int x = static_cast<int>(b.x) - X0, y = static_cast<int>(b.y) - Y0; u.Tegn(Fig(b.bilde), x, y, b.retning < 0); const bool f = std::fmod(klokke, 0.5) < 0.25; const int lx = x + (b.retning > 0 ? (b.swat ? -4 : -11) : (b.swat ? -18 : -11)); u.Flate(lx + (f ? 0 : 12), y - (b.swat ? 66 : 64), 11, 5, f ? 0xff6a5a : 0x7ab8ff); }
		else { const Slippt& t = v.slippt[q.i]; const int x = static_cast<int>(t.x) - X0, y = static_cast<int>(t.y) - Y0; u.Flate(x - 6, y - 7, 13, 9, BLEKK); u.Flate(x - 5, y - 6, 11, 7, t.v.navn == "Cash" ? 0x628a46 : t.v.navn == "Gold bar" ? 0xf5bd30 : 0x8a5532); u.Flate(x - 5, y - 6, 11, 1, 0xfff0a4, 0.6f); }
	}
	if (!h) Taake(); else { const int bb = B, hh = H; for (int y = 0; y < hh; ++y) for (int x = 0; x < bb; ++x) { const int cx = (x + X0) / CELLE, cy = (y + Y0) / CELLE; uint32_t& c = u.d[static_cast<size_t>(y) * bb + x]; if (x + X0 < 0 || y + Y0 < 0 || !k.Inne(cx, cy)) continue; if (u.m[static_cast<size_t>(y) * bb + x]) { c = Bland(c, 0x2a2440, 0.12f); continue; } const uint8_t* q = &k.lys[(static_cast<size_t>(cy) * k.cb + cx) * 3]; c = std::min(255u, ((c >> 16) * q[0]) >> 7) << 16 | std::min(255u, ((c >> 8 & 255) * q[1]) >> 7) << 8 | std::min(255u, ((c & 255) * q[2]) >> 7); } }
	// kuler, gnister og lyder, over tåken
	for (const Kule& q : v.kuler) { if (!v.SpillerSer(q.x, q.y + 4) && !q.min) continue; const double f = std::hypot(q.dx, q.dy), ex = q.dx / f, ey = q.dy / f; const double x = q.x - X0, y = q.y - 22 - Y0; u.Strek(x - ex * (q.min ? 15 : 11), y - ey * (q.min ? 15 : 11), x, y, q.min ? 0xffd070 : 0xff7050, 2, 0.75f); u.Strek(x - ex * 5, y - ey * 5, x, y, 0xffffff, q.min ? 1 : 2); }
	for (const Glimt& g : v.glimt) if (v.SpillerSer(g.x, g.y) || std::hypot(g.x - s.x, g.y - s.y) < 40) { const int x = static_cast<int>(g.x) - X0, y = static_cast<int>(g.y) - 30 - Y0, r = g.r > 140 ? 9 : 7; for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) if (std::abs(i) + std::abs(j) <= r && (std::abs(i) < 3 || std::abs(j) < 3 || std::abs(i) + std::abs(j) < r - 3)) u.P(x + i, y + j, std::abs(i) + std::abs(j) < 4 ? 0xffffff : 0xffc040); }
	for (const Gnist& g : v.gnister) if (v.SpillerSer(g.x, g.y)) u.Flate(static_cast<int>(g.x) - X0, static_cast<int>(g.y - g.z) - Y0, 2, 2, g.f);
	for (const Spor& q : v.spor) { const double m = q.slag == 1 ? 1.1 : 0.7, a = q.t / m; const int x = static_cast<int>(q.x) - X0, y = static_cast<int>(q.y) - Y0; const uint32_t f = q.slag == 1 ? 0xff8a5a : 0xb8c8f0; for (int i = 0; i < (q.slag == 1 ? 2 : 1); ++i) u.Ring(x, y, (1 - a) * (q.slag == 1 ? 26 : 13) + 4 + i * 5, f, static_cast<float>(a * 0.9), 0, 1, q.slag == 1 ? 2 : 1); }
	if (v.skadet > 0 && !v.dod) { const double x = s.x - X0, y = s.y - 28 - Y0; for (int i = -9; i <= 9; ++i) { const double a = v.truffetFra + i * 0.045; u.Flate(static_cast<int>(x + std::cos(a) * 52) - 1, static_cast<int>(y + std::sin(a) * 52) - 1, 4, 4, ROD, static_cast<float>(std::min(1.0, v.skadet * 2.5))); } }
	Skilt(); kx = ekx; ky = eky;
}
void Spill::Taake()
{
	const Kart& k = v.k; const Person& s = v.Jeg(); const int B = u.b, H = u.h, X0 = static_cast<int>(kx), Y0 = static_cast<int>(ky); const double ex = s.x, ey = s.y - 4; const float halv = static_cast<float>(v.siktSving), sikt = static_cast<float>(s.sikt); struct Lp { float x, y, r, f[3]; }; std::vector<Lp> lp; for (const Glimt& g : v.glimt) lp.push_back({static_cast<float>(g.x), static_cast<float>(g.y), static_cast<float>(g.r), {0.9f, 0.6f, 0.25f}}); for (const Bil& b : v.biler) { const bool f = std::fmod(klokke, 0.5) < 0.25; lp.push_back({static_cast<float>(b.x), static_cast<float>(b.y), 230, {f ? 0.75f : 0.05f, 0.08f, f ? 0.1f : 0.85f}}); }
	const auto Sett = [&](float x, float y, float ekstra) -> float { const float dx = x - static_cast<float>(ex), dy = y - static_cast<float>(ey), d2 = dx * dx + dy * dy; if (d2 > 720 * 720) return 0; const float d = std::sqrt(d2), a = std::atan2(dy, dx); int i = static_cast<int>(a * (STRAALER / 6.2831853f) + STRAALER) % STRAALER; const float r = straaler[static_cast<size_t>(i)] + ekstra; if (d > r) return 0; float da = std::abs(a - sikt); if (da > 3.14159f) da = 6.2831853f - da; float f = std::clamp((halv - da) * 9 + 1, 0.0f, 1.0f); f = std::max(f, std::clamp((92 - d) / 18, 0.0f, 1.0f)); f *= std::min(1.0f, (r - d) / 7) * std::clamp((720 - d) / 90, 0.0f, 1.0f); return f; };
	const auto Stripe = [&](int fra, int til) {
	for (int y = fra; y < til; y += 2)
	{
		const int Y = y + Y0; if (Y < 0 || Y >= k.H()) continue; const int cy = Y / CELLE; const float ly = (Y % CELLE + 0.5f) / CELLE - 0.5f; const int cy2 = std::clamp(cy + (ly < 0 ? -1 : 1), 0, k.ch - 1); const float wy = std::abs(ly);
		for (int x = 0; x < B; x += 2)
		{
			const int X = x + X0; if (X < 0 || X >= k.B()) continue; const int cx = X / CELLE; const size_t c = static_cast<size_t>(cy) * k.cb + cx; const float lx = (X % CELLE + 0.5f) / CELLE - 0.5f; const int cx2 = std::clamp(cx + (lx < 0 ? -1 : 1), 0, k.cb - 1); const float wx = std::abs(lx); const uint8_t *q0 = &k.lys[c * 3], *q1 = &k.lys[(static_cast<size_t>(cy) * k.cb + cx2) * 3], *q2 = &k.lys[(static_cast<size_t>(cy2) * k.cb + cx) * 3];
			float se = Sett(static_cast<float>(X), static_cast<float>(Y), 13); if (se < 1 && k.fot[c]) { const float f = static_cast<float>((cy + k.fot[c]) * CELLE) + 1; if (ey > f - 6) se = std::max(se, Sett(static_cast<float>(X), f, 6)); }
			float r[3]; for (int e = 0; e < 3; ++e) r[e] = (q0[e] * (1 - wx - wy) + q1[e] * wx + q2[e] * wy) / 128.0f; float dyn[3] = {0, 0, 0}; for (const Lp& l_ : lp) { const float dx = l_.x - X, dy = (l_.y - Y) * 1.2f, d2 = dx * dx + dy * dy; if (d2 < l_.r * l_.r) { const float f = 1 - std::sqrt(d2) / l_.r; for (int e = 0; e < 3; ++e) dyn[e] += l_.f[e] * f; } }
			// det som ses, er klart og i farger. Resten er et svakt, blått minne
			float a[3], g[3]; const float lv = (r[0] + r[1] + r[2]) / 3; static const float BL[3] = {0.25f, 0.30f, 0.48f}; for (int e = 0; e < 3; ++e) { const float full = std::min(1.7f, std::max(0.62f, r[e] * 1.16f) + dyn[e]); a[e] = se * full; g[e] = (1 - se) * (BL[e] * (0.55f + 0.5f * std::min(1.2f, lv)) + dyn[e] * 0.35f); } const int A[3] = {static_cast<int>(a[0] * 256), static_cast<int>(a[1] * 256), static_cast<int>(a[2] * 256)}, G[3] = {static_cast<int>(g[0] * 256), static_cast<int>(g[1] * 256), static_cast<int>(g[2] * 256)};
			for (int j = y; j < std::min(H, y + 2); ++j) for (int i = x; i < std::min(B, x + 2); ++i)
			{
				const size_t n = static_cast<size_t>(j) * B + i; const uint32_t p = u.d[n]; const int R = p >> 16, Gr = p >> 8 & 255, Bl = p & 255; if (u.m[n]) { const float m = 0.8f + 0.2f * lv; u.d[n] = static_cast<uint32_t>(std::min(255, static_cast<int>(R * (m + dyn[0] * 0.5f)))) << 16 | static_cast<uint32_t>(std::min(255, static_cast<int>(Gr * (m + dyn[1] * 0.5f)))) << 8 | static_cast<uint32_t>(std::min(255, static_cast<int>(Bl * (m + dyn[2] * 0.5f)))); continue; }
				const int L = (R * 77 + Gr * 150 + Bl * 29) >> 8; u.d[n] = static_cast<uint32_t>(std::min(255, (R * A[0] + L * G[0]) >> 8)) << 16 | static_cast<uint32_t>(std::min(255, (Gr * A[1] + L * G[1]) >> 8)) << 8 | static_cast<uint32_t>(std::min(255, (Bl * A[2] + L * G[2]) >> 8));
			}
		}
	}
	};
	const int n = std::clamp(static_cast<int>(std::thread::hardware_concurrency()), 1, 8), steg = (H / n / 2 + 1) * 2; std::vector<std::thread> tr; for (int i = 1; i < n; ++i) tr.emplace_back(Stripe, std::min(H, i * steg), std::min(H, (i + 1) * steg)); Stripe(0, std::min(H, steg)); for (std::thread& t : tr) t.join();
}
// merker over folk, snakkebobler og det E gjør
void Spill::Skilt()
{
	const int X0 = static_cast<int>(kx), Y0 = static_cast<int>(ky); const Kart& k = v.k;
	for (const Person& q : v.p)
	{
		if (q.borte || !q.Lever() || (q.slag != Folk::Spiller && q.vis < 0.4)) continue; const int x = static_cast<int>(q.x) - X0, y = static_cast<int>(q.y) - Y0 - 76;
		if (q.Fiende() && q.sinn != Sinn::Kamp && q.opp > 0.04) { u.Flate(x - 11, y - 3, 22, 5, BLEKK); u.Flate(x - 10, y - 2, static_cast<int>(20 * q.opp), 3, q.opp > 0.6 ? ROD : GULL); } if (q.Fiende() && (q.sinn == Sinn::Leter || q.sinn == Sinn::Mistenker)) u.Tegn(Fig("t_sporsmaal"), x, y - 4); if (q.Fiende() && q.sinn == Sinn::Kamp && q.reaksjon > 0 && q.saaNaa) u.Tegn(Fig("t_utrop"), x, y - 2); if (q.Fiende() && q.lader > 0) u.Tekst("reloading", x, y, SVAK, 0.5);
		if (q.Fiende() && q.hp < q.maks) { u.Flate(x - 13, y + 5, 26, 4, BLEKK); u.Flate(x - 12, y + 6, static_cast<int>(24 * q.hp / q.maks), 2, ROD); } if (q.sierT > 0) { const int b = Lerret::Bredde(q.sier) + 12, bx = std::clamp(x - b / 2, 4, std::max(4, u.b - b - 4)); u.Panel(bx, y - 24, b, 17, 0xfff6dc, 1); u.Flate(x - 2, y - 7, 5, 2, 0xfff6dc); u.P(x, y - 5, 0xfff6dc); u.Tekst(q.sier, bx + 6, y - 20, MORK, 0, 1, false); }
	}
	if (v.bruk != Bruk::Ingen && !v.dod && !v.ferdig)
	{
		double x = v.Jeg().x, y = v.Jeg().y - 60; if (v.bruk == Bruk::Beholder) { const Ting& t = k.ting[static_cast<size_t>(v.beholdere[static_cast<size_t>(v.brukNr)].ting)]; x = t.x; y = t.y - Fig(t.navn).h - 4; } else if (v.bruk == Bruk::Dor) { const Dor& d = k.dorer[static_cast<size_t>(v.brukNr)]; x = d.x; y = d.y - 92; } else if (v.bruk == Bruk::Kropp || v.bruk == Bruk::Bakfra) { const Person& q = v.p[static_cast<size_t>(v.brukNr)]; x = q.x; y = q.y - (v.bruk == Bruk::Kropp ? 34 : 88); } else if (v.bruk == Bruk::Utgang) { const Utgang& t = v.utganger[static_cast<size_t>(v.brukNr)]; x = t.x; y = t.y - (t.kum ? 40 : 74); }
		const int b = Lerret::Bredde(v.brukTekst) + 34, px = std::clamp(static_cast<int>(x) - X0 - b / 2, 6, std::max(6, u.b - b - 6)), py = std::clamp(static_cast<int>(y) - Y0 - 20, 80, u.h - 90); u.Panel(px, py, b, 20, MORK, 0.92f); if (v.bruktT > 0) u.Flate(px + 3, py + 17, static_cast<int>((b - 6) * v.bruktT / v.bruktMaks), 2, GULL); u.Flate(px + 6, py + 4, 13, 12, GULL); u.Tekst("E", px + 10, py + 6, MORK, 0, 1, false); u.Tekst(v.brukTekst, px + 25, py + 7);
	}
	// piler til utgangene
	if (!v.hjemme) for (const Utgang& t : v.utganger) { const double x = t.x - X0, y = t.y - 20 - Y0; const double d = std::hypot(t.x - v.Jeg().x, t.y - v.Jeg().y) / 32; if (x > 10 && y > 10 && x < u.b - 10 && y < u.h - 10) { const int yy = static_cast<int>(y) - (t.kum ? 16 : 58) - static_cast<int>(std::abs(std::sin(klokke * 3)) * 4); if (v.bruk != Bruk::Utgang) for (int j = 0; j < 6; ++j) u.Flate(static_cast<int>(x) - 5 + j, yy + j, 11 - j * 2, 1, GOD); continue; } const double cx = u.b / 2.0, cy = u.h / 2.0, dx = x - cx, dy = y - cy, f = std::min((cx - 34) / std::max(1.0, std::abs(dx)), (cy - 92) / std::max(1.0, std::abs(dy))); const int px = static_cast<int>(cx + dx * f), py = static_cast<int>(cy + dy * f); u.Panel(px - 27, py - 10, 54, 20, MORK, 0.8f); u.Tekst(t.kum ? "Drain" : "Van", px - 22, py - 3, GOD); u.Tekst(std::to_string(static_cast<int>(d)), px + 22, py - 3, KREM, 1); }
}
bool Spill::KnappPaa(int id, int x, int y, int b, int h, const std::string& s, bool paa, bool valgt) { const bool o = Over(x, y, b, h) && paa; u.Panel(x, y, b, h, valgt ? GULL : o ? 0x5a76c4 : paa ? 0x45609f : PANEL, 1); u.Tekst(s, x + b / 2, y + h / 2 - 3, valgt ? MORK : paa ? KREM : SVAK, 0.5, 1, !valgt); felt.push_back({id, x, y, b, h, paa}); return o; }
void Spill::Hud()
{
	const int B = u.b, H = u.h; const Person& s = v.Jeg(); const Maal& m = MaalDef(l.maal);
	if (v.skadet > 0 || (s.hp < 30 && !v.dod)) { const float a = static_cast<float>(std::max(v.skadet * 0.8, s.hp < 30 ? 0.16 + 0.1 * std::sin(klokke * 6) : 0.0)); for (int i = 0; i < 26; ++i) { const float f = a * (1 - i / 26.0f); u.Flate(i, i, B - 2 * i, 1, 0xc01828, f); u.Flate(i, H - 1 - i, B - 2 * i, 1, 0xc01828, f); u.Flate(i, i, 1, H - 2 * i, 0xc01828, f); u.Flate(B - 1 - i, i, 1, H - 2 * i, 0xc01828, f); } }
	const std::string mt = m.tekst; const int mb = std::max(150, Lerret::Bredde(mt) + 22); u.Panel(12, 12, mb, 34); u.Tekst(l.maal >= MAAL_ANTALL ? "Free play" : "Goal", 22, 19, GULL); u.Tekst(mt, 22, 32);
	// sekken
	u.Panel(B - 172, 12, 160, 46); u.Midt(Fig("i_sekk"), B - 152, 34); u.Tekst(Kr(v.Verdi()), B - 134, 20, GULL, 0, 2); const int f = v.Fylt(); u.Flate(B - 134, 44, 112, 5, DELE); for (int i = 0; i < v.plass; ++i) if (i < f) u.Flate(B - 134 + i * 112 / v.plass, 44, 112 / v.plass - 1, 5, f >= v.plass ? ROD : GRONN); u.Tekst(std::to_string(f) + "/" + std::to_string(v.plass), B - 22, 20, SVAK, 1); if (v.kort) { u.Panel(B - 206, 12, 30, 24); u.Midt(Fig("i_kort"), B - 191, 24); }
	if (v.alarm) { u.Panel(B / 2 - 62, 10, 124, 24, 0x3a1626); for (int i = 0; i < 5; ++i) u.Midt(Fig(i < v.stjerner ? "i_stjerne" : "i_stjerne0"), B / 2 - 44 + i * 22, 22); if (l.opp[RADIO] || v.bolge == 0) u.Tekst((v.bolge ? "More police in " : "Police in ") + std::to_string(std::max(0, static_cast<int>(std::ceil(v.politiOm)))), B / 2, 40, VOND, 0.5); } if (v.drill > 0) { const int x = B / 2 - 90; u.Panel(x, 54, 180, 22); u.Tekst("Drill", x + 8, 62, GULL); u.Flate(x + 42, 62, 128, 6, DELE); u.Flate(x + 42, 62, static_cast<int>(128 * (1 - v.drill / v.drillMaks)), 6, GULL); }
	if (v.beskjedT > 0) { const uint32_t fa[4] = {KREM, GULL, VOND, GOD}; const int b = Lerret::Bredde(v.beskjed) + 24; u.Panel(B / 2 - b / 2, 84, b, 22, MORK, static_cast<float>(std::min(0.92, v.beskjedT * 2))); u.Tekst(v.beskjed, B / 2, 92, fa[v.beskjedF & 3], 0.5, 1, true, static_cast<float>(std::min(1.0, v.beskjedT * 2))); }
	// helse og bandasjer
	u.Panel(12, H - 52, 214, 40); u.Tekst("Health", 22, H - 45, SVAK); u.Tekst(std::to_string(static_cast<int>(std::ceil(s.hp))), 150, H - 45, s.hp < 30 ? VOND : KREM, 1); u.Flate(22, H - 32, 128, 9, DELE); u.Flate(22, H - 32, static_cast<int>(128 * s.hp / s.maks), 9, s.hp < 30 ? ROD : GRONN); u.Flate(22, H - 32, static_cast<int>(128 * s.hp / s.maks), 2, 0xffffff, 0.3f); if (v.panser > 0) u.Flate(22, H - 21, static_cast<int>(128 * v.panser / 60), 3, 0x7ab8ff); if (v.bandasjeT > 0) { u.Flate(22, H - 32, static_cast<int>(128 * (1 - v.bandasjeT / 1.5)), 9, 0xffffff, 0.35f); } u.Midt(Fig("i_bandasje"), 176, H - 32, 1, v.bandasjer ? 1.0f : 0.35f); u.Tekst(std::to_string(v.bandasjer), 192, H - 35); u.Tekst("H", 208, H - 35, SVAK);
	// våpen
	int n = 0, ant = 0; for (int w = 0; w < RIFLE; ++w) ant += v.med[w]; const int x0 = B / 2 - (ant * 92 - 6) / 2; for (int w = 0; w < RIFLE; ++w) if (v.med[w]) { const int x = x0 + n * 92; const bool valgt = s.vp == w; u.Panel(x, H - 54, 86, 42, valgt ? s.framme ? GULL : OVER : PANEL, 0.95f); u.Midt(Fig(Def(w).bilde), x + 34, H - 36); u.Tekst(std::to_string(n + 1), x + 6, H - 48, valgt && s.framme ? MORK : SVAK, 0, 1, false); const int mg = valgt ? s.mag : v.mag[w]; u.Tekst(std::to_string(mg) + (v.reserve[w] < 0 ? "" : " / " + std::to_string(v.reserve[w])), x + 80, H - 24, valgt && s.framme ? MORK : KREM, 1, 1, !(valgt && s.framme)); if (valgt && v.laderT > 0) u.Flate(x + 4, H - 16, static_cast<int>(78 * (1 - v.laderT / Def(w).lading)), 2, ROD); ++n; }
	if (!s.framme) u.Tekst("Gun hidden", B / 2, H - 66, SVAK, 0.5);
	// hjelp den første turen, nederst til høyre
	if (l.turer <= 2 && v.tid < 75) { const char* T[7][2] = {{"WASD", "Move"}, {"Mouse", "Aim and shoot"}, {"E", "Hold to steal, open, leave"}, {"Shift", "Crouch behind cover"}, {"Space", "Roll"}, {"F", "Shout: hands up!"}, {"M", "Map"}}; u.Panel(B - 206, H - 134, 194, 122, MORK, 0.8f); for (int i = 0; i < 7; ++i) Linje(B - 196, H - 127 + i * 16, T[i][0], T[i][1]); } else { u.Tekst("M  Map     Esc  Menu", B - 16, H - 20, SVAK, 1); }
	// siktet
	if (!pause && !vedKart && !v.dod) { const int g = static_cast<int>(5 + Def(s.vp).spredning * 60 + std::hypot(s.vx, s.vy) * 0.03); const uint32_t f_ = v.laderT > 0 ? SVAK : 0xffffff; for (const auto& [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) { u.Flate(mx + dx * g - 1 - (dx ? 2 : 0), my + dy * g - 1 - (dy ? 2 : 0), dx ? 7 : 3, dy ? 7 : 3, BLEKK); u.Flate(mx + dx * g - (dx ? 2 : 0), my + dy * g - (dy ? 2 : 0), dx ? 5 : 1, dy ? 5 : 1, f_); } u.Flate(mx - 1, my - 1, 3, 3, BLEKK); u.P(mx, my, ROD); }
}
void Spill::Linje(int x, int y, const std::string& t, const std::string& s) { u.Tekst(t, x, y, GULL); u.Tekst(s, x + 44, y); }
void Spill::Kartet()
{
	const Kart& k = v.k; const int B = u.b, H = u.h, s = std::max(3, static_cast<int>(std::ceil(std::max(k.B() / (B - 80.0), k.H() / (H - 90.0))))), b = k.B() / s, h = k.H() / s, x0 = (B - b) / 2, y0 = (H - h) / 2 + 8; u.Flate(0, 0, B, H, SKYGGE, 0.6f); u.Panel(x0 - 10, y0 - 30, b + 20, h + 40, MORK, 1); u.Tekst("Harbor District", x0, y0 - 20, GULL); u.Tekst("M  Close", x0 + b, y0 - 20, SVAK, 1); for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) { const size_t q = static_cast<size_t>(y * s) * k.B() + x * s; const int n = k.rom[static_cast<size_t>(y * s / CELLE) * k.cb + x * s / CELLE]; u.P(x0 + x, y0 + y, n && romt[n] < 1 ? 0x3a4468 : Bland((*k.bakke)[q], 0x18213f, 0.25f)); }
	const auto Navn = [&](double x, double y, const char* t) { u.Tekst(t, x0 + static_cast<int>(x * 32 / s), y0 + static_cast<int>(y * 32 / s), KREM, 0.5); }; Navn(18.5, 15, "Harbor Savings"); Navn(50, 18, "Nightowl Market"); Navn(66.5, 16, "Second Chance"); Navn(66.5, 19, "Pawn"); Navn(12, 45, "Maple Court"); Navn(67, 45, "Blue Plate Diner"); Navn(51, 44, "Park"); Navn(27, 45, "Parking"); for (const Utgang& t : v.utganger) { const int x = x0 + static_cast<int>(t.x / s), y = y0 + static_cast<int>(t.y / s); u.Flate(x - 4, y - 8, 9, 9, BLEKK); u.Flate(x - 3, y - 7, 7, 7, GOD); u.Tekst(t.kum ? "Drain" : "Van", x, y - 20, GOD, 0.5); } if (std::fmod(klokke, 0.8) < 0.55) { const int x = x0 + static_cast<int>(v.Jeg().x / s), y = y0 + static_cast<int>(v.Jeg().y / s); u.Flate(x - 4, y - 4, 9, 9, BLEKK); u.Flate(x - 3, y - 3, 7, 7, ROD); }
}
void Spill::Panelet()
{
	const int B = 560, H = 352, x = (u.b - B) / 2, y = (u.h - H) / 2; u.Flate(0, 0, u.b, u.h, SKYGGE, 0.45f); u.Panel(x, y, B, H, MORK, 0.97f); static const char* N[3] = {"Guns and armour", "Jobs and goals", "Upgrades"}; u.Tekst(N[panel], x + 16, y + 14, GULL, 0, 2); u.Tekst(Kr(l.penger), x + B - 60, y + 14, GULL, 1, 2); KnappPaa(LUKK, x + B - 36, y + 10, 24, 22, "x"); u.Flate(x + 14, y + 40, B - 28, 1, DELE);
	if (panel == 0)
	{
		const char* T[3] = {"Always yours. Never runs dry", "Clears a room up close. Slow to load", "Fast fire. Hungry for ammo"}; for (int w = 0; w < RIFLE; ++w) { const int Y = y + 50 + w * 68; const bool har = l.eier[w], valgt = l.vaapen == w; u.Panel(x + 14, Y, B - 28, 62, valgt ? 0x34487a : PANEL, 1); u.Midt(Fig(Def(w).bilde), x + 68, Y + 31, 2); u.Tekst(Def(w).navn, x + 134, Y + 13, valgt ? GULL : KREM); u.Tekst(T[w], x + 134, Y + 28, SVAK); u.Tekst("Damage " + std::to_string(static_cast<int>(Def(w).skade)) + (Def(w).hagl > 1 ? " x " + std::to_string(Def(w).hagl) : "") + "    Magazine " + std::to_string(Def(w).magasin), x + 134, Y + 43); if (har) KnappPaa(VELG + w, x + B - 116, Y + 17, 90, 28, valgt ? "Equipped" : "Equip", !valgt, valgt); else KnappPaa(KJOP + w, x + B - 116, Y + 17, 90, 28, "Buy " + Kr(Def(w).pris), l.penger >= Def(w).pris); }
		const int Y = y + 254; u.Panel(x + 14, Y, B - 28, 50, PANEL, 1); u.Midt(Fig("i_vest"), x + 68, Y + 25); u.Tekst("Armour vest", x + 134, Y + 13, l.vest ? GULL : KREM); u.Tekst("Takes most of the hit until it breaks", x + 134, Y + 28, SVAK); KnappPaa(KJOP + KJ_VEST, x + B - 116, Y + 11, 90, 28, l.vest ? "Wearing it" : "Buy $350", !l.vest && l.penger >= 350, l.vest); u.Tekst(l.opp[SKAP] ? "The lucky locker keeps your gun safe if a job goes wrong." : "If you go down, you lose the bag, the vest and the gun you carry. Never the pistol.", x + 16, y + H - 32, SVAK);
	}
	else if (panel == 2) for (int o = 0; o < OPP_ANTALL; ++o) { const int Y = y + 48 + o * 42; u.Panel(x + 14, Y, B - 28, 38, PANEL, 1); u.Tekst(OppDef(o).navn, x + 26, Y + 9, l.opp[o] ? GULL : KREM); u.Tekst(OppDef(o).tekst, x + 26, Y + 23, SVAK); if (l.opp[o]) u.Tekst("Owned", x + B - 71, Y + 16, GOD, 0.5); else if (o == SEKK2 && !l.opp[SEKK1]) u.Tekst("Needs bigger bag", x + B - 26, Y + 16, SVAK, 1); else KnappPaa(KJOP + 10 + o, x + B - 116, Y + 6, 90, 26, "Buy " + Kr(OppDef(o).pris), l.penger >= OppDef(o).pris); }
	else
	{
		for (int i = 0; i < MAAL_ANTALL; ++i) { const int Y = y + 52 + i * 26; const bool gjort = i < l.maal, naa = i == l.maal; if (naa) u.Panel(x + 14, Y - 5, B - 28, 22, 0x34487a, 1); u.Midt(Fig(gjort ? "i_stjerne" : "i_stjerne0"), x + 32, Y + 6); u.Tekst(MaalDef(i).tekst, x + 50, Y + 3, gjort ? GOD : naa ? GULL : SVAK); if (MaalDef(i).bonus) u.Tekst("Bonus " + Kr(MaalDef(i).bonus), x + B - 26, Y + 3, gjort ? SVAK : KREM, 1); } u.Flate(x + 14, y + 212, B - 28, 1, DELE); u.Tekst("Where the money is", x + 16, y + 222, GULL); const char* T[6][2] = {{"Nightowl Market", "Easy cash. One guard out back"}, {"Second Chance", "Jewels under glass. The owner is armed"}, {"Maple Court", "Small finds, bandages, few eyes"}, {"Blue Plate Diner", "A register and a safe in the kitchen"}, {"Harbor Savings", "Three guards. Drawers, deposit boxes and the vault"}, {"The vault", "Find the keycard for a quiet job, or drill and hold out"}}; for (int i = 0; i < 6; ++i) { u.Tekst(T[i][0], x + 16, y + 240 + i * 16); u.Tekst(T[i][1], x + 150, y + 240 + i * 16, SVAK); }
	}
}
void Spill::Tittel()
{
	const int B = u.b, H = u.h; u.Flate(0, 0, B, H, SKYGGE, 0.5f); u.Tekst("LAST SHIFT", B / 2, H / 2 - 120, GULL, 0.5, 6); u.Tekst("Get in. Grab it. Get out.", B / 2, H / 2 - 40, KREM, 0.5, 2); const int x = B / 2 - 90; int y = H / 2 + 8; const bool har = l.turer > 0; KnappPaa(START, x, y, 180, 32, har ? "Continue" : "Play", true, true); y += 40; if (har) { KnappPaa(NYTT, x, y, 180, 28, "New game (erases this one)"); y += 34; } KnappPaa(LYD, x, y, 180, 28, lydPaa ? "Sound: on" : "Sound: off"); y += 34; KnappPaa(SKJERM, x, y, 180, 28, "Full screen (F11)"); y += 34; KnappPaa(AVSLUTT, x, y, 180, 28, "Quit"); if (har) u.Tekst(Kr(l.penger) + "     Jobs " + std::to_string(l.hjem) + " of " + std::to_string(l.turer) + "     Best " + Kr(l.best), B / 2, H / 2 - 14, SVAK, 0.5);
}
void Spill::Pausen() { const int B = u.b, H = u.h, x = B / 2 - 90, y = H / 2 - 84; u.Flate(0, 0, B, H, SKYGGE, 0.5f); u.Panel(x - 20, y - 14, 220, 196, MORK, 0.97f); u.Tekst("Paused", B / 2, y, GULL, 0.5, 2); KnappPaa(FORTSETT, x, y + 30, 180, 30, "Continue", true, true); KnappPaa(LYD, x, y + 66, 180, 28, lydPaa ? "Sound: on" : "Sound: off"); KnappPaa(SKJERM, x, y + 100, 180, 28, "Full screen (F11)"); KnappPaa(GIOPP, x, y + 134, 180, 28, modus == Modus::Tur ? "Give up (lose the bag)" : "Main menu"); }
void Spill::Resultat()
{
	const int B = 380, H = 320, x = (u.b - B) / 2, y = (u.h - H) / 2; u.Flate(0, 0, u.b, u.h, SKYGGE, 0.6f); u.Panel(x, y, B, H, MORK, 0.97f); u.Tekst(klarte ? "You got away" : "Busted", x + B / 2, y + 16, klarte ? GULL : VOND, 0.5, 3); const int s = static_cast<int>(v.tid); const std::string tid = std::to_string(s / 60) + (s % 60 < 10 ? ":0" : ":") + std::to_string(s % 60);
	if (klarte) { const int n = std::min(7, static_cast<int>(tatt.size())); for (int i = 0; i < n; ++i) { if (sluttT < 0.15 * (i + 1)) break; u.Tekst(tatt[static_cast<size_t>(i)].navn, x + 40, y + 60 + i * 16); u.Tekst(Kr(tatt[static_cast<size_t>(i)].verdi), x + B - 40, y + 60 + i * 16, GULL, 1); } if (static_cast<int>(tatt.size()) > n) u.Tekst("and " + std::to_string(tatt.size() - static_cast<size_t>(n)) + " more", x + 40, y + 60 + n * 16, SVAK); u.Flate(x + 36, y + 190, B - 72, 1, DELE); u.Tekst("Total", x + 40, y + 200, KREM, 0, 2); u.Tekst(Kr(utbytte), x + B - 40, y + 200, GULL, 1, 2); }
	else { u.Tekst("The bag is gone" + (utbytte ? ", with " + Kr(utbytte) + " in it" : std::string()) + ".", x + B / 2, y + 74, KREM, 0.5); if (!tapt.empty()) u.Tekst("You lost the " + tapt + " too.", x + B / 2, y + 94, KREM, 0.5); u.Tekst("Tips", x + 40, y + 122, GULL); const char* T[4] = {"Crouch behind cars and counters when they shoot.", "They reload too. That is your moment.", "Leave before the third star.", "A quiet job brings no police at all."}; for (int i = 0; i < 4; ++i) u.Tekst(T[i], x + 40, y + 140 + i * 16, SVAK); }
	u.Tekst("Time " + tid + "     Knocked out " + std::to_string(v.nedlagt) + "     In the hideout " + Kr(l.penger), x + B / 2, y + 226, SVAK, 0.5); if (!nyttMaal.empty()) { u.Panel(x + 30, y + 240, B - 60, 22, 0x2f6a4a, 1); u.Tekst("Goal reached: " + nyttMaal + (bonus ? "  +" + Kr(bonus) : ""), x + B / 2, y + 248, 0xe6ffe8, 0.5); } KnappPaa(VIDERE, x + B / 2 - 80, y + H - 44, 160, 30, "Back to the hideout", true, true);
}
void Spill::Tegn()
{
	felt.clear(); TegnVerden(); if (modus == Modus::Tittel) { Tittel(); return; } if (modus == Modus::Tur) Hud(); if (modus == Modus::Hjemme) { const Maal& m = MaalDef(l.maal); const int b = std::max(170, Lerret::Bredde(m.tekst) + 24); u.Panel(12, 12, b, 34); u.Tekst(l.maal >= MAAL_ANTALL ? "Free play" : "Goal", 22, 19, GULL); u.Tekst(m.tekst, 22, 32); u.Panel(u.b - 152, 12, 140, 34); u.Midt(Fig("i_penger"), u.b - 132, 29); u.Tekst(Kr(l.penger), u.b - 22, 22, GULL, 1, 2); if (v.bruk == Bruk::Ingen) u.Tekst("Walk to the van to start a job, or to the walls to get ready", u.b / 2, u.h - 30, SVAK, 0.5); }
	if (modus == Modus::Tur && v.dod && v.ut > 0.4) u.Flate(0, 0, u.b, u.h, 0x200810, static_cast<float>(std::min(0.55, (v.ut - 0.4) * 0.5))); if (vedKart) Kartet(); if (panel >= 0) Panelet(); if (pause) Pausen(); if (modus == Modus::Slutt) Resultat();
}
}
