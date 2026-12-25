// Prøver reglene og spiller hele verdener i høy fart
#include "../Kjerne/Verden.h"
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
