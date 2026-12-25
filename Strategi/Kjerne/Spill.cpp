#include "Spill.h"

#include <algorithm>
#include <cmath>

namespace front
{
namespace
{
constexpr double SKALA[5] = {0.25, 0.5, 1.0, 2.0, 3.0}; // skjermpiksler per kartpiksel
constexpr double TIMER[6] = {0, 5, 12, 28, 70, 160};   // timer i spillet per sekund
const uint32_t PLANF[6] = {0xffe14d, 0x5ff2f0, 0xff7ad9, 0xb6ff5c, 0xffa04a, 0xc8a2ff};
const char* FORESLAG[6] = {"NOR", "DEU", "BRA", "JPN", "EGY", "USA"}; const char* VANSKE[6] = {"Hard", "Medium", "Easy", "Medium", "Medium", "Easy"};
}

bool Spill::Les(const std::string& verden, const std::vector<uint8_t> (&k)[3], const std::vector<uint8_t>& fl)
{
	if (!v.Les(verden) || fl.size() < 4) return false; const size_t n = v.l.size(), en = 20 * 14 * 3 + 40 * 28 * 3; if (fl.size() != 4 + n * en + 128 * 192 / 8) return false; flagg.assign(fl.begin() + 4, fl.end()); Lerret::SettSkrift(&flagg[n * en]);
	for (int i = 0; i < 3; ++i) if (!kart.Les(i, k[i], v)) return false; v.Start(0, 7); kart.Farger(v); for (int i = 0; i < static_cast<int>(n); ++i) kart.koe.push_back(i); while (!kart.koe.empty()) kart.Navn(v); v.nyEier.clear(); v.endret = false; kart.LagLite(v);
	Gaatil(2750, 1000, 0); return true;
}

void Spill::Nytt(int land)
{
	v.Start(land, static_cast<unsigned>(tid * 1000) * 2654435761u + 17); modus = Modus::Spill; pause = true; fart = 3; meny = false; tegner = 0; valgt.clear(); fokus = -1; meldinger.clear(); fanfarer.clear(); glimt.clear(); plass.clear(); const Provins& h = v.p[v.l[land].hovedstad]; Gaatil(h.x, h.y, 2); lyder.push_back(Lyd::Bygg);
	Meld("Click a neighbouring country to declare war", GULL, 0); Meld("Select divisions and press Z to draw a front line", GULL, 0);
}

// ------------------------------------------------ kamera
void Spill::Gaatil(double x, double y, int z) { kx = x; ky = y; trinn = z; zoommaal = SKALA[z]; zoom = zoommaal; }
void Spill::TilKart(int x, int y, double& X, double& Y) const { X = kx + (x - u.b * 0.5) / zoom; Y = ky + (y - u.h * 0.5) / zoom; }
void Spill::Skjerm(double X, double Y, int& x, int& y) const { double d = X - kx; d -= v.B * std::floor(d / v.B + 0.5); x = static_cast<int>(std::lround(d * zoom + u.b * 0.5)); y = static_cast<int>(std::lround((Y - ky) * zoom + u.h * 0.5)); }
void Spill::Zoom(int d)
{
	const int n = std::clamp(trinn + d, 0, 4); if (n == trinn) return; trinn = n; zoommaal = SKALA[n];
}
void Spill::Hjul(int d) { if (!meny) Zoom(d > 0 ? 1 : -1); }

const Spill::Knapp* Spill::Under() const { for (size_t i = knapper.size(); i-- > 0;) { const Knapp& k = knapper[i]; if (mx >= k.x && my >= k.y && mx < k.x + k.b && my < k.y + k.h) return &k; } return nullptr; }
bool Spill::OverFelt() const { for (const Felt& f : felter) if (mx >= f.x && my >= f.y && mx < f.x + f.b && my < f.y + f.h) return true; return Under() != nullptr; }
bool Spill::Sted(Knp h, int nr, int& x, int& y) const { for (const Knapp& k : knapper) if (k.hva == h && (nr < 0 || k.nr == nr) && k.paa) { x = k.x + k.b / 2; y = k.y + k.h / 2; return true; } return false; }

void Spill::Klag(const std::string& t) { lyder.push_back(Lyd::Feil); Meld(t, VOND, 0); }
void Spill::Meld(const std::string& t, uint32_t f, int prov, int fl) { if (!meldinger.empty() && meldinger.back().t == t && meldinger.back().alder < 3) { meldinger.back().alder = 0; return; } meldinger.push_back({t, f, 0, prov, fl}); if (meldinger.size() > 6) meldinger.erase(meldinger.begin()); }
std::string Spill::Tall(double n) const { const int k = static_cast<int>(std::floor(n + 0.001)); if (k >= 10000) return std::to_string(k / 1000) + "k"; std::string s = std::to_string(k); if (k >= 1000) s.insert(s.size() - 3, ","); return s; }

// ------------------------------------------------ hvert bilde
void Spill::Tikk(double dt)
{
	tid += dt; hinttid += dt; const double gammel = zoom; zoom += (zoommaal - zoom) * (1 - std::exp(-dt * 16)); if (std::abs(zoom - zoommaal) < zoommaal * 0.01) zoom = zoommaal;
	if (zoom != gammel) { kx += (mx - u.b * 0.5) * (1 / gammel - 1 / zoom); ky += (my - u.h * 0.5) * (1 / gammel - 1 / zoom); } // punktet under musa står stille
	if (!meny)
	{
		double fx = taster[1] - taster[0], fy = taster[3] - taster[2]; if (inne && (!nede || tegner) && !midt) { if (mx <= 1) fx = -1; if (mx >= u.b - 2) fx = 1; if (my <= 1) fy = -1; if (my >= u.h - 2) fy = 1; }
		kx += fx * dt * 520 / zoom; ky += fy * dt * 520 / zoom;
	}
	kx -= v.B * std::floor(kx / v.B); const double halv = u.h * 0.5 / zoom; ky = halv * 2 >= v.H + 60 / zoom ? v.H * 0.5 : std::clamp(ky, halv - 30 / zoom, v.H - halv + 30 / zoom); if (zoom == zoommaal) { kx = std::round(kx * zoom) / zoom; ky = std::round(ky * zoom) / zoom; }
	if (modus == Modus::Spill && !pause && !meny && v.l[v.spiller].lever)
	{
		rest += std::min(dt, 0.1) * TIMER[fart]; int n = 0; while (rest >= 1 && n++ < 30) { rest -= 1; v.Time(); if (v.timer % (24 * 15) == 0) vilLagre = true; Hendelser(); if (pause) { rest = 0; break; } } if (rest > 2) rest = 0;
	}
	valgt.erase(std::remove_if(valgt.begin(), valgt.end(), [&](int id) { return !v.Finn(id); }), valgt.end());
	if (fokus >= 0 && !v.l[fokus].lever) fokus = -1;
	if (v.endret) { v.endret = false; kartgammelt = true; kart.LagLite(v); } for (int a : v.nyEier) if (std::find(kart.koe.begin(), kart.koe.end(), a) == kart.koe.end()) kart.koe.push_back(a); v.nyEier.clear(); for (int i = 0; i < 3; ++i) kart.Navn(v);
	for (Melding& m : meldinger) m.alder += dt; meldinger.erase(std::remove_if(meldinger.begin(), meldinger.end(), [](const Melding& m) { return m.alder > 7; }), meldinger.end());
	if (!fanfarer.empty() && (fanfarer[0].alder += dt) > 3.6) fanfarer.erase(fanfarer.begin()); for (Brukket& g : glimt) g.alder += dt; glimt.erase(std::remove_if(glimt.begin(), glimt.end(), [](const Brukket& g) { return g.alder > 0.9; }), glimt.end());
	if (nede && tegner) Strekpunkt(); if (valgt.empty() || modus != Modus::Spill) tegner = 0;
	if (nede && !drar && std::abs(mx - nx) + std::abs(my - ny) > 5) drar = true; if (midt) { kx = dx - mx / zoom; ky = dy - my / zoom; }
}

void Spill::Hendelser()
{
	const std::vector<Hendelse> alle = std::move(v.hendelser); v.hendelser.clear(); const int s = v.spiller; const auto N = [&](int a) { return v.l[a].navn; }; const auto Viktig = [&](int a, int b) { return v.l[a].fabrikker >= 9 || v.l[b].fabrikker >= 9 || v.Krig(a, s) || v.Krig(b, s) || v.Nabo(s, a) || v.Nabo(s, b); };
	for (const Hendelse& h : alle) switch (h.hva)
	{
	case Skjer::Krig: if (h.b == s) { Meld(N(h.a) + " has declared war on you!", ROD, v.p[v.l[h.a].hovedstad].hav ? 0 : v.l[h.a].hovedstad, h.a); fanfarer.push_back({"WAR", N(h.a) + " attacks you", h.a, 0, false}); lyder.push_back(Lyd::Krig); pause = true; } else if (h.a != s && Viktig(h.a, h.b)) Meld(N(h.a) + " attacks " + N(h.b), SVAK, v.l[h.b].hovedstad, h.a); break;
	case Skjer::Blandet: if (Viktig(h.a, h.b)) Meld(N(h.a) + " joins " + N(h.prov) + (h.b == s ? " against you" : ""), h.b == s ? VOND : SVAK, v.l[h.a].hovedstad, h.a); break;
	case Skjer::Tatt: if (h.a == s) { glimt.push_back({h.prov, 0}); lyder.push_back(Lyd::Tatt); if (!v.p[h.prov].by.empty() && v.p[h.prov].verdi >= 2) Meld("You captured " + v.p[h.prov].by, GOD, h.prov, h.b); } else if (h.b == s) { lyder.push_back(Lyd::Tap); if (!v.p[h.prov].by.empty()) Meld(N(h.a) + " took " + v.p[h.prov].by, VOND, h.prov, h.a); } break;
	case Skjer::Kapitulerte: if (h.b == s) { fanfarer.push_back({"VICTORY", N(h.a) + " has surrendered", h.a, 0, true}); lyder.push_back(Lyd::Seier); } if (h.b == s || Viktig(h.a, h.b)) Meld(N(h.a) + " surrendered to " + (h.b == s ? "you" : N(h.b)), h.b == s ? GOD : SVAK, h.prov, h.a); break;
	case Skjer::Trent: Meld(h.b ? "New tank division ready" : "New infantry division ready", KREM, h.prov); lyder.push_back(Lyd::Trent); break;
	case Skjer::Slag: lyder.push_back(Lyd::Slag); if (h.b == s) Meld(N(h.a) + " attacks " + (v.p[h.prov].by.empty() ? v.p[h.prov].navn : v.p[h.prov].by), VOND, h.prov, h.a); break;
	case Skjer::Knust: if (h.a == s) { Meld("A division was destroyed", VOND, h.prov); lyder.push_back(Lyd::Tap); } else if (v.Krig(h.a, s)) Meld("Enemy division destroyed", GOD, h.prov, h.a); break;
	case Skjer::Fred: if (h.a == s || h.b == s) { fanfarer.push_back({"PEACE", "You keep what you hold", h.a == s ? h.b : h.a, 0, true}); lyder.push_back(Lyd::Seier); } break;
	case Skjer::Maal: { fanfarer.push_back({"GOAL REACHED", "+" + std::to_string(h.b) + " equipment", s, 0, true}); lyder.push_back(Lyd::Seier); break; }
	case Skjer::Tapt: lyder.push_back(Lyd::Tap); pause = true; fokus = -1; valgt.clear(); break;
	case Skjer::PlanFerdig: fanfarer.push_back({"LINE REACHED", "Your troops hold the new front", h.a, 0, true}); lyder.push_back(Lyd::Seier); Meld("The attack on " + N(h.a) + " reached its line", GOD, h.prov, h.a); break;
	case Skjer::PlanBort: Meld("The plan against " + N(h.a) + " is over", KREM, 0, h.a); break;
	case Skjer::Fabrikk: lyder.push_back(Lyd::Bygg); break;
	default: break;
	}
	if (fanfarer.size() > 3) fanfarer.erase(fanfarer.begin() + 1);
}

// ------------------------------------------------ mus og taster
void Spill::Trykk(int k, bool ned)
{
	if (k == 2) { midt = ned && !meny; dx = kx + mx / zoom; dy = ky + my / zoom; return; }
	if (ned) { if (const Knapp* q = Under()) { if (k == 0) Trykket(Knapp(*q)); return; } if (meny || OverFelt()) return; if (tegner && k == 1) { tegner = 0; nede = false; strek.clear(); return; } if (k == 0) { nede = true; strek.clear(); drar = false; nx = mx; ny = my; } else if (modus == Modus::Spill) Ordren(); return; }
	if (k != 0 || !nede) return; nede = false; if (tegner) { Strekpunkt(); drar = false; StrekFerdig(); return; } if (!drar) { Klikk(); return; } drar = false; if (modus != Modus::Spill) return;
	if (!skift) valgt.clear(); const int x0 = std::min(mx, nx), x1 = std::max(mx, nx), y0 = std::min(my, ny), y1 = std::max(my, ny);
	for (const Divisjon& q : v.d) if (q.land == v.spiller) { const auto i = plass.find(q.id); if (i == plass.end()) continue; int x, y; Skjerm(i->second.first, i->second.second, x, y); if (x >= x0 - 4 && x <= x1 + 4 && y >= y0 - 2 && y <= y1 + 12 && std::find(valgt.begin(), valgt.end(), q.id) == valgt.end()) valgt.push_back(q.id); }
	if (!valgt.empty()) { fokus = -1; lyder.push_back(Lyd::Klikk); }
}
int Spill::Enhet(int x, int y) const { int best = 0; double b = 13; for (const Divisjon& q : v.d) { if (q.land != v.spiller) continue; const auto i = plass.find(q.id); if (i == plass.end()) continue; int X, Y; Skjerm(i->second.first, i->second.second, X, Y); const double d = std::hypot(X - x, (Y - 7 - y) * 0.9); if (d < b) { b = d; best = q.id; } } return best; }

void Spill::Klikk()
{
	double X, Y; TilKart(mx, my, X, Y); const int i = kart.Provinsen(X, Y); const bool dobbelt = tid - sisttrykk < 0.32; sisttrykk = tid;
	if (modus == Modus::Velg) { if (i > 0 && i <= v.landprov) { fokus = v.p[i].eier; lyder.push_back(Lyd::Klikk); } return; }
	if (const int e = Enhet(mx, my)) // alle i samme provins velges sammen, dobbeltklikk tar alle på skjermen
	{
		if (!skift) valgt.clear(); const int prov = v.Finn(e)->prov; for (const Divisjon& q : v.d) if (q.land == v.spiller && (dobbelt ? plass.count(q.id) > 0 : q.prov == prov) && std::find(valgt.begin(), valgt.end(), q.id) == valgt.end()) valgt.push_back(q.id); fokus = -1; lyder.push_back(Lyd::Klikk); return;
	}
	if (!skift) valgt.clear(); fokus = i > 0 && i <= v.landprov ? v.p[i].kontroll : -1; if (fokus >= 0) lyder.push_back(Lyd::Klikk);
}

void Spill::Ordren()
{
	if (valgt.empty()) { Klag("Select divisions first"); return; } double X, Y; TilKart(mx, my, X, Y); const int i = kart.Provinsen(X, Y); if (i <= 0) return; if (!v.KanInn(v.spiller, i)) { fokus = v.p[i].kontroll; Klag("You are at peace with " + v.l[v.p[i].kontroll].navn); return; }
	int ok = 0; for (int id : valgt) if (Divisjon* q = v.Finn(id)) { q->ordre = Ordre::Ingen; ok += v.Flytt(*q, i); } if (ok) lyder.push_back(Lyd::Ordre); else Klag("No way there"); v.RyddPlaner();
}
void Spill::Gi(Ordre o) { for (int id : valgt) if (Divisjon* q = v.Finn(id)) { q->ordre = o; q->plan = 0; if (!q->trekker) { q->rute.clear(); q->frem = 0; } } v.RyddPlaner(); lyder.push_back(Lyd::Ordre); if (o == Ordre::Angrip && !v.IKrig(v.spiller)) Meld("They will advance once you are at war", KREM, 0); }
void Spill::Krigen(int a) { if (a < 0 || a == v.spiller || v.Krig(v.spiller, a)) return; v.Erklaer(v.spiller, a); fanfarer.push_back({"WAR", "You attack " + v.l[a].navn, a, 0, false}); lyder.push_back(Lyd::Krig); Hendelser(); }

void Spill::Taste(Tast t, bool ned)
{
	switch (t) { case Tast::Venstre: taster[0] = ned; return; case Tast::Hoyre: taster[1] = ned; return; case Tast::Opp: taster[2] = ned; return; case Tast::Ned: taster[3] = ned; return; default: break; }
	if (!ned) return; if (t == Tast::Esc) { if (meny) meny = false; else if (tegner) { tegner = 0; nede = false; strek.clear(); } else if (!valgt.empty() || fokus >= 0) { valgt.clear(); fokus = -1; } else meny = true; return; } if (meny) return;
	if (t == Tast::Pluss) { Zoom(1); return; } if (t == Tast::Minus) { Zoom(-1); return; } if (t == Tast::M) { lydPaa = !lydPaa; return; } if (modus != Modus::Spill || !v.l[v.spiller].lever) return;
	const auto Gjor = [&](Knp k) { Trykket({0, 0, 0, 0, k, 0, true}); };
	switch (t)
	{
	case Tast::Mellomrom: Gjor(Knp::Pause); break; case Tast::En: case Tast::To: case Tast::Tre: case Tast::Fire: case Tast::Fem: Trykket({0, 0, 0, 0, Knp::Fart, static_cast<int>(t) - static_cast<int>(Tast::En) + 1, true}); break;
	case Tast::Z: Gjor(Knp::Frontlinje); break; case Tast::X: Gjor(Knp::Angrepslinje); break; case Tast::C: if (const int p = ValgtPlan()) Planstart(p); else Klag("Draw a front line first (Z)"); break;
	case Tast::A: Gjor(Knp::Alle); break; case Tast::H: if (!valgt.empty()) Gi(Ordre::Hold); break; case Tast::G: if (!valgt.empty()) Gi(Ordre::Angrip); break; case Tast::Q: Gjor(Knp::Tren); break; case Tast::E: Gjor(Knp::Panser); break; case Tast::R: Gjor(Knp::Bygg); break; case Tast::F: Gjor(Knp::Hjem); break; default: break;
	}
}

void Spill::Trykket(const Knapp& k)
{
	if (!k.paa) { lyder.push_back(Lyd::Feil); return; } const int s = v.spiller; const Land& a = v.l[s];
	switch (k.hva)
	{
	case Knp::Pause: pause = !pause; break; case Knp::Fart: fart = k.nr; pause = false; break; case Knp::Meny: meny = true; break; case Knp::Lukk: fokus = -1; valgt.clear(); break; case Knp::Videre: meny = false; break;
	case Knp::Tren: case Knp::Panser: { const bool p = k.hva == Knp::Panser; if (!v.Tren(s, p)) { Klag(a.divisjoner + static_cast<int>(a.trening.size()) >= v.Tak(s) ? "Army is full. Build factories to raise the limit" : a.utstyr < (p ? PRIS_PAN : PRIS_INF) ? "Not enough equipment" : "Not enough manpower"); return; } lyder.push_back(Lyd::Trent); return; }
	case Knp::Bygg: if (!v.Bygg(s)) { Klag("A factory costs " + std::to_string(static_cast<int>(PRIS_FAB)) + " equipment"); return; } Hendelser(); return;
	case Knp::Krig: Krigen(k.nr); return; case Knp::Fred: if (!v.Fred(s, k.nr)) { Klag(v.l[k.nr].navn + " refuses. Take more land first"); return; } Hendelser(); return;
	case Knp::Velg: fokus = k.nr; { const Provins& h = v.p[v.l[k.nr].hovedstad]; Gaatil(h.x, h.y + (modus == Modus::Velg ? 160 : 0), modus == Modus::Velg ? 1 : 2); } break;
	case Knp::Frontlinje: Tegnemodus(1); return; case Knp::Angrepslinje: Tegnemodus(2); return; case Knp::Planstart: Planstart(k.nr); return; case Knp::Planbli: v.Bli(k.nr, valgt); lyder.push_back(Lyd::Ordre); return;
	case Knp::Planvalg: valgt.clear(); for (const Divisjon& q : v.d) if (q.plan == k.nr) valgt.push_back(q.id); fokus = -1; tegner = 0; if (const Plan* q = v.FinnPlan(k.nr); q && !q->front.empty()) { const Provins& h = v.p[q->front[q->front.size() / 2]]; kx = h.x; ky = h.y; } break;
	case Knp::Hold: Gi(Ordre::Hold); return; case Knp::Angrip: Gi(Ordre::Angrip); return; case Knp::Stans: Gi(Ordre::Ingen); return;
	case Knp::Alle: valgt.clear(); for (const Divisjon& q : v.d) if (q.land == s) valgt.push_back(q.id); fokus = -1; break;
	case Knp::Kort: if (kontroll) valgt.erase(std::remove(valgt.begin(), valgt.end(), k.nr), valgt.end()); else valgt.assign(1, k.nr); if (const Divisjon* q = v.Finn(k.nr)) { kx = v.p[q->prov].x; ky = v.p[q->prov].y; } break;
	case Knp::Hjem: kx = v.p[a.hovedstad].x; ky = v.p[a.hovedstad].y; break;
	case Knp::Start: Nytt(k.nr); return; case Knp::Fortsett: if (v.Last(lagret)) { modus = Modus::Spill; pause = true; meny = false; fokus = -1; valgt.clear(); plass.clear(); const Provins& h = v.p[v.l[v.spiller].hovedstad]; Gaatil(h.x, h.y, 2); } else { lagret.clear(); Klag("The saved game could not be read"); } break;
	case Knp::Nytt: if (Spiller()) { vilLagre = true; lagret = v.Lagre(); } modus = Modus::Velg; meny = false; tegner = 0; v.Start(0, 7); valgt.clear(); fokus = -1; plass.clear(); fanfarer.clear(); meldinger.clear(); Gaatil(2750, 1000, 0); break;
	case Knp::Lydknapp: lydPaa = !lydPaa; break; case Knp::Skjerm: vilSkjerm = true; break; case Knp::Avslutt: vilAvslutte = true; break;
	}
	lyder.push_back(Lyd::Klikk);
}

// ------------------------------------------------ kampplaner: spilleren tegner linjene med musa
int Spill::ValgtPlan() const { for (int id : valgt) for (const Divisjon& q : v.d) if (q.id == id && q.plan) return q.plan; return 0; }
int Spill::Planantall(int id) const { int n = 0; for (const Divisjon& q : v.d) n += q.plan == id; return n; }
void Spill::Tegnemodus(int m) { if (valgt.empty()) { Klag("Select divisions first"); return; } tegner = tegner == m ? 0 : m; nede = false; strek.clear(); lyder.push_back(Lyd::Klikk); }
void Spill::Strekpunkt() { double X, Y; TilKart(mx, my, X, Y); if (strek.empty() || std::hypot(strek.back().first - X, strek.back().second - Y) * zoom > 3) strek.push_back({X, Y}); }
void Spill::Planstart(int id)
{
	const Plan* q = v.FinnPlan(id); if (!q) return; const int mot = q->mot; const bool ja = !q->aktiv; v.Sett(id, ja); lyder.push_back(Lyd::Ordre);
	if (ja && !v.Krig(v.spiller, mot)) Meld("Ready. The attack starts when you are at war with " + v.l[mot].navn, GULL, 0, mot); else Meld(ja ? "Attacking " + v.l[mot].navn : "Attack stopped. Holding the front", KREM, 0, mot);
}
void Spill::StrekFerdig()
{
	const std::vector<std::pair<double, double>> s = std::move(strek); strek.clear(); if (s.empty()) return; const int hva = tegner, sp = v.spiller; double lengde = 0; std::vector<int> prov; std::vector<std::pair<double, double>> sted;
	for (size_t i = 0; i < s.size(); ++i) { const double dx_ = i ? s[i].first - s[i - 1].first : 0, dy_ = i ? s[i].second - s[i - 1].second : 0, l = std::hypot(dx_, dy_); lengde += l; const int n = std::max(1, static_cast<int>(l / 3)); for (int k = 1; k <= n; ++k) { const double X = s[i].first - dx_ * (1 - static_cast<double>(k) / n), Y = s[i].second - dy_ * (1 - static_cast<double>(k) / n); const int q = kart.Provinsen(X, Y); if (q > 0 && q <= v.landprov && (prov.empty() || prov.back() != q)) { prov.push_back(q); sted.push_back({X, Y}); } } }
	if (prov.empty()) { Klag(hva == 1 ? "Draw along your own border" : "Draw the line on enemy land"); return; }
	const auto Nar = [&](int q, double X, double Y) { double d = v.p[q].x - X; d -= v.B * std::floor(d / v.B + 0.5); return std::hypot(d, v.p[q].y - Y); }; std::map<int, double> stemmer; // hvilket land linjen ligger mot
	for (size_t i = 0; i < prov.size(); ++i) { const int k = v.p[prov[i]].kontroll; if (!v.Venn(sp, k)) { stemmer[k] += 1; continue; } if (hva == 2) continue; int best = 0; double b = 1e9; for (int m : v.p[prov[i]].nabo) if (!v.p[m].hav && !v.Venn(sp, v.p[m].kontroll)) if (const double d = Nar(m, sted[i].first, sted[i].second); d < b) { b = d; best = m; } if (best) stemmer[v.p[best].kontroll] += 0.6; }
	int plan = ValgtPlan(), mot = -1; double b = 0; for (const auto& [k, n] : stemmer) if (n > b) { b = n; mot = k; } if (hva == 2 && plan && stemmer.count(v.FinnPlan(plan)->mot)) mot = v.FinnPlan(plan)->mot; if (mot < 0) { Klag(hva == 1 ? "Draw along your own border" : "Draw the line on enemy land"); return; }
	if (hva == 1)
	{
		const std::vector<int> g = v.Grense(mot); std::vector<int> front; if (lengde * zoom > 10) for (size_t i = 0; i < prov.size(); ++i) { int best = 0; double n = 1e9; if (std::find(g.begin(), g.end(), prov[i]) != g.end()) best = prov[i]; else for (int m : v.p[prov[i]].nabo) if (std::find(g.begin(), g.end(), m) != g.end()) if (const double d = Nar(m, sted[i].first, sted[i].second); d < n) { n = d; best = m; } if (best && std::find(front.begin(), front.end(), best) == front.end()) front.push_back(best); }
		if (front.size() == g.size()) front.clear(); if (!v.LagPlan(valgt, mot, front)) { Klag("You have no land border with " + v.l[mot].navn); return; } Meld("Front line against " + v.l[mot].navn + ". Now draw an attack line (X)", GOD, 0, mot);
	}
	else
	{
		if (!plan || v.FinnPlan(plan)->mot != mot) plan = v.LagPlan(valgt, mot, {}); if (!plan) { Klag("You have no land border with " + v.l[mot].navn); return; }
		std::vector<std::pair<int, int>> t; for (size_t i = 0; i < s.size(); ++i) if (t.empty() || i + 1 == s.size() || std::hypot(t.back().first - s[i].first, t.back().second - s[i].second) > 6) t.push_back({static_cast<int>(std::lround(s[i].first)), static_cast<int>(std::lround(s[i].second))});
		if (!v.Angrepslinje(plan, prov, t)) { Klag("The line cannot be reached over land"); return; } Meld(v.FinnPlan(plan)->aktiv ? "New attack line drawn" : "Attack line drawn. Start the plan with C", GOD, 0, mot);
	}
	lyder.push_back(Lyd::Ordre); tegner = 0;
}
Planlag Spill::Lag() const
{
	Planlag a; a.prov.assign(v.p.size(), 0); a.omraade.assign(v.p.size(), 0); a.farge.push_back(0); a.mot.emplace_back(); const int valgtplan = ValgtPlan();
	for (const Plan& q : v.planer) { if (a.farge.size() > 250) break; const auto nr = static_cast<uint8_t>(a.farge.size()); a.farge.push_back(PLANF[(q.id - 1) % 6]); std::vector<char> m(v.l.size(), 0); for (size_t k = 0; k < m.size(); ++k) m[k] = static_cast<int>(k) == q.mot || (v.Krig(v.spiller, q.mot) && v.Krig(v.spiller, static_cast<int>(k)) && v.Venn(q.mot, static_cast<int>(k))); a.mot.push_back(m); for (int n : q.front) if (!a.prov[n] || q.id == valgtplan) a.prov[n] = nr; for (int n : q.omraade) if (!v.Venn(v.spiller, v.p[n].kontroll)) a.omraade[n] = nr; }
	return a;
}
void Spill::Linje(const std::vector<std::pair<double, double>>& s, uint32_t f, bool stiplet)
{
	for (int lag = 0; lag < 2; ++lag) { double gaatt = 0; for (size_t i = 1; i < s.size(); ++i) { int x0, y0, x1, y1; Skjerm(s[i - 1].first, s[i - 1].second, x0, y0); Skjerm(s[i].first, s[i].second, x1, y1); const int n = std::max({std::abs(x1 - x0), std::abs(y1 - y0), 1}); if (n > u.b) continue; for (int k = 0; k <= n; ++k) { gaatt += std::hypot(x1 - x0, y1 - y0) / n; if (stiplet && std::fmod(gaatt, 12) > 8) continue; const int x = x0 + (x1 - x0) * k / n, y = y0 + (y1 - y0) * k / n; if (lag) u.Flate(x - 1, y - 1, 3, 3, f); else u.Flate(x - 2, y - 2, 5, 5, BLEKK); } } }
}
void Spill::TegnPlaner()
{
	for (const Plan& q : v.planer)
	{
		if (q.strek.empty() || q.front.empty()) continue; const uint32_t f = PLANF[(q.id - 1) % 6]; const std::vector<std::pair<double, double>> s(q.strek.begin(), q.strek.end()); Linje(s, f, true); const auto m = s[s.size() / 2]; int fra = q.front[0]; double b = 1e9; for (int n : q.front) { double d = v.p[n].x - m.first; d -= v.B * std::floor(d / v.B + 0.5); d = std::hypot(d, v.p[n].y - m.second); if (d < b) { b = d; fra = n; } }
		// en stor pil fra fronten til linjen
		int x0, y0, x1, y1; Skjerm(v.p[fra].x, v.p[fra].y, x0, y0); Skjerm(m.first, m.second, x1, y1); const double l = std::hypot(x1 - x0, y1 - y0); if (l < 16 || l > u.b * 2) continue; const double ex = (x1 - x0) / l, ey = (y1 - y0) / l; const bool gaar = q.aktiv && v.Krig(v.spiller, q.mot);
		for (int lag = 0; lag < 2; ++lag) for (int k = 4; k < static_cast<int>(l) - 3; ++k) { const double igjen = l - 3 - k; double br = igjen < 11 ? igjen * 0.75 : 2 + 1.5 * k / l; if (!lag) br += 1.5; if (lag && gaar && std::fmod(k - tid * 26 + 100000, 14) < 4) continue; for (double t = -br; t <= br; t += 0.5) u.P(static_cast<int>(std::lround(x0 + ex * k - ey * t)), static_cast<int>(std::lround(y0 + ey * k + ex * t)), lag ? f : BLEKK, 0.9f); }
	}
	if (tegner && strek.size() > 1) Linje(strek, tegner == 1 ? 0xffffff : GULL, tegner == 2);
}

// ------------------------------------------------ tegning
void Spill::Felt_(int x, int y, int b, int h) { felter.push_back({x, y, b, h}); u.Panel(x, y, b, h); }
void Spill::Flagget(int land, int x, int y, bool stort) { const size_t en = 20 * 14 * 3 + 40 * 28 * 3, o = static_cast<size_t>(land) * en + (stort ? 20 * 14 * 3 : 0); const int b = stort ? 40 : 20, h = stort ? 28 : 14; u.Flate(x - 1, y - 1, b + 2, h + 2, BLEKK); u.Bilde(&flagg[o], b, h, x, y); }
void Spill::Maaler(int x, int y, int b, double del, uint32_t f, int h) { u.Flate(x, y, b, h, 0x0d1226); u.Flate(x, y, static_cast<int>(std::lround(b * std::clamp(del, 0.0, 1.0))), h, f); }
bool Spill::Boks(int x, int y, int b, int h, Knp k, int nr, bool paa, bool valgt_, uint32_t f)
{
	const bool over = mx >= x && my >= y && mx < x + b && my < y + h; knapper.push_back({x, y, b, h, k, nr, paa}); u.Panel(x, y, b, h, !paa ? 0x222c4c : valgt_ ? GULL : over ? Bland(f, 0xffffff, 0.16f) : f, 1); return over;
}

void Spill::Tegn()
{
	knapper.clear(); felter.clear(); hint.clear(); double X, Y; TilKart(mx, my, X, Y); const int over = kart.Provinsen(X, Y);
	const int lyst = modus == Modus::Velg ? fokus : fokus >= 0 && fokus != v.spiller ? fokus : -1; const bool puls = lyst >= 0; const int ov = over <= v.landprov && !midt && !drar ? over : 0;
	if (kartgammelt || puls || bland != lyst || bkx != kx || bky != ky || bz != zoom || bover != ov || bilde.b != u.b || bilde.h != u.h) { bilde.Maal(u.b, u.h); kart.Tegn(bilde, v, kx, ky, zoom, ov, lyst, tid, Lag()); bkx = kx; bky = ky; bz = zoom; bover = ov; bland = lyst; kartgammelt = false; }
	u.d = bilde.d; TegnByer(); kart.TegnNavn(u, v, kx, ky, zoom); if (modus == Modus::Spill) { TegnPlaner(); TegnPiler(); TegnEnheter(); }
	if (nede && drar && !tegner && modus == Modus::Spill) { const int x0 = std::min(mx, nx), y0 = std::min(my, ny); u.Flate(x0, y0, std::abs(mx - nx), std::abs(my - ny), GULL, 0.15f); u.Ramme(x0, y0, std::abs(mx - nx) + 1, std::abs(my - ny) + 1, GULL); }
	if (modus == Modus::Velg) TegnVelg(); else { TegnToppen(); TegnMaal(); TegnLite(); if (!valgt.empty()) TegnValgte(); else if (fokus >= 0) TegnLand(); TegnMeldinger();
		if (tegner) { const std::string a = tegner == 1 ? "Drag along your border to draw the front line" : "Drag across enemy land to draw the line to reach", c = tegner == 1 ? "One click takes the whole border.  Esc: cancel" : "Your troops will advance up to it.  Esc: cancel"; const int b = std::max(Lerret::Bredde(a), Lerret::Bredde(c)) + 24; u.Panel(u.b / 2 - b / 2, 34, b, 34, GULL, 0.97f); u.Tekst(a, u.b / 2, 42, MORK, 0.5, 1, false); u.Tekst(c, u.b / 2, 55, 0x6b3a14, 0.5, 1, false); } }
	if (meny || (modus == Modus::Spill && !v.l[v.spiller].lever)) { knapper.clear(); TegnMeny(); }
	if (hint.empty() && !meny && over > 0 && over <= v.landprov && !OverFelt()) { const Provins& p = v.p[over]; static const char* T[5] = {"Plains", "Forest", "Mountains", "Desert", "Snow"}; hint = (p.by.empty() ? p.navn : p.by + ", " + p.navn) + "\n" + v.l[p.kontroll].navn + "  -  " + T[p.terreng] + (p.kontroll != p.eier ? "\nTaken from " + v.l[p.eier].navn : ""); } else if (hint.empty()) hinttid = 0;
	TegnHint();
}

void Spill::TegnHint()
{
	static std::string sist; if (hint != sist) { sist = hint; hinttid = 0; } if (hint.empty() || hinttid < 0.35 || drar) return; std::vector<std::string> l; size_t a = 0; for (size_t k; (k = hint.find('\n', a)) != std::string::npos; a = k + 1) l.push_back(hint.substr(a, k - a)); l.push_back(hint.substr(a));
	int b = 0; for (const auto& s : l) b = std::max(b, Lerret::Bredde(s)); b += 12; const int h = static_cast<int>(l.size()) * 12 + 6; int x = mx + 14, y = my + 14; if (x + b > u.b - 4) x = mx - b - 6; if (y + h > u.h - 4) y = my - h - 6; x = std::max(2, x); y = std::max(2, y); u.Panel(x, y, b, h, KREM, 0.97f); for (size_t i = 0; i < l.size(); ++i) u.Tekst(l[i], x + 6, y + 5 + static_cast<int>(i) * 12, i ? 0x4a5478 : MORK, 0, 1, false);
}

void Spill::TegnByer()
{
	if (zoom < 0.4) return; std::vector<int> rekke; for (int i = 1; i <= v.landprov; ++i) if (v.p[i].verdi) rekke.push_back(i); std::stable_sort(rekke.begin(), rekke.end(), [&](int a, int b) { return v.p[a].verdi > v.p[b].verdi; }); std::vector<Felt> navn; // de største byene får navnet sitt først
	for (int i : rekke)
	{
		const Provins& p = v.p[i]; const bool hoved = v.l[p.eier].hovedstad == i && v.l[p.eier].lever; if (zoom < 0.9 && !hoved) continue; if (zoom < 1.8 && !hoved && p.verdi < 2) continue; int x, y; Skjerm(p.byx, p.byy, x, y); if (x < -60 || y < -20 || x > u.b + 60 || y > u.h + 30) continue;
		if (zoom < 0.9) { u.Flate(x - 2, y - 2, 5, 5, BLEKK); u.Flate(x - 1, y - 1, 3, 3, GULL); continue; } u.Figur_(hoved ? Fig::Hoved : Fig::By, x, y + 4, Farge(p.kontroll)); if (zoom < 1.8 && !hoved && p.verdi < 6) continue;
		const int b = Lerret::Bredde(p.by) + 2; const Felt n{x - b / 2, y + 6, b, 10}; if (std::any_of(navn.begin(), navn.end(), [&](const Felt& f) { return n.x < f.x + f.b && f.x < n.x + n.b && n.y < f.y + f.h && f.y < n.y + n.h; })) continue; navn.push_back(n); u.Tekst(p.by, x, y + 7, hoved ? GULL : KREM, 0.5);
	}
}

void Spill::TegnPiler()
{
	for (const Divisjon& q : v.d)
	{
		if (q.rute.empty() || (q.land != v.spiller && !(v.Krig(q.land, v.spiller) && q.kamp))) continue; const bool val = std::find(valgt.begin(), valgt.end(), q.id) != valgt.end(); if (q.land == v.spiller && !val && !q.kamp && q.ordre != Ordre::Ingen && zoom < 0.9) continue; const uint32_t f = q.trekker ? 0xb9c4ce : q.land != v.spiller ? ROD : val ? GULL : 0x8ff0b4; int a = q.prov, x0, y0; Skjerm(v.p[a].x, v.p[a].y, x0, y0); int n = 0;
		for (int m : q.rute)
		{
			int x1, y1; Skjerm(v.p[m].x, v.p[m].y, x1, y1); if (std::abs(x1 - x0) > u.b) break; if (!(x0 < 0 && x1 < 0) && !(x0 > u.b && x1 > u.b) && !(y0 < 0 && y1 < 0) && !(y0 > u.h && y1 > u.h))
			{
				const double l = std::hypot(x1 - x0, y1 - y0); const int skritt = static_cast<int>(l / 6); for (int k = 0; k < skritt; ++k) { const double t = (k + std::fmod(tid * 1.6, 1.0)) / std::max(1, skritt); const int x = static_cast<int>(x0 + (x1 - x0) * t), y = static_cast<int>(y0 + (y1 - y0) * t); u.Flate(x - 1, y - 1, 4, 4, BLEKK); u.Flate(x, y, 2, 2, n == 0 && t < q.frem ? 0xffffff : f); }
			}
			x0 = x1; y0 = y1; if (++n > 25 || (!val && n >= 1)) break;
		}
		if (val && !q.trekker) { u.Figur_(Fig::Stjerne, x0, y0 + 4); }
	}
}

void Spill::TegnEnheter()
{
	// samler divisjoner fra samme land i samme provins til én figur
	struct Stabel { int land = 0, prov = 0, antall = 0, valgt = 0; bool panser = false, gaar = false, hav = false, kamp = false, avsk = false, auto_ = false; double x = 0, y = 0; float org = 0, styrke = 0; bool speil = false; int plan = 0; std::vector<int> id; }; std::vector<Stabel> s; std::map<std::pair<int, int>, size_t> nr; plass.clear(); std::vector<int> antProv(v.p.size(), 0);
	for (const Divisjon& q : v.d)
	{
		if (zoom < 1.8 && q.land != v.spiller && !v.Krig(q.land, v.spiller) && !v.Venn(q.land, v.spiller) && q.land != fokus) continue; const Provins& p = v.p[q.prov]; double x = p.x, y = p.y; if (!q.rute.empty() && q.frem > 0) { const Provins& m = v.p[q.rute[0]]; double d = m.x - x; d -= v.B * std::floor(d / v.B + 0.5); x += d * q.frem * 0.9; y += (m.y - y) * q.frem * 0.9; }
		if (q.land == v.spiller) plass[q.id] = {x, y}; int sx, sy; Skjerm(x, y, sx, sy); if (sx < -20 || sy < -10 || sx > u.b + 20 || sy > u.h + 24) { if (q.land == v.spiller) plass.erase(q.id); continue; }
		const int neste = q.rute.empty() ? 0 : q.rute[0]; const auto key = std::make_pair(q.land * 4096 + q.prov, neste * 2 + (q.frem > 0)); auto i = nr.find(key); if (i == nr.end()) { i = nr.emplace(key, s.size()).first; Stabel n; n.land = q.land; n.prov = q.prov; n.x = x; n.y = y; n.hav = p.hav; if (neste) { double d = v.p[neste].x - x; d -= v.B * std::floor(d / v.B + 0.5); n.speil = d < 0; } s.push_back(n); }
		Stabel& t = s[i->second]; ++t.antall; t.panser |= q.panser; t.gaar |= q.frem > 0; t.kamp |= q.kamp; t.avsk |= q.avskaaret; t.auto_ |= q.ordre != Ordre::Ingen; t.plan = std::max(t.plan, q.plan); t.org += q.org; t.styrke += q.styrke; t.id.push_back(q.id); if (std::find(valgt.begin(), valgt.end(), q.id) != valgt.end()) ++t.valgt;
	}
	std::sort(s.begin(), s.end(), [](const Stabel& a, const Stabel& b) { return a.y < b.y; });
	for (const Stabel& t : s)
	{
		int x, y; Skjerm(t.x, t.y, x, y); const int flere = antProv[t.prov]++; if (!t.gaar) x += flere * 9; const uint32_t f = Farge(t.land); const bool fiende = v.Krig(t.land, v.spiller), min = t.land == v.spiller; const uint32_t kant = t.valgt ? GULL : min ? 0x8ff0b4 : fiende ? ROD : 0x606a88; if (min) for (int id : t.id) { double X, Y; TilKart(x, y, X, Y); plass[id] = {X, Y}; }
		if (zoom < 0.4) { u.Flate(x - 2, y - 2, 5, 4, BLEKK); u.Flate(x - 1, y - 1, 3, 2, kant); continue; }
		if (zoom < 0.9) { const std::string n = std::to_string(t.antall); const int b = 9 + Lerret::Bredde(n); u.Flate(x - b / 2 - 1, y - 6, b + 2, 11, BLEKK); u.Flate(x - b / 2, y - 5, b, 9, kant); u.Flate(x - b / 2 + 1, y - 4, b - 2, 7, Bland(f, BLEKK, 0.35f)); u.Flate(x - b / 2 + 1, y - 4, 4, 7, f); u.Tekst(n, x - b / 2 + 7, y - 4, 0xffffff, 0, 1, false); continue; }
		const int hopp = t.gaar && !pause && static_cast<int>(tid * 5) % 2; for (int j = -2; j <= 2; ++j) for (int i = -9; i <= 9; ++i) if (i * i / 81.0 + j * j / 5.0 <= 1) u.P(x + i, y + 7 + j, t.valgt ? GULL : BLEKK, t.valgt ? 0.75f : 0.4f);
		if (t.hav) u.Figur_(Fig::Skip, x, y + 9 + (static_cast<int>(tid * 2) & 1), f, t.speil); else if (t.panser) { if (t.antall > 1) u.Figur_(Fig::Soldat, x - (t.speil ? -9 : 9), y + 6, f, t.speil); u.Figur_(Fig::Panser, x + 1, y + 8 - hopp, f, t.speil); } else { if (t.antall > 2) u.Figur_(Fig::Soldat, x + (t.speil ? 6 : -6), y + 6, Bland(f, BLEKK, 0.25f), t.speil); u.Figur_(hopp ? Fig::Soldat2 : Fig::Soldat, x, y + 8, f, t.speil); }
		if (t.kamp && !pause) { const int k = static_cast<int>(tid * 7 + t.x) % 9; if (k < 3) u.Figur_(static_cast<Fig>(static_cast<int>(Fig::Roeyk0) + k), x + (t.speil ? -12 : 12), y + 3); }
		// skilt over hodet: antall, styrke og kampvilje
		const std::string n = std::to_string(t.antall); const int b = std::max(18, 14 + Lerret::Bredde(n)), px = x - b / 2, py = y - 20; u.Flate(px - 1, py - 1, b + 2, 14, BLEKK); u.Flate(px, py, b, 12, kant); u.Flate(px + 1, py + 1, b - 2, 10, 0x1b2340); u.Flate(px + 2, py + 2, 7, 5, f); u.Tekst(n, px + b - 3 - Lerret::Bredde(n), py + 1, 0xffffff, 0, 1, false); Maaler(px + 2, py + 8, b - 4, t.org / t.antall / 100, t.avsk ? VOND : GRONN, 1); Maaler(px + 2, py + 9, b - 4, t.styrke / t.antall, GULL, 1);
		if (t.avsk) u.Figur_(Fig::Hodeskalle, px + b + 5, py + 9); else if (min && t.plan) { u.Flate(px + b - 3, py - 4, 7, 7, BLEKK); u.Flate(px + b - 2, py - 3, 5, 5, PLANF[(t.plan - 1) % 6]); } else if (min && t.auto_) u.Flate(px + b - 1, py - 2, 4, 4, 0x7cd4f4);
	}
	for (const Slag& q : v.slag)
	{
		if (zoom < 0.4) continue; const bool med = q.angriper == v.spiller || q.forsvarer == v.spiller || v.Venn(q.angriper, v.spiller) || v.Venn(q.forsvarer, v.spiller); if (!med && zoom < 0.9) continue; int x, y; Skjerm(v.p[q.prov].x, v.p[q.prov].y, x, y); if (x < -30 || x > u.b + 30 || y < -30 || y > u.h + 30) continue; const bool vi = q.angriper == v.spiller || v.Venn(q.angriper, v.spiller); const float andel = vi ? q.andel : 1 - q.andel; const uint32_t f = !med ? 0x8b8c92 : andel > 0.55f ? GRONN : andel < 0.42f ? ROD : GULL;
		y -= zoom < 0.9 ? 8 : 34; const int g = !pause && static_cast<int>(tid * 3) % 2; u.Panel(x - 11, y - 9 - g, 23, 19, f, 1); u.Figur_(Fig::Sverd, x, y + 6 - g); Maaler(x - 10, y + 11 - g, 21, andel, f, 2); if (std::abs(mx - x) < 12 && std::abs(my - y) < 11) hint = "Battle: " + v.l[q.angriper].navn + " attacks " + v.l[q.forsvarer].navn + "\n" + (med ? andel > 0.55f ? "We are winning" : andel < 0.42f ? "We are losing" : "Even fight" : "Not our war");
	}
	for (const Brukket& g : glimt) { int x, y; Skjerm(v.p[g.prov].x, v.p[g.prov].y, x, y); u.Figur_(Fig::Stjerne, x, y - static_cast<int>(g.alder * 26), 0, false, zoom >= 0.9 ? 2 : 1, static_cast<float>(1 - g.alder)); }
}

void Spill::TegnToppen()
{
	const Land& a = v.l[v.spiller]; Felt_(-4, -4, u.b + 8, 32); Flagget(v.spiller, 8, 7); if (Boks(34, 4, Lerret::Bredde(a.navn) + 12, 20, Knp::Hjem, 0)) hint = "Go to your capital (F)"; u.Tekst(a.navn, 40, 10, GULL); int x = 34 + Lerret::Bredde(a.navn) + 26;
	const auto Post = [&](Fig f, const std::string& t, const std::string& h) { u.Figur_(f, x, 20); const int b = u.Tekst(t, x + 11, 10); if (mx >= x - 8 && mx < x + b + 14 && my < 28) hint = h; x += b + 32; };
	const auto En = [](double n) { const int k = static_cast<int>(std::lround(n * 10)); return std::to_string(k / 10) + "." + std::to_string(k % 10); };
	Post(Fig::Kasse, Tall(a.utstyr), "Equipment: pays for divisions and factories\n+" + En(a.fabrikker * 0.42) + " every day"); Post(Fig::Folk, Tall(a.mannskap) + "k", "Manpower: soldiers ready to serve"); Post(Fig::Fabrikk, std::to_string(static_cast<int>(a.fabrikker + 0.5)), "Factories: make equipment and allow more divisions\nTake cities to get more"); Post(Fig::Hjelm, std::to_string(a.divisjoner + a.trening.size()) + "/" + std::to_string(v.Tak(v.spiller)), "Divisions, and how many you can support"); Post(Fig::Stjerne, En(v.Andel(v.spiller) * 100) + "%", "Your share of the world");
	const int r = u.b - 8; Boks(r - 22, 4, 22, 20, Knp::Meny, 0); for (int i = 0; i < 3; ++i) u.Flate(r - 17, 9 + i * 4, 12, 2, KREM);
	for (int i = 5; i >= 1; --i) { const int X = r - 28 - (6 - i) * 15; if (Boks(X, 4, 13, 20, Knp::Fart, i, true, !pause && fart >= i, PANEL)) hint = "Speed " + std::to_string(i) + "  (key " + std::to_string(i) + ")"; u.Tekst(std::to_string(i), X + 7, 10, !pause && fart >= i ? MORK : SVAK, 0.5, 1, false); }
	const int px = r - 130; if (Boks(px, 4, 22, 20, Knp::Pause, 0, true, false, pause ? 0xa83a3a : PANEL)) hint = "Pause or play  (Space)"; u.Figur_(pause ? Fig::Spill : Fig::Pause, px + 11, 18); u.Tekst(v.Dato(), px - 8, 10, KREM, 1);
	if (pause && !meny && static_cast<int>(tid * 1.5) % 2 == 0) u.Tekst("PAUSED - press Space", u.b / 2, 40, GULL, 0.5);
}

void Spill::TegnMaal()
{
	const int b = 178, x = u.b - b - 8, y = 36; Felt_(x, y, b, 46); if (v.maal >= MAALENE) { u.Tekst("The world is yours!", x + 10, y + 18, GULL); return; } double n = 0, m = 1; v.Maalstand(n, m); u.Tekst("Next goal", x + 10, y + 9, GULL); u.Tekst("+" + std::to_string(15 + v.maal * 10), x + b - 10, y + 9, KREM, 1); u.Figur_(Fig::Kasse, x + b - 36, y + 18); u.Tekst(v.Maaltekst(), x + 10, y + 21); Maaler(x + 10, y + 36, b - 20, n / m, GULL, 4);
	// kriger, og hvor langt unna seieren er
	int Y = y + 54; for (int a = 0; a < static_cast<int>(v.l.size()) && Y < u.h - 200; ++a) if (v.Krig(v.spiller, a))
	{
		int tatt = 0, alt = 0; for (int i = 1; i <= v.landprov; ++i) if (v.p[i].eier == a) { ++alt; tatt += v.p[i].kontroll == v.spiller || v.Venn(v.p[i].kontroll, v.spiller); } if (Boks(x + 28, Y, b - 28, 22, Knp::Velg, a, true, false, 0x5a2438)) hint = "At war with " + v.l[a].navn + "\nTake the capital and half the country to win"; Flagget(a, x + 34, Y + 4); u.Tekst(v.l[a].navn, x + 60, Y + 5); Maaler(x + 60, Y + 16, b - 70, alt ? tatt / (alt * 0.6) : 0, GRONN, 2); Y += 25;
	}
	for (const Plan& q : v.planer)
	{
		if (Y > u.h - 134) break; const uint32_t f = PLANF[(q.id - 1) % 6]; const bool krig = v.Krig(v.spiller, q.mot), alle = std::all_of(valgt.begin(), valgt.end(), [&](int id) { const Divisjon* a = v.Finn(id); return a && a->plan == q.id; }), min = !valgt.empty() && alle; const int X = x + 28, B = b - 28;
		if (Boks(X, Y, B - 26, 28, Knp::Planvalg, q.id, true, false, min ? 0x46598c : PANEL)) hint = "Battle plan against " + v.l[q.mot].navn + "\nClick to select its divisions"; u.Flate(X + 5, Y + 6, 5, 16, f); const std::string n = std::to_string(Planantall(q.id)); u.Tekst(v.l[q.mot].navn, X + 15, Y + 6); u.Tekst(n, X + B - 32, Y + 6, KREM, 1); u.Tekst(q.aktiv ? krig ? "Attacking" : "Waiting for war" : "Holding", X + 15, Y + 17, q.aktiv ? krig ? VOND : GULL : SVAK);
		if (Boks(X + B - 24, Y, 24, 28, Knp::Planstart, q.id, true, false, q.aktiv ? 0x9a3038 : 0x2c6a4c)) hint = q.aktiv ? "Stop the attack and hold (C)" : "Start the attack (C)"; u.Figur_(q.aktiv ? Fig::Pause : Fig::Spill, X + B - 12, Y + 18);
		if (!valgt.empty() && !alle) { if (Boks(X - 24, Y, 22, 28, Knp::Planbli, q.id, true, false, 0x2c6a4c)) hint = "Add the selected divisions to this plan"; u.Tekst("+", X - 13, Y + 11, KREM, 0.5); } Y += 32;
	}
}

void Spill::TegnLand()
{
	const Land& a = v.l[fokus]; const bool min = fokus == v.spiller, krig = v.Krig(fokus, v.spiller); const int b = 206, h = min ? 192 : 158, x = 8, y = u.h - h - 8; Felt_(x, y, b, h); Flagget(fokus, x + 10, y + 10, true); u.Tekst(a.navn, x + 58, y + 11, GULL); const std::string st = min ? "Your country" : krig ? "At war with you" : v.Venn(fokus, v.spiller) ? "Ally" : v.IKrig(fokus) ? "Fighting another war" : "At peace"; u.Tekst(st, x + 58, y + 25, krig ? VOND : SVAK); Boks(x + b - 20, y + 6, 14, 14, Knp::Lukk, 0); u.Tekst("x", x + b - 13, y + 9, KREM, 0.5, 1, false);
	if (min)
	{
		const auto Rad = [&](int Y, Fig f, const std::string& t, const std::string& pris, const char* tast, Knp k, bool paa) { Boks(x + 8, Y, b - 16, 26, k, 0, true, false, paa ? PANEL : 0x222c4c); u.Figur_(f, x + 26, Y + 21, Farge(v.spiller)); u.Tekst(t, x + 44, Y + 5, paa ? KREM : SVAK); u.Tekst(pris, x + 44, Y + 16, paa ? GULL : SVAK); u.Tekst(tast, x + b - 16, Y + 10, SVAK, 1); };
		Rad(y + 46, Fig::Soldat, "Train infantry", "10 equipment, 8k men", "Q", Knp::Tren, a.utstyr >= PRIS_INF && a.mannskap >= FOLK_INF); Rad(y + 76, Fig::Panser, "Train tanks", "26 equipment, 5k men", "E", Knp::Panser, a.utstyr >= PRIS_PAN && a.mannskap >= FOLK_PAN); Rad(y + 106, Fig::Fabrikk, "Build factory", "40 equipment", "R", Knp::Bygg, a.utstyr >= PRIS_FAB);
		u.Tekst(a.trening.empty() ? "Nothing in training" : "In training: " + std::to_string(a.trening.size()), x + 10, y + 140, SVAK); for (size_t i = 0; i < a.trening.size() && i < 9; ++i) Maaler(x + 10 + static_cast<int>(i) * 21, y + 153, 18, 1 - a.trening[i].dager / (a.trening[i].panser ? DAGER_PAN : DAGER_INF), a.trening[i].panser ? GULL : GRONN); if (Boks(x + 8, y + 162, b - 16, 22, Knp::Alle, 0)) hint = "Select every division (A)"; u.Tekst("Select whole army", x + b / 2, y + 169, KREM, 0.5); return;
	}
	const double vi = v.Makt(v.spiller), de = v.Makt(fokus); u.Tekst("Divisions", x + 10, y + 48, SVAK); u.Tekst(std::to_string(a.divisjoner), x + b - 10, y + 48, KREM, 1); u.Tekst("Factories", x + 10, y + 61, SVAK); u.Tekst(std::to_string(static_cast<int>(a.fabrikker + 0.5)), x + b - 10, y + 61, KREM, 1); u.Tekst("Provinces", x + 10, y + 74, SVAK); u.Tekst(std::to_string(a.provinser), x + b - 10, y + 74, KREM, 1);
	u.Tekst("Strength against you", x + 10, y + 91, SVAK); const double del = vi / std::max(0.1, vi + de); u.Flate(x + 10, y + 104, b - 20, 5, ROD); u.Flate(x + 10, y + 104, static_cast<int>((b - 20) * del), 5, GRONN); u.Tekst(del > 0.62 ? "You are much stronger" : del > 0.52 ? "You are a bit stronger" : del > 0.42 ? "A fair fight" : "They are stronger", x + 10, y + 113, del > 0.52 ? GOD : del > 0.42 ? GULL : VOND);
	if (krig) { const bool ja = v.VilHaFred(v.spiller, fokus); if (Boks(x + 8, y + 129, b - 16, 22, Knp::Fred, fokus, true, false, ja ? 0x2c6a4c : PANEL)) hint = ja ? "They will accept. You keep the land you hold" : "They will refuse for now"; u.Figur_(Fig::Fredsdue, x + 28, y + 145); u.Tekst("Offer peace", x + b / 2 + 6, y + 136, KREM, 0.5); }
	else { if (Boks(x + 8, y + 129, b - 16, 22, Knp::Krig, fokus, true, false, 0x9a3038)) hint = "Their neighbours may join them.\nEvery war makes others trust you less"; u.Figur_(Fig::Sverd, x + 28, y + 147); u.Tekst("Declare war", x + b / 2 + 6, y + 136, KREM, 0.5); }
}

void Spill::TegnValgte()
{
	const int n = static_cast<int>(valgt.size()), kol = std::min(n, std::max(3, std::min(9, (u.b - 200) / 52))), rader = std::min(2, (n + kol - 1) / kol), b = std::max(268, kol * 50 + 14), h = 72 + rader * 40, x = 8, y = u.h - h - 8; Felt_(x, y, b, h);
	u.Tekst(n == 1 ? "1 division" : std::to_string(n) + " divisions", x + 10, y + 9, GULL); int hold = 0, ang = 0; for (int id : valgt) { const Divisjon* q = v.Finn(id); hold += q->ordre == Ordre::Hold; ang += q->ordre == Ordre::Angrip; } const Plan* plan = v.FinnPlan(ValgtPlan()); if (plan) for (int id : valgt) if (v.Finn(id)->plan != plan->id) { plan = nullptr; break; }
	u.Tekst(plan ? plan->aktiv ? v.Krig(v.spiller, plan->mot) ? "Attacking " + v.l[plan->mot].navn : "Ready, waiting for war" : "Front line: " + v.l[plan->mot].navn : ang == n ? "Advancing on their own" : hold == n ? "Holding the front" : "Right-click a province to move", x + 84, y + 9, SVAK);
	const int bb = (b - 28) / 3; if (Boks(x + 8, y + 22, bb, 20, Knp::Angrip, 0, true, ang == n, 0x9a3038)) hint = "Advance (G): they find weak spots and attack by themselves"; u.Tekst("Advance", x + 8 + bb / 2, y + 28, ang == n ? MORK : KREM, 0.5, 1, false); if (Boks(x + 14 + bb, y + 22, bb, 20, Knp::Hold, 0, true, hold == n)) hint = "Hold (H): they spread out along the front and defend"; u.Tekst("Hold front", x + 14 + bb + bb / 2, y + 28, hold == n ? MORK : KREM, 0.5, 1, false); if (Boks(x + 20 + bb * 2, y + 22, bb, 20, Knp::Stans, 0)) hint = "Stop, leave the battle plan and wait for your orders"; u.Tekst("Stop", x + 20 + bb * 2 + bb / 2, y + 28, KREM, 0.5, 1, false);
	if (Boks(x + 8, y + 46, bb, 20, Knp::Frontlinje, 0, true, tegner == 1)) hint = "Draw a front line along a border (Z). Works in peace too"; u.Tekst("Front line", x + 8 + bb / 2, y + 52, tegner == 1 ? MORK : KREM, 0.5, 1, false); if (Boks(x + 14 + bb, y + 46, bb, 20, Knp::Angrepslinje, 0, true, tegner == 2)) hint = "Draw the line they should reach (X)"; u.Tekst("Attack line", x + 14 + bb + bb / 2, y + 52, tegner == 2 ? MORK : KREM, 0.5, 1, false);
	{ const bool gaar = plan && plan->aktiv; if (Boks(x + 20 + bb * 2, y + 46, bb, 20, Knp::Planstart, plan ? plan->id : 0, plan != nullptr, false, gaar ? 0x9a3038 : 0x2c6a4c)) hint = plan ? gaar ? "Stop the attack and hold (C)" : "Start the attack (C). In peace it waits for the war" : "Draw a front line first (Z)"; u.Tekst(gaar ? "Stop plan" : "Start plan", x + 20 + bb * 2 + bb / 2, y + 52, plan ? KREM : SVAK, 0.5, 1, false); }
	for (int i = 0; i < std::min(n, kol * 2); ++i)
	{
		const Divisjon& q = *v.Finn(valgt[static_cast<size_t>(i)]); const int X = x + 8 + (i % kol) * 50, Y = y + 70 + (i / kol) * 40; if (i == kol * 2 - 1 && n > kol * 2) { u.Tekst("+" + std::to_string(n - i), X + 23, Y + 14, KREM, 0.5); break; } if (Boks(X, Y, 46, 36, Knp::Kort, q.id, true, false, q.kamp ? 0x5a2438 : PANEL)) hint = std::string(q.panser ? "Tank division" : "Infantry division") + (q.avskaaret ? "\nCut off! No supplies" : q.trekker ? "\nRetreating" : q.kamp ? "\nIn battle" : "") + "\nGreen: will to fight. Yellow: strength";
		u.Figur_(v.p[q.prov].hav ? Fig::Skip : q.panser ? Fig::Panser : Fig::Soldat, X + 23, Y + (q.panser ? 23 : 25), Farge(q.land)); Maaler(X + 5, Y + 27, 36, q.org / 100, q.avskaaret ? VOND : GRONN, 2); Maaler(X + 5, Y + 31, 36, q.styrke, GULL, 2); if (q.avskaaret) u.Figur_(Fig::Hodeskalle, X + 39, Y + 13);
	}
}

void Spill::TegnLite()
{
	const int x = u.b - 176, y = u.h - 96; Felt_(x, y, 168, 88); const auto& l = kart.Lite(); for (int j = 0; j < 80; ++j) for (int i = 0; i < 160; ++i) u.P(x + 4 + i, y + 4 + j, l[static_cast<size_t>(j) * 160 + i]); const double k = 160.0 / v.B; const int b = static_cast<int>(u.b / zoom * k), h = static_cast<int>(u.h / zoom * k), cx = static_cast<int>(kx * k), cy = static_cast<int>(ky * k);
	for (int i = 0; i <= b && b < 160; ++i) for (int s : {cy - h / 2, cy + h / 2}) if (s >= 0 && s < 80) u.P(x + 4 + ((cx - b / 2 + i) % 160 + 160) % 160, y + 4 + s, 0xffffff); for (int j = -h / 2; j <= h / 2 && b < 160; ++j) for (int s : {cx - b / 2, cx - b / 2 + b}) if (cy + j >= 0 && cy + j < 80) u.P(x + 4 + (s % 160 + 160) % 160, y + 4 + cy + j, 0xffffff);
	if (nede && !drar && nx >= x + 4 && nx < x + 164 && ny >= y + 4) nede = false; if (taster[0] || taster[1]) return;
}

void Spill::TegnMeldinger()
{
	int y = 36; if (!fanfarer.empty())
	{
		const Fanfare& f = fanfarer[0]; const float inn = static_cast<float>(std::min({1.0, f.alder * 5, (3.6 - f.alder) * 3})); const int b = std::max(220, Lerret::Bredde(f.b) + 90), x = u.b / 2 - b / 2, Y = 54 - static_cast<int>((1 - inn) * 90); u.Panel(x, Y, b, 54, f.god ? 0x1f4a3c : 0x5a1f30, 0.95f); u.Flate(x + 4, Y + 4, b - 8, 1, f.god ? GULL : ROD); u.Flate(x + 4, Y + 49, b - 8, 1, f.god ? GULL : ROD); Flagget(f.flagg, x + 14, Y + 13, true); u.Tekst(f.a, x + 66 + (b - 80) / 2, Y + 13, f.god ? GULL : 0xffb0a0, 0.5, 2); u.Tekst(f.b, x + 66 + (b - 80) / 2, Y + 35, KREM, 0.5);
	}
	for (const Melding& m : meldinger) { const float a = static_cast<float>(std::min(1.0, (7 - m.alder) * 1.5)); const int b = Lerret::Bredde(m.t) + (m.flagg >= 0 ? 40 : 16), x = 8; u.Flate(x, y, b, 18, MORK, 0.78f * a); if (m.flagg >= 0) Flagget(m.flagg, x + 6, y + 2); u.Tekst(m.t, x + (m.flagg >= 0 ? 32 : 8), y + 5, m.f, 0, 1, true, a); y += 20; }
}

void Spill::TegnVelg()
{
	const int b = 330, x = u.b / 2 - b / 2; Felt_(x, 10, b, 46); u.Tekst("THE LONG FRONT", u.b / 2, 19, GULL, 0.5, 2); u.Tekst("Choose any country on the map", u.b / 2, 41, KREM, 0.5);
	const int k = 104, X0 = u.b / 2 - k * 3; Felt_(X0 - 6, u.h - 66, k * 6 + 8, 58); for (int i = 0; i < 6; ++i) { int a = 0; for (int n = 0; n < static_cast<int>(v.l.size()); ++n) if (v.l[n].merke == FORESLAG[i]) a = n; const int x1 = X0 + i * k, y1 = u.h - 60; Boks(x1, y1, k - 4, 44, Knp::Velg, a, true, fokus == a); Flagget(a, x1 + 7, y1 + 9); u.Tekst(v.l[a].navn, x1 + 32, y1 + 9, fokus == a ? MORK : KREM, 0, 1, fokus != a); u.Tekst(VANSKE[i], x1 + 32, y1 + 25, fokus == a ? 0x6b3a14 : VANSKE[i][0] == 'H' ? VOND : VANSKE[i][0] == 'M' ? GULL : GOD, 0, 1, fokus != a); }
	if (!lagret.empty()) { Felt_(8, 10, 140, 36); Boks(14, 16, 128, 24, Knp::Fortsett, 0, true, false, 0x2c6a4c); u.Tekst("Continue last game", 78, 24, KREM, 0.5); } Boks(u.b - 30, 10, 22, 20, Knp::Meny, 0); for (int i = 0; i < 3; ++i) u.Flate(u.b - 25, 15 + i * 4, 12, 2, KREM);
	if (fokus < 0) return; const Land& a = v.l[fokus]; const int h = 132, y = u.h - 66 - h - 8, xx = u.b / 2 - 110; Felt_(xx, y, 220, h); Flagget(fokus, xx + 12, y + 12, true); u.Tekst(a.navn, xx + 62, y + 16, GULL); u.Tekst("Capital: " + v.p[a.hovedstad].by, xx + 62, y + 30, SVAK); u.Tekst("Divisions", xx + 12, y + 52, SVAK); u.Tekst(std::to_string(a.divisjoner), xx + 208, y + 52, KREM, 1); u.Tekst("Factories", xx + 12, y + 65, SVAK); u.Tekst(std::to_string(static_cast<int>(a.fabrikker + 0.5)), xx + 208, y + 65, KREM, 1); u.Tekst("Provinces", xx + 12, y + 78, SVAK); u.Tekst(std::to_string(a.provinser), xx + 208, y + 78, KREM, 1); Boks(xx + 10, y + 98, 200, 26, Knp::Start, fokus, true, false, 0x2c6a4c); u.Tekst("Play as " + a.navn, xx + 110, y + 107, KREM, 0.5);
}

void Spill::TegnMeny()
{
	u.Flate(0, 0, u.b, u.h, 0x0a0a1e, 0.55f); const bool tapt = modus == Modus::Spill && !v.l[v.spiller].lever; const int b = 236, h = tapt ? 130 : 232, x = u.b / 2 - b / 2, y = u.h / 2 - h / 2; Felt_(x, y, b, h); int Y = y + 40; const auto Linje = [&](const std::string& t, Knp k, uint32_t f = PANEL) { Boks(x + 18, Y, b - 36, 22, k, 0, true, false, f); u.Tekst(t, x + b / 2, Y + 7, KREM, 0.5); Y += 26; };
	u.Tekst(tapt ? "YOUR COUNTRY HAS FALLEN" : "THE LONG FRONT", x + b / 2, y + 16, tapt ? VOND : GULL, 0.5, tapt ? 1 : 2); if (tapt) { Linje("Choose a new country", Knp::Nytt, 0x2c6a4c); Linje("Quit", Knp::Avslutt); return; }
	Linje(modus == Modus::Spill ? "Resume" : "Back", Knp::Videre, 0x2c6a4c); if (modus == Modus::Spill) Linje("Choose a new country", Knp::Nytt); Linje(lydPaa ? "Sound: on" : "Sound: off", Knp::Lydknapp); Linje("Full screen or window (F11)", Knp::Skjerm); Linje(modus == Modus::Spill ? "Save and quit" : "Quit", Knp::Avslutt); u.Tekst("Left-click: select    Right-click: move", x + b / 2, y + h - 48, SVAK, 0.5); u.Tekst("Drag: select many    Z, X, C: battle plan", x + b / 2, y + h - 34, SVAK, 0.5); u.Tekst("Arrows or screen edge: look around", x + b / 2, y + h - 20, SVAK, 0.5);
}
}
