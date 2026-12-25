#include "Gaard.h"

#include <algorithm>
#include <cmath>
#include <queue>
#include <sstream>

namespace gaard
{
namespace
{
const Avlingsdata AVL[AVLINGER] = {{"Carrot", 10, 1, 1, 2.4}, {"Potato", 11, 2, 3, 4.6}, {"Cabbage", 72, 1, 1, 8.0}};
const Kjopsdata KJOP[KJOPENE] = {
	{"Carrot seeds", "Quick and cheap", 4, 1}, {"Potato seeds", "Two or three from every plant", 10, 2}, {"Big watering can", "Waters 3 x 3 and holds 36", 60, 3}, {"Repair the henhouse", "Two hens move in", 120, 4}, {"Hen", "Lays eggs when there is hay", 45, 4},
	{"Cabbage seeds", "Slow, and worth the wait", 24, 5}, {"Wide hoe", "Digs three tiles at once", 110, 5}, {"Hire Wren", "Waters or harvests. 30 a day", 150, 6}, {"Sprinkler", "Waters 5 x 5 all by itself", 130, 7}, {"Golden watering can", "Waters 5 x 5 and holds 60", 700, 8}};
const Nivaadata NIV[NIVAAER] = {{0, "Carrots", Kjop::FroGulrot}, {40, "Potatoes", Kjop::FroPotet}, {130, "Big watering can", Kjop::StorKanne}, {280, "Henhouse", Kjop::Honsehus}, {600, "Cabbages and a wide hoe", Kjop::FroKaal}, {1100, "A helping hand", Kjop::Hjelper}, {2000, "Sprinklers", Kjop::Spreder}, {3600, "Golden watering can", Kjop::Gullkanne}, {6500, "Finest farm in the valley", Kjop::Gullkanne}};
constexpr double ROM = 0.27, FART = 4.7, HJELPERFART = 2.7; constexpr int LONN = 30, MAKSHONS = 6, KURV = 14;
}
const char* const HONENAVN[] = {"Button", "Pickle", "Marmalade", "Dot", "Waffles", "Clover", "Biscuit", "Tuppence"}; const int HONENAVNENE = 8;
const char* const PRAT[] = {"Grow, little ones!", "Drink up, dear.", "You look taller today.", "Who's a good cabbage?", "No slouching!", "I hummed to this one.", "Roots down, chin up.", "Oh, hello worm."}; const int PRATENE = 8;

const Avlingsdata& Avlingen(int a) { return AVL[a]; }
int Pris(int v) { return v == EGG ? 14 : AVL[v].pris; }
const Kjopsdata& Kjopet(Kjop k) { return KJOP[static_cast<int>(k)]; }
const Nivaadata& Nivaaet(int n) { return NIV[std::clamp(n, 1, NIVAAER) - 1]; }

double Gaard::Tilf() { terning ^= terning << 13; terning ^= terning >> 17; terning ^= terning << 5; return (terning & 0xffffffu) / 16777216.0; }

bool Gaard::Ny(const std::string& kart, unsigned f)
{
	*this = Gaard(); terning = f ? f : 1u; std::istringstream s(kart); if (!(s >> B >> H) || B < 10 || H < 10 || B > 200 || H > 200) return false; ruter.assign(static_cast<size_t>(B) * H, {});
	for (int y = 0; y < H; ++y) { std::string r; s >> r; if (static_cast<int>(r.size()) != B) return false; for (int x = 0; x < B; ++x) { Rute& q = R_(x, y); q.ting = r[x]; if (r[x] == 'c') { q.ting = '.'; q.jord = true; q.avling = GULROT; q.vekst = static_cast<float>(AVL[0].timer); } } }
	std::string n; double x, y; while (s >> n >> x >> y)
	{
		if (n[0] != '@') { const bool l = n[0] == '/'; pynt.push_back({l ? n.substr(1) : n, x, y, l}); continue; }
		if (n == "@dor") { dorX = x; dorY = y; } else if (n == "@bod") { bodX = x; bodY = y; } else if (n == "@bronn") { bronnX = x; bronnY = y; } else if (n == "@kasse") { kasseX = x; kasseY = y; } else if (n == "@trau") { trauX = x; trauY = y; } else if (n == "@hons") { honsX = x; honsY = y; }
		else if (n == "@gaard") { gx0 = static_cast<int>(x); gy0 = static_cast<int>(y); } else if (n == "@gaard2") { gx1 = static_cast<int>(x); gy1 = static_cast<int>(y); } else if (n == "@grind") grindX = static_cast<int>(x);
	}
	px = dorX; py = dorY + 0.5; fro[GULROT] = 6; return dorX > 0 && bodX > 0 && gx1 > gx0;
}

bool Gaard::Sperret(int x, int y) const { if (!Inne(x, y)) return true; const char t = R(x, y).ting; return t == '#' || t == '~' || t == 's' || t == 't' || t == 'S'; }
bool Gaard::Naar(double x, double y, double r) const { return std::hypot(x - px, y - py) <= r; }
bool Gaard::Vann(int x, int y) const { return Inne(x, y) && (R(x, y).ting == '~' || (std::abs(x + 0.5 - bronnX) < 1.6 && y + 0.5 > bronnY - 2.6 && y < bronnY)); }
int Gaard::Stadium(const Rute& r) const { if (r.avling < 0) return 0; const double d = r.vekst / AVL[r.avling].timer; return Moden(r) ? 5 : d > 0.66 ? 4 : d > 0.36 ? 3 : d > 0.1 ? 2 : 1; }
bool Gaard::Sprer(int x, int y) const { for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) if (Inne(x + i, y + j) && R(x + i, y + j).ting == 'S') return true; return false; }
int Gaard::Nivaa() const { int n = 1; while (n < NIVAAER && tjent >= NIV[n].krav) ++n; return n; }
int Gaard::Verdi() const { int n = 0; for (int v = 0; v < VARER; ++v) n += (sekk[v] + kasse[v]) * Pris(v); return n; }
bool Gaard::Kjopt(Kjop k) const { switch (k) { case Kjop::StorKanne: return storKanne; case Kjop::BredHakke: return bredHakke; case Kjop::Honsehus: return honsehus; case Kjop::Hjelper: return hjelper.ansatt; case Kjop::Gullkanne: return gullkanne; case Kjop::Hone: return static_cast<int>(hons.size()) >= MAKSHONS; default: return false; } }
int Gaard::Maks(Kjop k) const { return k == Kjop::Hone ? MAKSHONS : 0; }

