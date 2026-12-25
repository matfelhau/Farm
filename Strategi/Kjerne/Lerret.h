// Et lerret i minnet som alt tegnes på, piksel for piksel, og figurene i spillet
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace front
{
constexpr uint32_t BLEKK = 0x17111d, MORK = 0x18213f, PANEL = 0x2b3d68, OVER = 0x3a4f86, GULL = 0xffc83d, KREM = 0xfff6dc, SVAK = 0x8f9cc4, DELE = 0x3a4a78, GOD = 0x8ff0b4, VOND = 0xff8a7c, GRONN = 0x3fbf7a, ROD = 0xf4554a, SKYGGE = 0x05050f;
inline uint32_t Bland(uint32_t a, uint32_t b, float t) { const int k = static_cast<int>(t * 256); const uint32_t rb = ((a & 0xff00ff) * (256 - k) + (b & 0xff00ff) * k) >> 8, g = ((a & 0xff00) * (256 - k) + (b & 0xff00) * k) >> 8; return (rb & 0xff00ff) | (g & 0xff00); }

/** Et lite bilde skrevet som tekst. Punktum er tomt, tallene 1 til 5 er landets farge fra mørk til lys. */
struct Figur { std::vector<std::string> rader; };
enum class Fig : int { Soldat, Soldat2, Panser, Skip, By, Hoved, Sverd, Fabrikk, Hjelm, Kasse, Folk, Roeyk0, Roeyk1, Roeyk2, Pause, Spill, Laas, Hodeskalle, Fredsdue, Stjerne, Pil, Antall };
const Figur& Tegning(Fig f);

class Lerret
{
public:
	int b = 0, h = 0; std::vector<uint32_t> d;
	void Maal(int nb, int nh) { if (nb != b || nh != h) { b = nb; h = nh; d.assign(static_cast<size_t>(b) * h, 0); } }
	void P(int x, int y, uint32_t f) { if (x >= 0 && y >= 0 && x < b && y < h) d[static_cast<size_t>(y) * b + x] = f; }
	void P(int x, int y, uint32_t f, float a) { if (x >= 0 && y >= 0 && x < b && y < h) { uint32_t& q = d[static_cast<size_t>(y) * b + x]; q = Bland(q, f, a); } }
	void Flate(int x, int y, int bb, int hh, uint32_t f, float a = 1);
	void Ramme(int x, int y, int bb, int hh, uint32_t f);
	void Strek(int x0, int y0, int x1, int y1, uint32_t f, int tykk = 1);
	void Panel(int x, int y, int bb, int hh, uint32_t f = MORK, float a = 0.93f);
	void Figur_(Fig f, int x, int y, uint32_t farge = 0x808080, bool speil = false, int skala = 1, float dekning = 1); // x, y er midt nederst
	void Bilde(const uint8_t* rgb, int bb, int hh, int x, int y); // uten gjennomsikt
	int Tekst(const std::string& s, int x, int y, uint32_t f = KREM, double just = 0, int skala = 1, bool skygge = true, float a = 1);
	static int Bredde(const std::string& s, int skala = 1);
	static void Bokstav(unsigned char c, const uint8_t*& rader, int& bredde);
	static void SettSkrift(const uint8_t* bits); // 128 x 192, én bit per piksel
};
}
