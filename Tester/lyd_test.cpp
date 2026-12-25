// Lydene skal kunne høres, ikke sprekke, og begynne og slutte stille
#include "prove.h"
#include "../Source/Gaarden/Kjerne/Klang.h"
#include <algorithm>
#include <cmath>
int main()
{
	for (int e = 0; e < static_cast<int>(klang::Effekt::Antall); ++e) for (int u = 0; u < klang::Utgaver(static_cast<klang::Effekt>(e)); ++u) { const auto l = klang::Lag(static_cast<klang::Effekt>(e), u); float topp = 0; for (float v : l) topp = std::max(topp, std::abs(v)); SJEKK(topp > 0.05f && topp < 0.99f); if (topp <= 0.05f || topp >= 0.99f) std::printf("  %d: %.2f\n", e, topp); SJEKK(!l.empty() && std::abs(l.back()) < 0.03f && std::abs(l.front()) < 0.05f); }
	static klang::Bakgrunn b; b.natt = 0.5f; std::vector<float> p(klang::TAKT * 2 * 20); b.Fyll(p.data(), klang::TAKT * 20); float topp = 0; for (float v : p) topp = std::max(topp, std::abs(v)); SJEKK(topp > 0.05f && topp < 0.95f); std::printf("  bakgrunn, topp %.2f\n", topp); return Ferdig();
}