void Gaard::Gaa(double dx, double dy, double s)
{
	const double l = std::hypot(dx, dy); if (l < 1e-6) return; const Rute& her = R(static_cast<int>(px), static_cast<int>(py)); const double f = FART * (her.ting == 'w' ? 0.75 : 1.0) * s / l;
	const auto fri = [&](double x, double y) { for (const double i : {-ROM, ROM}) for (const double j : {-ROM * 0.7, ROM * 0.7}) if (Sperret(static_cast<int>(std::floor(x + i)), static_cast<int>(std::floor(y + j)))) return false; return true; };
	const bool fast = !fri(px, py); // står spilleren alt inne i noe, slipper den ut igjen
	const auto prov = [&](double x, double y) { if (!fast && !fri(x, y)) return false; px = std::clamp(x, 1.0, B - 1.0); py = std::clamp(y, 1.0, H - 1.0); return true; };
	const bool x = dx == 0.0 || prov(px + dx * f, py), y = dy == 0.0 || prov(px, py + dy * f);
	// glir rundt hjørner når veien rett fram er stengt av en kant
	if (!x && dy == 0.0) { const double m = std::floor(py) + 0.5 - py; if (std::abs(m) > 0.02 && !Sperret(static_cast<int>(std::floor(px + (dx > 0 ? 0.8 : -0.8))), static_cast<int>(py))) prov(px, py + (m > 0 ? 1 : -1) * std::min(std::abs(m), f * l * 0.7)); }
	if (!y && dx == 0.0) { const double m = std::floor(px) + 0.5 - px; if (std::abs(m) > 0.02 && !Sperret(static_cast<int>(px), static_cast<int>(std::floor(py + (dy > 0 ? 0.8 : -0.8))))) prov(px + (m > 0 ? 1 : -1) * std::min(std::abs(m), f * l * 0.7), py); }
}

