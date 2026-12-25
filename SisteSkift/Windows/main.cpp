// Vinduet på Windows: viser lerretet, sender mus og taster videre, spiller lyd og lagrer
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <shlobj.h>
#include <windowsx.h>

#include "../Kjerne/Lyd.h"
#include "../Kjerne/Spill.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <zlib.h>

using namespace skift;
namespace
{
std::unique_ptr<Spill> S; int SKALERT = 2; bool FULL = false; WINDOWPLACEMENT FOR = {sizeof(WINDOWPLACEMENT), 0, 0, {}, {}, {}};

// ------------------------------------------------ filer
std::wstring Mappe() { PWSTR p = nullptr; std::wstring m; if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &p)) && p) m = p; CoTaskMemFree(p); if (m.empty()) return L"."; m += L"\\My Games"; CreateDirectoryW(m.c_str(), nullptr); m += L"\\Last Shift"; CreateDirectoryW(m.c_str(), nullptr); return m; }
std::string LesFil(const std::wstring& n) { HANDLE f = CreateFileW(n.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return {}; std::string s(GetFileSize(f, nullptr), 0); DWORD k = 0; if (!ReadFile(f, s.data(), static_cast<DWORD>(s.size()), &k, nullptr)) k = 0; CloseHandle(f); s.resize(k); return s; }
bool SkrivFil(const std::wstring& n, const std::string& s)
{
	const std::wstring ny = n + L".ny"; HANDLE f = CreateFileW(ny.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false; DWORD k = 0; const bool ok = WriteFile(f, s.data(), static_cast<DWORD>(s.size()), &k, nullptr) && k == s.size(); CloseHandle(f); return ok && MoveFileExW(ny.c_str(), n.c_str(), MOVEFILE_REPLACE_EXISTING); // et strømbrudd ødelegger ikke den gamle
}
std::vector<uint8_t> Ressurs(int nr) { HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(nr), MAKEINTRESOURCEW(10)); if (!r) return {}; const auto* p = static_cast<const uint8_t*>(LockResource(LoadResource(nullptr, r))); return {p, p + SizeofResource(nullptr, r)}; }
void Lagre() { SkrivFil(Mappe() + L"\\game.txt", S->l.Skriv()); SkrivFil(Mappe() + L"\\sound.txt", S->lydPaa ? "1" : "0"); }
std::vector<uint8_t> Pakket(int nr) { const auto z = Ressurs(nr); if (z.size() < 5) return {}; uLongf m = z[0] | z[1] << 8 | z[2] << 16 | static_cast<uLongf>(z[3]) << 24; std::vector<uint8_t> k(m); return uncompress(k.data(), &m, &z[4], static_cast<uLong>(z.size() - 4)) == Z_OK ? k : std::vector<uint8_t>(); }

// ------------------------------------------------ lyd: en egen tråd blander stemmene
struct Stemme { const std::vector<float>* l; size_t n; float s; };
std::vector<std::vector<float>> LYDER; std::vector<Stemme> STEMMER; std::mutex LAAS; std::atomic<bool> SLUTT{false}; std::thread TRAAD;
void Lydtraad()
{
	WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 1; f.nSamplesPerSec = TAKT; f.wBitsPerSample = 16; f.nBlockAlign = 2; f.nAvgBytesPerSec = TAKT * 2; HANDLE h = CreateEventW(nullptr, FALSE, FALSE, nullptr); HWAVEOUT ut; if (waveOutOpen(&ut, WAVE_MAPPER, &f, reinterpret_cast<DWORD_PTR>(h), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { CloseHandle(h); return; } // uten lydkort er alt stille
	constexpr int N = 1024, ANT = 4; static int16_t d[ANT][N]; WAVEHDR b[ANT] = {}; for (int i = 0; i < ANT; ++i) { b[i].lpData = reinterpret_cast<LPSTR>(d[i]); b[i].dwBufferLength = N * 2; waveOutPrepareHeader(ut, &b[i], sizeof(WAVEHDR)); b[i].dwFlags |= WHDR_DONE; }
	while (!SLUTT)
	{
		for (int i = 0; i < ANT; ++i) if (b[i].dwFlags & WHDR_DONE)
		{
			float m[N] = {}; { std::lock_guard<std::mutex> l(LAAS); for (Stemme& s : STEMMER) for (int n = 0; n < N && s.n < s.l->size(); ++n) m[n] += (*s.l)[s.n++] * s.s; STEMMER.erase(std::remove_if(STEMMER.begin(), STEMMER.end(), [](const Stemme& s) { return s.n >= s.l->size(); }), STEMMER.end()); }
			for (int n = 0; n < N; ++n) d[i][n] = static_cast<int16_t>(std::tanh(m[n]) * 26000); b[i].dwFlags &= ~static_cast<DWORD>(WHDR_DONE); waveOutWrite(ut, &b[i], sizeof(WAVEHDR));
		}
		WaitForSingleObject(h, 100);
	}
	waveOutReset(ut); for (WAVEHDR& q : b) waveOutUnprepareHeader(ut, &q, sizeof(WAVEHDR)); waveOutClose(ut); CloseHandle(h);
}

// ------------------------------------------------ vinduet
void Storrelse(HWND v) { RECT r; GetClientRect(v, &r); if (r.right < 8 || r.bottom < 8) return; int s = std::min(r.right / 960, r.bottom / 540); if (s >= 4) --s; SKALERT = std::max(1, s); S->Vindu((r.right + SKALERT - 1) / SKALERT, (r.bottom + SKALERT - 1) / SKALERT); }
void Fullskjerm(HWND v)
{
	const DWORD st = static_cast<DWORD>(GetWindowLongPtrW(v, GWL_STYLE)); if (!FULL) { MONITORINFO m = {}; m.cbSize = sizeof m; GetWindowPlacement(v, &FOR); GetMonitorInfoW(MonitorFromWindow(v, MONITOR_DEFAULTTONEAREST), &m); SetWindowLongPtrW(v, GWL_STYLE, static_cast<LONG_PTR>(st & ~static_cast<DWORD>(WS_OVERLAPPEDWINDOW))); SetWindowPos(v, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
	else { SetWindowLongPtrW(v, GWL_STYLE, static_cast<LONG_PTR>(st | WS_OVERLAPPEDWINDOW)); SetWindowPlacement(v, &FOR); SetWindowPos(v, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } FULL = !FULL;
}
Tast Oversett(WPARAM k)
{
	switch (k)
	{
	case 'W': case VK_UP: return Tast::Opp; case 'S': case VK_DOWN: return Tast::Ned; case 'A': case VK_LEFT: return Tast::Venstre; case 'D': case VK_RIGHT: return Tast::Hoyre; case VK_SHIFT: case VK_CONTROL: case 'C': return Tast::Huk; case VK_SPACE: return Tast::Rull; case 'E': return Tast::Bruk; case 'F': return Tast::Rop; case 'R': return Tast::Lad; case 'H': return Tast::Bandasje; case 'Q': return Tast::Hylster; case 'M': case VK_TAB: return Tast::Kart; case VK_ESCAPE: return Tast::Esc; case '1': return Tast::En; case '2': return Tast::To; case '3': return Tast::Tre; default: return Tast::Ingen;
	}
}
bool Sikter() { return S->modus == Spill::Modus::Tur && !S->pause && !S->vedKart && S->v.leter == Bruk::Ingen; }
void Vis(HDC dc) { if (S->u.d.empty()) return; BITMAPINFO b = {}; b.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); b.bmiHeader.biWidth = S->u.b; b.bmiHeader.biHeight = -S->u.h; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32; b.bmiHeader.biCompression = BI_RGB; SetStretchBltMode(dc, COLORONCOLOR); StretchDIBits(dc, 0, 0, S->u.b * SKALERT, S->u.h * SKALERT, 0, 0, S->u.b, S->u.h, S->u.d.data(), &b, DIB_RGB_COLORS, SRCCOPY); }

LRESULT CALLBACK Vindu(HWND v, UINT m, WPARAM w, LPARAM l)
{
	if (!S) return DefWindowProcW(v, m, w, l); const auto Mus = [&] { S->Mus(GET_X_LPARAM(l) / SKALERT, GET_Y_LPARAM(l) / SKALERT); }; const auto Knapp = [&](int k, bool ned) { Mus(); S->Knapp(k, ned); if (ned) SetCapture(v); else if (!(w & (MK_LBUTTON | MK_RBUTTON))) ReleaseCapture(); };
	switch (m)
	{
	case WM_SIZE: Storrelse(v); return 0; case WM_ERASEBKGND: return 1; case WM_PAINT: { PAINTSTRUCT p; Vis(BeginPaint(v, &p)); EndPaint(v, &p); return 0; }
	case WM_MOUSEMOVE: Mus(); return 0; case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: Knapp(0, true); return 0; case WM_LBUTTONUP: Knapp(0, false); return 0; case WM_RBUTTONDOWN: Knapp(1, true); return 0; case WM_RBUTTONUP: Knapp(1, false); return 0;
	case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(Sikter() ? nullptr : LoadCursorW(nullptr, MAKEINTRESOURCEW(32512))); return TRUE; } return DefWindowProcW(v, m, w, l);
	case WM_MOUSEWHEEL: S->Hjul(GET_WHEEL_DELTA_WPARAM(w)); return 0; case WM_SYSKEYDOWN: if (w == VK_F4) break; if (w == VK_RETURN && !(l & (1 << 30))) Fullskjerm(v); return 0; case WM_SYSKEYUP: return 0; case WM_SYSCOMMAND: if ((w & 0xfff0) == SC_KEYMENU) return 0; break; // Alt skal ikke stanse spillet
	case WM_KEYDOWN: if (l & (1 << 30)) return 0; if (w == VK_F11) Fullskjerm(v); else if (const Tast t = Oversett(w); t != Tast::Ingen) S->Taste(t, true); return 0; case WM_KEYUP: if (const Tast t = Oversett(w); t != Tast::Ingen) S->Taste(t, false); return 0;
	case WM_KILLFOCUS: S->Slipp(); if (S->modus == Spill::Modus::Tur) S->pause = true; return 0; // tiden står når spilleren er et annet sted
	case WM_GETMINMAXINFO: reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize = {980, 600}; return 0; case WM_CLOSE: Lagre(); DestroyWindow(v); return 0; case WM_ENDSESSION: if (w) Lagre(); return 0; case WM_DESTROY: PostQuitMessage(0); return 0; default: break;
	}
	return DefWindowProcW(v, m, w, l);
}
}

int WINAPI WinMain(HINSTANCE i, HINSTANCE, LPSTR, int)
{
	// Windows skal ikke forstørre vinduet selv, for da blir pikslene ujevne
	if (HMODULE u = GetModuleHandleW(L"user32.dll")) if (auto* f = reinterpret_cast<BOOL(WINAPI*)(HANDLE)>(reinterpret_cast<void*>(GetProcAddress(u, "SetProcessDpiAwarenessContext")))) f(reinterpret_cast<HANDLE>(-4));
	auto ny = std::make_unique<Spill>(); if (!ny->Les(Pakket(100), Pakket(101), Pakket(102))) { MessageBoxW(nullptr, L"The game files are damaged.", L"Last Shift", MB_ICONERROR); return 1; }
	S = std::move(ny); S->l.Les(LesFil(Mappe() + L"\\game.txt")); S->lydPaa = LesFil(Mappe() + L"\\sound.txt") != "0"; S->fro = static_cast<unsigned>(GetTickCount64()); for (int n = 0; n < static_cast<int>(Lyd::Antall); ++n) LYDER.push_back(LagLyd(n)); TRAAD = std::thread(Lydtraad);
	WNDCLASSW c = {}; c.lpfnWndProc = Vindu; c.hInstance = i; c.hCursor = nullptr; c.hIcon = LoadIconW(i, MAKEINTRESOURCEW(1)); c.lpszClassName = L"LastShift"; RegisterClassW(&c);
	HWND v = CreateWindowExW(0, c.lpszClassName, L"Last Shift", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1300, 780, nullptr, nullptr, i, nullptr); if (!v) return 1; ShowWindow(v, SW_SHOW); Fullskjerm(v); Storrelse(v); SetForegroundWindow(v);
	timeBeginPeriod(1); LARGE_INTEGER f, forrige, naa; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&forrige); double lyd[static_cast<int>(Lyd::Antall)] = {}, tid = 9; MSG m; bool gaar = true;
	while (gaar)
	{
		while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) { gaar = false; break; } TranslateMessage(&m); DispatchMessageW(&m); } if (!gaar) break;
		QueryPerformanceCounter(&naa); const double dt = static_cast<double>(naa.QuadPart - forrige.QuadPart) / static_cast<double>(f.QuadPart); if (dt < 1.0 / 62) { Sleep(1); continue; } forrige = naa; tid += dt; if (IsIconic(v)) { Sleep(30); continue; }
		static double rest = 0; rest = std::min(rest + dt, 0.1); while (rest >= 1 / 120.0) { S->Tikk(1 / 120.0); rest -= 1 / 120.0; } S->Tegn(); HDC dc = GetDC(v); Vis(dc); ReleaseDC(v, dc);
		if (S->lydPaa) { std::lock_guard<std::mutex> l(LAAS); for (const Lydhendelse& q : S->lyder) { const int n = static_cast<int>(q.l); if (tid - lyd[n] < (q.l == Lyd::Sirene || q.l == Lyd::Alarm ? 2.0 : 0.045) || STEMMER.size() > 22) continue; lyd[n] = tid; STEMMER.push_back({&LYDER[static_cast<size_t>(n)], 0, static_cast<float>(q.styrke)}); } } S->lyder.clear();
		if (S->vilLagre) { S->vilLagre = false; Lagre(); } if (S->vilSkjerm) { S->vilSkjerm = false; Fullskjerm(v); } if (S->vilAvslutte) { S->vilAvslutte = false; PostMessageW(v, WM_CLOSE, 0, 0); }
	}
	SLUTT = true; TRAAD.join(); timeEndPeriod(1); return 0;
}
