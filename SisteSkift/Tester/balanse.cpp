// Lar maskinen spille mange turer og skriver hvor ofte den kommer seg ut, og med hvor mye: balanse [turer]
#include "bot.h"
#include "skjerm.h"
#include <cstdio>
#include <thread>
using namespace skift;
int main(int c, char** a)
{
	const int N = c > 1 ? std::atoi(a[1]) : 40; Kart by; if (!LesArk(Pakk("ark.bin")) || !by.Les(Pakk("by.bin"))) return 1;
	struct Plan { const char* navn; std::vector<std::string> o; double til; int vp; bool vest; }; const Plan P[] = { {"butikken, drar straks", {"kasse_disk", "safe"}, 5, PISTOL, false}, {"alle smaa steder", {"kasse_disk", "monter", "safe", "kommode", "garderobe"}, 70, PISTOL, false}, {"smaa steder, hagle", {"monter", "safe", "kasse_disk"}, 90, HAGLE, true}, {"bankkassene, pistol", {"bankkasse", "pult", "maleri"}, 45, PISTOL, false}, {"bankkassene, smg", {"bankkasse", "pult", "safe", "bokser"}, 90, SMG, true}, {"blir for lenge", {"bankkasse", "monter", "safe", "bokser", "kasse_disk", "hylle1", "hylle2"}, 400, SMG, true} };
	std::vector<std::thread> tr; std::vector<std::string> ut(18); for (int t = 0; t < 4; ++t) tr.emplace_back([&, t] { for (int n = t; n < 18; n += 4) { const Plan& p = P[n / 3]; const double d = 0.15 + 0.35 * (n % 3); int hjem = 0, dod = 0, sum = 0, ned = 0, alarm = 0; double tid = 0, lengst = 0; std::string fastn; for (int i = 0; i < N; ++i) { Lagret l; l.vaapen = p.vp; l.eier[p.vp] = true; l.vest = p.vest; l.opp[SEKK1] = p.vest; Verden v; v.Start(by, l, static_cast<unsigned>(1000 + i), false); Bot b; b.dyktig = d; b.onsker = p.o; b.til = p.til; b.r.seed(static_cast<unsigned>(i)); while (!v.ferdig && !v.dod && v.tid < 600) { const Inn q = b.Tenk(v, 1 / 60.0); v.Tikk(1 / 60.0, q); v.lyder.clear(); } hjem += v.ferdig; dod += v.dod; if (v.ferdig) sum += v.Verdi(); ned += v.nedlagt; alarm += v.alarm; tid += v.tid; if (!v.ferdig && !v.dod) { lengst++; char m[60]; std::snprintf(m, 60, " [%d: %.0f,%.0f]", 1000 + i, v.Jeg().x / 32, v.Jeg().y / 32); fastn += m; } } char m[400]; std::snprintf(m, 400, "%-24s dyktig %.2f  ut %3d%%  tatt %3d%%  fast %2.0f  bytte %5d  nede %.1f  alarm %3d%%  tid %3.0f s%s\n", p.navn, d, hjem * 100 / N, dod * 100 / N, lengst, hjem ? sum / hjem : 0, double(ned) / N, alarm * 100 / N, tid / N, fastn.substr(0, 90).c_str()); ut[static_cast<size_t>(n)] = m; } }); for (auto& q : tr) q.join(); for (const auto& s : ut) std::printf("%s", s.c_str()); return 0;
}