void Gaard::Inntekt(int n) { penger += n; tjent += n; dagTjent += n; while (sett < Nivaa()) Si(Skjer::Nivaa, px, py, ++sett); }

void Gaard::Host(int x, int y, Mengde& til)
{
	Rute& r = R_(x, y); const int a = r.avling; const Avlingsdata& d = AVL[a]; int n = d.minst + static_cast<int>(Tilf() * (d.mest - d.minst + 1)); if (Tilf() < 0.07) n *= 2; // en og annen blir uvanlig fin
	r.avling = INGEN; r.vekst = 0; til[a] += n; Si(Skjer::Host, x + 0.5, y + 0.5, a, n);
}

Svar Gaard::Bruk(Valg v, int x, int y)
{
	if (ventetid > 0.0) return Svar::Vent; if (!Inne(x, y)) return Svar::Ingenting; Rute& r = R_(x, y); const double mx = x + 0.5, my = y + 0.5;
	const bool vannet = Vann(x, y); if (!Naar(mx, my, vannet ? 3.0 : REKKE)) { const bool noe = Moden(r) || vannet || (v == Valg::Hakke ? r.ting != '#' && r.ting != ':' && r.ting != 'h' && r.ting != 'S' && !r.jord : v == Valg::Ljaa ? r.ting == 'w' : r.jord); return noe ? Svar::Langt : Svar::Ingenting; }
	if (vannet) { if (vann >= Kannerom()) return Svar::Ingenting; vann = Kannerom(); ventetid = 0.45; Si(Skjer::Fylt, mx, my); return Svar::Ja; }
	if (Moden(r)) { Host(x, y, sekk); ventetid = 0.14; return Svar::Ja; }
	const auto rundt = [&](int n, auto&& f) { bool noe = false; for (int j = -n; j <= n; ++j) for (int i = -n; i <= n; ++i) if (Inne(x + i, y + j)) noe |= f(R_(x + i, y + j), x + i, y + j); return noe; };
	switch (v)
	{
	case Valg::Hakke:
	{
		if (r.ting == 's' || r.ting == 't')
		{
			const int liv = r.ting == 's' ? 3 : 4; ventetid = 0.34; if (++r.slag < liv) { Si(Skjer::Truffet, mx, my, r.ting); return Svar::Ja; }
			const int m = r.ting == 's' ? 1 + static_cast<int>(Tilf() * 3) : 3 + static_cast<int>(Tilf() * 4); Si(Skjer::Knust, mx, my, r.ting, m); r.ting = '.'; r.slag = 0; penger += m; return Svar::Ja; // folk har mistet småpenger under stein og stubber
		}
		const auto hakk = [&](Rute& q, int i, int j) { if ((q.ting != '.' && q.ting != 'w') || q.jord) return false; q.ting = '.'; q.jord = true; q.fukt = 0; Si(Skjer::Hakket, i + 0.5, j + 0.5); return true; };
		bool noe = hakk(r, x, y); if (bredHakke) { const bool ned = std::abs(mx - px) < std::abs(my - py); for (const int d : {-1, 1}) { const int i = x + (ned ? d : 0), j = y + (ned ? 0 : d); if (Inne(i, j)) noe |= hakk(R_(i, j), i, j); } }
		if (!noe) return Svar::Ingenting; ventetid = 0.3; return Svar::Ja;
	}
	case Valg::Kanne:
	{
		if (!r.jord) return Svar::Ingenting; if (vann <= 0) return Svar::TomKanne; const int n = gullkanne ? 2 : storKanne ? 1 : 0;
		// planter først, så det ikke går til tom jord når det er lite igjen
		bool noe = false; for (const bool plante : {true, false}) noe |= rundt(n, [&](Rute& q, int i, int j) { if (!q.jord || (q.avling >= 0) != plante || Moden(q) || q.fukt > FUKT * 0.8 || vann <= 0) return false; if (!plante && (i != x || j != y)) return false; q.fukt = static_cast<float>(FUKT); --vann; Si(Skjer::Vannet, i + 0.5, j + 0.5); return true; });
		if (!noe) return Svar::Ingenting; ventetid = 0.3; return Svar::Ja;
	}
	case Valg::Ljaa: if (!rundt(1, [&](Rute& q, int i, int j) { if (q.ting != 'w') return false; q.ting = '.'; ++hoy; Si(Skjer::Slatt, i + 0.5, j + 0.5); return true; })) return Svar::Ingenting; ventetid = 0.36; return Svar::Ja;
	case Valg::FroGulrot: case Valg::FroPotet: case Valg::FroKaal: { const int a = static_cast<int>(v) - static_cast<int>(Valg::FroGulrot); if (!r.jord || r.avling >= 0) return Svar::Ingenting; if (fro[a] <= 0) return Svar::TomPose; --fro[a]; r.avling = static_cast<signed char>(a); r.vekst = 0; ventetid = 0.12; Si(Skjer::Sadd, mx, my, a); return Svar::Ja; }
	case Valg::Spreder: if (r.ting != '.' || r.avling >= 0 || (static_cast<int>(px) == x && static_cast<int>(py) == y)) return Svar::Ingenting; if (spredere <= 0) return Svar::TomPose; --spredere; r.ting = 'S'; ventetid = 0.3; Si(Skjer::Satt, mx, my); return Svar::Ja;
	default: return Svar::Ingenting;
	}
}
Svar Gaard::TaOpp(int x, int y) { if (!Inne(x, y) || R(x, y).ting != 'S') return Svar::Ingenting; if (!Naar(x + 0.5, y + 0.5)) return Svar::Langt; R_(x, y).ting = '.'; ++spredere; Si(Skjer::Tatt, x + 0.5, y + 0.5); return Svar::Ja; }

