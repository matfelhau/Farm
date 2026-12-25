#include "Lyd.h"
#include "Spill.h"

#include <cmath>

namespace front
{
std::vector<float> LagLyd(int lyd)
{
	std::vector<float> u; unsigned r = 12345; const auto Stoy = [&r] { r = r * 1664525u + 1013904223u; return static_cast<float>(static_cast<int>(r >> 8) % 20000) / 10000.0f - 1.0f; };
	const auto Plass = [&u](double t) { const size_t n = static_cast<size_t>(t * TAKT); if (u.size() < n) u.resize(n, 0.0f); };
	const auto Tone = [&](double fra, double lengde, double hz, double styrke, double fall, int art = 0) { Plass(fra + lengde); const size_t a = static_cast<size_t>(fra * TAKT); for (size_t n = 0; n < static_cast<size_t>(lengde * TAKT); ++n) { const double t = static_cast<double>(n) / TAKT, f = t * hz * 6.28318530718; const double b = art == 0 ? std::sin(f) + 0.25 * std::sin(2 * f) : (std::sin(f) + std::sin(3 * f) / 3 + std::sin(5 * f) / 5 + 0.4 * std::sin(2 * f)); u[a + n] += static_cast<float>(b * styrke * std::exp(-t * fall) * std::min(1.0, t * 220) * std::min(1.0, (lengde - t) * 90)); } };
	const auto Sus = [&](double fra, double lengde, double styrke, double fall, double lav) { Plass(fra + lengde); const size_t a = static_cast<size_t>(fra * TAKT); float l = 0; for (size_t n = 0; n < static_cast<size_t>(lengde * TAKT); ++n) { const double t = static_cast<double>(n) / TAKT; l += (Stoy() - l) * static_cast<float>(lav); u[a + n] += static_cast<float>(l * styrke * std::exp(-t * fall) * std::min(1.0, t * 400)); } };
	switch (static_cast<Lyd>(lyd))
	{
	case Lyd::Klikk: Tone(0, 0.05, 880, 0.16, 60); break;
	case Lyd::Ordre: Tone(0, 0.07, 523, 0.16, 30); Tone(0.06, 0.1, 784, 0.16, 26); break;
	case Lyd::Feil: Tone(0, 0.12, 196, 0.2, 14, 1); Tone(0.1, 0.16, 165, 0.18, 14, 1); break;
	case Lyd::Slag: for (int n = 0; n < 5; ++n) Sus(n * 0.085, 0.12, 0.5, 38, 0.5); Sus(0.3, 0.8, 1.5, 5, 0.035); Tone(0.3, 0.5, 58, 0.3, 7); break;
	case Lyd::Tatt: Tone(0, 0.12, 587, 0.15, 14); Tone(0.08, 0.22, 880, 0.15, 11); Sus(0, 0.06, 0.2, 50, 0.3); break;
	case Lyd::Krig: for (int n = 0; n < 4; ++n) { Sus(n * 0.22, 0.3, 1.1, 14, 0.05); Tone(n * 0.22, 0.28, 74, 0.35, 12); } Tone(0.88, 0.9, 147, 0.16, 2.5, 1); Tone(0.88, 0.9, 175, 0.13, 2.5, 1); break;
	case Lyd::Seier: { const double T[5] = {392, 523, 659, 784, 1047}; for (int n = 0; n < 5; ++n) Tone(n * 0.12, n == 4 ? 0.9 : 0.24, T[n], 0.13, n == 4 ? 3 : 8, 1); Tone(0.48, 0.9, 523, 0.1, 3, 1); Tone(0.48, 0.9, 659, 0.1, 3, 1); break; }
	case Lyd::Trent: for (int n = 0; n < 4; ++n) Sus(n * 0.11, 0.07, 0.5, 45, 0.18); Tone(0.44, 0.16, 440, 0.13, 12); break;
	case Lyd::Bygg: Tone(0, 0.2, 1320, 0.09, 18); Sus(0, 0.05, 0.5, 60, 0.4); Tone(0.16, 0.26, 1320, 0.1, 14); Sus(0.16, 0.05, 0.5, 60, 0.4); break;
	case Lyd::Tap: Tone(0, 0.26, 294, 0.14, 7, 1); Tone(0.2, 0.5, 220, 0.15, 5, 1); break;
	default: break;
	}
	for (float& f : u) f = std::tanh(f * 1.3f) * 0.75f; return u;
}
}
