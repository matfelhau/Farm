#include "Lerret.h"
#include "Kart.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>
#include <unordered_map>

namespace skift
{
namespace { uint8_t SKRIFT[256][12]; int BR[256]; std::vector<uint32_t> PX; std::unordered_map<std::string, Figur> FIGURER; }
bool LesArk(std::vector<uint8_t> z)
{
	if (z.size() < 4) return false; const size_t t = z[0] | z[1] << 8 | z[2] << 16 | static_cast<size_t>(z[3]) << 24; if (z.size() < 4 + t + 3072) return false; std::istringstream inn(std::string(z.begin() + 4, z.begin() + 4 + static_cast<long>(t))); const uint8_t* s = &z[4 + t]; PX.resize((z.size() - 4 - t - 3072) / 4); std::memcpy(PX.data(), s + 3072, PX.size() * 4);
	for (int c = 0; c < 256; ++c) { BR[c] = 0; for (int y = 0; y < 12; ++y) { SKRIFT[c][y] = s[((c >> 4) * 12 + y) * 16 + c % 16]; for (int x = 0; x < 8; ++x) if (SKRIFT[c][y] & (128 >> x)) BR[c] = std::max(BR[c], x + 1); } } BR[' '] = 3; for (int c = 1; c < 256; ++c) if (!BR[c]) { BR[c] = BR['?']; std::copy(SKRIFT['?'], SKRIFT['?'] + 12, SKRIFT[c]); }
	std::string l; size_t p = 0; while (std::getline(inn, l)) { std::istringstream q(l); std::string n; q >> n; if (n == "F") { Fot f; q >> n >> f.b >> f.d >> f.slag; FOTER[n] = f; } else { Figur f; q >> f.b >> f.h >> f.fx >> f.fy; if (!q || p + static_cast<size_t>(f.b) * f.h > PX.size()) return false; f.d = &PX[p]; p += static_cast<size_t>(f.b) * f.h; FIGURER[n] = f; } } return true;
}
const Figur& Fig(const std::string& n) { static const Figur tom; const auto i = FIGURER.find(n); return i == FIGURER.end() ? tom : i->second; }

int Lerret::Bredde(const std::string& s, int k) { int n = 0; for (unsigned char c : s) n += BR[c] + 1; return std::max(0, n - 1) * k; }
void Lerret::Flate(int x, int y, int bb, int hh, uint32_t f, float a)
{
	const int x0 = std::max(0, x), x1 = std::min(b, x + bb), y0 = std::max(0, y), y1 = std::min(h, y + hh); if (x0 >= x1) return;
	for (int j = y0; j < y1; ++j) { uint32_t* q = &d[static_cast<size_t>(j) * b]; if (a >= 1) std::fill(q + x0, q + x1, f); else for (int n = x0; n < x1; ++n) q[n] = Bland(q[n], f, a); }
}
void Lerret::Ramme(int x, int y, int bb, int hh, uint32_t f) { Flate(x, y, bb, 1, f); Flate(x, y + hh - 1, bb, 1, f); Flate(x, y, 1, hh, f); Flate(x + bb - 1, y, 1, hh, f); }
void Lerret::Strek(double x0, double y0, double x1, double y1, uint32_t f, int t, float a) { const int n = static_cast<int>(std::max({std::abs(x1 - x0), std::abs(y1 - y0), 1.0})); if (n > 6000) return; for (int k = 0; k <= n; ++k) { const int x = static_cast<int>(std::floor(x0 + (x1 - x0) * k / n)), y = static_cast<int>(std::floor(y0 + (y1 - y0) * k / n)); if (t == 1) P(x, y, f, a); else Flate(x - t / 2, y - t / 2, t, t, f, a); } }
void Lerret::Ring(double x, double y, double r, uint32_t f, float a, double fra, double til, int t) { const int n = std::max(12, static_cast<int>(r * 6.3)); for (int i = 0; i < n; ++i) { const double v = static_cast<double>(i) / n; if (v < fra || v >= til) continue; const int X = static_cast<int>(std::floor(x + std::sin(v * 6.28319) * r + 0.5)), Y = static_cast<int>(std::floor(y - std::cos(v * 6.28319) * r + 0.5)); if (t == 1) P(X, Y, f, a); else Flate(X - t / 2, Y - t / 2, t, t, f, a); } }
void Lerret::Panel(int x, int y, int bb, int hh, uint32_t f, float a) { static const int K[4] = {3, 2, 1, 1}; const auto Rad = [&](int j) { const int k = std::min(j, hh - 1 - j); return k < 4 ? K[k] - (k == 3) : 0; }; for (int j = hh - 2; j < hh; ++j) { const int k = Rad(j); Flate(x + k, y + j + 2, bb - 2 * k, 1, SKYGGE, 0.5f); } for (int j = 0; j < hh; ++j) { const int k = Rad(j); Flate(x + k, y + j, bb - 2 * k, 1, f, a); } }
void Lerret::Tegn(const Figur& f, int x, int y, bool speil, uint8_t maske, float dek, uint32_t farge, float fk)
{
	x -= speil ? f.b - 1 - f.fx : f.fx; y -= f.fy;
	for (int j = 0; j < f.h; ++j)
	{
		const int Y = y + j; if (Y < 0 || Y >= h) continue; const uint32_t* r = f.d + static_cast<size_t>(j) * f.b; for (int i = std::max(0, -x); i < f.b && x + i < b; ++i) { uint32_t c = r[speil ? f.b - 1 - i : i]; const uint32_t al = c >> 24; if (!al) continue; c &= 0xffffff; const size_t q = static_cast<size_t>(Y) * b + x + i; if (fk > 0) c = Bland(c, farge, fk); const float a = al / 255.0f * dek; d[q] = a >= 0.99f ? c : Bland(d[q], c, a); if (al > 127) m[q] = maske; }
	}
}
void Lerret::Dreid(const Figur& f, double x, double y, double v, bool speil, uint8_t maske, float dek, bool vannrett, uint32_t farge, float fk)
{
	const double c = std::cos(v), s = std::sin(v); const int r = static_cast<int>(std::hypot(std::max(f.fx, f.b - f.fx), std::max(f.fy, f.h - f.fy))) + 2; for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) { const double u = (i * c + j * s) * (speil && vannrett ? -1 : 1), w = (-i * s + j * c) * (speil && !vannrett ? -1 : 1); const int X = static_cast<int>(std::floor(u + f.fx + 0.5)), Y = static_cast<int>(std::floor(w + f.fy + 0.5)); if (X < 0 || Y < 0 || X >= f.b || Y >= f.h) continue; uint32_t k = f.d[static_cast<size_t>(Y) * f.b + X]; if (k >> 24 < 128) continue; if (fk > 0) k = Bland(k & 0xffffff, farge, fk); const int A = static_cast<int>(std::floor(x)) + i, B = static_cast<int>(std::floor(y)) + j; if (A < 0 || B < 0 || A >= b || B >= h) continue; const size_t q = static_cast<size_t>(B) * b + A; d[q] = dek >= 0.99f ? k & 0xffffff : Bland(d[q], k & 0xffffff, dek); m[q] = maske; }
}
void Lerret::Midt(const Figur& f, int x, int y, int s, float dek) { x -= f.b * s / 2; y -= f.h * s / 2; for (int j = 0; j < f.h; ++j) for (int i = 0; i < f.b; ++i) { const uint32_t c = f.d[static_cast<size_t>(j) * f.b + i]; if (c >> 24 > 100) Flate(x + i * s, y + j * s, s, s, c & 0xffffff, dek); } }
int Lerret::Tekst(const std::string& s, int x, int y, uint32_t f, double just, int k, bool skygge, float a)
{
	const int full = Bredde(s, k); x -= static_cast<int>(std::lround(full * just)); y -= 2 * k;
	for (int lag = skygge ? 0 : 1; lag < 2; ++lag) { int X = x; const int Y = y + (lag ? 0 : k); const uint32_t c = lag ? f : 0x0a0a1e; for (unsigned char t : s) { for (int j = 0; j < 12; ++j) if (const uint8_t r = SKRIFT[t][j]; r && t != ' ') for (int n = 0; n < 8; ++n) if (r & (128 >> n)) { if (k == 1) P(X + n, Y + j, c, a); else Flate(X + n * k, Y + j * k, k, k, c, a); } X += (BR[t] + 1) * k; } } return full;
}
}