bool Gaard::Klapp(int n) { if (n < 0 || n >= static_cast<int>(hons.size()) || !Naar(hons[n].x, hons[n].y)) return false; Hone& h = hons[n]; h.vent = 1.2; h.gaar = false; const bool ny = !h.klappet; if (ny) { h.klappet = true; h.humor = std::min(1.0, h.humor + 0.3); } Si(Skjer::Klappet, h.x, h.y, n, ny); return true; }
bool Gaard::Mat() { if (!honsehus || !Naar(trauX, trauY, 2.8) || hoy <= 0 || trau >= 24) return false; const int n = std::min(hoy, 24 - trau); hoy -= n; trau += n; Si(Skjer::Matet, trauX, trauY, INGEN, n); return true; }

bool Gaard::KanKjope(Kjop k) const { const Kjopsdata& d = Kjopet(k); return Nivaa() >= d.nivaa && penger >= d.pris && !Kjopt(k) && (k != Kjop::Hone || honsehus) && (k != Kjop::Gullkanne || storKanne); }
void Gaard::NyHone() { Hone h; h.navn = static_cast<int>(hons.size()) % HONENAVNENE; h.farge = static_cast<int>(hons.size()) % 3; h.x = h.tx = honsX + 0.6 + hons.size() * 0.4; h.y = h.ty = honsY + 1.0; h.egg = 1.6 + Tilf(); hons.push_back(h); }
bool Gaard::Kjop_(Kjop k, int antall)
{
	bool noe = false; for (; antall > 0 && KanKjope(k); --antall)
	{
		noe = true; penger -= Kjopet(k).pris; switch (k)
		{
		case Kjop::FroGulrot: ++fro[0]; break; case Kjop::FroPotet: ++fro[1]; break; case Kjop::FroKaal: ++fro[2]; break;
		case Kjop::StorKanne: storKanne = true; vann = Kannerom(); break; case Kjop::Gullkanne: gullkanne = true; vann = Kannerom(); break; case Kjop::BredHakke: bredHakke = true; break;
		case Kjop::Honsehus: honsehus = true; trau = std::max(trau, 8); NyHone(); NyHone(); break; case Kjop::Hone: NyHone(); break; case Kjop::Spreder: ++spredere; break;
		case Kjop::Hjelper: hjelper = Hjelper(); hjelper.ansatt = true; hjelper.jobb = Jobb::Vanne; hjelper.x = bodX - 2.5; hjelper.y = bodY + 1.2; break; default: break;
		}
	}
	if (noe) Si(Skjer::Kjopt, px, py, static_cast<int>(k)); return noe;
}
int Gaard::Selg(int v) { const int n = sekk[v] + kasse[v], m = n * Pris(v); if (!n) return 0; sekk[v] = kasse[v] = 0; dagSolgt[v] += n; solgtIAlt[v] += n; Si(Skjer::Solgt, bodX, bodY, v, m); Inntekt(m); return m; }
int Gaard::SelgAlt() { int m = 0; for (int v = 0; v < VARER; ++v) m += Selg(v); return m; }

