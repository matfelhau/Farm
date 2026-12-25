// Spiller med liksommus og liksomtaster og tar bilder. Kjøres med -Selvtest -Bildemappe=<mappe>. Svaret står i selvtest.txt
#include "Spill.h"
#include "Pensel.h"

#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

using namespace gaard;
using namespace tegning;

void AGaardSpill::Sjekk(const TCHAR* Navn, bool bOk) { ++Antall; if (!bOk) { ++Feil; Testfeil.Add(Navn); } UE_LOG(LogTemp, Display, TEXT("SELVTEST %s %s"), bOk ? TEXT("OK") : TEXT("FEIL"), Navn); }

void AGaardSpill::KjorTest(double Dt)
{
	if ((Pause -= Dt) > 0.0 || Stegnr >= Steg.Num()) return; if (Steg[Stegnr]()) ++Stegnr; if (Stegnr < Steg.Num()) return;
	Bildetid.Sort(); const double M = Bildetid.Num() ? Bildetid[Bildetid.Num() / 2] * 1000.0 : 0.0, H = Bildetid.Num() ? Bildetid[Bildetid.Num() * 99 / 100] * 1000.0 : 0.0; Sjekk(TEXT("ingen bilder manglet"), !P->bMangler());
	FString T = FString::Printf(TEXT("%d feil av %d. Bildetid %.1f ms, tregeste hundredel %.1f ms\n"), Feil, Antall, M, H); for (const FString& F : Testfeil) T += F + TEXT("\n"); FFileHelper::SaveStringToFile(T, *(Bildemappe / TEXT("selvtest.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	UE_LOG(LogTemp, Display, TEXT("SELVTEST FERDIG %s"), *T); UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void AGaardSpill::LagTest()
{
	for (const TCHAR* Navn : {TEXT("gaarden.txt"), TEXT("gaarden_forrige.txt")}) IFileManager::Get().Delete(*Fil(Navn), false, false, true);
	IFileManager::Get().Delete(*(Bildemappe / TEXT("selvtest.txt")), false, false, true);
	const auto Gjor1 = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { Pause = S; return true; }); };
	const auto Ta = [this](const TCHAR* Navn) { Steg.Add([this, Navn] { FScreenshotRequest::RequestScreenshot(Bildemappe / Navn + TEXT(".png"), true, false); Pause = 0.35; return true; }); };
	const auto Ned = [this](FKey K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Pressed, 1.0f)); }; const auto Opp = [this](FKey K) { InputKey(FInputKeyEventArgs::CreateSimulated(K, IE_Released, 0.0f)); }; const auto Trykk1 = [Ned, Opp](FKey K) { Ned(K); Opp(K); };
	const auto Pek = [this](double X, double Y) { Mus = (FVector2D(X, Y) * R - Kam) * Verdensskala() + Vindu * 0.5; };
	const auto PekKnapp = [this](EKnapp H, int32 Nr) { for (const FKnapp& K : Knapper) if (K.Hva == H && K.Nr == Nr && K.bPaa) { Mus = (K.Sted + K.Maal * 0.5) * U(); return true; } return false; };
	const auto Flytt = [this](double X, double Y) { G.px = X; G.py = Y; for (int32 I = 0; I < 60; ++I) Oppdater(0.0); const FVector2D Halv = Vindu * 0.5 / Verdensskala(); Kam = FVector2D(FMath::Clamp(X * R, Halv.X, G.B * R - Halv.X), FMath::Clamp((Y - 0.8) * R, Halv.Y, G.H * R - Halv.Y)); };
	const auto Klikk = [=, this](FKey Valgtast, double X, double Y) { Trykk1(Valgtast); G.ventetid = 0.0; Pek(X, Y); Trykk1(EKeys::LeftMouseButton); };

	Vent(1.0); Ta(TEXT("01_start"));
	Gjor1([=, this] { Testnede.Add(EKeys::S); }); Vent(0.6); Gjor1([=, this] { Sjekk(TEXT("spilleren går"), G.py > 13.0); Testnede.Reset(); Flytt(19.5, 16.3); }); Vent(0.3);
	Gjor1([=, this] { Klikk(EKeys::One, 19.5, 15.5); Sjekk(TEXT("den gamle gulroten høstes"), G.sekk[GULROT] >= 1); }); Vent(0.12); Ta(TEXT("02_hoster"));
	Gjor1([=, this] { Klikk(EKeys::One, 19.5, 15.5); int32 N = 0; for (int32 X = 0; X < 3; ++X) { Klikk(EKeys::One, 18.5 + X, 16.5); N += G.R(18 + X, 16).jord; } Sjekk(TEXT("hakka lager åker"), N > 0); Klikk(EKeys::Four, 19.5, 15.5); Sjekk(TEXT("frø kommer i jorden"), G.R(19, 15).avling == GULROT && G.fro[0] == 5); Klikk(EKeys::Two, 19.5, 15.5); Sjekk(TEXT("kanna vanner"), G.R(19, 15).fukt > 0.0f && G.vann < 12); }); Vent(0.12); Ta(TEXT("03_vanner"));
	// det første salget
	Gjor1([=, this] { G.sekk[GULROT] = 4; Flytt(27.0, 12.2); }); Vent(0.3); Ta(TEXT("04_ved_boden")); Gjor1([=, this] { Trykk1(EKeys::E); Sjekk(TEXT("E åpner boden"), Panelet == EPanel::Butikk); }); Vent(0.2); Ta(TEXT("05_butikk"));
	Gjor1([=, this] { Sjekk(TEXT("Sell all finnes"), PekKnapp(EKnapp::SelgAlt, 0)); Trykk1(EKeys::LeftMouseButton); Sjekk(TEXT("salget gir penger og nivå"), G.penger == 60 && G.Nivaa() == 2); }); Vent(0.6); Ta(TEXT("06_nytt_nivaa")); Gjor1([=, this] { Sjekk(TEXT("frø kan kjøpes fem om gangen"), PekKnapp(EKnapp::Kjop, 100)); Trykk1(EKeys::LeftMouseButton); Sjekk(TEXT("fem gulrotfrø"), G.fro[0] == 10 && G.penger == 40); Trykk1(EKeys::Escape); Sjekk(TEXT("Esc lukker boden"), Panelet == EPanel::Ingen); });
	// en gård litt ut i spillet
	Gjor1([=, this] {
		G.penger = 9000; G.tjent = 3000; G.sett = G.Nivaa(); for (const Kjop K : {Kjop::StorKanne, Kjop::Honsehus, Kjop::Hjelper, Kjop::BredHakke}) G.Kjop_(K); G.Kjop_(Kjop::Hone, 4); G.Kjop_(Kjop::Spreder, 3); G.Kjop_(Kjop::FroPotet, 40); G.Kjop_(Kjop::FroKaal, 40); G.fro[0] = 40; G.hendelser.clear(); Sjekk(TEXT("seks høner og en hjelper"), G.hons.size() == 6 && G.hjelper.ansatt);
		for (int32 Felt = 0; Felt < 3; ++Felt) for (int32 Y = 15; Y < 20; ++Y) for (int32 X = 0; X < 5; ++X) { const int32 I = 9 + Felt * 7 + X; if (G.Sperret(I, Y)) continue; G.px = I + 0.5; G.py = Y + 0.9; G.ventetid = 0.0; if (G.R(I, Y).avling >= 0) continue; G.Bruk(Valg::Hakke, I, Y); G.ventetid = 0.0; if (X == 2 && Y == 17) continue; G.Bruk(static_cast<Valg>(3 + Felt), I, Y); }
		for (const int32 X : {11, 18, 25}) { G.px = X + 1.5; G.py = 17.5; G.ventetid = 0.0; if (G.R(X, 17).avling >= 0) { G.Bruk(Valg::Spreder, X, 17); G.ventetid = 0.0; } G.Bruk(Valg::Spreder, X, 17); } G.hendelser.clear(); Sjekk(TEXT("sprederne står"), G.spredere == 0); for (int32 I = 0; I < 900; ++I) G.Tikk(0.1); G.hendelser.clear(); G.tid = 11.0; Flytt(15.0, 18.0); });
	Vent(1.6); Ta(TEXT("07_gaarden")); Gjor1([=, this] { Flytt(37.5, 20.5); }); Vent(0.5); Ta(TEXT("08_honsegaarden")); Gjor1([=, this] { G.px = G.hons[0].x + 0.6; G.py = G.hons[0].y + 0.3; for (Hone& H : G.hons) H.klappet = false; Trykk1(EKeys::E); bool bEn = false; for (const Hone& H : G.hons) bEn |= H.klappet; Sjekk(TEXT("E klapper hønen"), bEn); }); Vent(0.4); Ta(TEXT("09_klapp"));
	Gjor1([=, this] { G.hoy = 10; G.trau = 0; Flytt(39.0, 18.4); int32 N; if (Naermest(N) == ENaer::Trau) Trykk1(EKeys::E); Sjekk(TEXT("E fyller trauet"), G.trau >= 9); Flytt(G.hjelper.x + 0.8, G.hjelper.y + 0.4); }); Vent(0.2);
	Gjor1([=, this] { Pek(G.hjelper.x, G.hjelper.y - 0.8); Trykk1(EKeys::LeftMouseButton); Sjekk(TEXT("klikk på Wren åpner panelet"), Panelet == EPanel::Hjelper); }); Vent(0.2); Ta(TEXT("10_hjelper")); Gjor1([=, this] { Sjekk(TEXT("Harvest finnes"), PekKnapp(EKnapp::Jobb, 2)); Trykk1(EKeys::LeftMouseButton); Sjekk(TEXT("Wren får ny jobb"), G.hjelper.jobb == Jobb::Hoste); Trykk1(EKeys::Escape); });
	Gjor1([=, this] { Trykk1(EKeys::Seven); G.spredere = 1; Flytt(13.0, 21.4); Pek(13.5, 22.5); }); Vent(0.3); Ta(TEXT("11_spreder")); Gjor1([=, this] { Flytt(28.0, 12.2); Trykk1(EKeys::E); }); Vent(0.2); Ta(TEXT("12_butikk_senere")); Gjor1([=, this] { Trykk1(EKeys::Escape); G.tid = 21.4; Flytt(13.6, 11.8); }); Vent(0.5); Ta(TEXT("13_kveld"));
	Gjor1([=, this] { const int32 D = G.dag; Trykk1(EKeys::E); Sjekk(TEXT("E ved døra begynner natten"), Sovtid >= 0.0 && G.dag == D); }); Vent(1.3); Ta(TEXT("14_dagen")); Gjor1([=, this] { Sjekk(TEXT("ny dag"), G.dag == 2 && G.tid < 6.2 && Panelet == EPanel::Dag); PekKnapp(EKnapp::Morgen, 0); Trykk1(EKeys::LeftMouseButton); }); Vent(1.4); Gjor1([=, this] { Sjekk(TEXT("dagen er i gang"), Sovtid < 0.0 && Panelet == EPanel::Ingen); }); Ta(TEXT("15_morgen"));
	Gjor1([=, this] { const std::string T = G.Lagre(); Gaard N; Sjekk(TEXT("lagring og lasting"), N.Last(Kart, T) && N.Lagre() == T); FString Fra; Sjekk(TEXT("lagringen kommer på disken"), Lagre() && FFileHelper::LoadFileToString(Fra, *Fil(TEXT("gaarden.txt"))) && Fra == UTF8_TO_TCHAR(T.c_str())); Trykk1(EKeys::Escape); Sjekk(TEXT("Esc åpner menyen"), Panelet == EPanel::Meny); }); Vent(0.2); Ta(TEXT("16_meny")); Gjor1([=, this] { PekKnapp(EKnapp::NyGaard, 0); Trykk1(EKeys::LeftMouseButton); }); Vent(0.2); Ta(TEXT("17_ny_gaard")); Gjor1([=, this] { Trykk1(EKeys::Escape); Trykk1(EKeys::Escape); Sjekk(TEXT("Esc går tilbake"), Panelet == EPanel::Ingen); Zoommal = 1.5; }); Vent(0.9); Ta(TEXT("18_naer")); Vent(0.2);
	Gjor1([=, this] { NyGaard(); Sjekk(TEXT("ny gård begynner forfra"), G.dag == 1 && G.penger == 20 && G.hons.empty() && !G.hjelper.ansatt); Sjekk(TEXT("den forrige gården er tatt vare på"), IFileManager::Get().FileExists(*Fil(TEXT("gaarden_forrige.txt"))) && !IFileManager::Get().FileExists(*Fil(TEXT("gaarden.txt")))); }); Vent(0.3);
}
