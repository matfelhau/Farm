#include "Verden.h"

#include <algorithm>
#include <cmath>
#include <queue>
#include <sstream>

namespace front
{
bool Verden::Les(const std::string& tekst)
{
	std::istringstream s(tekst); std::string linje; int land = 0, alle = 0, nl = 0, np = 0; p.clear(); l.clear(); p.emplace_back();
	while (std::getline(s, linje))
	{
		std::istringstream q(linje); char t = 0; q >> t;
		if (t == 'K') { q >> B >> H >> land >> alle >> nl; landprov = land; }
		else if (t == 'L') { Land a; double f; q >> a.merke >> f >> a.hovedstad >> a.bnp >> a.folk; a.farge = static_cast<uint32_t>(f); a.hjem = a.hovedstad; std::getline(q >> std::ws, a.navn); l.push_back(a); }
		else if (t == 'P') { Provins a; q >> a.eier >> a.x >> a.y >> a.terreng >> a.verdi >> a.byx >> a.byy; std::string n; std::getline(q >> std::ws, n); const size_t k = n.find('|'); if (k == std::string::npos) return false; a.navn = n.substr(0, k); a.by = n.substr(k + 1); a.hjem = a.kontroll = a.eier; p.push_back(a); ++np; }
		else if (t == 'S') { Provins a; a.hav = true; a.eier = a.kontroll = -1; q >> a.x >> a.y; p.push_back(a); }
		else if (t == 'N') { int a, b; q >> a; while (q >> b) { p[a].nabo.push_back(b); p[b].nabo.push_back(a); } }
	}
	for (Provins& a : p) if (!a.hav) for (int b : a.nabo) a.kyst |= p[b].hav;
	return land > 0 && np == land && static_cast<int>(p.size()) == alle + 1 && static_cast<int>(l.size()) == nl;
}

void Verden::Start(int sp, unsigned fro)
{
	r = fro | 1; for (int n = 0; n < 8; ++n) Rnd(); spiller = sp; timer = 0; nesteId = 1; maal = 0; d.clear(); planer.clear(); nestePlan = 1; slag.clear(); hendelser.clear(); krig.assign(l.size() * l.size(), 0); i.assign(p.size(), {}); endret = true; nyEier.clear();
	for (Provins& a : p) if (!a.hav) a.kontroll = a.eier = a.hjem; // en ny verden begynner med de ekte grensene
	for (int n = 0; n < static_cast<int>(l.size()); ++n) { Land& a = l[n]; a.lever = true; a.hovedstad = a.hjem; a.blokk = -1; a.trussel = 0; a.ekstrafabrikk = a.tatt = a.felt = 0; a.trening.clear(); a.mannskap = std::max(12.0, a.folk / 1000 * 0.004); a.utstyr = 12; nyEier.push_back(n); }
	Tell();
	for (int n = 0; n < static_cast<int>(l.size()); ++n)
	{
		const Land& a = l[n]; int antall = std::min(60, static_cast<int>(1.5 + std::sqrt(a.folk / 1e6) * 1.15 + a.fabrikker * 0.55)); if (n == spiller) antall += 3; antall = std::min(antall, 2 + a.provinser * 3);
		std::vector<int> steder{a.hovedstad}; for (int q = 1; q <= landprov; ++q) if (p[q].eier == n) { bool grense = false; for (int k : p[q].nabo) grense |= !p[k].hav && p[k].eier != n; if (grense) steder.push_back(q); }
		if (steder.size() == 1) for (int q = 1; q <= landprov; ++q) if (p[q].eier == n && p[q].verdi) steder.push_back(q);
		const size_t hopp = std::max<size_t>(1, (steder.size() - 1) / std::max(1, antall - 1)); for (int k = 0; k < antall; ++k) Ny(n, k == 0 ? steder[0] : steder[(1 + (k - 1) * hopp) % steder.size()], k % 5 == 3 && a.fabrikker >= 3);
	}
	Land& s = l[spiller]; s.utstyr += 40; s.mannskap += 40; if (s.fabrikker < 6) s.ekstrafabrikk += static_cast<int>(6 - s.fabrikker); Tell(); startprov = std::max(1, s.provinser); Fordel();
}

void Verden::Ny(int land, int prov, bool panser) { Divisjon q; q.id = nesteId++; q.land = land; q.prov = prov; q.panser = panser; i[prov].push_back(static_cast<int>(d.size())); d.push_back(q); ++l[land].felt; }
Divisjon* Verden::Finn(int id) { for (Divisjon& q : d) if (q.id == id) return &q; return nullptr; }
void Verden::Fordel() { for (auto& a : i) a.clear(); for (int n = 0; n < static_cast<int>(d.size()); ++n) i[d[n].prov].push_back(n); }
void Verden::Rydd() { const size_t f = d.size(); d.erase(std::remove_if(d.begin(), d.end(), [](const Divisjon& q) { return q.styrke <= 0.0f; }), d.end()); if (d.size() != f) Fordel(); }

void Verden::Tell()
{
	std::vector<double> verdi(l.size(), 0); for (int n = 1; n <= landprov; ++n) verdi[p[n].eier] += p[n].verdi + 0.15; // fabrikkene følger byene
	std::vector<double> egen(l.size()); for (size_t n = 0; n < l.size(); ++n) { Land& a = l[n]; egen[n] = a.lever ? std::max(1.0, std::sqrt(a.bnp) / 100.0) : 0.0; a.provinser = a.divisjoner = 0; a.fabrikker = a.lever ? a.ekstrafabrikk + a.tatt : 0; }
	for (int n = 1; n <= landprov; ++n) { const Provins& a = p[n]; ++l[a.kontroll].provinser; const double f = egen[a.eier] * (a.verdi + 0.15) / std::max(0.15, verdi[a.eier]); l[a.kontroll].fabrikker += a.kontroll == a.eier ? f : f * 0.5; }
	for (const Divisjon& q : d) ++l[q.land].divisjoner;
}

bool Verden::IKrig(int a) const { for (size_t n = 0; n < l.size(); ++n) if (krig[a * l.size() + n]) return true; return false; }
bool Verden::Nabo(int a, int b) const { for (int n = 1; n <= landprov; ++n) if (p[n].kontroll == a) for (int k : p[n].nabo) if (!p[k].hav && p[k].kontroll == b) return true; return false; }
double Verden::Makt(int land) const { double m = 0; for (const Divisjon& q : d) if (q.land == land) m += (q.panser ? 2.2 : 1.0) * q.styrke; return m; }

void Verden::Erklaer(int a, int b)
{
	if (a == b || !l[a].lever || !l[b].lever || Krig(a, b)) return; if (Venn(a, b)) l[a].blokk = -1;
	SettKrig(a, b, true); hendelser.push_back({Skjer::Krig, a, b, 0}); int med = 0;
	std::vector<char> naer(l.size(), 0); for (int n = 1; n <= landprov; ++n) if (p[n].kontroll == b) for (int k : p[n].nabo) if (!p[k].hav) naer[p[k].kontroll] = 1;
	for (int c = 0; c < static_cast<int>(l.size()); ++c)
	{
		if (c == a || c == b || !l[c].lever || Krig(c, a) || Krig(c, b)) continue;
		const bool gammel = l[b].blokk >= 0 && l[c].blokk == l[b].blokk; if (!gammel && (c == spiller || !naer[c] || med >= 2 || l[c].blokk >= 0 || IKrig(c) || Rnd() > 0.06 + l[a].trussel)) continue;
		if (l[b].blokk < 0) l[b].blokk = b; l[c].blokk = l[b].blokk; SettKrig(a, c, true); ++med; hendelser.push_back({Skjer::Blandet, c, a, b});
	}
	l[a].trussel = std::min(0.75f, l[a].trussel + 0.1f);
}

bool Verden::VilHaFred(int a, int b) const
{
	int min = 0, din = 0; for (int n = 1; n <= landprov; ++n) { if (p[n].eier == a && p[n].kontroll == b) ++min; if (p[n].eier == b && p[n].kontroll == a) ++din; }
	const double A = Makt(a), Bm = Makt(b) + 0.1; return din >= min && (A > Bm * 0.85 || din > 0); // den som taper, tar imot fred
}
bool Verden::Fred(int a, int b)
{
	if (!Krig(a, b) || !VilHaFred(a, b)) return false; SettKrig(a, b, false);
	for (int n = 1; n <= landprov; ++n) { Provins& q = p[n]; if ((q.eier == a && q.kontroll == b) || (q.eier == b && q.kontroll == a)) { nyEier.push_back(q.eier); nyEier.push_back(q.kontroll); q.eier = q.kontroll; } }
	for (Divisjon& q : d) if ((q.land == a || q.land == b) && !KanInn(q.land, q.prov)) { q.prov = l[q.land].hovedstad; q.rute.clear(); q.frem = 0; }
	for (int c : {a, b}) if (p[l[c].hovedstad].eier != c) { int best = 0; for (int n = 1; n <= landprov; ++n) if (p[n].eier == c && (!best || p[n].verdi > p[best].verdi)) best = n; if (best) l[c].hovedstad = best; }
	for (Divisjon& q : d) if ((q.land == a || q.land == b) && !KanInn(q.land, q.prov)) q.prov = l[q.land].hovedstad;
	Fordel(); Tell(); endret = true; for (Plan& q : planer) if (a == spiller || b == spiller) if (q.mot == a || q.mot == b) { q.aktiv = false; q.maal.clear(); q.omraade.clear(); q.strek.clear(); } hendelser.push_back({Skjer::Fred, a, b, 0}); return true;
}

bool Verden::Tren(int land, bool panser)
{
	Land& a = l[land]; const float u = panser ? PRIS_PAN : PRIS_INF, f = panser ? FOLK_PAN : FOLK_INF; if (!a.lever || a.utstyr < u || a.mannskap < f || a.divisjoner + static_cast<int>(a.trening.size()) >= Tak(land)) return false;
	a.utstyr -= u; a.mannskap -= f; a.trening.push_back({panser, panser ? DAGER_PAN : DAGER_INF}); return true;
}
bool Verden::Bygg(int land) { Land& a = l[land]; if (!a.lever || a.utstyr < PRIS_FAB) return false; a.utstyr -= PRIS_FAB; ++a.ekstrafabrikk; a.fabrikker += 1; if (land == spiller) hendelser.push_back({Skjer::Fabrikk, land, 0, a.hovedstad}); return true; }

// ------------------------------------------------ bevegelse
double Verden::Avstand(int a, int b) const { double x = std::abs(p[a].x - p[b].x); x = std::min(x, B - x); return std::hypot(x, p[a].y - p[b].y); }
double Verden::Reise(int fra, int til, bool panser) const
{
	const double a = std::min(170.0, std::max(18.0, Avstand(fra, til))); if (p[til].hav || p[fra].hav) return a * 0.33 + (p[fra].hav != p[til].hav ? 10 : 0);
	static const double T[5] = {1.0, 1.25, 1.7, 1.15, 1.4}; return a * 0.8 * T[p[til].terreng] * (panser ? 0.55 : 1.0);
}
bool Verden::KanInn(int land, int prov) const { const Provins& a = p[prov]; return a.hav || Venn(land, a.kontroll) || Krig(land, a.kontroll); }
std::vector<int> Verden::Vei(int land, int fra, int til) const
{
	if (fra == til || !KanInn(land, til)) return {}; std::vector<float> kost(p.size(), 1e9f); std::vector<int> bak(p.size(), 0); using K = std::pair<float, int>; std::priority_queue<K, std::vector<K>, std::greater<K>> ko; kost[fra] = 0; ko.push({0.f, fra});
	while (!ko.empty())
	{
		const auto [k, n] = ko.top(); ko.pop(); if (k > kost[n]) continue; if (n == til) break;
		for (int m : p[n].nabo) { if (!KanInn(land, m)) continue; float ny = k + static_cast<float>(Reise(n, m, false)); if (!p[m].hav && Krig(land, p[m].kontroll)) ny += 60; if (p[m].hav && !p[n].hav) ny += 40; if (ny < kost[m]) { kost[m] = ny; bak[m] = n; ko.push({ny, m}); } }
	}
	if (kost[til] > 9e8f) return {}; std::vector<int> v; for (int n = til; n != fra; n = bak[n]) v.push_back(n); std::reverse(v.begin(), v.end()); return v;
}
bool Verden::Flytt(Divisjon& q, int til)
{
	if (q.trekker) return false; if (til == q.prov) { q.plan = 0; q.rute.clear(); q.frem = 0; return true; }
	std::vector<int> v = Vei(q.land, q.prov, til); if (v.empty()) return false; q.plan = 0; if (q.rute.empty() || q.rute[0] != v[0]) q.frem = 0; q.rute = v; return true;
}

void Verden::Ta(int land, int prov)
{
	Provins& a = p[prov]; if (a.hav || Venn(land, a.kontroll) || !Krig(land, a.kontroll)) return; const int for_ = a.kontroll;
	a.kontroll = a.eier != land && Venn(land, a.eier) && l[a.eier].lever ? a.eier : land; endret = true; hendelser.push_back({Skjer::Tatt, land, for_, prov});
}

void Verden::Gaa()
{
	for (int n = 0; n < static_cast<int>(d.size()); ++n)
	{
		Divisjon& q = d[n]; if (q.rute.empty() || q.styrke <= 0) continue; const int m = q.rute[0];
		if (!KanInn(q.land, m)) { q.rute.clear(); q.frem = 0; q.trekker = false; continue; }
		if (!q.trekker && !p[m].hav && Fiende(q.land, m)) { q.frem = std::min(q.frem, 0.35f); continue; } // må vinne slaget først
		q.frem += static_cast<float>((!p[m].hav && Krig(q.land, p[m].kontroll) ? 0.6 : 1.0) / Reise(q.prov, m, q.panser)); if (q.frem < 1) continue;
		q.frem = 0; auto& f = i[q.prov]; f.erase(std::remove(f.begin(), f.end(), n), f.end()); q.prov = m; i[m].push_back(n); q.rute.erase(q.rute.begin()); if (q.rute.empty()) q.trekker = false; Ta(q.land, m);
	}
}

void Verden::Trekk(Divisjon& q)
{
	int best = 0; double b = 1e9; for (int m : p[q.prov].nabo) { if (p[m].hav || !Venn(q.land, p[m].kontroll) || Fiende(q.land, m)) continue; const double k = Avstand(m, l[q.land].hovedstad) + i[m].size() * 25; if (k < b) { b = k; best = m; } }
	if (!best) { q.styrke = 0; ++l[q.land].felt; hendelser.push_back({Skjer::Knust, q.land, 0, q.prov}); return; } // omringet
	if (q.land == spiller) hendelser.push_back({Skjer::Trakk, q.land, 0, q.prov}); q.rute = {best}; q.frem = 0.3f; q.trekker = true; q.org = 5;
}

void Verden::Kamp()
{
	for (Divisjon& q : d) q.kamp = false; std::vector<std::vector<int>> mot(p.size()); std::vector<int> steder;
	for (int n = 0; n < static_cast<int>(d.size()); ++n) { const Divisjon& q = d[n]; if (q.rute.empty() || q.trekker || q.styrke <= 0 || p[q.rute[0]].hav || !Fiende(q.land, q.rute[0])) continue; if (mot[q.rute[0]].empty()) steder.push_back(q.rute[0]); mot[q.rute[0]].push_back(n); }
	const std::vector<Slag> gamle = std::move(slag); slag.clear();
	for (int s : steder)
	{
		std::vector<int> A, D; std::vector<int> fra; const int land = d[mot[s][0]].land; // bare de som er på samme side som den første
		for (int n : mot[s]) { const Divisjon& q = d[n]; if (!Venn(land, q.land)) continue; int her = 0; for (int k : A) her += d[k].prov == q.prov; if (her >= 5) continue; A.push_back(n); if (std::find(fra.begin(), fra.end(), q.prov) == fra.end()) fra.push_back(q.prov); }
		for (int n : i[s]) if (Krig(land, d[n].land) && d[n].styrke > 0 && D.size() < 7) D.push_back(n);
		if (D.empty()) continue; static const double T[5] = {1.0, 0.78, 0.55, 0.95, 0.85}, TP[5] = {1.0, 0.6, 0.35, 1.1, 0.7}; double a = 0, f = 0, oa = 0, od = 0;
		for (int n : A) { Divisjon& q = d[n]; q.kamp = true; oa += q.org; a += (q.panser ? 2.7 * TP[p[s].terreng] : T[p[s].terreng]) * (0.35 + 0.65 * q.styrke) * (p[q.prov].hav ? 0.5 : 1.0) * (q.avskaaret ? 0.6 : 1.0); }
		for (int n : D) { Divisjon& q = d[n]; q.kamp = true; od += q.org; f += (q.panser ? 1.3 : 1.2) * (0.35 + 0.65 * q.styrke) * (q.avskaaret ? 0.55 : 1.0) * (q.trekker ? 0.4 : 1.0); }
		a *= 1.0 + 0.2 * (fra.size() - 1.0); a *= 0.8 + 0.4 * Rnd(); f *= 0.8 + 0.4 * Rnd(); const float ta = static_cast<float>(1.5 * f / A.size()), td = static_cast<float>(1.35 * a / D.size());
		for (int n : A) { Divisjon& q = d[n]; q.org -= ta; q.styrke -= ta * 0.0022f; if (q.org <= 5) { q.org = 5; if (p[q.prov].hav) Trekk(q); else { q.rute.clear(); q.frem = 0; } } }
		for (int n : D) { Divisjon& q = d[n]; q.org -= td; q.styrke -= td * 0.0026f; if (q.org <= 0) { q.org = 0; if (!q.trekker) Trekk(q); } }
		slag.push_back({s, land, d[D[0]].land, static_cast<float>(oa / std::max(1.0, oa + od))});
		if (std::none_of(gamle.begin(), gamle.end(), [s](const Slag& g) { return g.prov == s; }) && (land == spiller || d[D[0]].land == spiller)) hendelser.push_back({Skjer::Slag, land, d[D[0]].land, s});
	}
	for (Divisjon& q : d)
	{
		if (q.styrke < 0.08f) { if (q.styrke > 0) hendelser.push_back({Skjer::Knust, q.land, 0, q.prov}); q.styrke = 0; continue; } if (q.kamp) continue;
		if (q.avskaaret) { q.org = std::max(15.0f, q.org - 0.6f); q.styrke -= 0.0015f; continue; }
		q.org = std::min(100.0f, q.org + (q.rute.empty() ? 1.5f : 0.5f)); Land& a = l[q.land]; const float u = q.panser ? PRIS_PAN : PRIS_INF, m = std::min(0.004f, 1.0f - q.styrke);
		if (m > 0 && a.utstyr > u * m && a.mannskap > FOLK_INF * m) { a.utstyr -= u * m * 0.7; a.mannskap -= FOLK_INF * m; q.styrke += m; }
	}
}

void Verden::Forsyning()
{
	// en gruppe provinser uten by med havn eller hovedstad er avskåret
	std::vector<char> sett(p.size(), 0), ok(p.size(), 1);
	for (int n = 1; n <= landprov; ++n)
	{
		if (sett[n] || !IKrig(p[n].kontroll)) continue; const int land = p[n].kontroll; std::vector<int> g{n}; sett[n] = 1; bool bra = false;
		for (size_t k = 0; k < g.size(); ++k) { const Provins& a = p[g[k]]; bra |= g[k] == l[land].hovedstad || (a.kyst && a.verdi >= 2) || (a.kyst && a.eier == land); for (int m : a.nabo) if (!sett[m] && !p[m].hav && Venn(land, p[m].kontroll)) { sett[m] = 1; g.push_back(m); } }
		if (!bra && !Venn(land, spiller) && g.size() > 12) bra = true; if (!bra) for (int k : g) ok[k] = 0;
	}
	for (Divisjon& q : d) { const bool strand = p[q.prov].kyst; q.avskaaret = !ok[q.prov] && !strand; }
}

// ------------------------------------------------ hver dag
void Verden::Slutt(int a) { l[a].lever = false; l[a].blokk = -1; for (size_t n = 0; n < l.size(); ++n) SettKrig(a, static_cast<int>(n), false); for (Divisjon& q : d) if (q.land == a) q.styrke = 0; }
void Verden::Kapituler(int a)
{
	std::vector<int> tatt(l.size(), 0); for (int n = 1; n <= landprov; ++n) if (p[n].eier == a && p[n].kontroll != a && Krig(a, p[n].kontroll)) tatt[p[n].kontroll] += 1 + p[n].verdi;
	int v = -1; for (int n = 0; n < static_cast<int>(l.size()); ++n) if (tatt[n] && (v < 0 || tatt[n] > tatt[v])) v = n; if (v < 0) return;
	for (int n = 1; n <= landprov; ++n) { Provins& q = p[n]; if (q.eier == a) { q.eier = Krig(a, q.kontroll) ? q.kontroll : v; q.kontroll = q.eier; nyEier.push_back(q.eier); } else if (q.kontroll == a) q.kontroll = q.eier; }
	l[v].tatt += std::max(1, static_cast<int>(l[a].ekstrafabrikk * 0.5)); l[v].utstyr += l[a].utstyr * 0.5 + 12; l[v].mannskap += 10; Slutt(a); nyEier.push_back(a); endret = true; hendelser.push_back({a == spiller ? Skjer::Tapt : Skjer::Kapitulerte, a, v, l[a].hovedstad});
	for (Divisjon& q : d) if (q.styrke > 0 && !KanInn(q.land, q.prov)) { q.prov = l[q.land].hovedstad; q.rute.clear(); q.frem = 0; } Rydd(); Fordel(); Tell();
}

void Verden::Dag()
{
	Tell(); Forsyning(); const int n = static_cast<int>(l.size());
	for (int a = 0; a < n; ++a)
	{
		Land& q = l[a]; if (!q.lever) continue; q.utstyr += q.fabrikker * 0.42; q.mannskap += 0.25 + std::sqrt(q.folk / 1e6) * 0.12 + q.provinser * 0.01; q.trussel = std::max(0.0f, q.trussel - 0.0012f);
		for (size_t k = 0; k < q.trening.size();) { if ((q.trening[k].dager -= 1) > 0) { ++k; continue; } int s = q.hovedstad; if (!Venn(a, p[s].kontroll)) { s = 0; for (int m = 1; m <= landprov; ++m) if (p[m].kontroll == a && p[m].eier == a && (!s || p[m].verdi > p[s].verdi)) s = m; } if (s) { Ny(a, s, q.trening[k].panser); ++q.divisjoner; if (a == spiller) hendelser.push_back({Skjer::Trent, a, q.trening[k].panser, s}); } q.trening.erase(q.trening.begin() + k); }
		if (a != spiller) Produser(a);
	}
	for (int a = 0; a < n; ++a)
	{
		if (!l[a].lever || !IKrig(a)) continue; double har = 0, alt = 0; for (int m = 1; m <= landprov; ++m) if (p[m].eier == a) { const double v = p[m].verdi + 0.3; alt += v; if (!Krig(a, p[m].kontroll)) har += v; }
		const bool hoved = Krig(a, p[l[a].hovedstad].kontroll); if (alt <= 0 || (hoved && har < alt * 0.45) || har < alt * 0.2) Kapituler(a);
	}
	NyKrig(); Sjekkmaal();
}

void Verden::Produser(int a)
{
	Land& q = l[a]; const bool k = IKrig(a); if (q.divisjoner + static_cast<int>(q.trening.size()) < Tak(a) * (k ? 1.0 : 0.75)) Tren(a, q.fabrikker >= 3 && Rnd() < 0.35 && q.utstyr >= PRIS_PAN); else if (!k && q.utstyr > PRIS_FAB * 3 && q.ekstrafabrikk < 1 + q.provinser / 8) Bygg(a);
	q.utstyr = std::min(q.utstyr, 300.0);
}

void Verden::NyKrig()
{
	const int dag = timer / 24; if (dag < 25 || Rnd() > 0.05) return; int kriger = 0; const int n = static_cast<int>(l.size()); for (int a = 0; a < n; ++a) for (int b = a + 1; b < n; ++b) kriger += a != spiller && b != spiller && Krig(a, b); if (kriger > 6) return;
	for (int f = 0; f < 12; ++f)
	{
		const int a = static_cast<int>(Rnd() * n) % n; if (a == spiller || !l[a].lever || IKrig(a) || l[a].fabrikker < 2) continue; std::vector<int> mulig;
		for (int m = 1; m <= landprov; ++m) if (p[m].kontroll == a) for (int k : p[m].nabo) if (!p[k].hav) { const int b = p[k].kontroll; if (b != a && !Venn(a, b) && (b != spiller || dag > 75) && std::find(mulig.begin(), mulig.end(), b) == mulig.end()) mulig.push_back(b); }
		if (mulig.empty()) continue; const int b = mulig[static_cast<size_t>(Rnd() * mulig.size()) % mulig.size()]; if (Makt(a) > Makt(b) * 1.35) { Erklaer(a, b); return; }
	}
}

// ------------------------------------------------ motstanderne, og spillerens divisjoner som styrer seg selv
void Verden::Tenk(int a, const Plan* plan)
{
	const auto Styrt = [&](const Divisjon& q) { return plan ? q.plan == plan->id : !q.plan && (a != spiller || q.ordre != Ordre::Ingen); };
	const auto Angriper = [&](const Divisjon& q) { return plan ? q.plan == plan->id && plan->aktiv : !q.plan && (a != spiller || q.ordre == Ordre::Angrip); };
	std::vector<int> egne; for (int n : [&] { std::vector<int> v; for (int k = 0; k < static_cast<int>(d.size()); ++k) if (d[k].land == a && d[k].styrke > 0) v.push_back(k); return v; }()) if (Styrt(d[n])) egne.push_back(n);
	if (egne.empty()) return; const bool krigen = IKrig(a);
	const auto Kraft = [&](int prov, bool fiende) { double m = 0; for (int n : i[prov]) { const Divisjon& q = d[n]; if (fiende ? Krig(a, q.land) || (plan && q.land == plan->mot) : q.land == a) m += (q.panser ? 1.3 : 1.2) * (0.3 + 0.7 * q.styrke) * (0.3 + 0.7 * q.org / 100); } return m; };
	std::vector<int> front; std::vector<double> trenger; if (plan) for (int n : plan->front) { double t = 0; for (int m : p[n].nabo) if (!p[m].hav && Motpart(*plan, p[m].kontroll)) t += Kraft(m, true) * 0.6; front.push_back(n); trenger.push_back(1.0 + t + p[n].verdi * 0.15); }
	else if (krigen) for (int n = 1; n <= landprov; ++n) if (Venn(a, p[n].kontroll)) { double t = 0; bool f = false; for (int m : p[n].nabo) if (!p[m].hav && Krig(a, p[m].kontroll)) { f = true; t += Kraft(m, true) * 0.6; } if (f) { front.push_back(n); trenger.push_back(1.0 + t + p[n].verdi * 0.15); } }
	// angrep der vi er sterkest
	std::vector<char> brukt(d.size(), 0); const double mot = plan ? 1.0 : a == spiller ? 1.15 : 1.3; // en plan tør mer, for den har spilleren bestemt
	const auto Mulig = [&](int m) { if (p[m].hav || !Krig(a, p[m].kontroll)) return false; if (!plan) return true; if (!plan->aktiv || !Motpart(*plan, p[m].kontroll)) return false; if (plan->omraade.empty() || std::find(plan->omraade.begin(), plan->omraade.end(), m) != plan->omraade.end()) return true; for (int k : p[m].nabo) if (!p[k].hav && !Venn(a, p[k].kontroll)) return false; return true; }; // lommer som er igjen bak linjen, tas også
	 std::vector<std::pair<double, int>> maalene;
	for (int f : front) for (int m : p[f].nabo) if (Mulig(m) && std::none_of(maalene.begin(), maalene.end(), [m](auto& q) { return q.second == m; })) maalene.push_back({Kraft(m, true) - p[m].verdi * 0.25 + Rnd() * 0.8, m});
	std::sort(maalene.begin(), maalene.end());
	for (auto& [vekt, m] : maalene)
	{
		static const double T[5] = {1.0, 0.78, 0.55, 0.95, 0.85}; double k = 0; const double f = Kraft(m, true); std::vector<int> med; bool alt = false;
		for (int s : p[m].nabo) for (int n : i[s]) { Divisjon& q = d[n]; if (q.land != a || !Angriper(q) || q.trekker || brukt[n]) continue; if (!q.rute.empty()) { alt |= q.rute[0] == m; continue; } if (q.org < 55 || p[s].hav) continue; med.push_back(n); k += (q.panser ? 2.7 : 1.0) * T[p[m].terreng] * (0.35 + 0.65 * q.styrke) * q.org / 100; }
		if (med.empty()) continue; if (f <= 0) { if (alt) continue; med.resize(1); } else if (k < f * mot && !(alt && k > f * 0.5)) continue;
		for (int n : med) { d[n].rute = {m}; d[n].frem = 0; brukt[n] = 1; }
	}
	std::vector<double> her(front.size(), 0); std::vector<int> nr(p.size(), -1); for (size_t k = 0; k < front.size(); ++k) nr[front[k]] = static_cast<int>(k);
	for (int n : egne) { const Divisjon& q = d[n]; const int s = q.rute.empty() ? q.prov : q.rute.back(); if (nr[s] >= 0) her[nr[s]] += 1.2; }
	for (int n : egne)
	{
		Divisjon& q = d[n]; if (brukt[n] || !q.rute.empty() || q.trekker || q.kamp) continue; const int na = nr[q.prov]; if (na >= 0 && her[na] <= trenger[na] * 1.35) continue; // trengs der den står
		if (!front.empty())
		{
			// søk utover til den fronten som mangler mest folk
			std::vector<int> bak(p.size(), -1), g{q.prov}, dyp(p.size(), 0); bak[q.prov] = q.prov; int best = -1; double b = na >= 0 ? her[na] / trenger[na] - 0.45 : 1e9;
			for (size_t k = 0; k < g.size(); ++k) { const int s = g[k]; if (nr[s] >= 0 && s != q.prov) { const double v = her[nr[s]] / trenger[nr[s]] + dyp[s] * 0.09; if (v < b) { b = v; best = s; } } for (int m : p[s].nabo) if (bak[m] < 0 && !p[m].hav && Venn(a, p[m].kontroll)) { bak[m] = s; dyp[m] = dyp[s] + 1; g.push_back(m); } }
			if (best >= 0) { std::vector<int> v; for (int s = best; s != q.prov; s = bak[s]) v.push_back(s); std::reverse(v.begin(), v.end()); q.rute = v; q.frem = 0; her[nr[best]] += 1.2; if (na >= 0) her[na] -= 1.2; continue; }
			if (na >= 0) continue;
			if (plan) { int m = 0; double k = 1e9; for (size_t i_ = 0; i_ < front.size(); ++i_) { const double v = her[i_] / trenger[i_] + Avstand(q.prov, front[i_]) * 0.002; if (v < k) { k = v; m = front[i_]; } } std::vector<int> v = Vei(a, q.prov, m); if (!v.empty()) { q.rute = v; q.frem = 0; her[nr[m]] += 1.2; } continue; } // over havet når det ikke finnes en vei på land
		}
		if (plan) continue; if (p[q.prov].hav || (krigen && !plan && q.org > 90 && (a == spiller ? q.ordre == Ordre::Angrip : Rnd() < 0.05)))
		{
			// ingen vei over land: gå i land på nærmeste fiendekyst, helst flere sammen
			int best = 0; double b = 1e9; for (int m = 1; m <= landprov; ++m) if (p[m].kyst && Krig(a, p[m].kontroll)) { const double v = Avstand(q.prov, m) + Kraft(m, true) * 60 - p[m].verdi * 8; if (v < b) { b = v; best = m; } }
			if (best && b < (a == spiller ? 4000 : 900)) { const std::vector<int> v = Vei(a, q.prov, best); if (!v.empty()) { const int s = q.prov; int med = 0; for (int k : std::vector<int>(i[s])) if (d[k].land == a && d[k].rute.empty() && !d[k].kamp && d[k].org > 70 && Angriper(d[k]) && med++ < 5) { d[k].rute = v; d[k].frem = 0; } } }
		}
	}
}

// ------------------------------------------------ kampplanene
Plan* Verden::FinnPlan(int id) { for (Plan& q : planer) if (q.id == id) return &q; return nullptr; }
bool Verden::Motpart(const Plan& q, int k) const { return k == q.mot || (Krig(spiller, q.mot) && Krig(spiller, k) && Venn(q.mot, k)); }
std::vector<int> Verden::Grense(int mot) const { std::vector<int> g; for (int n = 1; n <= landprov; ++n) if (Venn(spiller, p[n].kontroll)) for (int m : p[n].nabo) if (!p[m].hav && p[m].kontroll == mot) { g.push_back(n); break; } return g; }

int Verden::LagPlan(const std::vector<int>& divisjoner, int mot, const std::vector<int>& front)
{
	if (mot < 0 || mot >= static_cast<int>(l.size()) || Venn(spiller, mot) || divisjoner.empty()) return 0; Plan q; q.mot = mot; q.grense = Grense(mot); q.hele = front.empty();
	for (int n : q.grense) if (q.hele || std::find(front.begin(), front.end(), n) != front.end()) q.front.push_back(n); if (q.front.empty()) return 0;
	q.id = nestePlan++; planer.push_back(q); Bli(q.id, divisjoner); return q.id;
}
void Verden::Bli(int plan, const std::vector<int>& divisjoner)
{
	if (!FinnPlan(plan)) return; for (int id : divisjoner) if (Divisjon* q = Finn(id); q && q->land == spiller) { q->plan = plan; q->ordre = Ordre::Ingen; if (!q->trekker && !q->kamp) { q->rute.clear(); q->frem = 0; } }
	RyddPlaner(); endret = true; if (const Plan* a = FinnPlan(plan)) Tenk(spiller, a); // de går med en gang, også når spillet står i pause
}
void Verden::RyddPlaner() { const size_t f = planer.size(); planer.erase(std::remove_if(planer.begin(), planer.end(), [&](const Plan& a) { return std::none_of(d.begin(), d.end(), [&](const Divisjon& q) { return q.plan == a.id; }); }), planer.end()); endret |= planer.size() != f; } // en plan uten folk forsvinner
void Verden::SlettPlan(int id) { for (Divisjon& q : d) if (q.plan == id) { q.plan = 0; if (!q.trekker) { q.rute.clear(); q.frem = 0; } } planer.erase(std::remove_if(planer.begin(), planer.end(), [id](const Plan& q) { return q.id == id; }), planer.end()); endret = true; }
void Verden::Sett(int id, bool ja) { Plan* q = FinnPlan(id); if (!q) return; q->aktiv = ja; if (!ja) for (Divisjon& a : d) if (a.plan == id && !a.trekker && !a.rute.empty() && !Venn(spiller, p[a.rute.back()].kontroll)) { a.rute.clear(); a.frem = 0; } endret = true; Tenk(spiller, q); }

bool Verden::Angrepslinje(int id, const std::vector<int>& provinser, const std::vector<std::pair<int, int>>& strek)
{
	Plan* q = FinnPlan(id); if (!q) return false; const auto Der = [&](int n) { return !p[n].hav && Motpart(*q, p[n].kontroll); };
	// avstanden fra fronten, gjennom landet som skal tas
	std::vector<int> E(p.size(), -1), D(p.size(), -1), nl(p.size(), 0), g; for (int n : q->front) { E[n] = 0; g.push_back(n); } for (size_t k = 0; k < g.size(); ++k) for (int m : p[g[k]].nabo) if (E[m] < 0 && Der(m)) { E[m] = E[g[k]] + 1; g.push_back(m); }
	std::vector<int> maal_; g.clear(); for (int n : provinser) if (Der(n) && E[n] > 0 && D[n] < 0) { D[n] = 0; nl[n] = n; maal_.push_back(n); g.push_back(n); } if (maal_.empty()) return false;
	for (size_t k = 0; k < g.size(); ++k) for (int m : p[g[k]].nabo) if (D[m] < 0 && Der(m)) { D[m] = D[g[k]] + 1; nl[m] = nl[g[k]]; g.push_back(m); }
	q->maal = maal_; q->strek = strek; q->omraade.clear(); for (int n : g) if (E[n] > 0 && E[n] + D[n] <= E[nl[n]] + 1) q->omraade.push_back(n); endret = true; return true; // det som ligger bak linjen, er ikke med
}

void Verden::NyFront(Plan& q)
{
	std::vector<int> g; for (int n = 1; n <= landprov; ++n) if (Venn(spiller, p[n].kontroll)) for (int m : p[n].nabo) if (!p[m].hav && Motpart(q, p[m].kontroll)) { g.push_back(n); break; }
	const auto I = [](const std::vector<int>& v, int n) { return std::binary_search(v.begin(), v.end(), n); }; std::sort(q.front.begin(), q.front.end()); std::sort(q.grense.begin(), q.grense.end());
	if (g.empty()) { q.front.erase(std::remove_if(q.front.begin(), q.front.end(), [&](int n) { return !Venn(spiller, p[n].kontroll); }), q.front.end()); q.grense.clear(); return; }
	if (g == q.grense && std::none_of(q.front.begin(), q.front.end(), [&](int n) { return !I(g, n); })) return; std::vector<int> ny; if (q.hele) ny = g; else for (int n : g)
	{
		// en tegnet linje følger med når grensen flytter seg, men kryper ikke bortover den delen som står stille
		bool med = I(q.front, n); if (!med && !I(q.grense, n)) for (int m : p[n].nabo) { if (p[m].hav) continue; med |= I(q.front, m); for (int k : p[m].nabo) med |= !p[k].hav && I(q.front, k); } if (med) ny.push_back(n);
	}
	if (ny.empty() && !q.front.empty()) { const int f = q.front[q.front.size() / 2]; ny = g; std::sort(ny.begin(), ny.end(), [&](int x, int y) { return Avstand(x, f) < Avstand(y, f); }); ny.resize(std::min(ny.size(), q.front.size())); std::sort(ny.begin(), ny.end()); } q.front = ny; q.grense = g; endret = true;
}

void Verden::Planene()
{
	std::vector<int> bort; for (Plan& q : planer)
	{
		if (std::none_of(d.begin(), d.end(), [&](const Divisjon& a) { return a.plan == q.id; })) { bort.push_back(q.id); continue; } NyFront(q); if (!l[q.mot].lever || q.front.empty()) { bort.push_back(q.id); hendelser.push_back({Skjer::PlanBort, q.mot, 0, 0}); continue; }
		if (q.aktiv && !q.maal.empty() && Krig(spiller, q.mot) && std::none_of(q.maal.begin(), q.maal.end(), [&](int n) { return Motpart(q, p[n].kontroll); })) { q.aktiv = false; hendelser.push_back({Skjer::PlanFerdig, q.mot, q.id, q.maal[q.maal.size() / 2]}); q.maal.clear(); q.omraade.clear(); q.strek.clear(); endret = true; }
		Tenk(spiller, &q);
	}
	for (int id : bort) SlettPlan(id);
}

void Verden::Time()
{
	++timer; Kamp(); Rydd(); Gaa(); const int n = static_cast<int>(l.size()); for (int a = 0; a < n; ++a) if (l[a].lever && (timer + a * 5) % 12 == 0 && IKrig(a)) Tenk(a); if (timer % 6 == 0 && l[spiller].lever) Planene(); if (timer % 24 == 0) Dag();
}

// ------------------------------------------------ mål i sikte
void Verden::Maalstand(double& naa, double& vil) const
{
	int hoved = 0, tatt = 0; for (const Land& a : l) hoved += p[a.hovedstad].kontroll == spiller; for (int n = 1; n <= landprov; ++n) tatt += p[n].kontroll == spiller && (p[n].eier != spiller); const int netto = l[spiller].provinser - startprov;
	switch (maal)
	{
	case 0: naa = IKrig(spiller); vil = 1; break;
	case 1: naa = std::max(tatt, netto); vil = 1; break;
	case 2: naa = hoved - 1; vil = 1; break;
	case 3: naa = l[spiller].provinser; vil = startprov * 2; break;
	case 4: naa = hoved; vil = 5; break;
	case 5: naa = l[spiller].fabrikker; vil = 40; break;
	case 6: naa = Andel(spiller) * 100; vil = 10; break;
	case 7: naa = Andel(spiller) * 100; vil = 25; break;
	default: naa = Andel(spiller) * 100; vil = 50; break;
	}
}
std::string Verden::Maaltekst() const { static const char* T[MAALENE + 1] = {"Declare war on a neighbour", "Take your first province", "Capture an enemy capital", "Double your land", "Hold 5 capitals", "Reach 40 factories", "Control 10% of the world", "Control 25% of the world", "Control half the world", "The world is yours"}; return T[maal]; }
void Verden::Sjekkmaal() { if (maal >= MAALENE || !l[spiller].lever) return; double a = 0, b = 1; Maalstand(a, b); if (a < b) return; hendelser.push_back({Skjer::Maal, maal, 15 + maal * 10, 0}); l[spiller].utstyr += 15 + maal * 10; ++maal; }

std::string Verden::Dato() const
{
	static const char* M[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"}; static const int D[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}; int g = timer / 24 + 59, aar = 2030; const auto Skudd = [](int y) { return y % 4 == 0; };
	while (g >= 365 + Skudd(aar)) g -= 365 + Skudd(aar++); int m = 0; while (g >= D[m] + (m == 1 && Skudd(aar))) { g -= D[m] + (m == 1 && Skudd(aar)); ++m; } return std::to_string(g + 1) + " " + M[m] + " " + std::to_string(aar);
}

// ------------------------------------------------ lagring
std::string Verden::Lagre() const
{
	std::ostringstream s; s << "front 2 " << p.size() << ' ' << l.size() << ' ' << spiller << ' ' << timer << ' ' << nesteId << ' ' << maal << ' ' << startprov << ' ' << r << '\n'; for (int n = 1; n <= landprov; ++n) s << p[n].eier << ' ' << p[n].kontroll << ' '; s << '\n';
	for (const Land& a : l) { s << a.hovedstad << ' ' << a.lever << ' ' << a.blokk << ' ' << a.trussel << ' ' << a.utstyr << ' ' << a.mannskap << ' ' << a.ekstrafabrikk << ' ' << a.tatt << ' ' << a.trening.size(); for (const Trening& t : a.trening) s << ' ' << t.panser << ' ' << t.dager; s << '\n'; }
	int k = 0; for (char c : krig) k += c != 0; s << k; for (size_t n = 0; n < krig.size(); ++n) if (krig[n]) s << ' ' << n; s << '\n' << d.size() << '\n';
	for (const Divisjon& q : d) { s << q.id << ' ' << q.land << ' ' << q.prov << ' ' << q.panser << ' ' << q.trekker << ' ' << q.org << ' ' << q.styrke << ' ' << q.frem << ' ' << static_cast<int>(q.ordre) << ' ' << q.plan << ' ' << q.rute.size(); for (int m : q.rute) s << ' ' << m; s << '\n'; } s << planer.size() << ' ' << nestePlan << '\n';
	for (const Plan& q : planer) { s << q.id << ' ' << q.mot << ' ' << q.aktiv << ' ' << q.hele; for (const auto* v : {&q.front, &q.grense, &q.maal, &q.omraade}) { s << ' ' << v->size(); for (int n : *v) s << ' ' << n; } s << ' ' << q.strek.size(); for (const auto& [x, y] : q.strek) s << ' ' << x << ' ' << y; s << '\n'; } s << "slutt\n"; return s.str();
}
bool Verden::Last(const std::string& t)
{
	Verden v = *this; std::istringstream s(t); std::string o; int u = 0; size_t np = 0, nl = 0, k = 0; s >> o >> u >> np >> nl; if (o != "front" || (u != 1 && u != 2) || np != p.size() || nl != l.size()) return false; s >> v.spiller >> v.timer >> v.nesteId >> v.maal >> v.startprov >> v.r; const auto Land_ = [&](int n) { return n >= 0 && n < static_cast<int>(nl); }; const auto Prov = [&](int n) { return n > 0 && n < static_cast<int>(np); };
	if (!Land_(v.spiller) || v.maal < 0 || v.maal > MAALENE || !v.r) return false; for (int n = 1; n <= landprov; ++n) { s >> v.p[n].eier >> v.p[n].kontroll; if (!s || !Land_(v.p[n].eier) || !Land_(v.p[n].kontroll)) return false; }
	for (Land& a : v.l) { s >> a.hovedstad >> a.lever >> a.blokk >> a.trussel >> a.utstyr >> a.mannskap >> a.ekstrafabrikk >> a.tatt >> k; if (!s || !Prov(a.hovedstad) || a.hovedstad > landprov || k > 1000) return false; a.trening.assign(k, {}); for (Trening& q : a.trening) s >> q.panser >> q.dager; }
	v.krig.assign(nl * nl, 0); s >> k; if (!s || k > nl * nl) return false; for (size_t n = 0; n < k; ++n) { size_t q; s >> q; if (!s || q >= nl * nl) return false; v.krig[q] = 1; } s >> k; if (!s || k > 100000) return false; v.d.assign(k, {});
	for (Divisjon& q : v.d) { int c = 0; size_t m = 0; s >> q.id >> q.land >> q.prov >> q.panser >> q.trekker >> q.org >> q.styrke >> q.frem >> c; q.plan = 0; if (u >= 2) s >> q.plan; s >> m; if (!s || !Land_(q.land) || !Prov(q.prov) || c < 0 || c > 2 || m > np) return false; q.ordre = static_cast<Ordre>(c); q.rute.assign(m, 0); for (int& a : q.rute) { s >> a; if (!Prov(a)) return false; } }
	v.planer.clear(); v.nestePlan = 1; if (u >= 2) // utgave 1 hadde ingen planer
	{
		s >> k >> v.nestePlan; if (!s || k > 10000) return false; v.planer.assign(k, {});
		for (Plan& q : v.planer) { s >> q.id >> q.mot >> q.aktiv >> q.hele; if (!s || !Land_(q.mot)) return false; for (auto* a : {&q.front, &q.grense, &q.maal, &q.omraade}) { size_t m = 0; s >> m; if (!s || m > np) return false; a->assign(m, 0); for (int& n : *a) { s >> n; if (!Prov(n) || n > landprov) return false; } } size_t m = 0; s >> m; if (!s || m > 100000) return false; q.strek.assign(m, {}); for (auto& [x, y] : q.strek) s >> x >> y; }
	}
	s >> o; if (o != "slutt") return false; *this = std::move(v); i.assign(p.size(), {}); Fordel(); slag.clear(); hendelser.clear(); endret = true; nyEier.clear(); for (int n = 0; n < static_cast<int>(l.size()); ++n) nyEier.push_back(n); Tell(); return true;
}
}