void Gaard::Voks(double timer, bool natt)
{
	for (int y = 0; y < H; ++y) for (int x = 0; x < B; ++x) if (R(x, y).ting == 'S') for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) if (Inne(x + i, y + j) && R(x + i, y + j).jord) { Rute& q = R_(x + i, y + j); q.fukt = std::max(q.fukt, natt ? static_cast<float>(timer) : 1.0f); }
	for (Rute& r : ruter) if (r.fukt > 0) { const float t = std::min(r.fukt, static_cast<float>(timer)); if (r.avling >= 0) r.vekst = std::min(r.vekst + t, static_cast<float>(AVL[r.avling].timer)); r.fukt -= t; }
}

void Gaard::Tikk(double s)
{
	const double t = s / SEKUNDER; spilt += s; tid += t; ventetid = std::max(0.0, ventetid - s); Voks(t, false); if (honsehus) TikkHons(s, t); if (hjelper.ansatt) TikkHjelper(s);
	for (size_t i = 0; i < egg.size();) if (Naar(egg[i].x, egg[i].y, 0.95)) { ++sekk[EGG]; Si(Skjer::Plukket, egg[i].x, egg[i].y, EGG, 1); egg.erase(egg.begin() + i); } else ++i;
	if (tid >= NATT) { Si(Skjer::Trett, px, py); Sov(); }
}

void Gaard::TikkHons(double s, double timer)
{
	const bool natt = tid > 20.5; const double x0 = gx0 + 1.4, x1 = gx1 - 0.4, y0 = honsY + 0.5, y1 = gy1 - 0.3;
	for (Hone& h : hons)
	{
		if ((h.vent -= s) <= 0.0)
		{
			const double dx = h.tx - h.x, dy = h.ty - h.y, l = std::hypot(dx, dy); h.gaar = l > 0.08;
			if (h.gaar) { const double f = std::min(l, 1.1 * s); h.x += dx / l * f; h.y += dy / l * f; if (std::abs(dx) > 0.05) h.venstre = dx < 0; }
			else { h.vent = natt ? 20.0 : 0.8 + Tilf() * 3.5; h.tx = natt ? honsX + 0.2 + Tilf() * 2.0 : x0 + Tilf() * (x1 - x0); h.ty = natt ? y0 + Tilf() * 0.5 : y0 + Tilf() * (y1 - y0); }
		}
		if (trau <= 0) { h.humor = std::max(0.0, h.humor - timer * 0.04); continue; } if (natt) continue;
		if ((h.egg -= timer * (0.7 + 0.6 * h.humor)) <= 0.0) { h.egg = 3.2; --trau; egg.push_back({h.x - (h.venstre ? -0.3 : 0.3), h.y + 0.05}); Si(Skjer::Lagt, h.x, h.y); }
	}
}

