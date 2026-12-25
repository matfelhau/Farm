// Et lerret i minnet som alt tegnes på, piksel for piksel, og figurene fra ark.bin
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace skift
{
constexpr uint32_t BLEKK = 0x17111d, MORK = 0x18213f, PANEL = 0x2b3d68, OVER = 0x3a4f86, GULL = 0xffc83d, KREM = 0xfff6dc, SVAK = 0x8f9cc4, DELE = 0x3a4a78, GOD = 0x8ff0b4, VOND = 0xff8a7c, GRONN = 0x3fbf7a, ROD = 0xf4554a, SKYGGE = 0x05050f;
inline uint32_t Bland(uint32_t a, uint32_t b, float t) { const int k = static_cast<int>(t * 256); const uint32_t rb = ((a & 0xff00ff) * static_cast<uint32_t>(256 - k) + (b & 0xff00ff) * static_cast<uint32_t>(k)) >> 8, g = ((a & 0xff00) * static_cast<uint32_t>(256 - k) + (b & 0xff00) * static_cast<uint32_t>(k)) >> 8; return (rb & 0xff00ff) | (g & 0xff00); }
struct Figur { int b = 0, h = 0, fx = 0, fy = 0; const uint32_t* d = nullptr; };
bool LesArk(std::vector<uint8_t> data); // også skriften og FOTER
const Figur& Fig(const std::string& navn);

class Lerret
{
public:
	int b = 0, h = 0; std::vector<uint32_t> d; std::vector<uint8_t> m; // m: hvor synlig en person som er tegnet her, er. 0 er ingen
	void Maal(int nb, int nh) { if (nb != b || nh != h) { b = nb; h = nh; d.assign(static_cast<size_t>(b) * h, 0); m.assign(d.size(), 0); } }
	void P(int x, int y, uint32_t f) { if (x >= 0 && y >= 0 && x < b && y < h) d[static_cast<size_t>(y) * b + x] = f; }
	void P(int x, int y, uint32_t f, float a) { if (x >= 0 && y >= 0 && x < b && y < h) { uint32_t& q = d[static_cast<size_t>(y) * b + x]; q = Bland(q, f, a); } }
	void Flate(int x, int y, int bb, int hh, uint32_t f, float a = 1); void Ramme(int x, int y, int bb, int hh, uint32_t f); void Strek(double x0, double y0, double x1, double y1, uint32_t f, int tykk = 1, float a = 1); void Ring(double x, double y, double r, uint32_t f, float a = 1, double fra = 0, double til = 1, int tykk = 1); void Panel(int x, int y, int bb, int hh, uint32_t f = MORK, float a = 0.93f);
	// fx, fy lander på x, y. maske skrives i m der figuren dekker.
	void Tegn(const Figur& f, int x, int y, bool speil = false, uint8_t maske = 0, float dek = 1, uint32_t farge = 0, float fk = 0);
	void Dreid(const Figur& f, double x, double y, double v, bool speil, uint8_t maske, float dek = 1, bool vannrett = false, uint32_t farge = 0, float fk = 0); // vannrett: speiler bortover i stedet for opp ned
	void Midt(const Figur& f, int x, int y, int skala = 1, float dek = 1); // for ikoner
	int Tekst(const std::string& s, int x, int y, uint32_t f = KREM, double just = 0, int skala = 1, bool skygge = true, float a = 1); static int Bredde(const std::string& s, int skala = 1);
};
}
