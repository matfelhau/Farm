// Reglene: raneren, vaktene, politiet, byttet og pengene. Kjenner verken skjerm, lyd eller Windows
#pragma once
#include "Kart.h"
#include <deque>
#include <random>

namespace skift
{
constexpr double PI = 3.14159265358979;
enum Vp : int { PISTOL, HAGLE, SMG, RIFLE, VP_ANTALL };
struct Vaapen { const char *navn, *bilde; double skade, takt, lading, spredning, fart, rekkevidde, braak; int magasin, hagl; bool automat; int pris, reserve; };
const Vaapen& Def(int v);
enum class Lyd : int { Klikk, Kjop, Feil, Pistol, Hagle, Smg, Rifle, Treff, Vegg, Glass, Lad, Tomt, Dor, Dirk, Bytte, Penger, Rop, Alarm, Sirene, Drill, Hvelv, Steg, Rull, Skadet, Nede, Bandasje, Seier, Tap, Radio, Antall };
struct Lydhendelse { Lyd l; double styrke; };
struct Vare { std::string navn; int verdi = 0, plass = 1; bool funnet = false, vraket = false; }; // vraket: lagt tilbake av spilleren
enum class Folk : int { Spiller, Vakt, Eier, Politi, Swat, Sivil };
enum class Sinn : int { Rolig, Mistenker, Leter, Kamp, Redd, Flykter, Nede };

struct Person
{
	Folk slag = Folk::Sivil; Sinn sinn = Sinn::Rolig; std::string bilde; double x = 0, y = 0, sikt = 0, vx = 0, vy = 0, hp = 60, maks = 60, gang = 0, vis = 0; int vp = PISTOL, mag = 12; bool huk = false, framme = false, ansatt = false, kort = false, borte = false, tomt = false;
	double opp = 0, reaksjon = 0, nesteSkudd = 0, pause = 0, lader = 0, sett = -99, saa = 0, redd = 0, melder = 0, blunk = 0, steg = 0, trykket = 0, venter = 0, advart = 0, falt = 0; int salve = 0, rolle = 0; bool saaNaa = false;
	std::vector<std::pair<double, double>> runde; size_t rundeI = 0; std::vector<std::pair<double, double>> sti; size_t stiI = 0; double nySti = 0, mx = 0, my = 0; bool harMaal = false; std::string sier; double sierT = 0;
	std::vector<Vare> lomme; bool Lever() const { return sinn != Sinn::Nede; } bool Fiende() const { return slag == Folk::Vakt || slag == Folk::Eier || slag == Folk::Politi || slag == Folk::Swat; }
};
struct Kule { double x, y, dx, dy, igjen, skade, lav = -999; bool min; int vp; }; // lav: hvor langt igjen det var da den passerte et lavt dekke
struct Bil { std::string bilde; double x = 0, y = 0, v = 0, maal = 0; int retning = 1, folk = 2; bool swat = false, staar = false; };
struct Beholder { int ting = -1; const char* tekst = ""; double tid = 1; bool braak = false, tom = false, aapnet = false, forlatt = false; std::vector<Vare> i; int slag = 0; }; // ting er plassen i Kart::ting
struct Slippt { double x, y; Vare v; };
struct Utgang { double x, y; bool kum; };
struct Spor { double x, y, t; int slag; }; // noe som er hørt: 0 steg, 1 skudd, 2 annet
struct Gnist { double x, y, z, vx, vy, vz, t; uint32_t f; };
struct Merke { double x, y; int slag; }; // hylser og kulehull
struct Glimt { double x, y, t, r; uint32_t f; };

// Det spilleren gjør akkurat nå
struct Inn { double dx = 0, dy = 0, sx = 0, sy = 0; bool skyt = false, trykk = false, huk = false, rull = false, bruk = false, rop = false, lad = false, bandasje = false, hylster = false, lukk = false, taAlt = false; int velg = -1, ta = -1, leggI = -1; }; // ta og leggI: hvilken ting i kista eller sekken det er trykket på

enum Opp : int { SEKK1, SEKK2, RADIO, MEDISIN, DRILL, SKAP, DIRK, OPP_ANTALL };
struct Oppdef { const char *navn, *tekst; int pris; };
const Oppdef& OppDef(int o);
// Det som varer fra tur til tur
struct Lagret { int penger = 0, maal = 0, turer = 0, hjem = 0, best = 0, totalt = 0; bool eier[VP_ANTALL] = {true, false, false, false}, opp[OPP_ANTALL] = {}, vest = false, slutt = false, rom = true; int vaapen = PISTOL; std::string Skriv() const; bool Les(const std::string& s); int Plass() const { return opp[SEKK2] ? 24 : opp[SEKK1] ? 16 : 10; } };
struct Maal { const char* tekst; int bonus; };
const Maal& MaalDef(int n); constexpr int MAAL_ANTALL = 6;

enum class Bruk : int { Ingen, Beholder, Dor, Kropp, Slippt, Utgang, Bakfra, Stasjon, Ran };
class Verden
{
public:
	Kart k; std::vector<Person> p; // p[0] er spilleren
	std::vector<Kule> kuler; std::vector<Bil> biler; std::vector<Beholder> beholdere; std::vector<Slippt> slippt; std::vector<Utgang> utganger; std::vector<Spor> spor; std::vector<Gnist> gnister; std::deque<Merke> merker; std::vector<Glimt> glimt; std::vector<Lydhendelse> lyder;
	std::vector<Vare> sekk; Lagret* l = nullptr; int plass = 10, bandasjer = 2, reserve[VP_ANTALL] = {}, mag[VP_ANTALL] = {}; bool med[VP_ANTALL] = {}; double panser = 0;
	double tid = 0, rull = 0, rullPause = 0, rullx = 0, rully = 0, oppe = 0, laderT = 0, bandasjeT = 0, bruktT = 0, bruktMaks = 0, ropPause = 0, skadet = 0, rist = 0, ut = 0, truffetFra = 0, hylsterT = 0, visopp = 0; std::string beskjed; double beskjedT = 0; int beskjedF = 0;
	bool alarm = false, hjemme = false, kort = false, hvelvAapent = false, hvelvTatt = false, diamant = false, ferdig = false, dod = false, ute = false; double alarmT = 0, politiOm = 0, kjentx = 0, kjenty = 0, kjentT = -99, drill = 0, drillMaks = 0; int bolge = 0, stjerner = 0, nedlagt = 0, sumTatt = 0;
	Bruk bruk = Bruk::Ingen; int brukNr = -1; double brukTid = 0; std::string brukTekst; // det E gjør nå
	Bruk leter = Bruk::Ingen; int leterNr = -1; double leteT = 0, leteMaks = 1; // en åpen kiste eller lomme, som gjennomsøkes én ting om gangen
	std::vector<Vare>* Innhold(); std::string LeterNavn() const; int rom = 0, sivileSkutt = 0; double romSer[256] = {}; // hvor klart hvert rom ses fordi spilleren er inne i det
	std::mt19937 slump{1}; bool sett[256] = {}; // rom som er sett
	bool Start(const Kart& kart, Lagret& lag, unsigned fro, bool hjem);
	void Tikk(double dt, const Inn& i);
	Person& Jeg() { return p[0]; } const Person& Jeg() const { return p[0]; }
	bool Ser(const Person& a, double x, double y, double halv, double langt) const; // øyne i retning sikt
	bool SpillerSer(double x, double y) const;
	int Verdi() const; int Fylt() const; bool Kriminell() const; int Stasjon() const { return bruk == Bruk::Stasjon ? brukNr : -1; }
	bool Fri(double x, double y, bool dorer = true) const; bool Sti(double x0, double y0, double x1, double y1, std::vector<std::pair<double, double>>& ut_);
	void Si(Person& q, const std::string& s, double t = 1.8); void Meld(const std::string& s, int f = 0, double t = 3.2); void Alarm(const std::string& hvorfor); void Bilen(bool swat, int folk);
	double siktSving = PI / 3; // halve synsfeltet
	bool navNy = true; // cellene er endret
private:
	std::vector<uint8_t> nav; int nb = 0, nh = 0; int stier = 0; int skyttere = 0; std::vector<float> navG; std::vector<int> navF, navM; int navNr = 0;
	double T(double a, double b) { return std::uniform_real_distribution<double>(a, b)(slump); } int N(int a, int b) { return std::uniform_int_distribution<int>(a, b)(slump); }
	bool slippE = false, letGaa = false; double taPause = 0; void Aapne(Bruk b, int nr); void Lukk(); void Let(double dt, const Inn& i); bool Ta(size_t n, bool bytt); bool Rommet(double x, double y) const { return romSer[k.RomVed(x, y)] > 0.5; } void Lag(); void Navkart(); bool Gaa(Person& q, double dx, double dy, double fart, double dt); bool Folg(Person& q, double fart, double dt); void Mot(Person& q, double x, double y, double hver); void Skyt(Person& q, double v, double spred); void Kuler(double dt); void Treff(Person& q, const Kule& u); void Spiller_(double dt, const Inn& i); void Finn(); void Gjor(); void Tenk(Person& q, double dt); void Kamp(Person& q, double dt, double avst); void Sivil(Person& q, double dt); void Politi(double dt); void Lyden(Lyd l, double x, double y, double s = 1); void Braak(double x, double y, double r, bool skudd); void Legg(const Vare& v); bool Dekning(Person& q, double& x, double& y); void Gnister(double x, double y, int n, uint32_t f, double fart); void DorVed(Person& q, double x, double y); void Kjent() { kjentx = p[0].x; kjenty = p[0].y; kjentT = tid; }
};
}