bool Gaard::Finn(int fra, const std::vector<char>& mal, std::vector<int>& sti) const
{
	sti.clear(); std::vector<int> fr(ruter.size(), -2); std::queue<int> k; k.push(fra); fr[fra] = -1;
	while (!k.empty())
	{
		const int n = k.front(); k.pop(); if (mal[n]) { for (int m = n; m != fra && m >= 0; m = fr[m]) sti.push_back(m); return true; } // siste rute først
		const int x = n % B, y = n / B; static const int DX[4] = {1, 0, -1, 0}, DY[4] = {0, 1, 0, -1}; for (int d = 0; d < 4; ++d) { const int i = x + DX[d], j = y + DY[d]; if (Inne(i, j) && !Sperret(i, j) && fr[j * B + i] == -2) { fr[j * B + i] = n; k.push(j * B + i); } }
	}
	return false;
}

void Gaard::TikkHjelper(double s)
{
	Hjelper& h = hjelper; h.prat = std::max(0.0, h.prat - s); h.gaar = false; const int her = std::clamp(static_cast<int>(h.y), 0, H - 1) * B + std::clamp(static_cast<int>(h.x), 0, B - 1); const Jobb jobb = h.betalt && tid < 21.0 ? h.jobb : Jobb::Hvile;
	const auto trenger = [&](int n) { const Rute& r = ruter[n]; return jobb == Jobb::Vanne ? r.avling >= 0 && !Moden(r) && r.fukt < 0.6f && !Sprer(n % B, n / B) : jobb == Jobb::Hoste ? Moden(r) : false; };
	if (h.vent > 0.0) { h.vent -= s; return; }
	if (h.arbeid > 0.0)
	{
		if ((h.arbeid -= s) > 0.0) return; const int n = h.maal; h.maal = INGEN; if (n < 0 || !trenger(n)) return; Rute& r = ruter[n]; const int x = n % B, y = n / B;
		if (jobb == Jobb::Vanne) { r.fukt = static_cast<float>(FUKT); Si(Skjer::Vannet, x + 0.5, y + 0.5, INGEN, 1); if (Tilf() < 0.09) { h.ord = static_cast<int>(Tilf() * PRATENE); h.prat = 2.6; h.vent = 1.5; r.vekst = std::min(r.vekst + 0.5f, static_cast<float>(AVL[r.avling].timer)); Si(Skjer::Prat, h.x, h.y, h.ord); } } // Wren stopper for å prate, men plantene liker det
		else Host(x, y, h.baerer); return;
	}
	if (!h.sti.empty())
	{
		const int n = h.sti.back(); if (Sperret(n % B, n / B)) { h.sti.clear(); h.maal = INGEN; return; } const double dx = n % B + 0.5 - h.x, dy = n / B + 0.62 - h.y, l = std::hypot(dx, dy), f = HJELPERFART * (jobb == Jobb::Hvile ? 0.55 : 1.0) * s; h.gaar = true; if (std::abs(dx) > 0.1) h.venstre = dx < 0; h.blikk = dy < -0.1 && std::abs(dy) > std::abs(dx) ? -1.0 : 1.0;
		if (l <= f) { h.x += dx; h.y += dy; h.sti.pop_back(); } else { h.x += dx / l * f; h.y += dy / l * f; } if (!h.sti.empty()) return;
		if (h.lever) { int m = 0; for (int v = 0; v < VARER; ++v) { kasse[v] += h.baerer[v]; m += h.baerer[v]; h.baerer[v] = 0; } h.lever = false; Si(Skjer::Kasse, kasseX, kasseY, INGEN, m); } else if (h.maal >= 0) h.arbeid = 0.5; return;
	}
	std::vector<char> mal(ruter.size(), 0); bool noe = false; int baerer = 0; for (const int n : h.baerer) baerer += n; h.lever = false;
	if (baerer < KURV) for (int n = 0; n < static_cast<int>(ruter.size()); ++n) if (trenger(n)) mal[n] = 1, noe = true;
	if (noe) { if (Finn(her, mal, h.sti)) { h.maal = h.sti.empty() ? her : h.sti.front(); if (h.sti.empty()) h.arbeid = 0.5; return; } h.sti.clear(); }
	std::fill(mal.begin(), mal.end(), static_cast<char>(0)); if (baerer > 0) { mal[static_cast<int>(kasseY + 1.0) * B + static_cast<int>(kasseX)] = 1; h.lever = Finn(her, mal, h.sti); if (h.lever && h.sti.empty()) h.sti.push_back(her); return; }
	h.vent = 1.0 + Tilf() * 3.0; if (Tilf() < 0.6) { const int x = std::clamp(static_cast<int>(h.x + (Tilf() - 0.5) * 8), 5, 27), y = std::clamp(static_cast<int>(h.y + (Tilf() - 0.5) * 6), 12, 24); if (!Sperret(x, y)) { mal[y * B + x] = 1; Finn(her, mal, h.sti); } }
}

