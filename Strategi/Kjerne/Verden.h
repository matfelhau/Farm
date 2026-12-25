// Reglene i strategispillet, i ren C++: land, provinser, divisjoner, kamp og motstandere
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace front
{
enum class Terreng : int { Slette, Skog, Fjell, Orken, Is };
enum class Ordre : int { Ingen, Hold, Angrip }; // Hold og Angrip lar divisjonen styre seg selv langs fronten
enum class Skjer : int { Krig, Blandet, Tatt, Kapitulerte, Trent, Fabrikk, Slag, Trakk, Knust, Fred, Maal, Tapt, PlanFerdig, PlanBort };

struct Provins { int hjem = 0, eier = 0, kontroll = 0, x = 0, y = 0, terreng = 0, verdi = 0, byx = 0, byy = 0; bool hav = false, kyst = false; std::string navn, by; std::vector<int> nabo; };
struct Divisjon
{
	int id = 0, land = 0, prov = 0; bool panser = false, kamp = false, trekker = false, avskaaret = false; float org = 100, styrke = 1, frem = 0; Ordre ordre = Ordre::Ingen; int plan = 0; // nummeret på kampplanen den følger, 0 er ingen
	std::vector<int> rute; // neste provins ligger først
};
/** En kampplan: en frontlinje mot ett land, og kanskje en angrepslinje som gruppen rykker fram til. */
struct Plan
{
	int id = 0, mot = 0; bool aktiv = false, hele = true; // hele betyr hele grensen, ikke bare det som ble tegnet
	std::vector<int> front, grense, maal, omraade;        // egne provinser i linjen, hele grensen sist den ble sett, provinsene i angrepslinjen, og veien dit
	std::vector<std::pair<int, int>> strek;               // angrepslinjen slik den ble tegnet, i kartmål
};
struct Trening { bool panser = false; float dager = 0; };
struct Land
{
	std::string merke, navn; uint32_t farge = 0; int hovedstad = 0, hjem = 0; double bnp = 0, folk = 0;
	bool lever = true; int blokk = -1; float trussel = 0; double utstyr = 0, mannskap = 0; int ekstrafabrikk = 0, tatt = 0, felt = 0; std::vector<Trening> trening;
	double fabrikker = 0; int provinser = 0, divisjoner = 0; // regnet ut hver dag
};
struct Hendelse { Skjer hva; int a = 0, b = 0, prov = 0; };
struct Slag { int prov = 0, angriper = 0, forsvarer = 0; float andel = 0.5f; }; // andel er hvor nær angriperen er å vinne

constexpr float PRIS_INF = 10, PRIS_PAN = 26, PRIS_FAB = 40, FOLK_INF = 8, FOLK_PAN = 5, DAGER_INF = 5, DAGER_PAN = 9;
constexpr int MAALENE = 9;

class Verden
{
public:
	bool Les(const std::string& tekst);
	void Start(int spiller, unsigned fro);
	void Time();                       // én time i spillet
	int spiller = 0; int timer = 0;
	int B = 0, H = 0, landprov = 0;    // provinser over landprov er havsoner
	std::vector<Provins> p; std::vector<Land> l; std::vector<Divisjon> d; std::vector<Slag> slag; std::vector<Hendelse> hendelser;
	bool endret = true; std::vector<int> nyEier; // land som må få navnet sitt lagt på nytt

	bool Krig(int a, int b) const { return krig[a * l.size() + b] != 0; }
	bool IKrig(int a) const;
	bool Venn(int a, int b) const { return a == b || (l[a].blokk >= 0 && l[a].blokk == l[b].blokk); }
	void Erklaer(int a, int b);
	bool Fred(int a, int b);           // b svarer ja eller nei
	bool VilHaFred(int a, int b) const;
	double Makt(int land) const;       // samlet kampkraft
	int Tak(int land) const { return 4 + static_cast<int>(l[land].fabrikker * 2.3); }
	bool Tren(int land, bool panser);
	bool Bygg(int land);
	bool KanInn(int land, int prov) const;
	std::vector<int> Vei(int land, int fra, int til) const;
	bool Flytt(Divisjon& q, int til);  // ordre fra spilleren
	Divisjon* Finn(int id);
	// kampplanene er bare spillerens
	std::vector<Plan> planer; Plan* FinnPlan(int id);
	std::vector<int> Grense(int mot) const;                        // egne provinser som ligger mot landet
	int LagPlan(const std::vector<int>& divisjoner, int mot, const std::vector<int>& front); // tom front er hele grensen. 0 hvis det ikke går
	bool Angrepslinje(int plan, const std::vector<int>& provinser, const std::vector<std::pair<int, int>>& strek);
	void Sett(int plan, bool aktiv); void SlettPlan(int id); void RyddPlaner(); void Bli(int plan, const std::vector<int>& divisjoner);
	double Reise(int fra, int til, bool panser) const; // timer
	double Avstand(int a, int b) const;
	bool Nabo(int a, int b) const;     // deler land grense?

	int maal = 0; std::string Maaltekst() const; void Maalstand(double& naa, double& vil) const; int startprov = 1;
	double Andel(int land) const { return static_cast<double>(l[land].provinser) / landprov; }
	std::string Lagre() const; bool Last(const std::string& t);
	std::string Dato() const;
private:
	std::vector<char> krig; int nestePlan = 1; unsigned r = 1; int nesteId = 1; std::vector<std::vector<int>> i; // divisjonene i hver provins
	double Rnd() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (r % 100000) / 100000.0; }
	void SettKrig(int a, int b, bool ja) { krig[a * l.size() + b] = krig[b * l.size() + a] = ja; }
	void Ny(int land, int prov, bool panser); void Kamp(); void Gaa(); void Dag(); void Tell(); void Forsyning(); void Tenk(int land, const Plan* plan = nullptr); void Planene(); void NyFront(Plan& q); bool Motpart(const Plan& q, int land) const; void Produser(int land); void Kapituler(int a); void NyKrig(); void Ta(int land, int prov); void Trekk(Divisjon& q); void Fordel(); void Rydd(); void Sjekkmaal(); void Slutt(int land);
	bool Fiende(int land, int prov) const { for (int n : i[prov]) if (Krig(land, d[n].land)) return true; return false; }
};
}
