// Spillet slik spilleren ser det: kamera, valg, ordre, paneler og meldinger. Vet ikke noe om Windows
#pragma once
#include "Kart.h"
#include "Lerret.h"
#include "Verden.h"

#include <functional>
#include <map>

namespace front
{
enum class Lyd : int { Klikk, Ordre, Feil, Slag, Tatt, Krig, Seier, Trent, Bygg, Tap, Antall };
enum class Tast : int { Ingen, Mellomrom, Esc, Venstre, Hoyre, Opp, Ned, En, To, Tre, Fire, Fem, Pluss, Minus, A, H, G, Q, E, R, F, M, Tab, Z, X, C };
enum class Knp : int { Pause, Fart, Meny, Tren, Panser, Bygg, Krig, Fred, Velg, Hold, Angrip, Stans, Alle, Kort, Start, Fortsett, Nytt, Lydknapp, Skjerm, Avslutt, Videre, Lukk, Hjem, Frontlinje, Angrepslinje, Planstart, Planvalg, Planbli };

class Spill
{
public:
	bool Les(const std::string& verden, const std::vector<uint8_t> (&kart)[3], const std::vector<uint8_t>& flagg);
	void Vindu(int b, int h) { u.Maal(b, h); }
	void Mus(int x, int y) { mx = x; my = y; }
	void Trykk(int knapp, bool ned);   // 0 venstre, 1 høyre, 2 midten
	void Hjul(int d); void Taste(Tast t, bool ned); bool skift = false, kontroll = false, inne = true;
	void Tikk(double dt); void Tegn();
	Lerret u; std::vector<Lyd> lyder; bool lydPaa = true, vilAvslutte = false, vilSkjerm = false; std::string lagret; // lagret er sist lagrede spill, "" når det ikke finnes
	bool vilLagre = false; std::string Lagre() const { return v.Lagre(); } bool Spiller() const { return modus == Modus::Spill && v.l[v.spiller].lever; }
	Verden v;
	// brukes også av prøvene
	enum class Modus { Velg, Spill } modus = Modus::Velg; void Nytt(int land); void Gaatil(double x, double y, int zoom); bool Sted(Knp k, int nr, int& x, int& y) const; void Skjerm(double kx, double ky, int& x, int& y) const; std::vector<int> valgt; int fart = 3; bool pause = true, meny = false; int fokus = -1; int tegner = 0; // 1 tegner frontlinjen, 2 angrepslinjen
private:
	struct Knapp { int x, y, b, h; Knp hva; int nr; bool paa; }; std::vector<Knapp> knapper; struct Felt { int x, y, b, h; }; std::vector<Felt> felter;
	struct Melding { std::string t; uint32_t f; double alder; int prov; int flagg; }; std::vector<Melding> meldinger; struct Fanfare { std::string a, b; int flagg; double alder; bool god; }; std::vector<Fanfare> fanfarer;
	struct Brukket { int prov; double alder; }; std::vector<Brukket> glimt; std::map<int, std::pair<double, double>> plass; // hvor hver divisjon sto sist på skjermen, i kartmål
	Kart kart; std::vector<uint8_t> flagg; double kx = 2600, ky = 900, zoom = 1, zoommaal = 1, tid = 0, rest = 0; int trinn = 1; int mx = 0, my = 0, nx = 0, ny = 0; bool nede = false, drar = false, midt = false, taster[4] = {}; double dx = 0, dy = 0; double sisttrykk = -1; std::string hint; double hinttid = 0;
	Lerret bilde; bool kartgammelt = true; double bkx = 0, bky = 0, bz = 0; int bover = -1, bland = -2;
	void Trykket(const Knapp& k); void Klikk(); void Ordren(); void Gi(Ordre o); void Hendelser(); void Meld(const std::string& t, uint32_t f, int prov, int fl = -1); void Klag(const std::string& t); void Krigen(int a);
	std::vector<std::pair<double, double>> strek; void Tegnemodus(int m); void Strekpunkt(); void StrekFerdig(); int ValgtPlan() const; void Planstart(int id); Planlag Lag() const; void TegnPlaner(); void Linje(const std::vector<std::pair<double, double>>& s, uint32_t f, bool stiplet); int Planantall(int id) const;
	void Zoom(int d); void TilKart(int x, int y, double& X, double& Y) const; const Knapp* Under() const; bool OverFelt() const; int Enhet(int x, int y) const;
	bool Boks(int x, int y, int b, int h, Knp k, int nr, bool paa = true, bool paaslaatt = false, uint32_t farge = PANEL); void Felt_(int x, int y, int b, int h); void Flagget(int land, int x, int y, bool stort = false); void Maaler(int x, int y, int b, double del, uint32_t f, int h = 3); void Hint(const std::string& t) { hint = t; }
	void TegnEnheter(); void TegnToppen(); void TegnMaal(); void TegnLand(); void TegnValgte(); void TegnLite(); void TegnMeldinger(); void TegnMeny(); void TegnVelg(); void TegnByer(); void TegnPiler(); void TegnHint(); uint32_t Farge(int land) const { return v.l[land].farge; }
	std::string Tall(double n) const;
};
}