void Gaard::Sov()
{
	sist = {dag, dagTjent, 0, dagSolgt}; dagTjent = 0; dagSolgt = {}; Voks(4.0, true); tid = MORGEN; ++dag; vann = Kannerom(); px = dorX; py = dorY + 0.5;
	for (Hone& h : hons) { if (trau > 0) { --trau; egg.push_back({h.x + 0.3, h.y + 0.05}); } h.humor = std::clamp(h.humor - (h.klappet ? 0.05 : 0.15), 0.0, 1.0); h.klappet = false; h.vent = Tilf() * 2.0; }
	if (hjelper.ansatt) { hjelper.betalt = penger >= LONN; if (hjelper.betalt) { penger -= LONN; sist.lonn = LONN; } hjelper.vent = 0; hjelper.sti.clear(); hjelper.maal = INGEN; hjelper.arbeid = 0; hjelper.x = bodX - 2.5; hjelper.y = bodY + 1.2; for (int v = 0; v < VARER; ++v) { kasse[v] += hjelper.baerer[v]; hjelper.baerer[v] = 0; } }
	// ugresset kommer sakte tilbake der ingen har hakket, så det alltid finnes høy
	for (int y = 13; y < H - 1; ++y) for (int x = 1; x < B - 1; ++x) { Rute& r = R_(x, y); if (r.ting != '.' || r.jord) continue; int n = 0; for (const auto& [i, j] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) n += R(x + i, y + j).ting == 'w'; if (Tilf() < 0.01 + 0.07 * n) r.ting = 'w'; }
	Si(Skjer::Morgen, px, py, INGEN, dag);
}

