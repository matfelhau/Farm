#include "../Source/Gaarden/Kjerne/Gaard.h"
#include "prove.h"
#include <cmath>
using namespace gaard;
static void Vent(Gaard& g, double s) { for (double t = 0; t < s; t += 0.05) g.Tikk(0.05); }
static void Staa(Gaard& g, double x, double y) { g.px = x; g.py = y; g.ventetid = 0; }
int main()
{
	const std::string kart = LesFil("Content/Bilder/kart.txt"); Gaard g; SJEKK(g.Ny(kart)); SJEKK(g.penger == 20 && g.fro[0] == 6 && g.pynt.size() > 50); SJEKK(!g.Sperret(static_cast<int>(g.px), static_cast<int>(g.py)));
	int modne = 0; for (int y = 0; y < g.H; ++y) for (int x = 0; x < g.B; ++x) modne += g.Moden(g.R(x, y)); SJEKK(modne == 3);
	// finn en ren gressrute, og dyrk en gulrot fra start til salg
	int X = 0, Y = 0; for (int y = 14; y < 22 && !X; ++y) for (int x = 6; x < 20; ++x) if (g.R(x, y).ting == '.' && !g.R(x, y).jord && g.R(x + 1, y).ting == '.') { X = x; Y = y; break; }
	SJEKK(X > 0); Staa(g, X + 0.5, Y + 0.5); SJEKK(g.Bruk(Valg::FroGulrot, X, Y) == Svar::Ingenting); SJEKK(g.Bruk(Valg::Hakke, X, Y) == Svar::Ja && g.R(X, Y).jord); SJEKK(g.Bruk(Valg::FroGulrot, X, Y) == Svar::Vent); g.ventetid = 0; SJEKK(g.Bruk(Valg::FroGulrot, X, Y) == Svar::Ja && g.fro[0] == 5);
	Vent(g, 60); SJEKK(g.R(X, Y).vekst == 0.0f); g.ventetid = 0; SJEKK(g.Bruk(Valg::Kanne, X, Y) == Svar::Ja && g.vann == 11); Vent(g, 79); SJEKK(!g.Moden(g.R(X, Y))); Vent(g, 3); SJEKK(g.Moden(g.R(X, Y)) && g.Stadium(g.R(X, Y)) == 5);
	SJEKK(g.Bruk(Valg::Hakke, X, Y) == Svar::Ja && g.sekk[GULROT] >= 1 && g.R(X, Y).avling == INGEN && g.R(X, Y).jord); const int p = g.penger, n = g.sekk[GULROT]; SJEKK(g.SelgAlt() == n * 10 && g.penger == p + n * 10 && g.tjent == n * 10);
	Staa(g, X + 5.0, Y + 0.5); SJEKK(g.Bruk(Valg::Kanne, X, Y) == Svar::Langt); g.vann = 0; Staa(g, X + 0.5, Y + 0.5); g.Bruk(Valg::FroGulrot, X, Y); g.ventetid = 0; Vent(g, 60); SJEKK(g.Bruk(Valg::Kanne, X, Y) == Svar::TomKanne); Staa(g, 20.5, 11.6); SJEKK(g.Bruk(Valg::Hakke, 20, 10) == Svar::Ja && g.vann == 12);
	// spilleren kommer ikke gjennom huset, men rundt det
	Staa(g, 13.5, 12.0); for (int i = 0; i < 100; ++i) g.Gaa(0, -1, 0.03); SJEKK(g.py > 10.9); Staa(g, 13.5, 12.4); for (int i = 0; i < 400; ++i) g.Gaa(1, 0, 0.03); SJEKK(g.px > 22.0);
	// nivåer og butikken
	SJEKK(!g.KanKjope(Kjop::FroPotet)); g.sekk[GULROT] = 115; g.hendelser.clear(); g.SelgAlt(); int niv = 0; for (const Hendelse& h : g.hendelser) niv += h.hva == Skjer::Nivaa; SJEKK(g.Nivaa() == 6 && g.sett == 6 && niv == 5); g.penger = 2000; SJEKK(g.Kjop_(Kjop::FroPotet, 5) && g.fro[1] == 5); SJEKK(!g.Kjop_(Kjop::Hone)); SJEKK(g.Kjop_(Kjop::Honsehus) && g.hons.size() == 2); SJEKK(!g.Kjop_(Kjop::Honsehus)); SJEKK(g.Kjop_(Kjop::Hone, 9) && g.hons.size() == 6);
	// hønene legger egg så lenge det er fôr, og holder seg i hønsegården
	g.trau = 8; g.tid = 7; g.px = 9; Vent(g, 300); SJEKK(g.egg.size() == 8 && g.trau == 0); for (const Hone& h : g.hons) SJEKK(h.x > g.gx0 + 1 && h.x < g.gx1 && h.y > g.honsY && h.y < g.gy1); const size_t e = g.egg.size(); Vent(g, 60); SJEKK(g.egg.size() == e);
	Staa(g, g.egg[0].x, g.egg[0].y); g.Tikk(0.01); SJEKK(g.sekk[EGG] >= 1); g.hoy = 5; Staa(g, g.trauX, g.trauY + 1); SJEKK(g.Mat() && g.trau == 5 && g.hoy == 0); g.hons[0].x = g.px; g.hons[0].y = g.py; const double hu = g.hons[0].humor; SJEKK(g.Klapp(0) && g.hons[0].humor > hu);
	// hjelperen vanner det som er tørt, og høster det som er modent og bærer det til kassen
	g.tid = 7; SJEKK(g.Kjop_(Kjop::Hjelper)); for (int i = 0; i < 4; ++i) { Staa(g, X + i + 0.5, Y + 0.5); g.Bruk(Valg::Hakke, X + i, Y); g.ventetid = 0; g.Bruk(Valg::FroPotet, X + i, Y); } Staa(g, 5.5, 13); int torre = 0, planter = 0; Vent(g, 45); for (int i = 0; i < 4; ++i) { planter += g.R(X + i, Y).avling >= 0; torre += g.R(X + i, Y).avling >= 0 && g.R(X + i, Y).fukt <= 0; } SJEKK(planter > 1 && torre == 0);
	Vent(g, 200); g.Gi(Jobb::Hoste); Vent(g, 60); SJEKK(g.kasse[POTET] >= 4); const int v = g.Verdi(); SJEKK(v > 0 && g.SelgAlt() == v && g.kasse[POTET] == 0);
	// vannsprederen
	g.tjent = 2000; SJEKK(g.Kjop_(Kjop::Spreder) && g.spredere == 1); int sx = 0, sy = 0; for (int y = 15; y < 26 && !sx; ++y) for (int x = 6; x < 24; ++x) if (g.R(x, y).ting == '.' && g.R(x, y).avling < 0 && !g.R(x, y).jord) { sx = x; sy = y; break; } Staa(g, sx + 1.5, sy + 0.5); SJEKK(g.Bruk(Valg::Spreder, sx, sy) == Svar::Ja && g.Sperret(sx, sy) && g.Sprer(sx + 2, sy)); SJEKK(g.TaOpp(sx, sy) == Svar::Ja && g.spredere == 1);
	// natten, lagringen og en dag som går av seg selv
	const int d = g.dag; g.tid = 19; SJEKK(g.KanSove()); g.Sov(); SJEKK(g.dag == d + 1 && g.tid == MORGEN && g.sist.lonn == 30); const std::string l = g.Lagre(); Gaard q; SJEKK(q.Last(kart, l) && q.Lagre() == l); SJEKK(!q.Last(kart, l.substr(0, l.size() / 2)) && q.Lagre() == l); SJEKK(!q.Last(kart, "tull"));
	Vent(g, 601); SJEKK(g.dag == d + 2 && std::abs(g.tid - MORGEN) < 0.1);
	return Ferdig();
}
