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
	{ // kampplan tegnet med musa: USA mot Mexico
		const int usa = L("USA"), mex = L("MEX"); S.meny = false; S.Nytt(usa); Vent(0.1); S.Taste(Tast::A, true); Vent(0.05); const std::vector<int> g = S.v.Grense(mex); double mx = 0, my = 0; for (int n : g) { mx += S.v.p[n].x; my += S.v.p[n].y; } S.Gaatil(mx / g.size(), my / g.size() + 40, 3); Vent(0.05); Ta("20_haer"); Knapp("Front line", Knp::Frontlinje); Sjekk("tegnemodus", S.tegner == 1);
		std::vector<int> r = g; std::sort(r.begin(), r.end(), [&](int a, int b) { return S.v.p[a].x < S.v.p[b].x; }); const auto Dra = [&](const std::vector<std::pair<double, double>>& p, const char* bilde) { int x, y; S.Skjerm(p[0].first, p[0].second, x, y); S.Mus(x, y); S.Trykk(0, true); for (size_t i = 1; i < p.size(); ++i) { int x1, y1; S.Skjerm(p[i].first, p[i].second, x1, y1); for (int k = 1; k <= 10; ++k) { S.Mus(x + (x1 - x) * k / 10, y + (y1 - y) * k / 10); S.Tikk(1 / 60.0); } x = x1; y = y1; } if (bilde) Ta(bilde); S.Trykk(0, false); Vent(0.1); };
		std::vector<std::pair<double, double>> p; for (int n : r) p.push_back({S.v.p[n].x, S.v.p[n].y}); Dra(p, "21_tegner_front"); Sjekk("fronten ble laget i fred", S.v.planer.size() == 1 && S.v.planer[0].mot == mex && S.v.planer[0].front.size() >= g.size() - 1 && !S.v.IKrig(usa) && S.tegner == 0); int gaar = 0; for (const Divisjon& q : S.v.d) gaar += q.land == usa && !q.rute.empty(); Sjekk("hæren går dit selv", gaar > 10); Ta("22_front");
		S.Taste(Tast::X, true); for (auto& [x, y] : p) y += 62; for (auto& [x, y] : p) x += 6; Dra(p, "23_tegner_angrep"); Sjekk("angrepslinjen ble laget", !S.v.planer.empty() && !S.v.planer[0].maal.empty()); Ta("24_plan"); S.Taste(Tast::Fem, true); Vent(5); S.pause = true; Ta("25_klar"); S.Taste(Tast::C, true); Sjekk("planen venter på krig", S.v.planer[0].aktiv); S.Taste(Tast::Esc, true); S.fokus = mex; Vent(0.1); Knapp("krig mot Mexico", Knp::Krig, mex); S.Taste(Tast::Fire, true); Vent(3); Ta("26_angrep"); Knapp("planen kan velges i lista", Knp::Planvalg); Sjekk("gruppen er valgt", S.valgt.size() > 20); S.pause = false; S.Taste(Tast::Fem, true); for (int i = 0; i < 30 && S.v.planer.size() && S.v.planer[0].aktiv; ++i) { Vent(1); S.pause = false; } Sjekk("linjen ble nådd", S.v.planer.empty() || !S.v.planer[0].aktiv); Ta("27_ferdig");
		if (!S.v.planer.empty()) { Knapp("Stop", Knp::Stans); Sjekk("Stop fjerner planen", S.v.planer.empty()); }
	}
	std::printf("%s, Norge har %d provinser\n%d feil av %d, tregeste bilde %.1f ms\n", S.v.Dato().c_str(), S.v.l[nor].provinser, feil, antall, tregest); return feil != 0;
}
