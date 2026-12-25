#include "Verden.h"

#include <algorithm>
#include <cmath>
#include <queue>
#include <sstream>

namespace skift
{
namespace
{
const Vaapen VAAPEN[VP_ANTALL] = {
	{"Pistol", "v_pistol", 27, 0.19, 1.1, 0.035, 900, 520, 420, 12, 1, false, 0, -1},
	{"Shotgun", "v_shotgun", 15, 0.8, 2.0, 0.16, 860, 300, 560, 6, 7, false, 900, 24},
	{"SMG", "v_smg", 18, 0.085, 1.6, 0.075, 900, 460, 460, 28, 1, true, 1600, 112},
	{"Rifle", "v_rifle", 14, 0.12, 1.9, 0.05, 900, 560, 560, 24, 1, true, 0, 0},
};
const Oppdef OPPD[OPP_ANTALL] = {
	{"Bigger bag", "Carry 16 instead of 10", 500}, {"Duffel bag", "Carry 24", 1800}, {"Police scanner", "Police need 20 seconds more, and you see when they come", 700}, {"Medical cabinet", "Start with 4 bandages instead of 2", 600}, {"Better drill", "Open the vault in half the time", 1400}, {"Lucky locker", "Keep your gun when a job goes wrong", 1200}, {"Lockpicks", "Open doors and safes twice as fast", 800},
};
const Maal MAAL[MAAL_ANTALL + 1] = {{"Get out with $300", 200}, {"Buy a better gun", 0}, {"Get out with $1,500 in one job", 400}, {"Open the vault at Harbor Savings", 800}, {"Get out with $5,000 in one job", 1500}, {"Steal the Blue Star from the vault", 0}, {"You did it. The city is yours", 0}};
constexpr double GAA = 132, HUKFART = 62;
double Vinkel(double a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
bool Starter(const std::string& s, const char* t) { return s.rfind(t, 0) == 0; }
}
const Vaapen& Def(int v) { return VAAPEN[v]; }
const Oppdef& OppDef(int o) { return OPPD[o]; }
const Maal& MaalDef(int n) { return MAAL[std::clamp(n, 0, MAAL_ANTALL)]; }

std::string Lagret::Skriv() const { std::ostringstream s; s << "lastshift 1 " << penger << ' ' << maal << ' ' << turer << ' ' << hjem << ' ' << best << ' ' << totalt << ' ' << vest << ' ' << slutt << ' ' << vaapen; for (bool b : eier) s << ' ' << b; for (bool b : opp) s << ' ' << b; s << ' ' << rom; return s.str(); }
bool Lagret::Les(const std::string& t) { std::istringstream s(t); std::string m; int u = 0; Lagret n; if (!(s >> m >> u) || m != "lastshift" || u != 1) return false; s >> n.penger >> n.maal >> n.turer >> n.hjem >> n.best >> n.totalt >> n.vest >> n.slutt >> n.vaapen; for (bool& b : n.eier) s >> b; for (bool& b : n.opp) s >> b; if (!s || n.vaapen < 0 || n.vaapen >= RIFLE || !n.eier[n.vaapen]) return false; if (int q = 1; s >> q) n.rom = q != 0; *this = n; return true; }

// ---------------------------------------------------------------- oppstart
bool Verden::Start(const Kart& kart, Lagret& lag, unsigned fro, bool hjem)
{
	Verden n; std::swap(*this, n); k = kart; l = &lag; slump.seed(fro); hjemme = hjem; plass = lag.Plass(); bandasjer = lag.opp[MEDISIN] ? 4 : 2; panser = lag.vest ? 60 : 0;
	med[PISTOL] = true; med[lag.vaapen] = true; for (int v = 0; v < VP_ANTALL; ++v) { mag[v] = Def(v).magasin; reserve[v] = Def(v).reserve; }
	Person s; s.slag = Folk::Spiller; s.bilde = "raner"; s.hp = s.maks = 100; s.vp = lag.vaapen; s.vis = 1; p.push_back(s); Lag(); return true;
}
void Verden::Lag()
{
	std::vector<Utgang> van, kum; const auto Tall = [](const std::string& s) { return std::stod(s) * 32; };
	for (const auto& o : k.linjer)
	{
		if (o[0] == "U") (o[1] == "van" ? van : kum).push_back({Tall(o[2]), Tall(o[3]), o[1] == "kum"});
		if (o[0] == "V") { Person q; q.bilde = o[1]; q.slag = o[1] == "eier" ? Folk::Eier : o[1] == "politi" ? Folk::Politi : Folk::Vakt; if (o[1] == "politi" && N(0, 1)) q.bilde = "politib"; for (size_t i = 2; i + 1 < o.size(); i += 2) q.runde.push_back({Tall(o[i]), Tall(o[i + 1])}); if (q.runde.size() == 1) q.runde.push_back({q.runde[0].first - 60, q.runde[0].second}); q.rundeI = static_cast<size_t>(N(0, static_cast<int>(q.runde.size()) - 1)); q.x = q.runde[q.rundeI].first; q.y = q.runde[q.rundeI].second; q.vp = q.slag == Folk::Eier ? HAGLE : PISTOL; q.hp = q.maks = q.slag == Folk::Politi ? 75 : 62; q.mag = q.slag == Folk::Eier ? 2 : 10; q.lomme.push_back({"Cash", N(2, 9) * 5}); q.lomme.push_back({"Ammo", 0, 0}); p.push_back(q); }
		if (o[0] == "F") { Person q; q.bilde = o[1]; q.x = Tall(o[2]); q.y = Tall(o[3]); q.ansatt = o[4] == "1"; q.sikt = PI / 2 + T(-0.6, 0.6); q.vp = -1; q.hp = q.maks = 45; q.lomme.push_back({"Cash", N(3, 14) * 5}); if (N(0, 9) < 5) { static const char* T_[4] = {"Phone", "Sunglasses", "Perfume", "Gold watch"}; const int t = N(0, 3); q.lomme.push_back({T_[t], (t == 0 ? N(10, 24) : t == 3 ? N(16, 30) : N(3, 9)) * 5}); } p.push_back(q); }
	}
	// kortet til banken ligger enten hos en av vaktene der eller i pulten til sjefen
	const bool hosVakt = N(0, 1) == 0; if (hosVakt) { int n = 0; for (Person& q : p) if (q.slag == Folk::Vakt && n++ == 1) q.kort = true; }
	if (!hjemme)
	{
		const Utgang v = van[static_cast<size_t>(N(0, static_cast<int>(van.size()) - 1))]; utganger = {v, kum[static_cast<size_t>(N(0, static_cast<int>(kum.size()) - 1))]}; k.ting.push_back({"varebil", v.x, v.y, v.x > k.B() / 2.0}); k.ting.push_back({"kumlokk", utganger[1].x, utganger[1].y + 8, false});
		const Fot f = FOTER["varebil"]; for (int j = 0; j < f.d; ++j) for (int i = 0; i < f.b; ++i) { const int x = static_cast<int>(v.x) / CELLE - f.b / 2 + i, y = static_cast<int>(v.y) / CELLE - f.d + j; if (k.Inne(x, y)) k.slag[static_cast<size_t>(y) * k.cb + x] = LAV; }
		p[0].x = v.x; p[0].y = v.y + 18; p[0].sikt = -PI / 2;
	}
	else { utganger.clear(); const auto Ny = [&](const char* n, double x, double y) { k.ting.push_back({n, x * 32, y * 32, false}); const Fot f = FOTER[n]; for (int j = 0; j < f.d; ++j) for (int i = 0; i < f.b; ++i) if (const int a = static_cast<int>(x * 4) - f.b / 2 + i, b = static_cast<int>(y * 4) - f.d + j; k.Slag(a, b) == FRI) k.slag[static_cast<size_t>(b) * k.cb + a] = LAV; }; if (l->opp[MEDISIN]) Ny("medisin", 11, 6.4); if (l->opp[SKAP]) Ny("skap", 19, 6.4); if (l->opp[DRILL]) Ny("drill", 24.2, 13); if (l->opp[SEKK2]) Ny("kasser", 23.4, 15.2); if (l->totalt >= 1000) Ny("penger", 6.4, 12.6); if (l->totalt >= 6000) Ny("gull", 8.8, 12.6); if (l->slutt) Ny("diamant", 10.8, 12.6); p[0].x = van[0].x; p[0].y = van[0].y; p[0].sikt = -PI / 2; for (bool& b : sett) b = true; }
	const auto Penger = [&](int a, int b) { return Vare{"Cash", N(a / 5, b / 5) * 5}; }; const auto Smykke = [&] { const int n = N(0, 3); return n == 0 ? Vare{"Gold watch", N(16, 34) * 5} : n == 1 ? Vare{"Diamond ring", N(24, 52) * 5} : n == 2 ? Vare{"Necklace", N(28, 60) * 5} : Vare{"Old coins", N(12, 28) * 5}; };
	const auto Smaa = [&] { const int n = N(0, 4); return n == 0 ? Vare{"Phone", N(10, 24) * 5} : n == 1 ? Vare{"Perfume", N(3, 9) * 5} : n == 2 ? Vare{"Sunglasses", N(3, 8) * 5} : n == 3 ? Vare{"Silverware", N(5, 14) * 5} : Vare{"Cigarettes", N(3, 8) * 5}; }; bool sjefspult = true;
	for (int i = 0; i < static_cast<int>(k.ting.size()); ++i)
	{
		const std::string& n = k.ting[static_cast<size_t>(i)].navn; Beholder b; b.ting = i; const auto B = [&](const char* t, double s, std::vector<Vare> v, bool br = false) { b.tekst = t; b.tid = s; b.i = std::move(v); b.braak = br; beholdere.push_back(b); };
		if (hjemme) break;
		if (n == "kasse_disk") B("Open the register", 0.7, {Penger(70, 150)}); else if (n == "bankkasse") B("Open the drawer", 0.7, {Penger(160, 280)}); else if (Starter(n, "hylle")) B("Search the shelf", 0.3, {{"Snacks", N(2, 4) * 5}, {"Snacks", N(2, 4) * 5}}); else if (n == "kjoleskap") B("Search the fridge", 0.3, {{"Drinks", N(3, 5) * 5}, {"Drinks", N(3, 5) * 5}});
		else if (n == "monter") B("Smash the case", 0.5, {Smykke(), Smykke()}, true); else if (n == "tver") B("Search the electronics", 0.5, {{"Laptop", N(30, 50) * 5, 2}, {"Camera", N(16, 30) * 5, 1}}); else if (n == "safe") B("Crack the safe", 6, {Penger(180, 380), Penger(120, 300), Smykke()}); else if (n == "bokser") B("Pry open the boxes", 5, {Smykke(), Smykke(), Smykke(), Penger(200, 400), {"Bearer bonds", N(60, 120) * 5}});
		else if (n == "penger") B("Open the cash cart", 0.6, {Penger(350, 450), Penger(350, 450), Penger(350, 450)}); else if (n == "gull") B("Uncover the gold", 0.8, {{"Gold bar", 900, 3}, {"Gold bar", 900, 3}, {"Gold bar", 900, 3}}); else if (n == "diamant") { if (l && l->maal >= 4) B("Take the Blue Star", 2, {{"The Blue Star", 6000, 2}}, true); else { b.tom = true; B("", 1, {}); } }
		else if (n == "maleri") B("Cut out the painting", 2.2, {{"Painting", N(50, 110) * 5, 4}}); else if (n == "pult") { std::vector<Vare> v = {Penger(40, 90)}; if (sjefspult && !hosVakt) v.push_back({"Keycard", 0, 0}); sjefspult = false; if (N(0, 1)) v.push_back(Smaa()); B("Search the desk", 0.4, v); } else if (n == "skap") B("Search the locker", 0.4, {{"Bandage", 0, 0}, {"Ammo", 0, 0}, Smaa()});
		else if (n == "kommode") { std::vector<Vare> v = {Smaa()}; if (N(0, 2)) v.push_back(Penger(15, 60)); else { v.push_back({"Bandage", 0, 0}); v.push_back(Smykke()); } if (N(0, 1)) v.push_back(Smaa()); B("Search the drawers", 0.4, v); } else if (n == "garderobe") { std::vector<Vare> v = {N(0, 1) ? Penger(20, 80) : Vare{"Leather coat", N(16, 28) * 5, 2}}; if (N(0, 1)) v.push_back(Smaa()); B("Search the wardrobe", 0.4, v); } else if (n == "minibank") B("Break open the ATM", 7, {Penger(140, 240), Penger(140, 240)}, true); else if (n == "kasser" && N(0, 1)) B("Search the boxes", 0.4, {{"Cigarettes", N(6, 12) * 5}, Smaa()});
	}
	Navkart();
}

// ---------------------------------------------------------------- små hjelpere
void Verden::Lyden(Lyd q, double x, double y, double s) { const double d = std::hypot(x - p[0].x, y - p[0].y), v = s * std::clamp(1.15 - d / 900, 0.0, 1.0); if (v > 0.03) lyder.push_back({q, v}); }
void Verden::Si(Person& q, const std::string& s, double t) { q.sier = s; q.sierT = t; }
void Verden::Meld(const std::string& s, int f, double t) { beskjed = s; beskjedF = f; beskjedT = t; }
int Verden::Verdi() const { int n = 0; for (const Vare& v : sekk) n += v.verdi; return n; }
int Verden::Fylt() const { int n = 0; for (const Vare& v : sekk) n += v.plass; return n; }
bool Verden::Kriminell() const { return alarm || p[0].framme || k.SoneVed(p[0].x, p[0].y) || (bruktT > 0 && bruk != Bruk::Utgang); }
void Verden::Gnister(double x, double y, int n, uint32_t f, double fart) { for (int i = 0; i < n && gnister.size() < 400; ++i) { const double a = T(-PI, PI), v = T(0.3, 1) * fart; gnister.push_back({x, y, 26, std::cos(a) * v, std::sin(a) * v, T(10, 90), T(0.2, 0.55), f}); } }
bool Verden::Ser(const Person& a, double x, double y, double halv, double langt) const { const double dx = x - a.x, dy = y - a.y, d = std::hypot(dx, dy); if (d > langt) return false; if (d > 40 && std::abs(Vinkel(std::atan2(dy, dx) - a.sikt)) > halv) return false; return k.FriSikt(a.x, a.y - 4, x, y - 4); }
bool Verden::SpillerSer(double x, double y) const { if (Rommet(x, y - 4)) return true; const Person& s = p[0]; const double dx = x - s.x, dy = y - s.y, d = std::hypot(dx, dy); if (d > 720) return false; if (d > 76 && std::abs(Vinkel(std::atan2(dy, dx) - s.sikt)) > siktSving) return false; return k.FriSikt(s.x, s.y - 4, x, y - 4) || k.FriSikt(s.x, s.y - 4, x - 7, y - 4) || k.FriSikt(s.x, s.y - 4, x + 7, y - 4); }
bool Verden::Fri(double x, double y, bool dorer) const { const int x0 = static_cast<int>(std::floor((x - 7) / CELLE)), x1 = static_cast<int>(std::floor((x + 7) / CELLE)), y0 = static_cast<int>(std::floor((y - 6) / CELLE)), y1 = static_cast<int>(std::floor(y / CELLE)); for (int j = y0; j <= y1; ++j) for (int i = x0; i <= x1; ++i) { const uint8_t s = k.Slag(i, j); if (s != FRI && !(s == DOR && dorer)) return false; } return true; }

// ---------------------------------------------------------------- veien fram
void Verden::Navkart() { nb = k.cb / 2; nh = k.ch / 2; nav.assign(static_cast<size_t>(nb) * nh, 0); for (int j = 0; j < nh; ++j) for (int i = 0; i < nb; ++i) nav[static_cast<size_t>(j) * nb + i] = Fri(i * 16 + 8, j * 16 + 11); for (const Dor& d : k.dorer) if (d.laas == 3 && !d.aapen) for (int i = static_cast<int>(d.x - d.b / 2) / 16; i < static_cast<int>(d.x + d.b / 2) / 16; ++i) nav[static_cast<size_t>(static_cast<int>(d.y) / 16 - 1) * nb + static_cast<size_t>(i)] = 0; navNy = false; navG.assign(nav.size(), 0); navF.assign(nav.size(), -1); navM.assign(nav.size(), 0); }
bool Verden::Sti(double x0, double y0, double x1, double y1, std::vector<std::pair<double, double>>& ut_)
{
	ut_.clear(); if (navNy) Navkart(); const auto Naer = [&](double x, double y) { const int i = std::clamp(static_cast<int>(x) / 16, 0, nb - 1), j = std::clamp(static_cast<int>(y) / 16, 0, nh - 1); int b = -1; double bd = 1e9; for (int r = 0; r < 5 && b < 0; ++r) for (int v = -r; v <= r; ++v) for (int u = -r; u <= r; ++u) if (std::max(std::abs(u), std::abs(v)) == r && i + u >= 0 && j + v >= 0 && i + u < nb && j + v < nh && nav[static_cast<size_t>(j + v) * nb + i + u]) { const double d = std::hypot((i + u) * 16 + 8 - x, (j + v) * 16 + 11 - y); if (d < bd) { bd = d; b = (j + v) * nb + i + u; } } return b; };
	const int a = Naer(x0, y0), m = Naer(x1, y1); if (a < 0 || m < 0) return false; if (a == m) { ut_.push_back({x1, y1}); return true; } ++navNr; ++stier; using Par = std::pair<float, int>; std::priority_queue<Par, std::vector<Par>, std::greater<Par>> ko; const auto H_ = [&](int n) { const float dx = static_cast<float>(std::abs(n % nb - m % nb)), dy = static_cast<float>(std::abs(n / nb - m / nb)); return std::max(dx, dy) + 0.41f * std::min(dx, dy); };
	navG[a] = 0; navF[a] = -1; navM[a] = navNr; ko.push({H_(a), a}); int beste = a; float bh = H_(a); int n = 0; std::vector<uint8_t>& nv = nav; static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
	while (!ko.empty() && ++n < 24000) { const auto [f, c] = ko.top(); ko.pop(); if (f > navG[c] + H_(c) + 0.01f) continue; if (H_(c) < bh) { bh = H_(c); beste = c; } if (c == m) break; const int x = c % nb, y = c / nb; for (int d = 0; d < 8; ++d) { const int X = x + DX[d], Y = y + DY[d]; if (X < 0 || Y < 0 || X >= nb || Y >= nh) continue; const int q = Y * nb + X; if (!nv[q] || (d > 3 && (!nv[y * nb + X] || !nv[Y * nb + x]))) continue; const float g = navG[c] + (d > 3 ? 1.41f : 1.0f); if (navM[q] == navNr && navG[q] <= g) continue; navM[q] = navNr; navG[q] = g; navF[q] = c; ko.push({g + H_(q), q}); } }
	for (int c = beste; c >= 0; c = navF[c]) ut_.push_back({c % nb * 16 + 8, c / nb * 16 + 11}); std::reverse(ut_.begin(), ut_.end()); if (beste == m) ut_.push_back({x1, y1}); return beste == m;
}
void Verden::DorVed(Person& q, double x, double y)
{
	for (Dor& d : k.dorer) if (!d.aapen && std::abs(x - d.x) < d.b / 2.0 + 6 && y > d.y - 20 && y < d.y + 10) { if (d.laas == 3 || (d.laas && q.slag == Folk::Spiller) || q.slag == Folk::Sivil) return; k.SettDor(d, true); d.t = 2.5; Lyden(Lyd::Dor, d.x, d.y, 0.6); return; }
}
bool Verden::Gaa(Person& q, double dx, double dy, double fart, double dt)
{
	const double l_ = std::hypot(dx, dy); q.vx = q.vy = 0; if (l_ < 0.01) return false; dx *= fart * dt / l_; dy *= fart * dt / l_; bool g = false; const double x0 = q.x, y0 = q.y;
	const auto Prov = [&](double x, double y) { if (Fri(x, y, false)) return true; DorVed(q, x, y); return false; };
	if (Prov(q.x + dx, q.y)) { q.x += dx; g = true; } else if (std::abs(dy) < std::abs(dx) * 0.3) for (int s : {-5, 5}) if (Fri(q.x + dx, q.y + s * 2, false) && Fri(q.x, q.y + (s > 0 ? 1.0 : -1.0), false)) { q.y += (s > 0 ? 1 : -1) * std::abs(dx) * 0.7; break; } // glir rundt hjørner
	if (Prov(q.x, q.y + dy)) { q.y += dy; g = true; } else if (std::abs(dx) < std::abs(dy) * 0.3) for (int s : {-5, 5}) if (Fri(q.x + s * 2, q.y + dy, false) && Fri(q.x + (s > 0 ? 1.0 : -1.0), q.y, false)) { q.x += (s > 0 ? 1 : -1) * std::abs(dy) * 0.7; break; }
	q.vx = (q.x - x0) / dt; q.vy = (q.y - y0) / dt; const double gikk = std::hypot(q.x - x0, q.y - y0); q.gang += gikk; q.steg += gikk; return g && gikk > fart * dt * 0.25;
}
void Verden::Mot(Person& q, double x, double y, double hver) { if (q.nySti > tid && q.harMaal && std::hypot(q.mx - x, q.my - y) < 60) return; if (stier > 1) return; q.mx = x; q.my = y; q.harMaal = true; q.nySti = tid + hver; Sti(q.x, q.y, x, y, q.sti); q.stiI = q.sti.size() > 1 ? 1 : 0; }
bool Verden::Folg(Person& q, double fart, double dt) // sann når den er framme
{
	if (q.stiI >= q.sti.size()) { q.harMaal = false; return true; }
	const auto Rett = [&](double x, double y) { const double d = std::hypot(x - q.x, y - q.y); const int n = static_cast<int>(d / 7) + 1; for (int i = 1; i <= n; ++i) if (!Fri(q.x + (x - q.x) * i / n, q.y + (y - q.y) * i / n)) return false; return true; }; for (int i = 0; i < 3 && q.stiI + 1 < q.sti.size() && Rett(q.sti[q.stiI + 1].first, q.sti[q.stiI + 1].second); ++i) ++q.stiI;
	const auto [x, y] = q.sti[q.stiI]; if (std::hypot(x - q.x, y - q.y) < 5) { ++q.stiI; return q.stiI >= q.sti.size(); } if (!Gaa(q, x - q.x, y - q.y, fart, dt)) { q.trykket += dt; if (q.trykket > 0.7) { q.trykket = 0; q.nySti = 0; ++q.stiI; } } else q.trykket = 0; return false;
}

// ---------------------------------------------------------------- skudd
void Verden::Skyt(Person& q, double v, double spred)
{
	const Vaapen& d = Def(q.vp); const bool min = q.slag == Folk::Spiller; for (int i = 0; i < d.hagl; ++i) { const double a = v + T(-1, 1) * spred + (d.hagl > 1 ? T(-1, 1) * d.spredning : 0); double sk = d.skade; if (!min) sk = q.slag == Folk::Vakt ? 15 : q.slag == Folk::Politi ? 16 : q.slag == Folk::Eier ? 8 : 12; kuler.push_back({q.x + std::cos(a) * 10, q.y - 4 + std::sin(a) * 10, std::cos(a) * (min ? d.fart : 560), std::sin(a) * (min ? d.fart : 560), d.rekkevidde * T(0.92, 1.08), sk, -999, min, q.vp}); }
	const double mx = q.x + std::cos(v) * 26, my = q.y + std::sin(v) * 26; glimt.push_back({mx, my, 0.07, q.vp == HAGLE ? 150.0 : 110.0, 0xffd070}); Lyden(q.vp == HAGLE ? Lyd::Hagle : q.vp == SMG ? Lyd::Smg : q.vp == RIFLE ? Lyd::Rifle : Lyd::Pistol, q.x, q.y, min ? 0.9 : 0.8); if (merker.size() > 260) merker.pop_front(); merker.push_back({q.x + T(-9, 9), q.y + T(-3, 7), q.vp == HAGLE ? 1 : 0}); if (!min && !SpillerSer(q.x, q.y)) spor.push_back({q.x, q.y - 26, 1.1, 1}); Braak(q.x, q.y, d.braak, true);
}
void Verden::Braak(double x, double y, double r, bool skudd)
{
	for (size_t i = 1; i < p.size(); ++i) { Person& q = p[i]; if (!q.Lever() || std::hypot(q.x - x, q.y - y) > r) continue; if (q.slag == Folk::Sivil) { if (q.sinn == Sinn::Rolig) { q.sinn = Sinn::Redd; q.redd = T(6, 12); } } else if (q.sinn != Sinn::Kamp) { if (q.sinn != Sinn::Leter) { q.pause = T(0.3, 0.9); q.harMaal = false; } q.sinn = Sinn::Leter; kjentx = x; kjenty = y; kjentT = tid; q.sikt = std::atan2(y - q.y, x - q.x); } }
	if (skudd && !alarm) Alarm("Shots fired! Someone called the police");
}
void Verden::Alarm(const std::string& h) { if (alarm || hjemme || ferdig) return; alarm = true; alarmT = tid; politiOm = l && l->opp[RADIO] ? 48 : 28; stjerner = 1; Meld(h, 2, 4); lyder.push_back({Lyd::Alarm, 0.8}); }
void Verden::Kuler(double dt)
{
	for (Kule& u : kuler)
	{
		const double f = std::hypot(u.dx, u.dy); double s = std::min(f * dt, u.igjen); const double ex = u.dx / f, ey = u.dy / f;
		while (s > 0 && u.igjen > 0)
		{
			const double n = std::min(5.0, s); u.x += ex * n; u.y += ey * n; s -= n; u.igjen -= n; const uint8_t c = k.SlagVed(u.x, u.y);
			if (c == LAV) u.lav = u.igjen; if (c == GLASS && T(0, 1) < 0.05) { Lyden(Lyd::Glass, u.x, u.y, 0.5); Gnister(u.x, u.y, 5, 0xbfeaf5, 60); }
			if (Kart::Stenger(c)) { Gnister(u.x - ex * 4, u.y - ey * 4, 4, 0xffe0a0, 80); if (T(0, 1) < 0.5) Lyden(Lyd::Vegg, u.x, u.y, 0.35); u.igjen = 0; break; }
			for (size_t i = u.min ? 1 : 0; i < (u.min ? p.size() : 1); ++i) { Person& q = p[i]; if (!q.Lever() || q.borte || std::hypot(q.x - u.x, q.y - 4 - u.y) > 12) continue; if (!u.min && rull > 0.1) continue; if (q.huk && (u.min || oppe <= 0) && u.lav > -900 && u.lav - u.igjen < 60) continue; Treff(q, u); u.igjen = 0; break; }
		}
	}
	kuler.erase(std::remove_if(kuler.begin(), kuler.end(), [](const Kule& u) { return u.igjen <= 0; }), kuler.end());
}
void Verden::Treff(Person& q, const Kule& u)
{
	const double a = std::atan2(u.dy, u.dx); Gnister(u.x, u.y, 5, q.slag == Folk::Spiller ? 0xff8a6a : 0xffffff, 70); if (q.slag == Folk::Spiller)
	{
		double s = u.skade; if (panser > 0) { const double t = std::min(panser, s * 0.65); panser -= t; s -= t; } q.hp -= s; skadet = 0.45; truffetFra = a + PI; rist = std::max(rist, 5.0); Lyden(Lyd::Skadet, q.x, q.y, 0.9); if (bandasjeT > 0) { bandasjeT = 0; Meld("Bandage interrupted", 1, 1.6); }
		if (q.hp <= 0 && !dod) { q.hp = 0; q.sinn = Sinn::Nede; dod = true; ut = 0; Lyden(Lyd::Tap, q.x, q.y); } return;
	}
	if (q.slag == Folk::Sivil)
	{
		q.hp -= u.skade; q.blunk = 0.12; Lyden(Lyd::Treff, q.x, q.y, 0.7); if (q.hp > 0) { q.sinn = Sinn::Flykter; q.harMaal = false; return; }
		q.sinn = Sinn::Nede; ++sivileSkutt; Lyden(Lyd::Nede, q.x, q.y); if (alarm) { politiOm = std::min(politiOm, 10.0); stjerner = std::min(5, stjerner + 1); } Meld("You shot a bystander. The police are in a hurry now", 2, 4); return;
	}
	q.hp -= u.skade; q.blunk = 0.12; q.x += std::cos(a) * (Fri(q.x + std::cos(a) * 3, q.y, false) ? 3 : 0); Lyden(Lyd::Treff, q.x, q.y, 0.7); if (q.sinn != Sinn::Kamp) { q.sinn = Sinn::Kamp; q.reaksjon = 0.5; q.sett = tid; } Kjent();
	if (q.hp <= 0) { q.sinn = Sinn::Nede; q.huk = false; ++nedlagt; Lyden(Lyd::Nede, q.x, q.y); }
}

// ---------------------------------------------------------------- spilleren
void Verden::Legg(const Vare& v)
{
	if (v.navn == "Keycard") { kort = true; Meld("You found the keycard to the vault", 3); return; } if (v.navn == "Bandage") { ++bandasjer; Meld("Bandage", 3, 1.4); return; } if (v.navn == "Ammo") { const int w = l ? l->vaapen : 0; if (Def(w).reserve > 0) { reserve[w] += Def(w).magasin; Meld("Ammo", 3, 1.4); } else Meld("Ammo, but not for your gun", 0, 1.4); return; }
	const double t = static_cast<double>(v.verdi) / v.plass;
	while (Fylt() + v.plass > plass) { int d = -1; double dt = 1e9; for (int i = 0; i < static_cast<int>(sekk.size()); ++i) { const double q = static_cast<double>(sekk[i].verdi) / sekk[i].plass; if (q < dt) { dt = q; d = i; } } if (d < 0 || dt * 1.25 >= t || v.plass > plass) { slippt.push_back({p[0].x + T(-12, 12), p[0].y + T(2, 10), v}); Meld("Bag full: " + v.navn + " left on the ground", 1); return; } slippt.push_back({p[0].x + T(-12, 12), p[0].y + T(2, 10), sekk[static_cast<size_t>(d)]}); sekk.erase(sekk.begin() + d); }
	sekk.push_back(v); sekk.back().funnet = true; sumTatt += v.verdi; if (v.navn == "The Blue Star") diamant = true; Meld("+$" + std::to_string(v.verdi) + "  " + v.navn, 3, 1.6); Lyden(v.navn == "Cash" ? Lyd::Penger : Lyd::Bytte, p[0].x, p[0].y, 0.7);
}
// ---------------------------------------------------------------- kister og lommer
std::vector<Vare>* Verden::Innhold() { if (leter == Bruk::Beholder) return &beholdere[static_cast<size_t>(leterNr)].i; if (leter == Bruk::Kropp) return &p[static_cast<size_t>(leterNr)].lomme; return nullptr; }
std::string Verden::LeterNavn() const
{
	if (leter == Bruk::Kropp) return "Pockets"; if (leter != Bruk::Beholder) return ""; std::string n = k.ting[static_cast<size_t>(beholdere[static_cast<size_t>(leterNr)].ting)].navn; if (n.size() > 2 && n.substr(n.size() - 2) == "_t") n.resize(n.size() - 2);
	static const std::map<std::string, std::string> N_ = {{"kasse_disk", "Register"}, {"bankkasse", "Cash drawer"}, {"kjoleskap", "Fridge"}, {"monter", "Display case"}, {"tver", "Electronics"}, {"safe", "Safe"}, {"bokser", "Deposit boxes"}, {"penger", "Cash cart"}, {"gull", "Gold"}, {"diamant", "The Blue Star"}, {"maleri", "Painting"}, {"pult", "Desk"}, {"skap", "Locker"}, {"kommode", "Drawers"}, {"garderobe", "Wardrobe"}, {"minibank", "ATM"}, {"kasser", "Boxes"}}; const auto i = N_.find(n); return i == N_.end() ? "Shelf" : i->second;
}
void Verden::Aapne(Bruk b, int nr) { leter = b; leterNr = nr; leteT = 0; taPause = 0.12; letGaa = false; p[0].vx = p[0].vy = 0; Lyden(Lyd::Dor, p[0].x, p[0].y, 0.3); }
void Verden::Lukk() { leter = Bruk::Ingen; leterNr = -1; slippE = true; }
bool Verden::Ta(size_t n, bool bytt) // tar en ting fra det som er åpent. bytt: legger igjen det billigste i sekken når den er full
{
	std::vector<Vare>& i = *Innhold(); if (n >= i.size() || !i[n].funnet) return false; const Vare v = i[n]; std::vector<Vare> ny = sekk, ut_; int f = Fylt(); const double t = static_cast<double>(v.verdi) / std::max(1, v.plass);
	while (v.plass && f + v.plass > plass) { if (!bytt) return false; size_t d = 0; double lavest = 1e9; for (size_t m = 0; m < ny.size(); ++m) if (const double q = static_cast<double>(ny[m].verdi) / ny[m].plass; q < lavest) { lavest = q; d = m; } if (ny.empty() || lavest * 1.25 >= t) return false; f -= ny[d].plass; ut_.push_back(ny[d]); ny.erase(ny.begin() + static_cast<long>(d)); }
	i.erase(i.begin() + static_cast<long>(n)); sekk = ny; for (Vare& q : ut_) { q.funnet = q.vraket = true; sumTatt -= q.verdi; i.push_back(q); } Vare w = v; w.vraket = false; Legg(w); return true;
}
void Verden::Let(double dt, const Inn& i)
{
	std::vector<Vare>& v = *Innhold(); if (!i.dx && !i.dy) letGaa = true; if (i.lukk || i.rull || (letGaa && (i.dx || i.dy))) { Lukk(); return; } taPause -= dt;
	const auto neste = std::find_if(v.begin(), v.end(), [](const Vare& q) { return !q.funnet; }); if (neste != v.end()) { if (leteT <= 0) { leteT = leteMaks = 0.45 + std::min(0.6, neste->verdi / 900.0) + (neste->plass > 2 ? 0.2 : 0); Lyden(Lyd::Dirk, p[0].x, p[0].y, 0.25); } if ((leteT -= dt) <= 0) { neste->funnet = true; leteT = 0; Lyden(neste->verdi >= 150 ? Lyd::Penger : Lyd::Klikk, p[0].x, p[0].y, 0.5); } }
	if (i.ta >= 0 && !Ta(static_cast<size_t>(i.ta), false)) { Meld("The bag is full. Click something in it to leave it here", 1, 2.4); lyder.push_back({Lyd::Feil, 0.5}); }
	if (i.leggI >= 0 && i.leggI < static_cast<int>(sekk.size())) { Vare q = sekk[static_cast<size_t>(i.leggI)]; sekk.erase(sekk.begin() + i.leggI); sumTatt -= q.verdi; q.funnet = q.vraket = true; if (q.navn == "The Blue Star") diamant = false; v.push_back(q); lyder.push_back({Lyd::Klikk, 0.5}); }
	if ((i.bruk && taPause <= 0) || i.taAlt) // E tar det som er funnet, i tur og orden
	{
		bool tok = false, alt = std::all_of(v.begin(), v.end(), [](const Vare& q) { return q.funnet; }); for (size_t n = 0; n < v.size() && (!tok || i.taAlt);) { if (v[n].funnet && !v[n].vraket && Ta(n, true)) tok = true; else ++n; } taPause = 0.16;
		if (!tok && alt && !v.empty()) { if (leter == Bruk::Beholder) { Beholder& b = beholdere[static_cast<size_t>(leterNr)]; if (!b.forlatt) { Meld("Nothing better here. Click to swap by hand", 1, 2.4); b.forlatt = true; } } }
	}
	if (!v.empty()) return;
	if (leter == Bruk::Kropp) p[static_cast<size_t>(leterNr)].tomt = true; else { Beholder& b = beholdere[static_cast<size_t>(leterNr)]; std::string& n = k.ting[static_cast<size_t>(b.ting)].navn; b.tom = true; if (n.size() < 2 || n.substr(n.size() - 2) != "_t") n += "_t"; } Lukk();
}
void Verden::Finn()
{
	const Bruk gb = bruk; const int gn = brukNr; bruk = Bruk::Ingen; brukNr = -1; double best = 30; const Person& s = p[0]; const auto Prov = [&](Bruk b, int n, double x, double y, double hb, double d, double ekstra, double t, const std::string& txt) { const double dx = std::max(0.0, std::abs(s.x - x) - hb), dy = s.y < y - d ? y - d - s.y : std::max(0.0, s.y - 6 - y), q = std::hypot(dx, dy) + ekstra - (b == gb && n == gn ? 5 : 0); if (q < best) { best = q; bruk = b; brukNr = n; brukTid = t; brukTekst = txt; } }; const double fort = l && l->opp[DIRK] ? 0.5 : 1;
	if (hjemme) { int n = 0; for (const auto& o : k.linjer) if (o[0] == "H") { static const std::map<std::string, std::string> N_ = {{"vaapen", "Guns and armour"}, {"kart", "Jobs and goals"}, {"benk", "Upgrades"}, {"bil", "Start the job"}}; Prov(Bruk::Stasjon, n++, std::stod(o[2]) * 32, std::stod(o[3]) * 32, o[1] == "bil" ? 92 : 44, 20, 0, 0, N_.at(o[1])); } return; }
	for (int i = 0; i < static_cast<int>(beholdere.size()); ++i) { const Beholder& b = beholdere[static_cast<size_t>(i)]; if (b.tom) continue; const Ting& t = k.ting[static_cast<size_t>(b.ting)]; if (std::abs(t.x - s.x) > 110 || std::abs(t.y - s.y) > 80) continue; const auto f = FOTER.find(t.navn.size() > 2 && t.navn.substr(t.navn.size() - 2) == "_t" ? t.navn.substr(0, t.navn.size() - 2) : t.navn); Prov(Bruk::Beholder, i, t.x, t.y + (f == FOTER.end() && t.navn == "maleri" ? 28 : 0), f == FOTER.end() ? 40 : f->second.b * 4, f == FOTER.end() ? 8 : f->second.d * 8, 8, b.aapnet ? 0.2 : b.tid * (b.tid >= 5 ? fort : 1), b.aapnet ? "Search again" : b.tekst); }
	for (int i = 0; i < static_cast<int>(slippt.size()); ++i) Prov(Bruk::Slippt, i, slippt[static_cast<size_t>(i)].x, slippt[static_cast<size_t>(i)].y, 4, 4, 14, 0.3, "Pick up " + slippt[static_cast<size_t>(i)].v.navn + " ($" + std::to_string(slippt[static_cast<size_t>(i)].v.verdi) + ")");
	for (int i = 0; i < static_cast<int>(k.dorer.size()); ++i) { const Dor& d = k.dorer[static_cast<size_t>(i)]; if (!d.laas || d.aapen) continue; if (d.laas == 3) { if (drill <= 0) Prov(Bruk::Dor, i, d.x, d.y, d.b / 2, 20, 0, kort ? 2.0 : 1.5, kort ? "Open the vault with the keycard" : "Set up the drill (loud, " + std::to_string(l && l->opp[DRILL] ? 20 : 40) + " seconds)"); } else Prov(Bruk::Dor, i, d.x, d.y, d.b / 2, 20, 2, d.laas == 2 && kort ? 0.5 : (d.laas == 2 ? 5 : 3) * fort, d.laas == 2 && kort ? "Unlock with the keycard" : "Pick the lock"); }
	for (int i = 1; i < static_cast<int>(p.size()); ++i) { const Person& q = p[static_cast<size_t>(i)]; if (q.borte) continue; if (q.slag == Folk::Sivil && q.Lever()) { if (!q.tomt && s.framme && std::hypot(q.x - s.x, q.y - s.y) < 62) Prov(Bruk::Ran, i, q.x, q.y, 14, 14, -4, 0.9, "Rob them"); continue; } if (!q.Lever()) { if (!q.tomt) Prov(Bruk::Kropp, i, q.x, q.y, 14, 8, 10, 0.4, "Search the pockets"); } else if (q.sinn != Sinn::Kamp && std::hypot(q.x - s.x, q.y - s.y) < 34 && std::abs(Vinkel(std::atan2(s.y - q.y, s.x - q.x) - q.sikt)) > 1.7) Prov(Bruk::Bakfra, i, q.x, q.y, 8, 8, -8, 0.25, "Knock out from behind"); }
	if (ute) for (int i = 0; i < static_cast<int>(utganger.size()); ++i) { const Utgang& u = utganger[static_cast<size_t>(i)]; Prov(Bruk::Utgang, i, u.x, u.y, u.kum ? 16 : 64, u.kum ? 12 : 32, 4, u.kum ? 3.0 : 1.6, sekk.empty() ? "Leave with nothing" : "Get away with $" + std::to_string(Verdi())); }
}
void Verden::Gjor()
{
	Person& s = p[0]; switch (bruk)
	{
	case Bruk::Beholder:
	{
		Beholder& b = beholdere[static_cast<size_t>(brukNr)]; Ting& t = k.ting[static_cast<size_t>(b.ting)]; if (!b.aapnet) { b.aapnet = true; const std::string n = t.navn; if (n == "minibank" || n == "monter" || n == "diamant") { Lyden(Lyd::Glass, t.x, t.y); Gnister(t.x, t.y, 14, 0xbfeaf5, 90); t.navn += "_t"; } if (b.braak) { Braak(t.x, t.y, 330, false); if (n != "monter" || T(0, 1) < 0.35) Alarm("The alarm is going off"); } if (n == "diamant" || n == "penger" || n == "gull") hvelvTatt = true; }
		Aapne(Bruk::Beholder, brukNr); break;
	}
	case Bruk::Dor: { Dor& d = k.dorer[static_cast<size_t>(brukNr)]; if (d.laas == 3 && !kort) { drill = drillMaks = l && l->opp[DRILL] ? 20 : 40; Meld("The drill is running. Hold your ground", 2, 4); Alarm("The vault alarm is going off"); break; } if (d.laas == 3) { hvelvAapent = true; Lyden(Lyd::Hvelv, d.x, d.y); Meld("The vault is open", 3); } else Lyden(Lyd::Dor, d.x, d.y); d.laas = 0; k.SettDor(d, true); d.t = 1e9; navNy = true; break; }
	case Bruk::Kropp: { Person& q = p[static_cast<size_t>(brukNr)]; if (q.kort) { q.lomme.insert(q.lomme.begin(), {"Keycard", 0, 0}); q.kort = false; } Aapne(Bruk::Kropp, brukNr); break; }
	case Bruk::Ran: { Person& q = p[static_cast<size_t>(brukNr)]; int sum = 0; for (const Vare& v : q.lomme) { sum += v.verdi; Legg(v); } q.lomme.clear(); q.tomt = true; q.sinn = Sinn::Redd; q.redd = T(5, 9); Si(q, N(0, 1) ? "Take it! Just go!" : "That's all I have!", 1.8); Meld("+$" + std::to_string(sum) + "  Robbed", 3, 1.8); break; }
	case Bruk::Slippt: { const Slippt q = slippt[static_cast<size_t>(brukNr)]; if (Fylt() + q.v.plass <= plass) { slippt.erase(slippt.begin() + brukNr); sumTatt -= q.v.verdi; Legg(q.v); } else { Meld("The bag is full", 1); lyder.push_back({Lyd::Feil, 0.6}); } break; }
	case Bruk::Bakfra: { Person& q = p[static_cast<size_t>(brukNr)]; q.sinn = Sinn::Nede; ++nedlagt; Lyden(Lyd::Nede, q.x, q.y, 0.6); break; }
	case Bruk::Utgang: ferdig = true; Lyden(Lyd::Seier, s.x, s.y); break;
	default: break;
	}
}
void Verden::Spiller_(double dt, const Inn& inn)
{
	Inn i = inn; const bool aapent = leter != Bruk::Ingen; if (aapent) { i.skyt = i.trykk = i.rop = i.rull = i.bruk = i.hylster = false; i.dx = i.dy = 0; i.velg = -1; }
	Person& s = p[0]; const Vaapen& d = Def(s.vp); if (!aapent) s.sikt = std::atan2(i.sy + 26 - s.y, i.sx - s.x); rullPause -= dt; s.nesteSkudd -= dt; oppe -= dt; hylsterT -= dt; ropPause -= dt;
	if (i.hylster && !hjemme) { s.framme = !s.framme; hylsterT = 0.25; laderT = 0; lyder.push_back({Lyd::Klikk, 0.5}); }
	if (i.velg >= 0 && !hjemme) { int n = 0; const int v0 = s.vp; const bool f0 = s.framme; for (int v = 0; v < RIFLE; ++v) if (med[v] && n++ == i.velg && s.vp != v) { mag[s.vp] = s.mag; s.vp = v; laderT = 0; hylsterT = 0.25; lyder.push_back({Lyd::Klikk, 0.5}); } if (i.velg < n) { s.framme = !(f0 && v0 == s.vp); if (v0 == s.vp) { hylsterT = 0.25; laderT = 0; lyder.push_back({Lyd::Klikk, 0.5}); } } } // samme tall en gang til gjemmer våpenet
	if (rull > 0) { rull -= dt; Gaa(s, rullx, rully, 330, dt); s.huk = false; }
	else
	{
		s.huk = i.huk; if (i.rull && rullPause <= 0 && !hjemme) { rullx = i.dx; rully = i.dy; if (!rullx && !rully) { rullx = std::cos(s.sikt); rully = std::sin(s.sikt); } rull = 0.32; rullPause = 1.0; bandasjeT = 0; laderT = 0; Lyden(Lyd::Rull, s.x, s.y, 0.5); }
		double f = i.huk ? HUKFART : GAA; f *= 1 - 0.18 * Fylt() / plass; if (bandasjeT > 0) f *= 0.5; if (s.nesteSkudd > 0) f *= 0.85; if (bruktT > 0) f = 0; Gaa(s, i.dx, i.dy, f, dt);
	}
	if (s.steg > 40) { s.steg = 0; if (!s.huk) { Lyden(Lyd::Steg, s.x, s.y, 0.25); for (size_t n = 1; n < p.size(); ++n) { Person& q = p[n]; if (q.Lever() && q.Fiende() && q.sinn == Sinn::Rolig && std::hypot(q.x - s.x, q.y - s.y) < 74 && Kriminell()) { q.sinn = Sinn::Mistenker; q.venter = 1.4; q.sikt = std::atan2(s.y - q.y, s.x - q.x); } } } }
	if (hjemme) { s.framme = false; Finn(); return; }
	// lade, bandasje og skyte
	const auto Lad = [&] { const int r = reserve[s.vp]; if (laderT <= 0 && s.mag < d.magasin && r != 0) { laderT = d.lading; Lyden(Lyd::Lad, s.x, s.y, 0.6); } }; if (i.lad) { s.framme = true; Lad(); }
	if (laderT > 0 && (laderT -= dt) <= 0) { const int n = reserve[s.vp] < 0 ? d.magasin - s.mag : std::min(d.magasin - s.mag, reserve[s.vp]); s.mag += n; if (reserve[s.vp] > 0) reserve[s.vp] -= n; laderT = 0; }
	if (i.bandasje && bandasjeT <= 0) { if (bandasjer > 0 && s.hp < s.maks - 3) { bandasjeT = 1.5; Lyden(Lyd::Bandasje, s.x, s.y, 0.6); } else lyder.push_back({Lyd::Feil, 0.4}); } if (bandasjeT > 0 && (bandasjeT -= dt) <= 0) { --bandasjer; s.hp = std::min(s.maks, s.hp + 50); }
	if ((d.automat ? i.skyt : i.trykk) && rull <= 0 && bruktT <= 0 && s.nesteSkudd <= 0 && laderT <= 0)
	{
		if (!s.framme) { s.framme = true; hylsterT = 0.22; } else if (hylsterT <= 0) { if (s.mag > 0) { --s.mag; s.nesteSkudd = d.takt; oppe = 0.35; bandasjeT = 0; const double fart = std::hypot(s.vx, s.vy); Skyt(s, s.sikt, (d.hagl > 1 ? 0 : d.spredning) * (1 + fart / 130) * (s.huk ? 0.6 : 1)); rist = std::max(rist, s.vp == HAGLE ? 5.0 : 2.2); Kjent(); if (!s.mag) Lad(); } else { Lyden(Lyd::Tomt, s.x, s.y, 0.6); s.nesteSkudd = 0.25; Lad(); if (!reserve[s.vp]) Meld("Out of ammo. Press 1 for the pistol", 1); } }
	}
	if (i.rop && ropPause <= 0) { ropPause = 1.2; static const char* R[3] = {"Hands up!", "Nobody moves!", "Stay down!"}; Si(s, R[N(0, 2)], 1.4); Lyden(Lyd::Rop, s.x, s.y, 0.8); s.framme = true; for (size_t n = 1; n < p.size(); ++n) { Person& q = p[n]; if (q.slag == Folk::Sivil && q.sinn != Sinn::Nede && std::hypot(q.x - s.x, q.y - s.y) < 300 && k.FriSikt(s.x, s.y - 4, q.x, q.y - 4)) { q.sinn = Sinn::Redd; q.redd = 25; q.melder = 0; } } Braak(s.x, s.y, 170, false); }
	// E: må holdes inne
	if (aapent) { Let(dt, inn); return; } if (!i.bruk) slippE = false; if (slippE) i.bruk = false;
	const Bruk b0 = bruk; const int n0 = brukNr; if (bruktT <= 0) Finn(); if (i.bruk && bruk != Bruk::Ingen && b0 == bruk && n0 == brukNr && rull <= 0) { if (bruktT <= 0) { bruktMaks = brukTid; if (bruk == Bruk::Beholder && beholdere[static_cast<size_t>(brukNr)].tid >= 5) Lyden(Lyd::Dirk, s.x, s.y, 0.6); } const double f = bruktT; bruktT += dt; if (static_cast<int>(f / 0.8) != static_cast<int>(bruktT / 0.8)) Lyden(Lyd::Dirk, s.x, s.y, 0.4); if (bruktT >= bruktMaks) { Gjor(); bruktT = 0; if (leter == Bruk::Ingen) bruk = Bruk::Ingen; } } else bruktT = 0;
}

// ---------------------------------------------------------------- fiendene
bool Verden::Dekning(Person& q, double& x, double& y)
{
	const Person& s = p[0]; const double ideal = q.vp == HAGLE ? 120 : q.vp == RIFLE ? 250 : 210; double best = -1e9; for (int i = 0; i < 16; ++i) { const double a = T(-PI, PI), r = T(30, 150), X = q.x + std::cos(a) * r, Y = q.y + std::sin(a) * r; if (!Fri(X, Y, false)) continue; bool rett = true; for (int n = 1; n < 8 && rett; ++n) rett = Fri(q.x + (X - q.x) * n / 8, q.y + (Y - q.y) * n / 8, false); if (!rett) continue; const double d = std::hypot(X - s.x, Y - s.y); double v = T(0, 1) - std::abs(d - ideal) / 70; if (k.FriSikt(X, Y - 4, s.x, s.y - 4)) v += 2; const double ex = (s.x - X) / d, ey = (s.y - Y) / d; for (int n = 8; n <= 24; n += 8) if (k.SlagVed(X + ex * n, Y - 3 + ey * n) == LAV) { v += 2.5; break; } for (size_t n = 1; n < p.size(); ++n) if (&p[n] != &q && p[n].Lever() && p[n].Fiende() && std::hypot(p[n].x - X, p[n].y - Y) < 44) v -= 2; if (v > best) { best = v; x = X; y = Y; } } return best > -1e8;
}
void Verden::Kamp(Person& q, double dt, double avst)
{
	const Person& s = p[0]; const double fart = q.slag == Folk::Swat ? 88 : q.slag == Folk::Politi ? 98 : 92; const double mot = std::atan2(s.y - q.y, s.x - q.x), snu = 7 * dt; q.framme = true;
	if (q.saaNaa)
	{
		if (tid - q.sett > 1.2) { q.reaksjon = (q.slag == Folk::Swat ? 0.42 : q.slag == Folk::Politi ? 0.52 : 0.62) * T(0.9, 1.25); q.saa = 0; q.salve = 0; if (q.sierT <= 0 && T(0, 1) < 0.6) { static const char* R[5] = {"Drop it!", "Freeze!", "There!", "On the ground!", "I see them!"}; Si(q, R[N(0, 4)], 1.3); } } q.sett = tid; q.saa += dt; Kjent(); q.sikt += std::clamp(Vinkel(mot - q.sikt), -snu, snu);
	}
	if (q.lader > 0) { q.lader -= dt; q.huk = true; if (q.lader <= 0) { q.mag = q.vp == HAGLE ? 2 : q.vp == RIFLE ? 20 : 10; q.huk = false; } else if (q.harMaal) Folg(q, fart * 0.9, dt); return; }
	if (q.mag <= 0) { q.lader = q.vp == HAGLE ? 2.4 : 2; q.salve = 0; Lyden(Lyd::Lad, q.x, q.y, 0.5); double x, y; if (Dekning(q, x, y)) { q.sti = {{x, y}}; q.stiI = 0; q.harMaal = true; } return; }
	if (q.saaNaa && (std::abs(s.x - q.x) > 450 || std::abs(s.y - q.y) > 255)) { q.salve = 0; q.huk = false; Mot(q, s.x, s.y, 0.6); Folg(q, fart, dt); return; } // skyter aldri fra utenfor skjermen, men kommer nærmere
	if (q.saaNaa)
	{
		if (q.reaksjon > 0) { q.reaksjon -= dt; q.huk = false; return; }
		if (q.salve > 0) { q.huk = false; if ((q.nesteSkudd -= dt) <= 0) { double feil = q.slag == Folk::Swat ? 0.045 : q.slag == Folk::Politi ? 0.06 : 0.075; feil += 0.12 * std::exp(-q.saa * 0.9) + std::hypot(s.vx, s.vy) / 132 * 0.045 + (rull > 0 ? 0.2 : 0) + (avst < 90 ? -0.02 : 0); Skyt(q, mot + T(-1, 1) * feil, 0); --q.mag; --q.salve; q.nesteSkudd = q.vp == RIFLE ? 0.13 : T(0.26, 0.36); if (!q.salve || q.mag <= 0) { q.salve = 0; q.pause = T(0.9, 1.7); double x, y; if (Dekning(q, x, y)) { q.sti = {{x, y}}; q.stiI = 0; q.harMaal = true; } } } return; }
		if (q.pause > 0) { q.pause -= dt; if (q.harMaal && !Folg(q, fart, dt)) q.huk = false; else q.huk = true; return; }
		if (skyttere < 3) { q.salve = q.vp == RIFLE ? 4 : q.vp == HAGLE ? 1 : N(2, 3); q.nesteSkudd = 0.16; q.huk = false; ++skyttere; } else q.pause = T(0.3, 0.7); return;
	}
	q.salve = 0; q.huk = false; if (tid - q.sett < 0.7) return;
	double x = kjentx, y = kjenty; if (q.rolle % 3 && std::hypot(q.x - x, q.y - y) > 170) { const double a = std::atan2(q.y - y, q.x - x) + (q.rolle % 3 == 1 ? 1.2 : -1.2), X = x + std::cos(a) * 130, Y = y + std::sin(a) * 130; if (Fri(X, Y) && k.FriSikt(X, Y - 4, x, y - 4)) { x = X; y = Y; } }
	Mot(q, x, y, 0.9); const bool fram = Folg(q, fart, dt); if (std::hypot(q.vx, q.vy) > 5) { const double v = std::atan2(q.vy, q.vx); q.sikt += std::clamp(Vinkel(v - q.sikt), -snu, snu); } if (fram || std::hypot(q.x - kjentx, q.y - kjenty) < 40) { q.sinn = Sinn::Leter; q.pause = T(0.6, 1.6); q.harMaal = false; }
}
void Verden::Tenk(Person& q, double dt)
{
	const Person& s = p[0]; const double d = std::hypot(s.x - q.x, s.y - q.y); const bool krim = Kriminell(), kamp = q.sinn == Sinn::Kamp; const double syn = kamp || alarm ? 560 : s.huk ? 270 : 430; q.saaNaa = !dod && Ser(q, s.x, s.y, kamp ? 2.4 : q.sinn == Sinn::Leter ? 1.35 : 1.05, syn);
	if (q.saaNaa && krim) { const double r = (alarm || s.framme ? 2.4 : 0.75) * std::clamp(1.5 - d / 420, 0.35, 1.5) * (s.huk ? 0.6 : 1); q.opp = std::min(1.0, q.opp + r * dt); } else q.opp = std::max(0.0, q.opp - 0.22 * dt);
	if (!kamp && q.opp >= 1) { q.sinn = Sinn::Kamp; q.sett = tid - 9; q.framme = true; q.melder = 3.5; Lyden(Lyd::Radio, q.x, q.y, 0.7); } if (kamp && !alarm && (q.melder -= dt) <= 0) Alarm(q.slag == Folk::Eier ? "The owner called the police" : "A guard called the police");
	const double snu = 4 * dt; const auto Snu = [&](double v) { q.sikt += std::clamp(Vinkel(v - q.sikt), -snu, snu); }; const auto Gang = [&] { if (std::hypot(q.vx, q.vy) > 5) Snu(std::atan2(q.vy, q.vx)); };
	switch (q.sinn)
	{
	case Sinn::Rolig: q.huk = false; if (q.opp > 0.3) { q.sinn = Sinn::Mistenker; q.venter = 1.6; if (!s.framme && q.advart < tid) { Si(q, q.slag == Folk::Eier ? "Hey! Get out of there!" : "Hey! Staff only!", 2); q.advart = tid + 6; } break; } if (q.venter > 0) { q.venter -= dt; Snu(q.y > 0 ? std::sin(tid * 0.7 + q.runde[0].first) * 1.1 + PI / 2 : 0); break; } if (q.runde.empty()) break; if (!q.harMaal) { q.rundeI = (q.rundeI + 1) % q.runde.size(); Mot(q, q.runde[q.rundeI].first, q.runde[q.rundeI].second, 99); } if (q.harMaal && Folg(q, 46, dt)) { q.harMaal = false; q.venter = T(1.5, 3.5); } Gang(); break;
	case Sinn::Mistenker: if (q.saaNaa) { Snu(std::atan2(s.y - q.y, s.x - q.x)); q.venter = 1.5; } else if ((q.venter -= dt) <= 0) { q.sinn = Sinn::Rolig; q.harMaal = false; } if (q.opp < 0.05 && q.saaNaa && !krim) { q.sinn = Sinn::Rolig; q.harMaal = false; } break;
	case Sinn::Leter: q.framme = true; q.huk = false; if (q.pause > 0) { q.pause -= dt; Snu(q.sikt + std::sin(tid * 2 + q.rolle) * 1.2); break; } if (!alarm && tid - kjentT > 16) { q.sinn = Sinn::Rolig; q.framme = false; q.harMaal = false; break; } if (!q.harMaal) { const double vent = std::min(260.0, 40 + (tid - kjentT) * 9); for (int i = 0; i < 6; ++i) { const double a = T(-PI, PI), r = T(0.2, 1) * vent, x = kjentx + std::cos(a) * r, y = kjenty + std::sin(a) * r; if (Fri(x, y)) { Mot(q, x, y, 99); break; } } } if (q.harMaal && Folg(q, q.slag == Folk::Swat ? 74 : 82, dt)) { q.harMaal = false; q.pause = T(0.8, 2); } Gang(); break;
	case Sinn::Kamp: Kamp(q, dt, d); break;
	default: break;
	}
}
void Verden::Sivil(Person& q, double dt)
{
	const Person& s = p[0]; const double d = std::hypot(s.x - q.x, s.y - q.y); const bool ser = Ser(q, s.x, s.y, 1.5, 340), farlig = ser && (s.framme || (alarm && s.framme)), rart = ser && Kriminell();
	switch (q.sinn)
	{
	case Sinn::Rolig: if (farlig) { q.sinn = Sinn::Redd; q.redd = T(7, 11); if (d < 200) Si(q, N(0, 1) ? "Please, no!" : "Oh no...", 1.6); } else if (rart && q.ansatt && !alarm) { q.melder += dt; if (q.melder > 0.8 && q.advart < tid) { Si(q, "You can't be back here!", 1.8); q.advart = tid + 5; } if (q.melder > 4.5) Alarm("The clerk pressed the silent alarm"); } break;
	case Sinn::Redd: q.redd -= farlig && d < 220 ? dt * 0.3 : dt; q.sikt = std::atan2(s.y - q.y, s.x - q.x); if (q.redd <= 0) { if (q.ansatt) { if (!alarm) Alarm("The clerk pressed the silent alarm"); q.redd = 10; } else { q.sinn = Sinn::Flykter; q.harMaal = false; } } break;
	case Sinn::Flykter: if (!q.harMaal) { const double x = N(0, 1) ? 40 : k.B() - 40, y = N(0, 1) ? 27.4 * 32 : 54.8 * 32; for (Dor& u : k.dorer) if (!u.aapen && !u.laas && std::hypot(u.x - q.x, u.y - q.y) < 44) { k.SettDor(u, true); u.t = 2.5; } Mot(q, x, y, 99); } if (q.harMaal) { for (Dor& u : k.dorer) if (!u.aapen && !u.laas && std::abs(u.x - q.x) < u.b / 2 + 8 && std::abs(u.y - 10 - q.y) < 30) { k.SettDor(u, true); u.t = 2.5; } if (Folg(q, 112, dt)) { q.harMaal = false; if (!alarm) Alarm("A witness called the police"); if (q.vis < 0.05 || q.x < 80 || q.x > k.B() - 80) q.borte = true; } } if (std::hypot(q.vx, q.vy) > 5) q.sikt = std::atan2(q.vy, q.vx); break;
	default: break;
	}
}
void Verden::Bilen(bool swat, int folk)
{
	Bil b; b.bilde = swat ? "swatbil" : "politibil"; b.swat = swat; b.folk = folk; double y[2] = {31.8 * 32, 59.2 * 32}; b.y = std::abs(y[0] - p[0].y) < std::abs(y[1] - p[0].y) ? y[0] : y[1]; b.retning = p[0].x > k.B() / 2.0 ? 1 : -1; if (N(0, 3) == 0) b.retning = -b.retning; b.x = b.retning > 0 ? -80 : k.B() + 80; b.v = 300;
	double m = std::clamp(p[0].x - b.retning * T(210, 330), 120.0, k.B() - 120.0); for (int n = 0; n < 30; ++n) { bool fri = std::abs(m - p[0].x) > 170 || std::abs(b.y - p[0].y) > 150; for (const Bil& o : biler) if (std::abs(o.y - b.y) < 20 && std::abs((o.staar ? o.x : o.maal) - m) < 150) fri = false; if (fri) break; m -= b.retning * 40; if (m < 100 || m > k.B() - 100) { m = T(120, k.B() - 120); } } b.maal = m; for (const Bil& o : biler) if (o.staar && std::abs(o.y - b.y) < 20 && (b.retning > 0 ? o.x < m : o.x > m)) { b.retning = -b.retning; b.x = b.retning > 0 ? -80 : k.B() + 80; break; }
	biler.push_back(b); Lyden(Lyd::Sirene, p[0].x, p[0].y, 0.55);
}
void Verden::Politi(double dt)
{
	if (alarm && !ferdig) { int ute = 0; for (const Person& q : p) if (q.Lever() && (q.slag == Folk::Politi || q.slag == Folk::Swat)) ++ute; politiOm -= dt; if (politiOm <= 0 && ute < 8) { if (bolge < 3) Bilen(false, bolge == 2 ? 3 : 2); else Bilen(true, bolge > 5 ? 3 : 2); ++bolge; stjerner = std::min(5, 1 + bolge); politiOm = bolge < 3 ? 36 : 42; if (bolge == 1) Meld("Police are here", 2); if (bolge == 4) Meld("SWAT is here. Time to leave", 2, 4); } }
	for (Bil& b : biler) if (!b.staar)
	{
		const double igjen = (b.maal - b.x) * b.retning; double f = std::min(300.0, 40 + igjen * 1.6); const bool foran = std::abs(p[0].y - 12 - b.y) < 40 && (p[0].x - b.x) * b.retning > 0 && (p[0].x - b.x) * b.retning < 170; if (foran) f = std::min(f, 60.0); b.v += std::clamp(f - b.v, -600 * dt, 300 * dt); b.x += b.v * b.retning * dt;
		if (igjen < 3 || (foran && (p[0].x - b.x) * b.retning < 110))
		{
			b.staar = true; Lyden(Lyd::Dor, b.x, b.y, 0.7); const int x0 = static_cast<int>(b.x) / CELLE - 8, y0 = static_cast<int>(b.y) / CELLE - 4; for (int j = 0; j < 4; ++j) for (int i = 0; i < 16; ++i) if (k.Inne(x0 + i, y0 + j) && k.Slag(x0 + i, y0 + j) == FRI) k.slag[static_cast<size_t>(y0 + j) * k.cb + x0 + i] = LAV;
			for (Person& q : p) if (!Fri(q.x, q.y, false)) for (int n = 1; n < 12; ++n) { if (Fri(q.x, q.y + n * 6, false)) { q.y += n * 6; break; } if (Fri(q.x, q.y - n * 6, false)) { q.y -= n * 6; break; } } navNy = true; const double side = p[0].y > b.y ? -44 : 16;
			for (int i = 0; i < b.folk; ++i) { Person q; q.slag = b.swat ? Folk::Swat : Folk::Politi; q.bilde = b.swat ? "swat" : N(0, 1) ? "politi" : "politib"; q.vp = b.swat ? (i == 1 && b.folk > 2 ? HAGLE : RIFLE) : PISTOL; q.mag = q.vp == RIFLE ? 20 : q.vp == HAGLE ? 2 : 10; q.hp = q.maks = b.swat ? 115 : 72; q.x = b.x - 34 + i * 30; q.y = b.y + side; if (!Fri(q.x, q.y, false)) q.y = b.y + (side < 0 ? 16 : -44); q.sinn = Sinn::Kamp; q.framme = true; q.sett = tid - 5; q.rolle = i + bolge; q.opp = 1; q.lomme.push_back({"Ammo", 0, 0}); if (N(0, 2) == 0) q.lomme.push_back({"Bandage", 0, 0}); q.sikt = std::atan2(p[0].y - q.y, p[0].x - q.x); p.push_back(q); }
		}
	}
}

// ---------------------------------------------------------------- ett steg
void Verden::Tikk(double dt, const Inn& i)
{
	tid += dt; stier = 0; if (!utganger.empty() && std::hypot(p[0].x - utganger[0].x, p[0].y - utganger[0].y) > 170) ute = true; // man kan ikke dra før man har vært noe sted
	 skadet = std::max(0.0, skadet - dt); rist = std::max(0.0, rist - 18 * dt); beskjedT -= dt; if (ferdig) { ut += dt; return; } if (dod) ut += dt;
	if (const int r = k.RomVed(p[0].x, p[0].y - 4); r != rom && k.SlagVed(p[0].x, p[0].y - 4) != DOR) rom = r; for (int r = 1; r < 256; ++r) romSer[r] = std::clamp(romSer[r] + (r == rom && l && l->rom ? 5 : -5) * dt, 0.0, 1.0); if (rom) sett[rom] = true; if (dod) { leter = Bruk::Ingen; p[0].falt += dt; }
	if (!dod) Spiller_(dt, i); if (ferdig) return; if (navNy) Navkart(); skyttere = 0; for (const Person& q : p) if (q.salve > 0 && q.Lever()) ++skyttere;
	for (size_t n = 1; n < p.size(); ++n)
	{
		Person& q = p[n]; q.blunk -= dt; q.sierT -= dt; if (q.borte) { q.vis = 0; continue; } const bool ser = SpillerSer(q.x, q.y); q.vis = std::clamp(q.vis + (ser ? 9 : -5) * dt, 0.0, 1.0); if (!q.Lever()) { q.falt += dt; continue; } q.vx = q.vy = 0; if (q.slag == Folk::Sivil) Sivil(q, dt); else Tenk(q, dt);
		if (q.steg > 34) { q.steg = 0; if (!ser && q.sinn != Sinn::Rolig && std::hypot(q.x - p[0].x, q.y - p[0].y) < 250) { spor.push_back({q.x, q.y - 8, 0.7, 0}); Lyden(Lyd::Steg, q.x, q.y, 0.3); } }
		for (size_t m = 1; m < n; ++m) if (p[m].Lever() && !p[m].borte) { const double dx = q.x - p[m].x, dy = q.y - p[m].y, d = std::hypot(dx, dy); if (d < 17 && d > 0.01) { const double f = (17 - d) * 4 * dt; if (Fri(q.x + dx / d * f, q.y + dy / d * f, false)) { q.x += dx / d * f; q.y += dy / d * f; } } }
	}
	p[0].sierT -= dt; Kuler(dt); Politi(dt);
	if (drill > 0) { const double f = drill; drill -= dt; if (static_cast<int>(f / 1.6) != static_cast<int>(drill / 1.6)) for (const Dor& d : k.dorer) if (d.laas == 3) { Lyden(Lyd::Drill, d.x, d.y, 0.7); Gnister(d.x, d.y + 4, 5, 0xffd070, 70); } if (drill <= 0) for (Dor& d : k.dorer) if (d.laas == 3) { d.laas = 0; k.SettDor(d, true); d.t = 1e9; hvelvAapent = true; navNy = true; Lyden(Lyd::Hvelv, d.x, d.y); Meld("The vault is open", 3); } }
	for (Dor& d : k.dorer) if (d.aapen && d.t < 1e8) { bool opptatt = false; for (const Person& q : p) if (!q.borte && std::abs(q.x - d.x) < d.b / 2.0 + 8 && q.y > d.y - 26 && q.y < d.y + 14) opptatt = true; if (opptatt) d.t = 1.6; else if ((d.t -= dt) <= 0) k.SettDor(d, false); }
	for (Gnist& g : gnister) { g.t -= dt; g.x += g.vx * dt; g.y += g.vy * dt; g.z = std::max(0.0, g.z + g.vz * dt); g.vz -= 380 * dt; } gnister.erase(std::remove_if(gnister.begin(), gnister.end(), [](const Gnist& g) { return g.t <= 0; }), gnister.end()); for (Spor& s : spor) s.t -= dt; spor.erase(std::remove_if(spor.begin(), spor.end(), [](const Spor& s) { return s.t <= 0; }), spor.end()); for (Glimt& g : glimt) g.t -= dt; glimt.erase(std::remove_if(glimt.begin(), glimt.end(), [](const Glimt& g) { return g.t <= 0; }), glimt.end());
}
}