std::string Gaard::Lagre() const
{
	std::ostringstream s; s.precision(9); s << "gaarden 1 " << B << ' ' << H << '\n' << penger << ' ' << tjent << ' ' << dag << ' ' << hoy << ' ' << trau << ' ' << vann << ' ' << sett << ' ' << spredere << ' ' << tid << ' ' << px << ' ' << py << ' ' << spilt << ' ' << terning << ' ' << dagTjent << '\n';
	s << storKanne << ' ' << gullkanne << ' ' << bredHakke << ' ' << honsehus << '\n'; for (const auto* m : {&sekk, &kasse, &solgtIAlt, &dagSolgt, &hjelper.baerer}) { for (const int n : *m) s << n << ' '; s << '\n'; } for (const int n : fro) s << n << ' '; s << '\n';
	s << hjelper.ansatt << ' ' << hjelper.betalt << ' ' << hjelper.x << ' ' << hjelper.y << ' ' << static_cast<int>(hjelper.jobb) << '\n' << hons.size() << '\n'; for (const Hone& h : hons) s << h.x << ' ' << h.y << ' ' << h.egg << ' ' << h.humor << ' ' << h.navn << ' ' << h.farge << ' ' << h.klappet << '\n'; s << egg.size() << '\n'; for (const Egg& e : egg) s << e.x << ' ' << e.y << '\n';
	for (int y = 0; y < H; ++y) { for (int x = 0; x < B; ++x) s << R(x, y).ting; s << '\n'; } int n = 0; for (const Rute& r : ruter) n += r.jord || r.slag; s << n << '\n';
	for (int i = 0; i < static_cast<int>(ruter.size()); ++i) if (const Rute& r = ruter[i]; r.jord || r.slag) s << i << ' ' << r.jord << ' ' << static_cast<int>(r.avling) << ' ' << static_cast<int>(r.slag) << ' ' << r.vekst << ' ' << r.fukt << '\n'; s << "slutt\n"; return s.str();
}

bool Gaard::Last(const std::string& kart, const std::string& t)
{
	Gaard g; if (!g.Ny(kart)) return false; std::istringstream s(t); std::string o; int u = 0, b = 0, h = 0, n = 0, j = 0; if (!(s >> o >> u >> b >> h) || o != "gaarden" || u != 1 || b != g.B || h != g.H) return false;
	s >> g.penger >> g.tjent >> g.dag >> g.hoy >> g.trau >> g.vann >> g.sett >> g.spredere >> g.tid >> g.px >> g.py >> g.spilt >> g.terning >> g.dagTjent >> g.storKanne >> g.gullkanne >> g.bredHakke >> g.honsehus;
	for (auto* m : {&g.sekk, &g.kasse, &g.solgtIAlt, &g.dagSolgt, &g.hjelper.baerer}) for (int& q : *m) s >> q; for (int& q : g.fro) s >> q; s >> g.hjelper.ansatt >> g.hjelper.betalt >> g.hjelper.x >> g.hjelper.y >> j >> n; if (!s || n < 0 || n > 99 || j < 0 || j > 2) return false; g.hjelper.jobb = static_cast<Jobb>(j);
	for (int i = 0; i < n; ++i) { Hone q; s >> q.x >> q.y >> q.egg >> q.humor >> q.navn >> q.farge >> q.klappet; if (q.navn < 0 || q.navn >= HONENAVNENE || q.farge < 0 || q.farge > 2) return false; q.tx = q.x; q.ty = q.y; g.hons.push_back(q); } s >> n; if (!s || n < 0 || n > 9999) return false; for (int i = 0; i < n; ++i) { Egg e; s >> e.x >> e.y; g.egg.push_back(e); }
	for (int y = 0; y < h; ++y) { std::string r; s >> r; if (static_cast<int>(r.size()) != b) return false; for (int x = 0; x < b; ++x) { g.R_(x, y) = Rute(); g.R_(x, y).ting = r[x]; } } s >> n; if (!s || n < 0 || n > b * h) return false;
	for (int i = 0; i < n; ++i) { int k = 0, a = 0, sl = 0; bool jo = false; float v = 0, f = 0; s >> k >> jo >> a >> sl >> v >> f; if (!s || k < 0 || k >= b * h || a < -1 || a >= AVLINGER) return false; Rute& r = g.ruter[k]; r.jord = jo; r.avling = static_cast<signed char>(a); r.slag = static_cast<signed char>(sl); r.vekst = v; r.fukt = f; }
	s >> o; if (o != "slutt" || g.px < 1 || g.py < 1 || g.px > b || g.py > h || !g.terning) return false; *this = std::move(g); return true;
}
}
