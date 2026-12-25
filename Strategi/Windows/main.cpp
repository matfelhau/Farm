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

using namespace front;
namespace
{
std::unique_ptr<Spill> S; int SKALERT = 2; bool FULL = false; WINDOWPLACEMENT FOR = {sizeof(WINDOWPLACEMENT), 0, 0, {}, {}, {}}; bool FOLGER = false;

// ------------------------------------------------ filer
std::wstring Mappe() { PWSTR p = nullptr; std::wstring m; if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &p)) && p) m = p; CoTaskMemFree(p); if (m.empty()) return L"."; m += L"\\My Games"; CreateDirectoryW(m.c_str(), nullptr); m += L"\\The Long Front"; CreateDirectoryW(m.c_str(), nullptr); return m; }
std::string LesFil(const std::wstring& n) { HANDLE f = CreateFileW(n.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return {}; std::string s(GetFileSize(f, nullptr), 0); DWORD k = 0; if (!ReadFile(f, s.data(), static_cast<DWORD>(s.size()), &k, nullptr)) k = 0; CloseHandle(f); s.resize(k); return s; }
bool SkrivFil(const std::wstring& n, const std::string& s)
{
	const std::wstring ny = n + L".ny"; HANDLE f = CreateFileW(ny.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false; DWORD k = 0; const bool ok = WriteFile(f, s.data(), static_cast<DWORD>(s.size()), &k, nullptr) && k == s.size(); CloseHandle(f); return ok && MoveFileExW(ny.c_str(), n.c_str(), MOVEFILE_REPLACE_EXISTING); // et strømbrudd ødelegger ikke den gamle
}
std::vector<uint8_t> Ressurs(int nr) { HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(nr), MAKEINTRESOURCEW(10)); if (!r) return {}; const auto* p = static_cast<const uint8_t*>(LockResource(LoadResource(nullptr, r))); return {p, p + SizeofResource(nullptr, r)}; }
void Lagre() { if (S->Spiller()) { S->lagret = S->v.Lagre(); SkrivFil(Mappe() + L"\\game.txt", S->lagret); } SkrivFil(Mappe() + L"\\sound.txt", S->lydPaa ? "1" : "0"); }

// ------------------------------------------------ lyd: en egen tråd blander stemmene
struct Stemme { const std::vector<float>* l; size_t n; };
std::vector<std::vector<float>> LYDER; std::vector<Stemme> STEMMER; std::mutex LAAS; std::atomic<bool> SLUTT{false}; std::thread TRAAD;
void Lydtraad()
{
	WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 1; f.nSamplesPerSec = TAKT; f.wBitsPerSample = 16; f.nBlockAlign = 2; f.nAvgBytesPerSec = TAKT * 2; HANDLE h = CreateEventW(nullptr, FALSE, FALSE, nullptr); HWAVEOUT ut; if (waveOutOpen(&ut, WAVE_MAPPER, &f, reinterpret_cast<DWORD_PTR>(h), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { CloseHandle(h); return; } // uten lydkort er alt stille
	constexpr int N = 1024, ANT = 4; static int16_t d[ANT][N]; WAVEHDR b[ANT] = {}; for (int i = 0; i < ANT; ++i) { b[i].lpData = reinterpret_cast<LPSTR>(d[i]); b[i].dwBufferLength = N * 2; waveOutPrepareHeader(ut, &b[i], sizeof(WAVEHDR)); b[i].dwFlags |= WHDR_DONE; }
	while (!SLUTT)
	{
		for (int i = 0; i < ANT; ++i) if (b[i].dwFlags & WHDR_DONE)
		{
			float m[N] = {}; { std::lock_guard<std::mutex> l(LAAS); for (Stemme& s : STEMMER) for (int n = 0; n < N && s.n < s.l->size(); ++n) m[n] += (*s.l)[s.n++]; STEMMER.erase(std::remove_if(STEMMER.begin(), STEMMER.end(), [](const Stemme& s) { return s.n >= s.l->size(); }), STEMMER.end()); }
			for (int n = 0; n < N; ++n) d[i][n] = static_cast<int16_t>(std::tanh(m[n]) * 26000); b[i].dwFlags &= ~static_cast<DWORD>(WHDR_DONE); waveOutWrite(ut, &b[i], sizeof(WAVEHDR));
		}
		WaitForSingleObject(h, 100);
	}
	waveOutReset(ut); for (WAVEHDR& q : b) waveOutUnprepareHeader(ut, &q, sizeof(WAVEHDR)); waveOutClose(ut); CloseHandle(h);
}

// ------------------------------------------------ vinduet
void Maal(HWND v) { RECT r; GetClientRect(v, &r); if (r.right < 8 || r.bottom < 8) return; int s = std::min(r.right / 960, r.bottom / 540); if (s >= 4) --s; SKALERT = std::max(1, s); S->Vindu((r.right + SKALERT - 1) / SKALERT, (r.bottom + SKALERT - 1) / SKALERT); }
void Fullskjerm(HWND v)
{
	const DWORD st = static_cast<DWORD>(GetWindowLongPtrW(v, GWL_STYLE)); if (!FULL) { MONITORINFO m = {}; m.cbSize = sizeof m; GetWindowPlacement(v, &FOR); GetMonitorInfoW(MonitorFromWindow(v, MONITOR_DEFAULTTONEAREST), &m); SetWindowLongPtrW(v, GWL_STYLE, static_cast<LONG_PTR>(st & ~static_cast<DWORD>(WS_OVERLAPPEDWINDOW))); SetWindowPos(v, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
	else { SetWindowLongPtrW(v, GWL_STYLE, static_cast<LONG_PTR>(st | WS_OVERLAPPEDWINDOW)); SetWindowPlacement(v, &FOR); SetWindowPos(v, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } FULL = !FULL;
}
Tast Oversett(WPARAM k)
{
	switch (k)
	{
	case VK_SPACE: return Tast::Mellomrom; case VK_ESCAPE: return Tast::Esc; case VK_LEFT: return Tast::Venstre; case VK_RIGHT: return Tast::Hoyre; case VK_UP: return Tast::Opp; case VK_DOWN: return Tast::Ned; case VK_OEM_PLUS: case VK_ADD: return Tast::Pluss; case VK_OEM_MINUS: case VK_SUBTRACT: return Tast::Minus;
	case '1': case '2': case '3': case '4': case '5': return static_cast<Tast>(static_cast<int>(Tast::En) + static_cast<int>(k - '1')); case 'A': return Tast::A; case 'H': return Tast::H; case 'G': return Tast::G; case 'Q': return Tast::Q; case 'E': return Tast::E; case 'R': return Tast::R; case 'F': return Tast::F; case 'M': return Tast::M; case 'Z': return Tast::Z; case 'X': return Tast::X; case 'C': return Tast::C; default: return Tast::Ingen;
	}
}
void Vis(HDC dc) { if (S->u.d.empty()) return; BITMAPINFO b = {}; b.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); b.bmiHeader.biWidth = S->u.b; b.bmiHeader.biHeight = -S->u.h; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32; b.bmiHeader.biCompression = BI_RGB; SetStretchBltMode(dc, COLORONCOLOR); StretchDIBits(dc, 0, 0, S->u.b * SKALERT, S->u.h * SKALERT, 0, 0, S->u.b, S->u.h, S->u.d.data(), &b, DIB_RGB_COLORS, SRCCOPY); }

LRESULT CALLBACK Vindu(HWND v, UINT m, WPARAM w, LPARAM l)
{
	if (!S) return DefWindowProcW(v, m, w, l); const auto Mus = [&] { S->Mus(GET_X_LPARAM(l) / SKALERT, GET_Y_LPARAM(l) / SKALERT); S->skift = (w & MK_SHIFT) != 0; S->kontroll = (w & MK_CONTROL) != 0; }; const auto Knapp = [&](int k, bool ned) { Mus(); S->Trykk(k, ned); if (ned) SetCapture(v); else if (!(w & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON))) ReleaseCapture(); };
	switch (m)
	{
	case WM_SIZE: Maal(v); return 0; case WM_ERASEBKGND: return 1; case WM_PAINT: { PAINTSTRUCT p; Vis(BeginPaint(v, &p)); EndPaint(v, &p); return 0; }
	case WM_MOUSEMOVE: Mus(); if (!FOLGER) { TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, v, 0}; TrackMouseEvent(&t); FOLGER = true; } S->inne = true; return 0; case WM_MOUSELEAVE: FOLGER = false; S->inne = false; return 0;
	case WM_LBUTTONDOWN: Knapp(0, true); return 0; case WM_LBUTTONUP: Knapp(0, false); return 0; case WM_RBUTTONDOWN: Knapp(1, true); return 0; case WM_RBUTTONUP: Knapp(1, false); return 0; case WM_MBUTTONDOWN: Knapp(2, true); return 0; case WM_MBUTTONUP: Knapp(2, false); return 0;
	case WM_MOUSEWHEEL: S->Hjul(GET_WHEEL_DELTA_WPARAM(w)); return 0; case WM_KEYDOWN: if (w == VK_F11) { if (!(l & (1 << 30))) Fullskjerm(v); return 0; } if (!(l & (1 << 30))) S->Taste(Oversett(w), true); return 0; case WM_KEYUP: S->Taste(Oversett(w), false); return 0;
	case WM_KILLFOCUS: for (Tast t : {Tast::Venstre, Tast::Hoyre, Tast::Opp, Tast::Ned}) S->Taste(t, false); S->inne = false; S->Trykk(2, false); if (S->Spiller()) S->pause = true; return 0; // tiden står når spilleren er et annet sted
	case WM_GETMINMAXINFO: reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize = {980, 600}; return 0; case WM_CLOSE: Lagre(); DestroyWindow(v); return 0; case WM_ENDSESSION: if (w) Lagre(); return 0; case WM_DESTROY: PostQuitMessage(0); return 0; default: return DefWindowProcW(v, m, w, l);
	}
}
}

int WINAPI WinMain(HINSTANCE i, HINSTANCE, LPSTR, int)
{
	// Windows skal ikke forstørre vinduet selv, for da blir pikslene ujevne
	if (HMODULE u = GetModuleHandleW(L"user32.dll")) if (auto* f = reinterpret_cast<BOOL(WINAPI*)(HANDLE)>(reinterpret_cast<void*>(GetProcAddress(u, "SetProcessDpiAwarenessContext")))) f(reinterpret_cast<HANDLE>(-4));
	auto ny = std::make_unique<Spill>(); std::vector<uint8_t> k[3]; bool ok = true; for (int n = 0; n < 3; ++n) { const auto z = Ressurs(101 + n); uLongf m = static_cast<uLongf>((5120 >> (2 - n)) * (2560 >> (2 - n)) * 3); k[n].resize(m); ok &= !z.empty() && uncompress(k[n].data(), &m, z.data(), static_cast<uLong>(z.size())) == Z_OK; }
	const auto t = Ressurs(100); if (!ok || !ny->Les(std::string(t.begin(), t.end()), k, Ressurs(104))) { MessageBoxW(nullptr, L"The game files are damaged.", L"The Long Front", MB_ICONERROR); return 1; }
	S = std::move(ny); S->lagret = LesFil(Mappe() + L"\\game.txt"); S->lydPaa = LesFil(Mappe() + L"\\sound.txt") != "0"; for (int n = 0; n < static_cast<int>(Lyd::Antall); ++n) LYDER.push_back(LagLyd(n)); TRAAD = std::thread(Lydtraad);
	WNDCLASSW c = {}; c.lpfnWndProc = Vindu; c.hInstance = i; c.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)); c.hIcon = LoadIconW(i, MAKEINTRESOURCEW(1)); c.lpszClassName = L"TheLongFront"; RegisterClassW(&c);
	HWND v = CreateWindowExW(0, c.lpszClassName, L"The Long Front", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1300, 780, nullptr, nullptr, i, nullptr); if (!v) return 1; ShowWindow(v, SW_SHOW); Fullskjerm(v); Maal(v); SetForegroundWindow(v);
	timeBeginPeriod(1); LARGE_INTEGER f, forrige, naa; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&forrige); double lyd[static_cast<int>(Lyd::Antall)] = {}, tid = 1; MSG m; bool gaar = true;
	while (gaar)
	{
		while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) { gaar = false; break; } TranslateMessage(&m); DispatchMessageW(&m); } if (!gaar) break;
		QueryPerformanceCounter(&naa); const double dt = static_cast<double>(naa.QuadPart - forrige.QuadPart) / static_cast<double>(f.QuadPart); if (dt < 1.0 / 62) { Sleep(1); continue; } forrige = naa; tid += dt; if (IsIconic(v)) { Sleep(30); continue; }
		S->Tikk(std::min(dt, 0.1)); S->Tegn(); HDC dc = GetDC(v); Vis(dc); ReleaseDC(v, dc);
		if (S->lydPaa) { std::lock_guard<std::mutex> l(LAAS); for (Lyd q : S->lyder) { const int n = static_cast<int>(q); if (tid - lyd[n] < (q == Lyd::Slag ? 1.2 : 0.08) || STEMMER.size() > 10) continue; lyd[n] = tid; STEMMER.push_back({&LYDER[static_cast<size_t>(n)], 0}); } } S->lyder.clear();
		if (S->vilLagre) { S->vilLagre = false; if (S->Spiller()) Lagre(); else if (!S->lagret.empty()) SkrivFil(Mappe() + L"\\game.txt", S->lagret); } if (S->vilSkjerm) { S->vilSkjerm = false; Fullskjerm(v); } if (S->vilAvslutte) { S->vilAvslutte = false; PostMessageW(v, WM_CLOSE, 0, 0); }
	}
	SLUTT = true; TRAAD.join(); timeEndPeriod(1); return 0;
}
