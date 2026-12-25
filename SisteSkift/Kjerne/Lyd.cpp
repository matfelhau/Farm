#include "Lyd.h"
#include "Verden.h"

#include <algorithm>
#include <cmath>

namespace skift
{
std::vector<float> LagLyd(int lyd)
{
	std::vector<float> u; unsigned r = 12345u + static_cast<unsigned>(lyd) * 977u; const auto Stoy = [&r] { r = r * 1664525u + 1013904223u; return static_cast<float>(static_cast<int>(r >> 8) % 20000) / 10000.0f - 1.0f; };
	const auto Plass = [&u](double t) { const size_t n = static_cast<size_t>(t * TAKT) + 1; if (u.size() < n) u.resize(n, 0.0f); };
	// tone som kan gli fra hz til hz2. art 0 er myk, 1 er skarp
	const auto Tone = [&](double fra, double lengde, double hz, double styrke, double fall, int art = 0, double hz2 = 0) { Plass(fra + lengde); const size_t a = static_cast<size_t>(fra * TAKT); double f = 0; for (size_t n = 0; n < static_cast<size_t>(lengde * TAKT); ++n) { const double t = static_cast<double>(n) / TAKT; f += (hz + (hz2 > 0 ? (hz2 - hz) * t / lengde : 0)) * 6.28318530718 / TAKT; const double b = art == 0 ? std::sin(f) + 0.25 * std::sin(2 * f) : std::sin(f) + std::sin(3 * f) / 3 + std::sin(5 * f) / 5 + 0.4 * std::sin(2 * f); u[a + n] += static_cast<float>(b * styrke * std::exp(-t * fall) * std::min(1.0, t * 260) * std::min(1.0, (lengde - t) * 90)); } };
	const auto Sus = [&](double fra, double lengde, double styrke, double fall, double lav) { Plass(fra + lengde); const size_t a = static_cast<size_t>(fra * TAKT); float l = 0; for (size_t n = 0; n < static_cast<size_t>(lengde * TAKT); ++n) { const double t = static_cast<double>(n) / TAKT; l += (Stoy() - l) * static_cast<float>(lav); u[a + n] += static_cast<float>(l * styrke * std::exp(-t * fall) * std::min(1.0, t * 900) * std::min(1.0, (lengde - t) * 60)); } };
	switch (static_cast<Lyd>(lyd))
	{
	case Lyd::Klikk: Tone(0, 0.05, 880, 0.14, 60); break;
	case Lyd::Kjop: Tone(0, 0.08, 660, 0.15, 24); Tone(0.07, 0.2, 990, 0.15, 14); Sus(0, 0.05, 0.2, 60, 0.4); break;
	case Lyd::Feil: Tone(0, 0.12, 196, 0.16, 14, 1); Tone(0.1, 0.16, 165, 0.14, 14, 1); break;
	case Lyd::Pistol: Sus(0, 0.03, 1.1, 60, 0.9); Sus(0, 0.22, 1.6, 20, 0.22); Tone(0, 0.12, 170, 0.6, 28, 0, 60); Sus(0.03, 0.4, 0.5, 8, 0.05); break;
	case Lyd::Smg: Sus(0, 0.025, 1.0, 70, 0.9); Sus(0, 0.12, 1.3, 32, 0.28); Tone(0, 0.08, 200, 0.45, 40, 0, 80); break;
	case Lyd::Rifle: Sus(0, 0.03, 1.2, 55, 0.95); Sus(0, 0.2, 1.7, 20, 0.3); Tone(0, 0.12, 140, 0.6, 26, 0, 55); break;
	case Lyd::Hagle: Sus(0, 0.05, 1.4, 35, 0.8); Sus(0, 0.5, 2.6, 9, 0.09); Tone(0, 0.25, 110, 0.9, 14, 0, 38); Sus(0.38, 0.05, 0.5, 60, 0.5); Sus(0.5, 0.06, 0.6, 50, 0.4); break;
	case Lyd::Treff: Sus(0, 0.07, 1.1, 40, 0.12); Tone(0, 0.06, 130, 0.35, 40); break;
	case Lyd::Vegg: Sus(0, 0.05, 0.6, 70, 0.7); Tone(0, 0.09, 2100, 0.08, 40, 0, 1200); break;
	case Lyd::Glass: Sus(0, 0.06, 0.7, 40, 0.95); for (int n = 0; n < 9; ++n) Tone(0.01 + n * 0.028, 0.22, 2300 + (n * 733) % 2600, 0.07, 18); break;
	case Lyd::Lad: Sus(0, 0.04, 0.6, 70, 0.5); Tone(0, 0.03, 900, 0.1, 80); Sus(0.22, 0.05, 0.7, 60, 0.4); Sus(0.36, 0.04, 0.8, 70, 0.6); Tone(0.36, 0.04, 1300, 0.1, 70); break;
	case Lyd::Tomt: Tone(0, 0.03, 1500, 0.12, 90); Sus(0, 0.02, 0.3, 90, 0.7); break;
	case Lyd::Dor: Sus(0, 0.1, 0.7, 26, 0.08); Tone(0.02, 0.1, 150, 0.2, 26); Sus(0.1, 0.04, 0.4, 60, 0.4); break;
	case Lyd::Dirk: for (int n = 0; n < 3; ++n) { Tone(n * 0.09, 0.03, 1700 + n * 260, 0.08, 80); Sus(n * 0.09, 0.02, 0.2, 90, 0.7); } break;
	case Lyd::Bytte: Tone(0, 0.07, 784, 0.12, 26); Tone(0.06, 0.18, 1175, 0.12, 16); break;
	case Lyd::Penger: for (int n = 0; n < 4; ++n) Sus(n * 0.045, 0.04, 0.35, 60, 0.7); Tone(0.14, 0.24, 1568, 0.1, 14); break;
	case Lyd::Rop: Tone(0, 0.13, 210, 0.28, 8, 1, 270); Sus(0, 0.13, 0.4, 10, 0.2); Tone(0.16, 0.22, 290, 0.32, 8, 1, 180); Sus(0.16, 0.2, 0.4, 10, 0.2); break;
	case Lyd::Alarm: for (int n = 0; n < 14; ++n) Tone(n * 0.12, 0.11, n % 2 ? 1318 : 1047, 0.1, 6, 1); break;
	case Lyd::Sirene: for (int n = 0; n < 4; ++n) { Tone(n * 0.7, 0.35, 620, 0.1, 0.3, 1, 980); Tone(n * 0.7 + 0.35, 0.35, 980, 0.1, 0.3, 1, 620); } break;
	case Lyd::Drill: Tone(0, 1.62, 96, 0.1, 0.05, 1); Tone(0, 1.62, 143, 0.07, 0.05, 1); Sus(0, 1.62, 0.2, 0.05, 0.6); break;
	case Lyd::Hvelv: Sus(0, 0.12, 1.0, 20, 0.1); Tone(0, 0.5, 70, 0.5, 5); for (int n = 0; n < 5; ++n) Sus(0.2 + n * 0.1, 0.05, 0.5, 60, 0.3); Tone(0.8, 1.1, 58, 0.5, 2.2, 0, 44); Sus(0.8, 1.0, 0.7, 2, 0.03); break;
	case Lyd::Steg: Sus(0, 0.05, 0.6, 60, 0.13); break;
	case Lyd::Rull: Sus(0, 0.22, 0.7, 10, 0.1); break;
	case Lyd::Skadet: Sus(0, 0.1, 1.2, 26, 0.1); Tone(0, 0.18, 220, 0.35, 14, 1, 120); break;
	case Lyd::Nede: Sus(0.05, 0.16, 1.3, 18, 0.06); Tone(0, 0.2, 180, 0.24, 12, 1, 80); break;
	case Lyd::Bandasje: for (int n = 0; n < 5; ++n) Sus(n * 0.2, 0.14, 0.3, 12, 0.5); break;
	case Lyd::Seier: { const double T[5] = {392, 523, 659, 784, 1047}; for (int n = 0; n < 5; ++n) Tone(n * 0.1, n == 4 ? 0.8 : 0.2, T[n], 0.13, n == 4 ? 3 : 8, 1); break; }
	case Lyd::Tap: Tone(0, 0.3, 294, 0.16, 6, 1); Tone(0.22, 0.32, 233, 0.16, 6, 1); Tone(0.46, 0.8, 147, 0.2, 3, 1); break;
	case Lyd::Radio: Sus(0, 0.05, 0.4, 20, 0.9); Tone(0.03, 0.06, 1200, 0.1, 10, 1); Sus(0.1, 0.2, 0.25, 8, 0.6); Tone(0.3, 0.05, 900, 0.1, 10, 1); break;
	default: break;
	}
	for (float& f : u) f = std::tanh(f * 1.2f) * 0.75f; return u;
}
}
