// Alle reglene på gården, i ren C++ uten Unreal. Mål i ruter, tid i spilltimer der det ikke står noe annet
#pragma once
#include <array>
#include <string>
#include <vector>

namespace gaard
{
constexpr double SEKUNDER = 100.0 / 3.0; // en spilltime varer så lenge, så dagen fra 6 til 24 tar ti minutter
constexpr double MORGEN = 6.0, KVELD = 18.0, NATT = 24.0, FUKT = 3.0, REKKE = 2.4;
constexpr int INGEN = -1;

enum Vare { GULROT, POTET, KAAL, EGG, VARER };
constexpr int AVLINGER = 3;
struct Avlingsdata { const char* navn; int pris, minst, mest; double timer; };
const Avlingsdata& Avlingen(int a);
int Pris(int vare);
using Mengde = std::array<int, VARER>;

enum class Valg { Hakke, Kanne, Ljaa, FroGulrot, FroPotet, FroKaal, Spreder, Antall };
enum class Kjop { FroGulrot, FroPotet, StorKanne, Honsehus, Hone, FroKaal, BredHakke, Hjelper, Spreder, Gullkanne, Antall };
constexpr int VALGENE = static_cast<int>(Valg::Antall), KJOPENE = static_cast<int>(Kjop::Antall), NIVAAER = 9;
struct Kjopsdata { const char* navn; const char* om; int pris, nivaa; };
const Kjopsdata& Kjopet(Kjop k);
struct Nivaadata { int krav; const char* navn; Kjop bilde; }; // navnet på det nivået åpner
const Nivaadata& Nivaaet(int n); // 1 til NIVAAER

struct Rute
{
	char ting = '.';          // . gress  : sti  # sperret  ~ vann  h hønsegård  w høyt gress  s stein  t stubbe  S vannspreder
	bool jord = false;
	signed char avling = INGEN, slag = 0; // slag: hvor mange ganger den er truffet
	float vekst = 0.0f, fukt = 0.0f;
};

struct Hone { double x = 0, y = 0, tx = 0, ty = 0, vent = 0, egg = 0, humor = 0.5; int navn = 0, farge = 0; bool klappet = false, gaar = false, venstre = false; };
struct Egg { double x = 0, y = 0; };
enum class Jobb { Hvile, Vanne, Hoste };
struct Hjelper
{
	bool ansatt = false, betalt = true; double x = 0, y = 0; Jobb jobb = Jobb::Hvile;
	Mengde baerer{}; std::vector<int> sti; int maal = INGEN; double arbeid = 0, vent = 0, prat = 0; int ord = 0; bool gaar = false, venstre = false, lever = false; double blikk = 1.0;
};

enum class Skjer { Hakket, Sadd, Vannet, Fylt, Slatt, Truffet, Knust, Host, Solgt, Kjopt, Nivaa, Lagt, Plukket, Klappet, Matet, Prat, Satt, Tatt, Kasse, Morgen, Trett };
struct Hendelse { Skjer hva; double x = 0, y = 0; int vare = INGEN, antall = 0; };
enum class Svar { Ja, Ingenting, Langt, TomKanne, TomPose, Vent };
struct Dagsslutt { int dag = 0, tjent = 0, lonn = 0; Mengde solgt{}; };

class Gaard
{
public:
	bool Ny(const std::string& kart, unsigned fro = 1);
	std::string Lagre() const;
	bool Last(const std::string& kart, const std::string& lagret);

	void Tikk(double sekunder);
	void Gaa(double dx, double dy, double sekunder);
	Svar Bruk(Valg v, int x, int y); // en moden plante høstes med hva som helst i hånden
	Svar TaOpp(int x, int y);        // vannsprederen tilbake i sekken
	bool Klapp(int hone);
	bool Mat();
	bool KanKjope(Kjop k) const;
	bool Kjop_(Kjop k, int antall = 1);
	int SelgAlt(); int Selg(int vare);
	void Gi(Jobb j) { hjelper.jobb = j; hjelper.sti.clear(); hjelper.maal = INGEN; hjelper.arbeid = 0; }
	void Sov();

	bool Inne(int x, int y) const { return x >= 0 && y >= 0 && x < B && y < H; }
	const Rute& R(int x, int y) const { return ruter[y * B + x]; }
	bool Sperret(int x, int y) const;
	bool Naar(double x, double y, double r = REKKE) const;
	bool VedBoden() const { return Naar(bodX, bodY + 0.5, 3.6); }
	bool VedDora() const { return Naar(dorX, dorY, 1.7); }
	bool KanSove() const { return tid >= KVELD; }
	bool Vann(int x, int y) const; // vann i dammen eller brønnen
	int Stadium(const Rute& r) const; // 0 uten plante, 1 til 5
	bool Moden(const Rute& r) const { return r.avling >= 0 && r.vekst >= static_cast<float>(Avlingen(r.avling).timer); }
	bool Sprer(int x, int y) const;
	bool Kjopt(Kjop k) const;
	int Nivaa() const; int Verdi() const; int Kannerom() const { return gullkanne ? 60 : storKanne ? 36 : 12; }
	int Maks(Kjop k) const;

	int B = 0, H = 0, penger = 20, tjent = 0, dag = 1, hoy = 0, trau = 0, vann = 12, sett = 1; // sett er nivået spilleren har fått vite om
	double tid = MORGEN, px = 0, py = 0, ventetid = 0, spilt = 0;
	Mengde sekk{}, kasse{}, solgtIAlt{}; std::array<int, AVLINGER> fro{}; int spredere = 0;
	bool storKanne = false, gullkanne = false, bredHakke = false, honsehus = false;
	std::vector<Hone> hons; std::vector<Egg> egg; Hjelper hjelper; Dagsslutt sist;
	std::vector<Hendelse> hendelser;
	double dorX = 0, dorY = 0, bodX = 0, bodY = 0, bronnX = 0, bronnY = 0, kasseX = 0, kasseY = 0, trauX = 0, trauY = 0, honsX = 0, honsY = 0; int gx0 = 0, gy0 = 0, gx1 = 0, gy1 = 0, grindX = 0;
	struct Pynt { std::string navn; double x, y; bool lost; }; std::vector<Pynt> pynt;

private:
	std::vector<Rute> ruter; unsigned terning = 1; int dagTjent = 0; Mengde dagSolgt{};
	Rute& R_(int x, int y) { return ruter[y * B + x]; }
	double Tilf(); void Si(Skjer s, double x, double y, int vare = INGEN, int n = 0) { hendelser.push_back({s, x, y, vare, n}); }
	void Host(int x, int y, Mengde& til); void Inntekt(int n); void Voks(double timer, bool natt); void NyHone();
	void TikkHons(double s, double timer); void TikkHjelper(double s); bool Finn(int fra, const std::vector<char>& mal, std::vector<int>& sti) const;
};

extern const char* const HONENAVN[]; extern const int HONENAVNENE;
extern const char* const PRAT[]; extern const int PRATENE; // det hjelperen sier til plantene
}
