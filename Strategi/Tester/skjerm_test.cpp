// Spiller med liksommus uten vindu og lagrer bilder: skjerm_test <mappe> [bredde høyde]
#include "../Kjerne/Spill.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <zlib.h>
using namespace front;
static int feil = 0, antall = 0; static void Sjekk(const char* n, bool a) { ++antall; if (!a) { ++feil; std::printf("FEIL %s\n", n); } }
static std::vector<uint8_t> Fil(const std::string& n) { std::ifstream f("Data/" + n, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
int main(int c, char** a)
{
	const std::string mappe = a[1]; const int B = c > 3 ? std::atoi(a[2]) : 1280, H = c > 3 ? std::atoi(a[3]) : 720; static Spill S; std::vector<uint8_t> k[3];
	for (int i = 0; i < 3; ++i) { const auto z = Fil("kart" + std::to_string(i) + ".z"); uLongf n = static_cast<uLongf>((5120 >> (2 - i)) * (2560 >> (2 - i)) * 3); k[i].resize(n); uncompress(k[i].data(), &n, z.data(), z.size()); }
	const auto t = Fil("verden.txt"); Sjekk("alt leses", S.Les(std::string(t.begin(), t.end()), k, Fil("flagg.bin"))); S.Vindu(B, H); S.inne = false; double tregest = 0;
	const auto Vent = [&](double s) { for (double x = 0; x < s; x += 1 / 60.0) { S.Tikk(1 / 60.0); const auto t0 = std::chrono::steady_clock::now(); S.Tegn(); tregest = std::max(tregest, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count()); } };
	const auto Ta = [&](const char* n) { S.Tegn(); std::ofstream f(mappe + "/" + n + ".ppm", std::ios::binary); f << "P6 " << B << ' ' << H << " 255\n"; std::string r; for (uint32_t p : S.u.d) { r += static_cast<char>(p >> 16); r += static_cast<char>(p >> 8); r += static_cast<char>(p); } f << r; };
	const auto Klikk = [&](int x, int y, int kn = 0) { S.Mus(x, y); S.Trykk(kn, true); S.Trykk(kn, false); }; const auto Knapp = [&](const char* n, Knp h, int nr = -1) { int x = 0, y = 0; const bool ok = S.Sted(h, nr, x, y); Sjekk(n, ok); if (ok) Klikk(x, y); Vent(0.05); };
	const auto L = [&](const char* m) { for (int n = 0; n < static_cast<int>(S.v.l.size()); ++n) if (S.v.l[n].merke == m) return n; return -1; }; const int nor = L("NOR"), swe = L("SWE");
	S.Mus(B / 2, 5); Vent(0.1); Ta("01_velg"); Knapp("Norge kan velges", Knp::Velg, nor); Vent(0.5); Ta("02_norge"); Knapp("spill som Norge", Knp::Start, nor); Vent(0.4); Sjekk("spillet er i gang", S.modus == Spill::Modus::Spill && S.v.spiller == nor); Ta("03_start");
	{ int x, y; int i = 0; for (int n = 1; n <= S.v.landprov; ++n) if (S.v.p[n].eier == swe && std::none_of(S.v.d.begin(), S.v.d.end(), [&](const Divisjon& q) { return q.prov == n; })) i = n; const Provins& p = S.v.p[i]; S.Gaatil(p.x, p.y, 2); Vent(0.05); S.Skjerm(p.x, p.y, x, y); Klikk(x, y); Vent(0.1); Sjekk("klikk på Sverige åpner panelet", S.fokus == swe); Ta("04_sverige"); } Knapp("krig kan erklæres", Knp::Krig, swe); Sjekk("krig", S.v.Krig(nor, swe)); Vent(0.4); Ta("05_krig");
	S.Taste(Tast::A, true); Sjekk("A velger hæren", static_cast<int>(S.valgt.size()) == S.v.l[nor].divisjoner); { int x = 0, y = 0; for (int i = 1; i <= S.v.landprov; ++i) if (S.v.p[i].kontroll == swe) for (int m : S.v.p[i].nabo) if (S.v.p[m].kontroll == nor) S.Skjerm(S.v.p[i].x, S.v.p[i].y, x, y); Vent(0.1); Klikk(x, y, 1); int gaar = 0; for (const Divisjon& q : S.v.d) gaar += q.land == nor && !q.rute.empty(); Sjekk("høyreklikk gir ordre", gaar > 3); } Vent(0.2); Ta("06_ordre");
	S.Taste(Tast::Mellomrom, true); Vent(1.5); Ta("07_marsj"); Vent(1.0); Ta("08_slag"); S.Taste(Tast::A, true); Vent(0.1); Knapp("Advance", Knp::Angrip); S.Taste(Tast::Tre, true); for (int i = 0; i < 12; ++i) { Vent(2); S.pause = false; S.Taste(Tast::Q, true); if (i == 2) Ta("09_fremgang"); if (i == 6) { S.Taste(Tast::Esc, true); S.fokus = nor; Vent(0.1); Ta("10_hjemme"); S.Taste(Tast::A, true); } } S.Taste(Tast::Esc, true); Vent(0.4); Ta("11_senere");
	S.Gaatil(2950, 640, 1); Vent(0.1); Ta("12_europa"); S.Gaatil(2560, 1100, 0); Vent(0.1); Ta("13_verden"); S.Gaatil(3000, 780, 3); Vent(0.1); Ta("14_naert"); S.Taste(Tast::Fem, true); Vent(20); S.Gaatil(2950, 740, 1); Vent(0.1); Ta("15_etter"); S.Taste(Tast::Esc, true); S.Taste(Tast::Esc, true); if (!S.meny) S.meny = true; Vent(0.1); Ta("16_meny");
	std::printf("%s, Norge har %d provinser\n%d feil av %d, tregeste bilde %.1f ms\n", S.v.Dato().c_str(), S.v.l[nor].provinser, feil, antall, tregest); return feil != 0;
}
