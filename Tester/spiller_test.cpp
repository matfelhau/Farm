// En tenkt spiller som går, hakker, sår og handler i vanlig tempo. Viser når noe nytt skjer i de første 20 minuttene
#include "../Source/Gaarden/Kjerne/Gaard.h"
#include "prove.h"
#include <algorithm>
#include <cmath>
#include <vector>
using namespace gaard;
struct Spiller
{
	Gaard g; double sek = 0, sisteNytt = 0, lengst = 0, forsteSalg = 0, ledig = 0; unsigned fro; double treg; int salg = 0; bool prat = true; std::vector<double> nivaaTid;
	void Steg(double dx = 0, double dy = 0) { g.Gaa(dx, dy, 0.05); g.Tikk(0.05); sek += 0.05; for (const Hendelse& h : g.hendelser) { if (h.hva == Skjer::Nivaa || (h.hva == Skjer::Kjopt && h.vare != 0 && h.vare != 1 && h.vare != 5) || (h.hva == Skjer::Solgt && !forsteSalg)) { if (h.hva == Skjer::Solgt) forsteSalg = sek; lengst = std::max(lengst, sek - sisteNytt); sisteNytt = sek; if (h.hva == Skjer::Nivaa) nivaaTid.push_back(sek); if (prat) std::printf("%5.1f min  dag %d kl %4.1f  %s %s  (penger %d, tjent %d)\n", sek / 60, g.dag, g.tid, h.hva == Skjer::Nivaa ? "NYTT NIVÅ:" : h.hva == Skjer::Kjopt ? "kjøpt" : "første salg", h.hva == Skjer::Nivaa ? Nivaaet(h.antall ? h.antall : h.vare).navn : h.hva == Skjer::Kjopt ? Kjopet(static_cast<Kjop>(h.vare)).navn : "", g.penger, g.tjent); } } g.hendelser.clear(); }
	void Vent(double s) { for (double e = sek + s; sek < e;) Steg(); }
	void Til(double x, double y, double r) { for (int i = 0; i < 600 && !g.Naar(x, y, r); ++i) { const double dx = x - g.px, dy = y - g.py; const double a = g.px, b = g.py; Steg(std::abs(dx) > 0.1 ? (dx > 0 ? 1 : -1) : 0, std::abs(dy) > 0.1 ? (dy > 0 ? 1 : -1) : 0); if (std::hypot(g.px - a, g.py - b) < 0.02) for (int k = 0; k < 14; ++k) Steg((i / 3) % 2 ? 1 : -1, (i / 7) % 2 ? 1 : -1); } }
	bool Gjor(Valg v, int x, int y) { Til(x + 0.5, y + 0.5, 1.9); while (g.ventetid > 0) Steg(); const Svar s = g.Bruk(v, x, y); Vent(0.1 * treg); return s == Svar::Ja; }
	template <class F> bool Naermeste(F f, int& X, int& Y) { double best = 1e9; for (int y = 14; y < 27; ++y) for (int x = 5; x < 29; ++x) if (f(g.R(x, y), x, y)) if (const double d = std::hypot(x + 0.5 - g.px, y + 0.5 - g.py); d < best) { best = d; X = x; Y = y; } return best < 1e8; }
	void Kjop1(Kjop k, int n = 1, int spar = 0) { while (n-- > 0 && g.penger - Kjopet(k).pris >= spar && g.Kjop_(k)) Vent(0.12); }
	void Handle()
	{
		Til(g.bodX, g.bodY + 0.9, 1.5); Vent(1.0 * treg); if (g.SelgAlt()) ++salg; Vent(1.5 * treg);
		for (const Kjop k : {Kjop::StorKanne, Kjop::Honsehus, Kjop::Hjelper, Kjop::Gullkanne}) Kjop1(k, 1, 25); if (g.hons.size() < 5) Kjop1(Kjop::Hone, 1, 150); if (g.spredere < 1) Kjop1(Kjop::Spreder, 1, 150); Kjop1(Kjop::BredHakke, 1, 150);
		int jord = 0; for (int y = 14; y < 27; ++y) for (int x = 5; x < 29; ++x) jord += g.R(x, y).jord && g.R(x, y).avling < 0; const int har = g.fro[0] + g.fro[1] + g.fro[2]; int vil = std::max(0, std::min(30, 14 + 4 * g.Nivaa()) - har);
		const int kaal = g.Nivaa() >= 5 ? std::min(vil / 2, (g.penger - 60) / 24) : 0; if (kaal > 0) { Kjop1(Kjop::FroKaal, kaal); vil -= kaal; } const int pot = g.Nivaa() >= 2 ? std::min(vil / 2, (g.penger - 20) / 10) : 0; if (pot > 0) { Kjop1(Kjop::FroPotet, pot); vil -= pot; } Kjop1(Kjop::FroGulrot, vil);
	}
	void Spill(double minutter)
	{
		int X = 0, Y = 0; g.Ny(LesFil("Content/Bilder/kart.txt"), fro); while (sek < minutter * 60)
		{
			if (g.tid > 22.5) { Handle(); Til(g.dorX, g.dorY, 1.5); g.Sov(); Vent(4); continue; }
			if (g.hjelper.ansatt) g.hjelper.jobb = Jobb::Vanne;
			if (Naermeste([&](const Rute& r, int, int) { return g.Moden(r); }, X, Y)) { Gjor(Valg::Hakke, X, Y); continue; }
			if (g.Verdi() >= 40 + 30 * g.Nivaa() || (g.Verdi() > 0 && g.fro[0] + g.fro[1] + g.fro[2] == 0)) { Handle(); continue; }
			if (Naermeste([&](const Rute& r, int x, int y) { return r.avling >= 0 && !g.Moden(r) && r.fukt <= 0.05f && !g.Sprer(x, y); }, X, Y)) { if (g.vann < 1) { Til(g.bronnX, g.bronnY + 0.6, 1.5); while (g.ventetid > 0) Steg(); g.Bruk(Valg::Kanne, static_cast<int>(g.bronnX), static_cast<int>(g.bronnY) - 1); Vent(0.5); } else Gjor(Valg::Kanne, X, Y); continue; }
			if (g.spredere && Naermeste([&](const Rute& r, int x, int y) { return r.ting == '.' && r.avling < 0 && y > 15 && y < 23 && !g.Sprer(x, y) && !g.Sprer(x + 2, y) && !g.Sprer(x - 2, y); }, X, Y)) { if (Gjor(Valg::Spreder, X, Y)) continue; }
			if (g.fro[0] + g.fro[1] + g.fro[2] > 0) { if (Naermeste([&](const Rute& r, int, int) { return r.jord && r.avling < 0 && r.ting == '.'; }, X, Y)) { const Valg v = g.fro[2] ? Valg::FroKaal : g.fro[1] ? Valg::FroPotet : Valg::FroGulrot; Gjor(v, X, Y); continue; } if (Naermeste([&](const Rute& r, int, int) { return !r.jord && (r.ting == '.' || r.ting == 'w'); }, X, Y)) { Gjor(Valg::Hakke, X, Y); continue; } }
			if (g.honsehus && (g.egg.size() > 2 || (g.trau < 6 && g.hoy > 3))) { Til(g.grindX + 0.5, g.gy0 - 0.8, 0.5); Til(g.trauX, g.trauY + 1.0, 1.2); g.Mat(); for (size_t i = 0; i < 12 && !g.egg.empty(); ++i) Til(g.egg[0].x, g.egg[0].y, 0.9); Til(g.grindX + 0.5, g.gy0 + 1.2, 0.5); Til(g.grindX + 0.5, g.gy0 - 0.8, 0.5); continue; }
			if (g.fro[0] + g.fro[1] + g.fro[2] == 0 && g.penger >= 4) { Handle(); continue; }
			if (Naermeste([&](const Rute& r, int, int) { return r.ting == 'w' || r.ting == 's' || r.ting == 't'; }, X, Y)) { ledig += 0.4; Gjor(g.R(X, Y).ting == 'w' ? Valg::Ljaa : Valg::Hakke, X, Y); continue; }
			Vent(0.5);
		}
		lengst = std::max(lengst, sek - sisteNytt);
	}
};
int main()
{
	for (unsigned f = 1; f <= 5; ++f) for (const double t : {1.0, 3.0}) { Spiller s; s.fro = f * 77; s.treg = t; s.prat = f == 1; if (s.prat) std::printf("--- %s spiller\n", t > 2 ? "rolig" : "rask"); s.Spill(20); std::printf("fro %u treg %.0f: første salg %.1f min, nivå %d, tjent %d, lengst uten noe nytt %.1f min, salg %d\n", f, t, s.forsteSalg / 60, s.g.Nivaa(), s.g.tjent, s.lengst / 60, s.salg); SJEKK(s.forsteSalg < 150); SJEKK(s.lengst < 5 * 60); SJEKK(s.g.Nivaa() >= 6); }
	return Ferdig();
}
