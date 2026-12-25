// Bydelen: hvilke celler som sperrer, hvilke rom de hører til, lyset og bakken. Bakt av Verktoy/bak.js
#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace skift
{
constexpr int CELLE = 8; // piksler
enum Sperre : uint8_t { FRI = 0, VEGG = 1, LAV = 2, HOY = 3, GLASS = 4, DOR = 5 }; // LAV kan skytes og ses over. GLASS stopper bare den som går
struct Ting { std::string navn; double x = 0, y = 0; bool speil = false; };
struct Dor { double x = 0, y = 0; int b = 0, laas = 0; std::string slag; bool aapen = false; double t = 0; }; // laas: 1 kan dirkes, 2 trenger kort eller dirk, 3 er hvelvet
struct Fot { int b = 0, d = 0, slag = 0; };
extern std::map<std::string, Fot> FOTER; // hva hver ting tar av bakken, lest fra ark.bin

class Kart
{
public:
	int cb = 0, ch = 0; std::vector<uint8_t> slag, rom, fot, sone, lys; std::shared_ptr<std::vector<uint32_t>> bakke, tak; std::vector<Ting> ting; std::vector<Dor> dorer; std::vector<std::vector<std::string>> linjer; std::string romnavn[256];
	bool Les(const std::vector<uint8_t>& d);
	int B() const { return cb * CELLE; } int H() const { return ch * CELLE; }
	bool Inne(int x, int y) const { return x >= 0 && y >= 0 && x < cb && y < ch; }
	uint8_t Slag(int x, int y) const { return Inne(x, y) ? slag[static_cast<size_t>(y) * cb + x] : static_cast<uint8_t>(VEGG); }
	uint8_t SlagVed(double x, double y) const { return Slag(static_cast<int>(x) / CELLE, static_cast<int>(y) / CELLE); }
	int RomVed(double x, double y) const { const int i = static_cast<int>(x) / CELLE, j = static_cast<int>(y) / CELLE; return Inne(i, j) ? rom[static_cast<size_t>(j) * cb + i] : 0; }
	bool SoneVed(double x, double y) const { const int i = static_cast<int>(x) / CELLE, j = static_cast<int>(y) / CELLE; return Inne(i, j) && sone[static_cast<size_t>(j) * cb + i]; }
	void SettDor(Dor& d, bool aapen); // endrer cellene i åpningen
	static bool Stenger(uint8_t s) { return s == VEGG || s == HOY || s == DOR; } // for blikket og kulene
	bool FriSikt(double x0, double y0, double x1, double y1) const;
	double Straale(double x, double y, double dx, double dy, double lengst) const; // hvor langt blikket når i en retning
};
}
