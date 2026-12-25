// Verdenskartet: farger, grenser og navn, tegnet på nytt fra provinsene hver gang noe endrer seg
#pragma once
#include "Lerret.h"
#include "Verden.h"

namespace front
{
/** Kampplanene slik kartet skal vise dem. prov og omraade har plannummeret for hver provins, 0 er ingen. */
struct Planlag { std::vector<uint8_t> prov, omraade; std::vector<uint32_t> farge; std::vector<std::vector<char>> mot; };

class Kart
{
public:
	bool Les(int nivaa, const std::vector<uint8_t>& raa, const Verden& v); // koder og provinsnumre, B x H på hvert nivå
	void Farger(const Verden& v);
	void Navn(const Verden& v);        // legger ett landnavn på nytt per kall
	/** Midt er i kartets egne mål (nivå 2). skala er skjermpiksler per piksel på nivå 2. */
	void Tegn(Lerret& u, const Verden& v, double mx, double my, double skala, int over, int valgtland, double tid, const Planlag& planer);
	void TegnNavn(Lerret& u, const Verden& v, double mx, double my, double skala) const;
	int Provinsen(double x, double y) const; // også havsoner
	const std::vector<uint32_t>& Lite() const { return lite; } // 160 x 80
	void LagLite(const Verden& v);
	std::vector<int> koe;
private:
	struct Nivaa { int b = 0, h = 0; std::vector<uint8_t> kode; std::vector<uint16_t> id; } n[3]; int land = 0;
	struct Boks { int x0 = 99999, y0 = 99999, x1 = -1, y1 = -1; }; std::vector<Boks> boks; // på nivå 0
	struct Merke { struct Bok { unsigned char c; float x, y; }; std::vector<Bok> bok; float str = 0; }; std::vector<Merke> navn;
	std::vector<uint32_t> farger, lite; void LagNavn(const Verden& v, int a);
};
}
