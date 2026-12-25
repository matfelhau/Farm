// Skjermen og styringen: tegner verden med lys og tåke, viser paneler og sender det spilleren gjør, til reglene
#pragma once
#include "Lerret.h"
#include "Verden.h"

namespace skift
{
enum class Tast : int { Ingen, Opp, Ned, Venstre, Hoyre, Huk, Rull, Bruk, Rop, Lad, Bandasje, Hylster, Kart, Esc, En, To, Tre };
class Spill
{
public:
	Lerret u; Verden v; Lagret l; Kart by, hjem; enum class Modus { Tittel, Hjemme, Tur, Slutt } modus = Modus::Tittel; int panel = -1; bool pause = false, vedKart = false, lydPaa = true, vilLagre = false, vilSkjerm = false, vilAvslutte = false; std::vector<Lydhendelse> lyder; unsigned fro = 1; double klokke = 0;
	bool Les(const std::vector<uint8_t>& ark, const std::vector<uint8_t>& b, const std::vector<uint8_t>& h);
	void Vindu(int b, int h) { u.Maal(b, h); } void Mus(int x, int y) { mx = x; my = y; } void Knapp(int k, bool ned); void Hjul(int d); void Taste(Tast t, bool ned); void Slipp(); void Tikk(double dt); void Tegn();
	void Hjem(); void Tur(); void Kjop(int hva); double Kx() const { return kx; } double Ky() const { return ky; }
	bool Sted(int id, int& x, int& y) const { for (const Felt& f : felt) if (f.id == id) { x = f.x + f.b / 2; y = f.y + f.h / 2; return true; } return false; }
	// resultatet av siste tur
	bool klarte = false; int utbytte = 0, bonus = 0; std::string nyttMaal, tapt; std::vector<Vare> tatt;
private:
	struct Felt { int id, x, y, b, h; bool paa; }; std::vector<Felt> felt; int mx = 0, my = 0; bool nede[20] = {}, venstre = false, trykk = false, rulla = false, rop = false, lad = false, band = false, hylster = false, lukk = false, taAlt = false; int velg = -1, ta = -1, leggI = -1; double kx = 0, ky = 0, sluttT = 0, tips = 0; bool ny = true; int hint = 0;
	std::vector<float> straaler; std::vector<uint8_t> romv; double romt[256] = {};
	bool KnappPaa(int id, int x, int y, int b, int h, const std::string& s, bool paa = true, bool valgt = false); void TegnVerden(); void Taake(); void Person_(const Person& q); void Hud(); void Skilt(); void Panelet(); void Kartet(); void Tittel(); void Resultat(); void Pausen(); void Lete(); void Linje(int x, int y, const std::string& tast, const std::string& s);
	bool Over(int x, int y, int b, int h) const { return mx >= x && my >= y && mx < x + b && my < y + h; }
};
}
