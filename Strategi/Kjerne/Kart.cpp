#include "Kart.h"

#include <algorithm>
#include <cmath>

namespace front
{
namespace
{
constexpr int KODER = 64, SETT = 3; // vanlig, bånd langs grensen, stripe
const uint32_t VANN[8] = {0x1d3a72, 0x20427e, 0x26529a - 0x020203, 0x2c62a6, 0x3f86c0, 0x6cb4d8, 0xa8dcea, 0xd8f4f4};
const uint32_t FAST[16] = {0x17202f, 0x3f86c0, 0x16302f, 0x28583a, 0x4f8a3c, 0xa4c354, 0x13272f, 0x1f4840, 0x35704c, 0x6ba060, 0x2a2a38, 0x565a68, 0x8b8c92, 0xc8c6bc, 0xffffff, 0xb8c8dc};
}

bool Kart::Les(int k, const std::vector<uint8_t>& raa, const Verden& v)
{
	Nivaa& q = n[k]; q.b = v.B >> (2 - k); q.h = v.H >> (2 - k); const size_t m = static_cast<size_t>(q.b) * q.h; if (raa.size() != m * 3) return false; land = v.landprov;
	q.kode.assign(raa.begin(), raa.begin() + static_cast<std::ptrdiff_t>(m)); q.id.resize(m); for (size_t i = 0; i < m; ++i) { q.id[i] = static_cast<uint16_t>(raa[m + i] | raa[m * 2 + i] << 8); if (q.id[i] >= v.p.size()) return false; }
	if (k == 0) { boks.assign(v.p.size(), {}); for (int y = 0; y < q.h; ++y) for (int x = 0; x < q.b; ++x) { Boks& a = boks[q.id[static_cast<size_t>(y) * q.b + x]]; a.x0 = std::min(a.x0, x); a.x1 = std::max(a.x1, x); a.y0 = std::min(a.y0, y); a.y1 = std::max(a.y1, y); } navn.assign(v.l.size(), {}); }
	return true;
}

void Kart::Farger(const Verden& v)
{
	farger.assign(v.l.size() * SETT * KODER, 0);
	for (size_t a = 0; a < v.l.size(); ++a) for (int s = 0; s < SETT; ++s) for (int k = 0; k < KODER; ++k)
	{
		uint32_t f = v.l[a].farge; const int t = k & 7; const float g = (t - 3.4f) / 4.6f; f = g < 0 ? Bland(f, 0x1c2348, -g * 0.75f) : Bland(f, 0xfff0b4, g * 0.62f);
		if (k >= 8 && k < 16) f = Bland(f, Bland(0xb09058, 0xf0d298, t / 7.0f), 0.5f); if (k >= 16 && k < 24) f = Bland(f, Bland(0xc4d2e4, 0xffffff, t / 7.0f), 0.62f);
		if (k >= 32) f = k < 40 ? VANN[k - 32] : k < 56 ? FAST[k - 40] : 0; else if (s == 1) f = Bland(f, Bland(v.l[a].farge, 0x17111d, 0.55f), 0.55f);
		if (s == 2 && k >= 40) f = Bland(f, v.l[a].farge, 0.3f); farger[(a * SETT + s) * KODER + k] = f;
	}
}

int Kart::Provinsen(double x, double y) const
{
	x = std::fmod(std::fmod(x, n[2].b) + n[2].b, n[2].b); if (y < 0 || y >= n[2].h) return 0; const int i = n[2].id[static_cast<size_t>(y) * n[2].b + static_cast<size_t>(x)]; return i ? i : [&] { const int k = n[0].id[static_cast<size_t>(y / 4) * n[0].b + static_cast<size_t>(x / 4)]; return k > land ? k : 0; }();
}

void Kart::Tegn(Lerret& u, const Verden& v, double mx, double my, double skala, int over, int valgtland, double tid, const Planlag& planer)
{
	const int k = skala < 0.36 ? 0 : skala < 0.72 ? 1 : 2; const Nivaa& q = n[k]; const double s = skala * (4 >> k), ox = mx / (4 >> k) - u.b * 0.5 / s, oy = my / (4 >> k) - u.h * 0.5 / s;
	static std::vector<int> X; X.resize(static_cast<size_t>(u.b)); for (int x = 0; x < u.b; ++x) { int a = static_cast<int>(std::floor(ox + (x + 0.001) / s)) % q.b; X[x] = a < 0 ? a + q.b : a; }
	const int band = k + 1; std::vector<int16_t> K(static_cast<size_t>(land) + 1), E(static_cast<size_t>(land) + 1); for (int i = 1; i <= land; ++i) { K[i] = static_cast<int16_t>(v.p[i].kontroll); E[i] = static_cast<int16_t>(v.p[i].eier); }
	const float puls = 0.12f + 0.08f * static_cast<float>(std::sin(tid * 4)); int forrige = -1;
	for (int y = 0; y < u.h; ++y)
	{
		const int Y = static_cast<int>(std::floor(oy + (y + 0.001) / s)); uint32_t* ut = &u.d[static_cast<size_t>(y) * u.b]; if (Y == forrige) { std::copy(ut - u.b, ut, ut); continue; } forrige = Y;
		if (Y < 0 || Y >= q.h) { std::fill(ut, ut + u.b, Y < 0 ? VANN[2] : VANN[0]); continue; }
		const uint16_t* id = &q.id[static_cast<size_t>(Y) * q.b]; const uint8_t* kode = &q.kode[static_cast<size_t>(Y) * q.b]; const uint16_t *ned = Y + 1 < q.h ? id + q.b : id, *op2 = Y >= band ? id - static_cast<size_t>(band) * q.b : id, *ne2 = Y + band < q.h ? id + static_cast<size_t>(band) * q.b : id; int fx = -1;
		for (int x = 0; x < u.b; ++x)
		{
			const int a = X[x]; if (a == fx) { ut[x] = ut[x - 1]; continue; } fx = a; const int i = id[a], c = kode[a]; if (i == 0 || i > land) { ut[x] = farger[c]; continue; }
			const int e = K[i], hi = id[a + 1 < q.b ? a + 1 : 0], ne = ned[a]; uint32_t f;
			const auto Annet = [&](int j) { return j > 0 && j <= land && K[j] != e; };
			if (c != 40 && (Annet(hi) || Annet(ne))) { ut[x] = BLEKK; continue; }
			int sett = Annet(op2[a]) || Annet(ne2[a]) || Annet(id[a >= band ? a - band : a - band + q.b]) || Annet(id[a + band < q.b ? a + band : a + band - q.b]) ? 1 : 0;
			f = farger[(static_cast<size_t>(E[i] != e && ((a + Y) & 7) < 3 ? E[i] : e) * SETT + sett) * KODER + c];
			if (const int o = planer.omraade[i]; o && c < 32) f = Bland(f, planer.farge[o], ((a - Y) & 7) < 2 ? 0.5f : 0.16f);
			if (const int o = planer.prov[i]; o && sett) { const auto Mot = [&](int j) { return j > 0 && j <= land && planer.mot[o][static_cast<size_t>(K[j])]; }; if (Mot(op2[a]) || Mot(ne2[a]) || Mot(id[a >= band ? a - band : a - band + q.b]) || Mot(id[a + band < q.b ? a + band : a + band - q.b])) { ut[x] = planer.farge[o]; continue; } }
			if (c != 40 && ((hi != i && hi && hi <= land) || (ne != i && ne && ne <= land))) f = Bland(f, 0x17111d, 0.3f);
			if (i == over) f = Bland(f, 0xffffff, 0.22f); else if (e == valgtland) f = Bland(f, 0xffffff, puls);
			ut[x] = f;
		}
	}
}

void Kart::LagLite(const Verden& v)
{
	lite.assign(160 * 80, 0); const Nivaa& q = n[0]; for (int y = 0; y < 80; ++y) for (int x = 0; x < 160; ++x) { int i = 0; for (int k : {4 * q.b + 4, 2 * q.b + 2, 6 * q.b + 6}) if (const int j = q.id[static_cast<size_t>(y) * 8 * q.b + static_cast<size_t>(x) * 8 + static_cast<size_t>(k)]; j && j <= land) { i = j; break; } lite[static_cast<size_t>(y) * 160 + x] = i ? v.p[i].kontroll == v.spiller ? GULL : Bland(v.l[v.p[i].kontroll].farge, 0x1c2348, 0.15f) : 0x1f3f78; }
}

// ------------------------------------------------ navnene ligger langs landet, så store som det er plass til
void Kart::Navn(const Verden& v) { if (koe.empty()) return; const int a = koe.back(); koe.erase(std::remove(koe.begin(), koe.end(), a), koe.end()); LagNavn(v, a); }
void Kart::LagNavn(const Verden& v, int a)
{
	Merke& m = navn[a]; m.bok.clear(); const Nivaa& q = n[0]; if (!v.l[a].lever) return; Boks b; std::vector<char> min(v.p.size(), 0);
	for (int i = 1; i <= land; ++i) if (v.p[i].eier == a && boks[i].x1 >= 0 && boks[i].x1 - boks[i].x0 < q.b / 2) { min[i] = 1; b.x0 = std::min(b.x0, boks[i].x0); b.x1 = std::max(b.x1, boks[i].x1); b.y0 = std::min(b.y0, boks[i].y0); b.y1 = std::max(b.y1, boks[i].y1); } if (b.x1 < 0) return;
	const int bb = b.x1 - b.x0 + 1, hh = b.y1 - b.y0 + 1; std::vector<int> merke(static_cast<size_t>(bb) * hh, 0); std::vector<int> best, g; int nr = 0, bestnr = 0;
	const auto Min = [&](int x, int y) { return min[q.id[static_cast<size_t>(y + b.y0) * q.b + x + b.x0]] != 0; };
	for (int y = 0; y < hh; ++y) for (int x = 0; x < bb; ++x) if (!merke[static_cast<size_t>(y) * bb + x] && Min(x, y))
	{
		g.assign(1, y * bb + x); merke[g[0]] = ++nr; for (size_t k = 0; k < g.size(); ++k) { const int X = g[k] % bb, Y = g[k] / bb; const auto Ta = [&](int x1, int y1) { if (x1 >= 0 && y1 >= 0 && x1 < bb && y1 < hh && !merke[static_cast<size_t>(y1) * bb + x1] && Min(x1, y1)) { merke[static_cast<size_t>(y1) * bb + x1] = nr; g.push_back(y1 * bb + x1); } }; Ta(X + 1, Y); Ta(X - 1, Y); Ta(X, Y + 1); Ta(X, Y - 1); } if (g.size() > best.size()) { best = g; bestnr = nr; }
	}
	if (best.size() < 6) return; double sx = 0, sy = 0, xx = 0, yy = 0, xy = 0; for (int i : best) { sx += i % bb; sy += i / bb; } sx /= best.size(); sy /= best.size(); for (int i : best) { const double dx = i % bb - sx, dy = i / bb - sy; xx += dx * dx; yy += dy * dy; xy += dx * dy; }
	const double v0 = 0.5 * std::atan2(2 * xy, xx - yy), hel = std::clamp(std::tan(std::clamp(v0, -1.2, 1.2)), -0.75, 0.75); const auto Inne = [&](double x, double y) { const int X = static_cast<int>(std::floor(x)), Y = static_cast<int>(std::floor(y)); return X >= 0 && Y >= 0 && X < bb && Y < hh && merke[static_cast<size_t>(Y) * bb + X] == bestnr; };
	std::string t = v.l[a].navn; for (char& c : t) { const unsigned char k = static_cast<unsigned char>(c); if ((k >= 'a' && k <= 'z') || (k >= 0xe0 && k != 0xf7 && k != 0xff)) c = static_cast<char>(k - 32); }
	const int skritt = std::max<int>(1, static_cast<int>(best.size() / 260)); double lb = 0; for (double str : {2.0, 1.0, 0.5, 0.25})
	{
		bool funnet = false; for (double luft : {9.0, 6.0, 4.0, 2.5, 1.5, 1.0})
		{
			lb = 0; std::vector<double> plass; for (unsigned char c : t) { const uint8_t* r; int w; Lerret::Bokstav(c, r, w); plass.push_back(lb + w * 0.5); lb += w + luft; } lb -= luft; if (lb * str > bb * 1.02 + 2) continue; double bestd = 1e9;
			for (double h : {hel, hel * 0.5, 0.0}) for (size_t i = 0; i < best.size(); i += static_cast<size_t>(skritt))
			{
				const double cx = best[i] % bb + 0.5, cy = best[i] / bb + 0.5, d = std::hypot(cx - sx, (cy - sy) * 1.5) + std::abs(h - hel) * 4; if (d >= bestd) continue; int ute = 0; const int tillatt = str <= 0.25 ? static_cast<int>(t.size()) * 2 : static_cast<int>(t.size()) / 3;
				for (size_t k = 0; k < t.size() && ute <= tillatt; ++k) if (t[k] != ' ') { const double x = cx + (plass[k] - lb * 0.5) * str, y = cy + (plass[k] - lb * 0.5) * str * h; for (double ex : {-2.5, 2.5}) for (double ey : {-4.0, 4.0}) ute += !Inne(x + ex * str, y + ey * str); }
				if (ute > tillatt) continue; bestd = d; m.bok.clear(); m.str = static_cast<float>(str); for (size_t k = 0; k < t.size(); ++k) if (t[k] != ' ') m.bok.push_back({static_cast<unsigned char>(t[k]), static_cast<float>(cx + b.x0 + (plass[k] - lb * 0.5) * str), static_cast<float>(cy + b.y0 + (plass[k] - lb * 0.5) * str * h)});
			}
			if (bestd < 1e8) { funnet = true; break; }
		}
		if (funnet) return;
	}
	m.bok.clear();
}
void Kart::TegnNavn(Lerret& u, const Verden& v, double mx, double my, double skala) const
{
	const double s = skala * 4; const int W = n[0].b;
	for (size_t a = 0; a < navn.size(); ++a)
	{
		const Merke& m = navn[a]; if (m.bok.empty() || !v.l[a].lever) continue; const int k = static_cast<int>(m.str * s + 0.01); if (k < 1) continue; const float dek = k >= 4 ? 0.34f : k >= 2 ? 0.62f : 0.95f;
		for (const auto& b : m.bok)
		{
			double x = b.x - mx / 4; x -= W * std::floor(x / W + 0.5); const uint8_t* r; int w; Lerret::Bokstav(b.c, r, w); const int X = static_cast<int>(std::lround(x * s + u.b * 0.5 - w * k * 0.5)), Y = static_cast<int>(std::lround((b.y - my / 4) * s + u.h * 0.5 - 6 * k)); if (X < -9 * k || X > u.b || Y < -13 * k || Y > u.h) continue;
			for (int lag = 0; lag < 2; ++lag) for (int j = 0; j < 12; ++j) for (int i = 0; i < w; ++i) if (r[j] & (128 >> i)) { if (lag) u.Flate(X + i * k, Y + j * k, k, k, 0xfff6dc, dek); else if (k == 1) { u.P(X + i + 1, Y + j, BLEKK, 0.75f); u.P(X + i - 1, Y + j, BLEKK, 0.75f); u.P(X + i, Y + j + 1, BLEKK, 0.75f); u.P(X + i, Y + j - 1, BLEKK, 0.75f); } else if (k < 4) u.Flate(X + i * k, Y + j * k + k, k, k, BLEKK, 0.7f); }
		}
	}
}
}
