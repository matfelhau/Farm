#include "Lerret.h"

#include <algorithm>
#include <cmath>

namespace front
{
namespace
{
uint8_t SKRIFT[256][12]; int BR[256];
const Figur FIG[static_cast<int>(Fig::Antall)] = {
	/* Soldat */ {{"....kkkk....", "...k4553k...", "..k345433k..", "..k233332k..", "..kkkkkkkk..", "...khhhhk...", "...khehek.g.", "...khhhhk.g.", "..k3hhh2kgg.", ".k34433322k.", ".k3k3332kwk.", ".khkoooohkw.", "..kk3322kkw.", "...k32k2k...", "...k2kk2k...", "...kbkkbk...", "...kkk.kkk.."}},
	/* Soldat2 */ {{"............", "....kkkk....", "...k4553k...", "..k345433k..", "..k233332k..", "..kkkkkkkk..", "...khhhhk.g.", "...khehek.g.", "...khhhhkgg.", "..k3hhh22kk.", ".k34433322k.", ".k3k3332kwk.", ".khkoooohkw.", "..kk3322kkw.", "..k32k.k2k..", "..kbk..kbk..", "..kkk..kkk.."}},
	/* Panser */ {{"......kkkkkk............", ".....k455544k...........", "....k45433333kkkkkkkkkk.", "....k34333332gGGGGGGGGgk", "....k23333222kkkkkkkkkk.", "..kkkkkkkkkkkkkkkk......", ".k4555544444444433k.....", "k344333333333333322k....", "k233333333333332222k....", "kkkkkkkkkkkkkkkkkkkk....", "kgGgkgGgkgGgkgGgkgGk....", "kGwGkGwGkGwGkGwGkGwk....", ".kgkkkgkkkgkkkgkkkk.....", "..kkkkkkkkkkkkkkkk......"}},
	/* Skip */ {{"..........k...........", ".........kwk..........", ".........kWk.k........", "......kkkkwkkkk.......", "......kWWWWWWwk.......", "...k..kWeWeWewk..k....", "..kgkkkWWWWWWwkkkgk...", "kkkkkkkkkkkkkkkkkkkkkk", "k45555555555555555554k", ".k333333333333333333k.", ".k2323232323232323 2k.", "..k2222222222222222k..", "vvVVvvVVVvvvVVVvvVVVvv"}},
	/* By */ {{"......kk....", "..kk.krrk...", ".krrkrrrrk..", "krrrrkccck..", "kccckkcyckk.", "kcyckrrkckrk", "kccckrrrkrrk", "kcyckcyckcck", "kkkkkkkkkkkk"}},
	/* Hoved */ {{".......y........", ".......kYY......", ".......kYY......", "......kkk.......", ".....kbbbk......", "..kk.kcyck..kk..", ".krrkkccckkkrrk.", "krrrrkcyckkrrrrk", "kccckkccckkkccck", "kcyckrrkrrkkcyck", "kccckccckcckccck", "kcyckcyckcykcyck", "kkkkkkkkkkkkkkkk"}},
	/* Sverd */ {{"kk.........kk", "kWk.......kWk", ".kWk.....kWk.", "..kWk...kWk..", "...kWk.kWk...", "....kWkWk....", ".....kWk.....", "..y.kWkWk.y..", "..yykk.kkyy..", "...yy...yy...", "..bbyy.yybb..", ".bbk.y.y.kbb.", ".kk.......kk."}},
	/* Fabrikk */ {{"..s..s........", ".ss.ss........", "..kk.kk.......", "..kr.kr.......", "..kr.kr..k..k.", "..kr.kr.kGkkGk", "..kr.krkGGkGGk", ".kkkkkkGGGGGGk", ".kggggggggggGk", ".kgygygygygyGk", ".kggggggggggGk", ".kkkkkkkkkkkkk"}},
	/* Hjelm */ {{"...kkkkkk...", "..k455443k..", ".k45444333k.", ".k34443333k.", "k3333333222k", "k2222222222k", "kkkkkkkkkkkk", "..kbk..kbk..", "...kbkkbk...", "....kkkk...."}},
	/* Kasse */ {{"..kkkkkkkk..", ".kBBBBBBBBk.", "kBBBBBBBBBBk", "kkkkkkkkkkkk", "kBbBBkkBBbBk", "kBbBkyykBbBk", "kBbBkyykBbBk", "kBbBBkkBBbBk", "kBbBBBBBBbBk", "kkkkkkkkkkkk"}},
	/* Folk */ {{"...kkk......", "..khhhkkkk..", "..khhhkhhhk.", "..khhhkhhhk.", "...kkkkhhhk.", "..kuuukkkk..", ".kuuuuukUUk.", ".kuuuuukUUUk", ".kuuuuukUUUk", ".kkkkkkkkkkk"}},
	/* Roeyk0 */ {{"...o...", "..oyo..", ".oyWyo.", "oyWWWyo", ".oyWyo.", "..oyo..", "...o..."}},
	/* Roeyk1 */ {{"...ooo...", "..oyyyoo.", ".oyWWyyo.", "ooyWWWyoo", "oyyWWyyo.", ".ooyyyoo.", "..ooooo..", "....o...."}},
	/* Roeyk2 */ {{"...sss....", "..sSSSss..", ".sSSssSSs.", ".sSs..sSs.", "..sSssSSs.", "...ssSss..", "....sss..."}},
	/* Pause */ {{"WW.WW", "WW.WW", "WW.WW", "WW.WW", "WW.WW", "WW.WW", "WW.WW"}},
	/* Spill */ {{"W...", "WW..", "WWW.", "WWWW", "WWW.", "WW..", "W..."}},
	/* Laas */ {{".kkkk.", "kGkkGk", "kkkkkk", "kyyyyk", "kykkyk", "kyyyyk", "kkkkkk"}},
	/* Hodeskalle */ {{".kkkkkkk.", "kWWWWWWWk", "kWWWWWWWk", "kWkkWkkWk", "kWkkWkkWk", "kWWWkWWWk", ".kWWWWWk.", ".kWkWkWk.", ".kkkkkkk."}},
	/* Fredsdue */ {{"........kkk..", ".kk....kWWWkk", "kWWkk.kWWeWyy", ".kWWWkWWWWkk.", "..kWWWWWWWk..", ".kWWWWWWWk...", "kWwwWWWwk....", "kkkkwwwk.....", "....kkk......"}},
	/* Stjerne */ {{"....k....", "...kyk...", "...kyk...", "kkkyWykkk", "kyyWWyyyk", ".kyyyyyk.", "..kyyyk..", ".kyykyyk.", ".kkk.kkk."}},
	/* Pil */ {{"kk.....", "kykk...", "kyyykk.", "kyyyyyk", "kyyykk.", "kykk...", "kk....."}},
};
uint32_t Kode(char c, uint32_t f)
{
	switch (c)
	{
	case '1': return Bland(f, 0x141a38, 0.62f); case '2': return Bland(f, 0x1c2348, 0.4f); case '3': return Bland(f, 0x1c2348, 0.1f); case '4': return Bland(f, 0xfff0b4, 0.28f); case '5': return Bland(f, 0xfff6d0, 0.55f);
	case 'k': return BLEKK; case 'h': return 0xeda67c; case 'e': return 0x2a2030; case 'g': return 0x474f60; case 'G': return 0x808c9b; case 'w': return 0xb9c4ce; case 'W': return 0xffffff; case 'o': return 0xe8762f; case 'b': return 0x5c3830; case 'B': return 0xa8713e;
	case 'r': return 0xc04f36; case 'c': return 0xe3cda6; case 'y': return 0xffc83d; case 'Y': return Bland(f, 0xfff0b4, 0.2f); case 's': return 0x8b8c92; case 'S': return 0xc8c6bc; case 'v': return 0x4a93c8; case 'V': return 0xa8dcea; case 'u': return 0x4f7dbd; case 'U': return 0x5caf6b;
	default: return f;
	}
}
}
const Figur& Tegning(Fig f) { return FIG[static_cast<int>(f)]; }

void Lerret::SettSkrift(const uint8_t* bits)
{
	for (int c = 0; c < 256; ++c) { BR[c] = 0; for (int y = 0; y < 12; ++y) { SKRIFT[c][y] = bits[((c >> 4) * 12 + y) * 16 + c % 16]; for (int x = 0; x < 8; ++x) if (SKRIFT[c][y] & (128 >> x)) BR[c] = std::max(BR[c], x + 1); } }
	BR[' '] = 3; for (int c = 1; c < 256; ++c) if (!BR[c]) { BR[c] = BR['?']; std::copy(SKRIFT['?'], SKRIFT['?'] + 12, SKRIFT[c]); }
}
void Lerret::Bokstav(unsigned char c, const uint8_t*& rader, int& bredde) { rader = SKRIFT[c]; bredde = BR[c]; }
int Lerret::Bredde(const std::string& s, int k) { int n = 0; for (unsigned char c : s) n += BR[c] + 1; return std::max(0, n - 1) * k; }

void Lerret::Flate(int x, int y, int bb, int hh, uint32_t f, float a)
{
	const int x0 = std::max(0, x), x1 = std::min(b, x + bb), y0 = std::max(0, y), y1 = std::min(h, y + hh); if (x0 >= x1) return;
	for (int j = y0; j < y1; ++j) { uint32_t* q = &d[static_cast<size_t>(j) * b]; if (a >= 1) std::fill(q + x0, q + x1, f); else for (int n = x0; n < x1; ++n) q[n] = Bland(q[n], f, a); }
}
void Lerret::Ramme(int x, int y, int bb, int hh, uint32_t f) { Flate(x, y, bb, 1, f); Flate(x, y + hh - 1, bb, 1, f); Flate(x, y, 1, hh, f); Flate(x + bb - 1, y, 1, hh, f); }
void Lerret::Strek(int x0, int y0, int x1, int y1, uint32_t f, int t)
{
	const int n = std::max({std::abs(x1 - x0), std::abs(y1 - y0), 1}); if (n > 6000) return; for (int k = 0; k <= n; ++k) { const int x = x0 + (x1 - x0) * k / n, y = y0 + (y1 - y0) * k / n; if (t == 1) P(x, y, f); else Flate(x - t / 2, y - t / 2, t, t, f); }
}
void Lerret::Panel(int x, int y, int bb, int hh, uint32_t f, float a)
{
	static const int K[4] = {3, 2, 1, 1}; const auto Rad = [&](int j) { const int k = std::min(j, hh - 1 - j); return k < 4 ? K[k] - (k == 3) : 0; };
	for (int j = 0; j < hh; ++j) { const int k = Rad(j); Flate(x + k, y + j + 2, bb - 2 * k, 1, SKYGGE, j >= hh - 2 ? 0.5f : 0.0f); } for (int j = 0; j < hh; ++j) { const int k = Rad(j); Flate(x + k, y + j, bb - 2 * k, 1, f, a); }
}
void Lerret::Figur_(Fig f, int x, int y, uint32_t farge, bool speil, int s, float a)
{
	const auto& r = FIG[static_cast<int>(f)].rader; const int bb = static_cast<int>(r[0].size()), hh = static_cast<int>(r.size()); x -= bb * s / 2; y -= hh * s; if (x > b || y > h || x + bb * s < 0 || y + hh * s < 0) return; uint32_t kart[128]; bool har[128] = {};
	for (int j = 0; j < hh; ++j) for (int n = 0; n < bb; ++n) { const char c = r[j][speil ? bb - 1 - n : n]; if (c == '.' || c == ' ') continue; const int q = c & 127; if (!har[q]) { kart[q] = Kode(c, farge); har[q] = true; } if (s == 1) { if (a >= 1) P(x + n, y + j, kart[q]); else P(x + n, y + j, kart[q], a); } else Flate(x + n * s, y + j * s, s, s, kart[q], a); }
}
void Lerret::Bilde(const uint8_t* q, int bb, int hh, int x, int y) { for (int j = 0; j < hh; ++j) for (int n = 0; n < bb; ++n, q += 3) P(x + n, y + j, static_cast<uint32_t>(q[0] << 16 | q[1] << 8 | q[2])); }
int Lerret::Tekst(const std::string& s, int x, int y, uint32_t f, double just, int k, bool skygge, float a)
{
	const int full = Bredde(s, k); x -= static_cast<int>(std::lround(full * just)); y -= 2 * k;
	for (int lag = skygge ? 0 : 1; lag < 2; ++lag) { int X = x; const int Y = y + (lag ? 0 : k); const uint32_t c = lag ? f : 0x0a0a1e; for (unsigned char t : s) { for (int j = 0; j < 12; ++j) if (const uint8_t r = SKRIFT[t][j]; r && t != ' ') for (int n = 0; n < 8; ++n) if (r & (128 >> n)) { if (k == 1) P(X + n, Y + j, c, a); else Flate(X + n * k, Y + j * k, k, k, c, a); } X += (BR[t] + 1) * k; } } return full;
}
}
