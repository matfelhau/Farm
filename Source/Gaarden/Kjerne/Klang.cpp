#include "Klang.h"

#include <algorithm>
#include <cmath>

namespace klang
{
namespace
{
constexpr double TAU = 6.283185307179586;
struct Sus { unsigned s; float operator()() { s = s * 1664525u + 1013904223u; return static_cast<float>(s >> 8) / 8388608.0f - 1.0f; } };
double Tone(double note) { return 220.0 * std::pow(2.0, note / 12.0); }
// en klokkeaktig tone lagt oppå det som er der
void Klokke(std::vector<float>& u, double start, double f, double lengde, double styrke)
{
	const int a = static_cast<int>(start * TAKT), n = static_cast<int>(lengde * TAKT); if (static_cast<int>(u.size()) < a + n) u.resize(a + n);
	for (int k = 0; k < n; ++k) { const double t = static_cast<double>(k) / TAKT, h = std::exp(-t * 5.0 / lengde) * std::min(1.0, k / 60.0) * std::min(1.0, (n - k) / 200.0); u[a + k] += static_cast<float>(styrke * h * (std::sin(TAU * f * t) + 0.35 * std::sin(TAU * 2.0 * f * t) * std::exp(-t * 9.0) + 0.16 * std::sin(TAU * 3.01 * f * t) * std::exp(-t * 16.0))); }
}
// et slag: sus gjennom et filter, og et dump under
void Slag(std::vector<float>& u, double start, double lengde, double mykt, double dump, double styrke, unsigned fro)
{
	const int a = static_cast<int>(start * TAKT), n = static_cast<int>(lengde * TAKT); if (static_cast<int>(u.size()) < a + n) u.resize(a + n);
	Sus s{fro}; double l = 0.0, fase = 0.0; for (int k = 0; k < n; ++k) { const double q = static_cast<double>(k) / n; l += (s() - l) * mykt; fase += TAU * dump * (1.0 - q * 0.5) / TAKT; const double h = std::exp(-q * 6.0) * std::min(1.0, k / 30.0) * (1.0 - q); u[a + k] += static_cast<float>(styrke * h * (l * 0.9 + (dump > 0.0 ? std::sin(fase) * 0.8 : 0.0))); }
}
}

int Utgaver(Effekt e) { return e == Effekt::Hakk || e == Effekt::Stein || e == Effekt::Vann || e == Effekt::Ljaa || e == Effekt::Saa || e == Effekt::Hone ? 4 : e == Effekt::Plukk ? 5 : 1; }

std::vector<float> Lag(Effekt e, int nr)
{
	std::vector<float> u; const unsigned fro = 77u + static_cast<unsigned>(nr) * 991u; const double skala[5] = {0, 2, 4, 7, 9};
	switch (e)
	{
	case Effekt::Klikk: Slag(u, 0, 0.04, 0.5, 900, 0.35, fro); break;
	case Effekt::Hakk: Slag(u, 0, 0.13, 0.16, 105 + nr * 8, 0.75, fro); Slag(u, 0.04, 0.14, 0.4, 0, 0.3, fro + 5); break;
	case Effekt::Stein: Slag(u, 0, 0.1, 0.45, 190 + nr * 14, 0.5, fro); Klokke(u, 0.003, 1400 + nr * 120, 0.15, 0.12); break;
	case Effekt::Knus: Slag(u, 0, 0.22, 0.3, 85, 0.65, fro); Slag(u, 0.06, 0.2, 0.5, 0, 0.35, fro + 7); Klokke(u, 0.1, Tone(24), 0.25, 0.12); break;
	case Effekt::Vann: { const int n = TAKT * 3 / 10; u.resize(n); Sus s{fro}; double l = 0.0, l2 = 0.0; for (int k = 0; k < n; ++k) { const double q = static_cast<double>(k) / n; l += (s() - l) * 0.35; l2 += (l - l2) * 0.12; u[k] = static_cast<float>((l - l2) * 0.42 * std::sin(3.14159 * q) * (0.75 + 0.25 * std::sin(k * 0.004 * (3 + nr)))); } for (int k = 0; k < 3; ++k) Klokke(u, 0.05 + k * 0.07, 900 + ((nr * 5 + k * 7) % 9) * 110, 0.06, 0.05); break; }
	case Effekt::Fyll: for (int k = 0; k < 7; ++k) Klokke(u, k * 0.05, 340 + k * 62, 0.1, 0.16); Slag(u, 0, 0.4, 0.2, 0, 0.2, fro); break;
	case Effekt::Ljaa: { const int n = TAKT / 4; u.resize(n); Sus s{fro}; double l = 0.0, l2 = 0.0; for (int k = 0; k < n; ++k) { const double q = static_cast<double>(k) / n; l += (s() - l) * (0.2 + 0.5 * q); l2 += (l - l2) * 0.15; u[k] = static_cast<float>((l - l2) * 0.6 * std::pow(std::sin(3.14159 * q), 2.0)); } break; }
	case Effekt::Saa: Slag(u, 0, 0.05, 0.6, 320 + nr * 40, 0.3, fro); Slag(u, 0.04, 0.05, 0.6, 260 + nr * 30, 0.22, fro + 2); break;
	case Effekt::Plukk: Slag(u, 0, 0.05, 0.3, 240, 0.3, fro); Klokke(u, 0.01, Tone(24 + skala[nr % 5]), 0.2, 0.2); break;
	case Effekt::Mynt: for (int k = 0; k < 5; ++k) Klokke(u, k * 0.055, Tone(31 + skala[k]), 0.28, 0.13); break;
	case Effekt::Kjop: Klokke(u, 0, Tone(19), 0.14, 0.16); Klokke(u, 0.07, Tone(24), 0.24, 0.16); break;
	case Effekt::Nivaa: { const double n[6] = {0, 4, 7, 12, 16, 19}; for (int k = 0; k < 6; ++k) Klokke(u, k * 0.1, Tone(n[k] + 7), 1.1, 0.19); break; }
	case Effekt::Hone: { const int kl = 2 + nr % 3; for (int j = 0; j < kl; ++j) { const int a = static_cast<int>((j * 0.13) * TAKT), n = TAKT / 11; if (static_cast<int>(u.size()) < a + n) u.resize(a + n); double f = 0.0; for (int k = 0; k < n; ++k) { const double q = static_cast<double>(k) / n; f += TAU * (420 + nr * 30 + 260 * std::sin(3.14159 * q) + (j == kl - 1 ? 120 : 0)) / TAKT; u[a + k] += static_cast<float>(std::sin(3.14159 * q) * 0.2 * (std::sin(f) + 0.5 * std::sin(2 * f) + 0.3 * std::sin(3 * f))); } } break; }
	case Effekt::Hjerte: Klokke(u, 0, Tone(28), 0.2, 0.14); Klokke(u, 0.09, Tone(33), 0.35, 0.14); break;
	case Effekt::Sov: { const double n[4] = {19, 15, 12, 7}; for (int k = 0; k < 4; ++k) Klokke(u, k * 0.22, Tone(n[k]), 1.2, 0.16); break; }
	case Effekt::Morgen: { const double n[5] = {7, 12, 16, 19, 24}; for (int k = 0; k < 5; ++k) Klokke(u, k * 0.15, Tone(n[k]), 1.2, 0.15); break; }
	case Effekt::Feil: Klokke(u, 0, Tone(3), 0.12, 0.22); Klokke(u, 0.08, Tone(0), 0.16, 0.22); break;
	default: break;
	}
	for (float& v : u) v = std::clamp(v, -1.0f, 1.0f);
	return u;
}

void Bakgrunn::Fyll(float* ut, int antall)
{
	// lyse akkorder om dagen, og en melodi i en skala der alt passer sammen. Om natten er melodien sjeldnere
	static const double akkord[4][3] = {{-9, 3, 7}, {-14, 2, 7}, {-12, 0, 5}, {-16, -2, 5}}; static const int skala[7] = {10, 12, 15, 17, 19, 22, 24};
	for (int k = 0; k < antall; ++k)
	{
		t += 1.0 / TAKT; n += (natt - n) * 0.00004f; m += (musikk - m) * 0.0001f;
		const double del = std::fmod(t / 6.0, 4.0), inni = (del - std::floor(del)) * 6.0; const int a = static_cast<int>(del); double pute = 0.0; const double hevet = std::min(1.0, inni / 1.5) * std::min(1.0, (6.0 - inni) / 1.5);
		for (int j = 0; j < 3; ++j) { const double f = Tone(akkord[a][j]); pute += std::sin(TAU * f * t) * 0.5 + std::sin(TAU * f * 1.003 * t) * 0.5; } pute *= hevet * 0.035;
		const double steg = t / 0.375; const unsigned nr = static_cast<unsigned>(steg), r = (nr * 2654435761u) >> 16; double mel = 0.0;
		if (r % 10 < (n > 0.5f ? 2u : 5u) && nr / 32 % 4 != 3) { const double q = (steg - nr) * 0.375; mel = (std::sin(TAU * Tone(skala[r / 11 % 7]) * q) + 0.25 * std::sin(TAU * 2.0 * Tone(skala[r / 11 % 7]) * q)) * std::exp(-q * 8.0) * std::min(1.0, q * 250.0) * std::min(1.0, (0.375 - q) * 60.0) * 0.075; }
		fro = fro * 1664525u + 1013904223u; const float sus = static_cast<float>(fro >> 8) / 8388608.0f - 1.0f; lav += (sus - lav) * 0.02f;
		// en fugl kvitrer noen korte triller og tar pause
		double fugl = 0.0; kvitt -= 1.0 / TAKT; if (kvitt <= 0.0) { if (kvitter > 0) { --kvitter; kvitt = kvitter ? 0.13 : 2.5 + (fro % 1000) * 0.006; } else { kvitter = 3 + static_cast<int>(fro % 5); kvitt = 0.13; side = 0.2f + (fro % 97) / 160.0f; hoyde = 0.85f + (fro % 53) / 150.0f; } }
		if (kvitter > 0) { const double q = 1.0 - kvitt / 0.13; if (q < 0.6) { const double h = q / 0.6; fase += TAU * hoyde * (2900.0 + 900.0 * std::sin(h * 6.0)) / TAKT; fugl = std::sin(fase) * std::sin(3.14159 * h) * 0.022 * (1.0 - n); } }
		const double siriss = n * 0.012 * std::sin(TAU * 4100.0 * t) * std::max(0.0, std::sin(TAU * 17.0 * t)) * (std::fmod(t, 1.7) < 0.75 ? 1.0 : 0.0), vind = lav * 0.05 * (0.6 + 0.4 * std::sin(t * 0.21));
		const float ny = static_cast<float>(mel) * m, ev = ekko[0][e], eh = ekko[1][e]; ekko[0][e] = ny + eh * 0.42f; ekko[1][e] = ev * 0.42f + ny * 0.3f; e = (e + 1) % 30000;
		const float midt = static_cast<float>(pute * m + vind + siriss) + ny * 0.7f; ut[k * 2] = midt + ev + static_cast<float>(fugl) * (1.0f - side); ut[k * 2 + 1] = midt + eh + static_cast<float>(fugl) * side;
	}
}
}
