// Lager skissen: et ran i Harbor Savings mens politiet kommer. skisse <mappe>
#include "skjerm.h"
#include <cstdio>
using namespace skift;
int main(int, char** a)
{
	static Spill S; if (!S.Les(Pakk("ark.bin"), Pakk("by.bin"), Pakk("hjem.bin"))) { std::puts("les"); return 1; } S.Vindu(1280, 720); S.l.turer = 5; S.l.maal = 4; S.l.eier[SMG] = true; S.l.vaapen = SMG; S.l.opp[SEKK1] = S.l.opp[SEKK2] = true; S.l.vest = true; S.fro = 6; S.Hjem(); for (int i = 0; i < 20; ++i) { S.Tikk(1 / 60.0); S.Tegn(); } Bilde(S.u, std::string(a[1]) + "/hjem.ppm"); S.Tur();
	Verden& v = S.v; Person& s = v.Jeg(); for (int i = 0; i < 8; ++i) S.Tikk(1 / 60.0); S.Tegn(); Bilde(S.u, std::string(a[1]) + "/start.ppm");
	for (int r : {3, 5, 4, 1, 2}) v.sett[r] = true; for (int i = 0; i < 40; ++i) S.Tikk(1 / 60.0);
	s.x = 20.9 * 32; s.y = 17.4 * 32; s.framme = true; v.alarm = true; v.stjerner = 3; v.bolge = 3; v.politiOm = 21; v.drill = 14; v.drillMaks = 40; v.beskjedT = 0; for (int i = 0; i < 5; ++i) v.sekk.push_back({"Cash", 215}); v.sekk.push_back({"Necklace", 280}); v.panser = 34; s.hp = 71; v.oppe = 1;
	for (size_t i = 1; i < v.p.size(); ++i) if (v.p[i].Fiende()) v.p[i].borte = true; const auto Ny = [&](const char* b, Folk f, double x, double y, bool huk, double vis) { Person q; q.bilde = b; q.slag = f; q.x = x * 32; q.y = y * 32; q.sinn = Sinn::Kamp; q.framme = true; q.huk = huk; q.vis = vis; q.vp = f == Folk::Swat ? RIFLE : PISTOL; q.hp = q.maks = 80; q.sikt = std::atan2(v.p[0].y - q.y, v.p[0].x - q.x); q.sett = v.tid; q.pause = 5; v.p.push_back(q); };
	Ny("politi", Folk::Politi, 12.4, 22.4, false, 1); Ny("politib", Folk::Politi, 17.2, 22.7, false, 1); v.p[v.p.size() - 2].sier = "Drop it!"; v.p[v.p.size() - 2].sierT = 3; v.p[v.p.size() - 1].hp = 48; Bil b; b.bilde = "politibil"; b.x = 17 * 32; b.y = 31.8 * 32; b.staar = true; v.biler.push_back(b); b.x = 26 * 32; b.retning = -1; v.biler.push_back(b);
	Person& s2 = v.p[0]; for (Person& q : v.p) if (q.slag == Folk::Sivil && q.y < 26 * 32 && q.x < 34 * 32) { q.sinn = Sinn::Redd; q.vis = v.SpillerSer(q.x, q.y); }
	const double mal = std::atan2(22.6 * 32 - s2.y, 13.4 * 32 - s2.x), c = std::cos(mal), n = std::sin(mal); s2.sikt = mal; for (int i = 0; i < 70; ++i) { S.Mus(430, 560); S.Tegn(); }
	for (Person& q : v.p) if (q.slag != Folk::Spiller) q.vis = v.SpillerSer(q.x, q.y); for (double d : {70.0, 128.0, 186.0}) v.kuler.push_back({s2.x + c * d, s2.y - 4 + n * d, c * 700, n * 700, 200, 10, -999, true, 2}); const Person& po = v.p[v.p.size() - 2]; const double a2 = po.sikt; for (double d : {62.0, 120.0}) v.kuler.push_back({po.x + std::cos(a2) * d, po.y - 4 + std::sin(a2) * d + 6, std::cos(a2) * 500, std::sin(a2) * 500, 200, 10, -999, false, 0}); v.glimt.push_back({s2.x + c * 34, s2.y + n * 24, 0.05, 150, 0xffd070}); v.glimt.push_back({po.x + std::cos(a2) * 27, po.y + std::sin(a2) * 18, 0.05, 110, 0xffd070}); v.spor.push_back({29.6 * 32, 20.4 * 32, 0.75, 1}); v.spor.push_back({27.4 * 32, 16.6 * 32, 0.4, 0}); for (int i = 0; i < 9; ++i) v.merker.push_back({s2.x + (i * 37 % 40) - 20.0, s2.y + (i * 23 % 12), 0});
	S.Tegn(); Bilde(S.u, std::string(a[1]) + "/skisse.ppm"); S.vedKart = true; S.Tegn(); Bilde(S.u, std::string(a[1]) + "/kart.ppm"); return 0;
}
