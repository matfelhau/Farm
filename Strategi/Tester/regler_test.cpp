// Prøver reglene og spiller hele verdener i høy fart
#include "../Kjerne/Verden.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace front;
static int feil = 0, antall = 0;
#define SJEKK(navn, a) do { ++antall; if (!(a)) { ++feil; std::printf("FEIL %s\n", navn); } } while (0)
int main(int c, char** v)
{
	std::ifstream f("Data/verden.txt", std::ios::binary); std::stringstream s; s << f.rdbuf(); Verden V; SJEKK("verden leses", V.Les(s.str()));
	const auto L = [&](const char* m) { for (int n = 0; n < (int)V.l.size(); ++n) if (V.l[n].merke == m) return n; std::printf("mangler %s\n", m); return 0; };
	const int nor = L("NOR"), swe = L("SWE");
	int uten = 0; for (size_t n = 1; n < V.p.size(); ++n) uten += V.p[n].nabo.empty(); SJEKK("alle provinser har naboer", uten == 0);
	V.Start(nor, 5); SJEKK("Norge og Sverige er naboer", V.Nabo(nor, swe));
	SJEKK("kan ikke gå inn i land i fred", !V.KanInn(nor, V.l[swe].hovedstad)); V.Erklaer(nor, swe); SJEKK("krig gjelder begge veier", V.Krig(swe, nor) && V.KanInn(nor, V.l[swe].hovedstad));
	SJEKK("vei til Stockholm", !V.Vei(nor, V.l[nor].hovedstad, V.l[swe].hovedstad).empty()); SJEKK("vei over havet til Island finnes ikke i fred", V.Vei(nor, V.l[nor].hovedstad, V.l[L("ISL")].hovedstad).empty()); V.Erklaer(nor, L("ISL")); SJEKK("vei over havet til Island i krig", !V.Vei(nor, V.l[nor].hovedstad, V.l[L("ISL")].hovedstad).empty());
	{ V.Start(nor, 5); const double u = V.l[nor].utstyr; const int n = V.l[nor].divisjoner; SJEKK("trening koster", V.Tren(nor, false) && V.l[nor].utstyr < u); for (int k = 0; k < 24 * 6; ++k) V.Time(); SJEKK("ny divisjon", V.l[nor].divisjoner == n + 1); }
	{ const std::string t = V.Lagre(); Verden U; U.Les(s.str()); U.Start(0, 1); SJEKK("lagring og lasting", U.Last(t) && U.Lagre() == t); SJEKK("ødelagt lagring avvises", !U.Last(t.substr(0, t.size() / 2)) && U.Lagre() == t); }
	{ V.Start(nor, 5); const std::string a = V.Lagre(); for (int n = 1; n <= V.landprov; ++n) if (V.p[n].eier == swe) V.p[n].eier = V.p[n].kontroll = nor; V.l[swe].hovedstad = 1; V.Start(nor, 5); SJEKK("nytt spill begynner med ekte grenser", V.Lagre() == a); }
	{ // kampplaner: USA mot Mexico
		const int usa = L("USA"), mex = L("MEX"); V.Start(usa, 5); std::vector<int> alle, halve; for (const Divisjon& q : V.d) if (q.land == usa) { alle.push_back(q.id); if (halve.size() < 14) halve.push_back(q.id); } const std::vector<int> g = V.Grense(mex); std::printf("grensen mot Mexico: %zu provinser, %zu divisjoner i USA\n", g.size(), alle.size()); SJEKK("grensen finnes", g.size() >= 4);
		const int id = V.LagPlan(halve, mex, {}); SJEKK("plan i fredstid", id > 0 && V.FinnPlan(id)->front == g && !V.Krig(usa, mex)); for (int t = 0; t < 24 * 45; ++t) V.Time(); int ved = 0, tomme = 0, utenfor = 0; for (int n : g) { int her = 0; for (const Divisjon& q : V.d) her += q.plan == id && q.prov == n; ved += her; tomme += !her; } for (const Divisjon& q : V.d) if (q.plan == id) utenfor += std::find(g.begin(), g.end(), q.prov) == g.end(); std::printf("etter 45 dager i fred: %d ved grensen, %d utenfor, %d tomme provinser\n", ved, utenfor, tomme); if (V.FinnPlan(id)) SJEKK("gruppen dekker grensen i fred", V.IKrig(mex) || (tomme == 0 && utenfor <= 1));
		SJEKK("angrepslinje utenfor Mexico avvises", !V.Angrepslinje(id, {V.l[L("CAN")].hovedstad}, {})); std::vector<int> linje; for (int n : g) for (int m : V.p[n].nabo) if (V.p[m].kontroll == mex) for (int k : V.p[m].nabo) if (V.p[k].kontroll == mex) linje.push_back(k); SJEKK("angrepslinje", V.Angrepslinje(id, linje, {{1, 2}, {3, 4}})); const std::vector<int> om = V.FinnPlan(id)->omraade; V.Sett(id, true); for (int t = 0; t < 48; ++t) V.Time(); int inne = 0; for (int n = 1; n <= V.landprov; ++n) inne += V.p[n].eier == mex && V.p[n].kontroll == usa; SJEKK("en klar plan angriper ikke i fred", inne == 0 && V.FinnPlan(id)->aktiv);
		V.Bli(id, alle); for (int t = 0; t < 24 * 12; ++t) V.Time(); const std::string lagret = V.Lagre(); { Verden U; U.Les(s.str()); U.Start(0, 1); SJEKK("planer lagres", U.Last(lagret) && U.Lagre() == lagret && U.planer.size() == 1); }
		V.hendelser.clear(); V.Erklaer(usa, mex); bool ferdig = false; int feilsted = 0, dager = 0; for (int t = 0; t < 24 * 120 && !ferdig; ++t) { V.Time(); dager = t / 24; for (const Hendelse& h : V.hendelser) { ferdig |= h.hva == Skjer::PlanFerdig || h.hva == Skjer::PlanBort; if (h.hva == Skjer::Tatt && h.a == usa && V.p[h.prov].eier == mex && std::find(om.begin(), om.end(), h.prov) == om.end()) ++feilsted; } V.hendelser.clear(); } std::printf("linjen nådd etter %d dager, område %zu, tatt utenfor: %d\n", dager, om.size(), feilsted); SJEKK("planen når linjen", ferdig); SJEKK("planen holder seg innenfor området", feilsted <= 2);
		if (V.FinnPlan(id)) { int foer = V.l[usa].provinser; for (int t = 0; t < 24 * 10; ++t) V.Time(); SJEKK("holder linjen etterpå", V.l[usa].provinser <= foer + 2 && !V.FinnPlan(id)->aktiv); }
		// en tegnet del av grensen skal ikke krype bortover
		V.Start(usa, 5); const int del = V.LagPlan(halve, mex, {g[0], g[1]}); for (int t = 0; t < 24 * 20; ++t) V.Time(); if (const Plan* q = V.FinnPlan(del)) std::printf("tegnet del: %zu av %zu, Mexico i krig: %d\n", q->front.size(), V.Grense(mex).size(), V.IKrig(mex)); else std::printf("tegnet del borte (%d)\n", del); SJEKK("en tegnet del står stille", V.FinnPlan(del) && V.FinnPlan(del)->front.size() == 2); V.Bli(del, alle); SJEKK("flere kan bli med", std::all_of(V.d.begin(), V.d.end(), [&](const Divisjon& q) { return q.land != usa || q.plan == del || q.id > alle.back(); })); V.SlettPlan(del); SJEKK("planen kan slettes", V.planer.empty()); SJEKK("ingen grense, ingen plan", V.LagPlan(halve, nor, {}) == 0);
	}
	if (std::ifstream e("/tmp/vk/gammel.txt"); e) { std::stringstream t; t << e.rdbuf(); SJEKK("lagring fra forrige utgave kan åpnes", V.Last(t.str()) && V.planer.empty() && !V.d.empty()); std::printf("gammel lagring: %s, %s\n", V.l[V.spiller].navn.c_str(), V.Dato().c_str()); }
	const char* land[] = {"NOR", "DEU", "BRA", "JPN", "EGY", "EST"}; const int fra = c > 1 ? std::atoi(v[1]) : 0, til = c > 2 ? std::atoi(v[2]) : 6;
	for (int g = fra; g < til; ++g)
	{
		const int a = L(land[g % 6]); V.Start(a, 11 + g * 7); std::printf("\n%s: %d provinser, %d divisjoner, %.1f fabrikker\n", land[g % 6], V.l[a].provinser, V.l[a].divisjoner, V.l[a].fabrikker); int kap = 0, kriger = 0; auto t0 = std::chrono::steady_clock::now(); double tregest = 0;
		for (int t = 0; t < 24 * 540 && V.l[a].lever; ++t)
		{
			// en enkel spiller: angriper den svakeste naboen, bygger det den kan, og lar divisjonene styre seg selv
			if (t % 24 == 0) { for (Divisjon& q : V.d) if (q.land == a) q.ordre = Ordre::Angrip; if (!V.Tren(a, t % 72 == 0)) V.Tren(a, false); if (!V.IKrig(a)) { int b = -1; for (int n = 0; n < (int)V.l.size(); ++n) if (n != a && V.l[n].lever && (V.Nabo(a, n) || g % 6 == 3) && (b < 0 || V.Makt(n) < V.Makt(b))) b = n; if (b >= 0 && (t > 24 * 3)) { V.Erklaer(a, b); std::printf("  %s krig mot %s (%.0f mot %.0f)\n", V.Dato().c_str(), V.l[b].navn.c_str(), V.Makt(a), V.Makt(b)); } } }
			auto t1 = std::chrono::steady_clock::now(); V.Time(); tregest = std::max(tregest, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count());
			for (Hendelse& h : V.hendelser) { if (h.hva == Skjer::Kapitulerte) { ++kap; if (h.b == a) std::printf("  %s %s kapitulerte\n", V.Dato().c_str(), V.l[h.a].navn.c_str()); } if (h.hva == Skjer::Krig) ++kriger; if (h.hva == Skjer::Maal) std::printf("  %s mål %d nådd\n", V.Dato().c_str(), h.a + 1); if (h.hva == Skjer::Tapt) std::printf("  %s TAPTE mot %s\n", V.Dato().c_str(), V.l[h.b].navn.c_str()); } V.hendelser.clear();
			for (const Divisjon& q : V.d) if (q.prov <= 0 || q.prov >= (int)V.p.size() || !(q.org >= 0 && q.org <= 100.1f) || q.styrke > 1.01f) { if (feil < 20) SJEKK("gyldig divisjon", false); break; }
		}
		std::printf("  slutt %s: %d provinser, %d divisjoner, %.0f fabrikker. %d kriger, %d kapitulasjoner, %zu divisjoner i verden. %.0f ms per år, tregeste time %.1f ms\n", V.Dato().c_str(), V.l[a].provinser, V.l[a].divisjoner, V.l[a].fabrikker, kriger, kap, V.d.size(), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 1.48, tregest);
	}
	std::printf("\n%d feil av %d\n", feil, antall); return feil != 0;
}
