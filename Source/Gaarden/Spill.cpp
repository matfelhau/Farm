#include "Spill.h"
#include "Lyd.h"
#include "Pensel.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "InputKeyEventArgs.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Widgets/SLeafWidget.h"

using namespace gaard;
using namespace tegning;
using klang::Effekt;

namespace
{
class SLerret : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLerret) {}
		SLATE_ARGUMENT(AGaardSpill*, Spill)
	SLATE_END_ARGS()
	void Construct(const FArguments& A) { Spill = A._Spill; SetVisibility(EVisibility::HitTestInvisible); ForceVolatile(true); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(960.0, 540.0); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Plass, const FSlateRect&, FSlateWindowElementList& Ut, int32 Lag, const FWidgetStyle&, bool) const override { AGaardSpill* S = Spill.Get(); return S ? S->Tegn(Plass, Ut, Lag) : Lag; }
	TWeakObjectPtr<AGaardSpill> Spill;
};
std::string Les(const FString& Fil) { TArray<uint8> B; if (!FFileHelper::LoadFileToArray(B, *Fil, FILEREAD_Silent)) return {}; return std::string(reinterpret_cast<const char*>(B.GetData()), B.Num()); }
void SettVerdi(const TCHAR* Navn, int32 Verdi) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Navn)) C->Set(Verdi, ECVF_SetByGameSetting); }
constexpr double ZOOMTRINN[3] = {0.75, 1.0, 1.5};
}

AGaardModus::AGaardModus() { PlayerControllerClass = AGaardSpill::StaticClass(); DefaultPawnClass = nullptr; }
AGaardSpill::AGaardSpill() { bShowMouseCursor = true; PrimaryActorTick.bCanEverTick = true; Lyd = CreateDefaultSubobject<ULyd>(TEXT("Lyd")); }

void AGaardSpill::BeginPlay()
{
	Super::BeginPlay();
	bTest = FParse::Param(FCommandLine::Get(), TEXT("Selvtest")); if (bTest && !FParse::Value(FCommandLine::Get(), TEXT("Bildemappe="), Bildemappe)) Bildemappe = FPaths::ProjectSavedDir() / TEXT("Bilder");
	P = NewObject<UPensel>(this); const bool bBilder = P->Start(); Kart = Les(FPaths::ProjectContentDir() / TEXT("Bilder/kart.txt")); const bool bKart = G.Ny(Kart, bTest ? 7u : static_cast<unsigned>(FDateTime::Now().ToUnixTimestamp() | 1));
	if (!bBilder || !bKart) UE_LOG(LogTemp, Error, TEXT("Bildene eller kartet mangler"));
	if (!bTest)
	{
		Lyd->bStille = Les(Fil(TEXT("lyd.txt"))) == "0"; const FString F = Fil(TEXT("gaarden.txt")); const std::string L = Les(F);
		// en lagring som ikke lar seg lese, legges til side, så den ikke blir skrevet over
		if (!L.empty() && !G.Last(Kart, L)) IFileManager::Get().Move(*(FPaths::GetPath(F) / FString::Printf(TEXT("gaarden_ulest_%lld.txt"), FDateTime::Now().ToUnixTimestamp())), *F);
	}
	for (const Gaard::Pynt& Q : G.pynt) Pyntfigur.Add(&P->Finn(UTF8_TO_TCHAR(Q.navn.c_str())));
	Lyd->Start(); Kam = FVector2D(G.px, G.py) * R; Pengevis = G.penger;
	if (UGameViewportClient* V = GetWorld()->GetGameViewport()) { V->bDisableWorldRendering = true; Lerret = SNew(SLerret).Spill(this); V->AddViewportWidgetContent(Lerret.ToSharedRef(), 10); }
	FInputModeGameAndUI Modus; Modus.SetHideCursorDuringCapture(false); SetInputMode(Modus);
	if (bTest) { LagTest(); Sjekk(TEXT("alle bilder og kartet finnes"), bBilder && bKart); }
}

void AGaardSpill::EndPlay(const EEndPlayReason::Type Grunn)
{
	Lagre(); if (UGameViewportClient* V = GetWorld()->GetGameViewport(); V && Lerret) V->RemoveViewportWidgetContent(Lerret.ToSharedRef());
	Lerret.Reset(); Super::EndPlay(Grunn);
}

// i Dokumenter, så en ny utgave av spillet aldri tar med seg lagringen
FString AGaardSpill::Fil(const TCHAR* Navn) const { return FString(FPlatformProcess::UserDir()) / TEXT("My Games/Gaarden") / Navn; }
bool AGaardSpill::Lagre()
{
	if (bTest || G.spilt < 1.0) return true;
	const std::string T = G.Lagre(); const FString F = Fil(TEXT("gaarden.txt")), Ny = F + TEXT(".ny"); // skrives ved siden av først, så et strømbrudd ikke ødelegger den gamle
	return FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(T.data()), static_cast<int32>(T.size())), *Ny) && IFileManager::Get().Move(*F, *Ny, true);
}
void AGaardSpill::NyGaard()
{
	if (!bTest) { Lagre(); IFileManager::Get().Move(*Fil(TEXT("gaarden_forrige.txt")), *Fil(TEXT("gaarden.txt")), true); }
	G.Ny(Kart, static_cast<unsigned>(FDateTime::Now().ToUnixTimestamp() | 1)); Effekter.Reset(); Rist.Reset(); Valgt = 0; Panelet = EPanel::Ingen; Fanfare = Sovtid = Slagtid = -1.0; Kam = FVector2D(G.px, G.py) * R; Pengevis = G.penger;
}

// ------------------------------------------------ hvor musa er
double AGaardSpill::U() const { return FMath::Max(0.25, FMath::Min(Vindu.Y / 540.0, Vindu.X / 760.0)); }
double AGaardSpill::Verdensskala() const { return U() * Zoom; }
FVector2D AGaardSpill::Peker() const { return (Kam + (Mus - Vindu * 0.5) / Verdensskala()) / R; }
FVector2D AGaardSpill::Skjerm(FVector2D S) const { return (S * R - Kam) * Zoom + Vindu * 0.5 / U(); }
FIntPoint AGaardSpill::Rute() const { const FVector2D M = Peker(); return FIntPoint(FMath::FloorToInt32(M.X), FMath::FloorToInt32(M.Y)); }
const FKnapp* AGaardSpill::Knapp() const { const FVector2D M = Mus / U(); for (int32 I = Knapper.Num() - 1; I >= 0; --I) if (const FKnapp& K = Knapper[I]; M.X >= K.Sted.X && M.Y >= K.Sted.Y && M.X < K.Sted.X + K.Maal.X && M.Y < K.Sted.Y + K.Maal.Y) return &K; return nullptr; }
bool AGaardSpill::OverFlaten() const { const FVector2D M = Mus / U(); for (const FBox2D& B : Flater) if (B.IsInside(M)) return true; return Knapp() != nullptr; }

ENaer AGaardSpill::Under(int32& Nr) const
{
	const FVector2D M = Peker(); const auto I = [&M](double X, double Y, double B, double Opp, double Ned) { return FMath::Abs(M.X - X) < B && M.Y > Y - Opp && M.Y < Y + Ned; }; Nr = 0;
	if (G.hjelper.ansatt && I(G.hjelper.x, G.hjelper.y, 0.55, 2.1, 0.2)) return ENaer::Hjelper;
	double Best = 0.8; bool bHone = false; for (int32 N = 0; N < static_cast<int32>(G.hons.size()); ++N) if (const double D = FVector2D::Distance(M, FVector2D(G.hons[N].x, G.hons[N].y - 0.4)); D < Best) { Best = D; Nr = N; bHone = true; } if (bHone) return ENaer::Hone;
	if (I(G.bodX, G.bodY, 2.1, 3.6, 0.2) || I(G.bodX + 2.8, G.bodY + 0.25, 0.7, 2.2, 0.2)) return ENaer::Butikk;
	if (I(G.dorX, G.dorY, 0.9, 3.2, 0.3)) return ENaer::Dor;
	if (G.honsehus && I(G.trauX, G.trauY, 0.9, 1.0, 0.2)) return ENaer::Trau;
	return ENaer::Ingen;
}
ENaer AGaardSpill::Naermest(int32& Nr) const
{
	Nr = 0; if (G.Naar(G.bodX + 0.6, G.bodY + 0.8, 2.6)) return ENaer::Butikk; if (G.VedDora()) return ENaer::Dor;
	double Best = 1.5; ENaer H = ENaer::Ingen; const auto Prov = [&](double X, double Y, ENaer Hva, int32 N) { if (const double D = FMath::Sqrt(FMath::Square(X - G.px) + FMath::Square(Y - G.py)); D < Best) { Best = D; H = Hva; Nr = N; } };
	if (G.honsehus && G.hoy > 0 && G.trau < 24 && G.Naar(G.trauX, G.trauY, 1.9)) return ENaer::Trau;
	for (int32 N = 0; N < static_cast<int32>(G.hons.size()); ++N) if (!G.hons[N].klappet) Prov(G.hons[N].x, G.hons[N].y, ENaer::Hone, N);
	if (G.hjelper.ansatt) Prov(G.hjelper.x, G.hjelper.y, ENaer::Hjelper, 0); return H;
}

void AGaardSpill::Fx(EFx Art, FVector2D Sted, FVector2D Fart, double Liv, const FLinearColor& Tone, const FString& Ord, const FString& Bilde)
{
	if (Effekter.Num() > 600) return; FFx E; E.Art = Art; E.Sted = Sted; E.Fart = Fart; E.Liv = Liv; E.Tone = Tone; E.Ord = Ord; E.Bilde = Bilde; Effekter.Add(E);
}
void AGaardSpill::Klag(const FString& Ord) { Fx(EFx::Tekst, FVector2D(G.px, G.py - 2.3), FVector2D(0.0, -0.5), 1.3, UPensel::Farge(DAARLIG), Ord); Lyd->Spill(Effekt::Feil, 0.6f); }

// ------------------------------------------------ hvert bilde
void AGaardSpill::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (UGameViewportClient* V = GetWorld()->GetGameViewport(); V && !bTest)
	{
		FVector2D S, M; V->GetViewportSize(S); if (V->GetMousePosition(M) && S.X > 0.0) Mus = M * Vindu / S; // Vindu er målet Slate tegner i
		const bool bFokus = FApp::HasFocus(); static int32 Takt = 0; if (const int32 Ny = bFokus ? 144 : 30; Ny != Takt) { Takt = Ny; SettVerdi(TEXT("t.MaxFPS"), Ny); if (!bFokus && Panelet == EPanel::Ingen && Sovtid < 0.0 && G.spilt > 1.0) Apne(EPanel::Meny); } // tiden står når spilleren er et annet sted
	}
	const double Dt = FMath::Min(DeltaTime, 0.1f); if (bTest) { Bildetid.Add(DeltaTime); KjorTest(Dt); }
	Oppdater(Dt);
}

void AGaardSpill::Oppdater(double Dt)
{
	Tid += Dt; Zoom = FMath::Lerp(Zoom, Zoommal, 1.0 - FMath::Exp(-Dt * 14.0)); bGaar = false;
	if (Slagtid >= 0.0 && (Slagtid += Dt) > SLAGTID) Slagtid = -1.0;
	if (!Pause_())
	{
		const double Dx = (Nede(EKeys::D) || Nede(EKeys::Right)) - (Nede(EKeys::A) || Nede(EKeys::Left)), Dy = (Nede(EKeys::S) || Nede(EKeys::Down)) - (Nede(EKeys::W) || Nede(EKeys::Up));
		const double Fx0 = G.px, Fy0 = G.py; if (Dx != 0.0 || Dy != 0.0) { G.Gaa(Dx, Dy, Dt); bGaar = FMath::Abs(G.px - Fx0) + FMath::Abs(G.py - Fy0) > 1e-4; bBak = Dy < 0.0 && Dx == 0.0; if (Dx != 0.0) bSpeil = Dx < 0.0; }
		if (bGaar) Gang += Dt; else Gang = 0.0;
		if (bHolder && !OverFlaten()) Bruk();
		G.Tikk(Dt);
	}
	else bHolder = false;
	Hendelser();
	if (Sovtid >= 0.0)
	{
		if (!bSovet) { if ((Sovtid += Dt) >= 0.9) { G.Sov(); Hendelser(); } }
		else if (Panelet != EPanel::Dag && (Sovtid += Dt) >= SOVETID) { Sovtid = -1.0; bSovet = false; }
	}
	if (!Pause_() && FMath::FRand() < Dt * 1.3) Fx(EFx::Roeyk, FVector2D(G.dorX + 1.74, G.dorY - 8.2), FVector2D(FMath::FRandRange(0.1, 0.35), FMath::FRandRange(-0.7, -0.45)), FMath::FRandRange(1.8, 2.8), FLinearColor(0.95f, 0.95f, 1.0f, 0.55f)); // fra pipa
	if (!Pause_()) for (int32 Y = 0; Y < G.H; ++Y) for (int32 X = 0; X < G.B; ++X) if (G.R(X, Y).ting == 'S' && FMath::FRand() < Dt * 34.0) { const double V = Tid * 2.4 + FMath::RandRange(0, 3) * HALF_PI; Fx(EFx::Draape, FVector2D(X + 0.5, Y - 0.1), FVector2D(FMath::Cos(V) * 3.1, FMath::Sin(V) * 2.5 - 2.6), 0.72, UPensel::Farge(FMath::RandBool() ? 0xf0ffff : 0x7cd4f4)); }
	for (FFx& E : Effekter) { E.Alder += Dt; if (E.Alder < 0.0) continue; if (E.Art == EFx::Flis) E.Fart.Y += Dt * 9.0; if (E.Art == EFx::Draape) E.Fart.Y += Dt * 7.4; E.Sted += E.Fart * Dt; } Effekter.RemoveAll([](const FFx& E) { return E.Alder >= E.Liv; });
	for (auto I = Rist.CreateIterator(); I; ++I) if ((I.Value() += Dt) > 0.3) I.RemoveCurrent();
	if (Fanfare >= 0.0 && Panelet != EPanel::Butikk && Panelet != EPanel::Dag && (Fanfare += Dt) > 4.5) Fanfare = -1.0;
	Pengevis = FMath::Abs(Pengevis - G.penger) < 1.0 ? G.penger : FMath::Lerp(Pengevis, static_cast<double>(G.penger), 1.0 - FMath::Exp(-Dt * 10.0)); Pengerist += Dt;
	Lyd->Folg(static_cast<float>(FMath::SmoothStep(18.5, 20.5, G.tid)));
	// kameraet følger spilleren, og ser aldri utenfor kartet
	const FVector2D Vil = FVector2D(G.px, G.py - 0.8) * R, Halv = Vindu * 0.5 / Verdensskala(), Kartet(G.B * R, G.H * R); Kam = FMath::Lerp(Kam, Vil, 1.0 - FMath::Exp(-Dt * 8.0));
	Kam.X = Halv.X * 2.0 < Kartet.X ? FMath::Clamp(Kam.X, Halv.X, Kartet.X - Halv.X) : Kartet.X * 0.5; Kam.Y = Halv.Y * 2.0 < Kartet.Y ? FMath::Clamp(Kam.Y, Halv.Y, Kartet.Y - Halv.Y) : Kartet.Y * 0.5;
}

void AGaardSpill::Hendelser()
{
	const auto Rnd = [](double A, double B) { return FMath::FRandRange(A, B); };
	const auto Sprut = [&](FVector2D S, uint32 F, int32 N, double Fart = 1.0) { for (int32 I = 0; I < N; ++I) Fx(EFx::Flis, S + FVector2D(Rnd(-0.25, 0.25), Rnd(-0.1, 0.1)), FVector2D(Rnd(-2.0, 2.0), Rnd(-3.4, -1.3)) * Fart, Rnd(0.3, 0.55), UPensel::Farge(F)); };
	const auto Pluss = [&](FVector2D S, const FString& Ord, const TCHAR* Bilde, uint32 Tone = KREM) { Fx(EFx::Tekst, S, FVector2D(0.0, -0.9), 1.0, UPensel::Farge(Tone), Ord, Bilde); };
	const auto Fly = [&](FVector2D S, const TCHAR* Bilde, double Vent) { FFx E; E.Art = EFx::Fly; E.Sted = S; E.Til = FVector2D(G.px, G.py - 0.9); E.Bilde = Bilde; E.Alder = -Vent; E.Liv = 0.32; Effekter.Add(E); };
	const std::vector<Hendelse> Alle = std::move(G.hendelser); G.hendelser.clear(); int32 Vannet = 0;
	for (const Hendelse& H : Alle)
	{
		const FVector2D S(H.x, H.y); const FIntPoint F(FMath::FloorToInt32(H.x), FMath::FloorToInt32(H.y)); const bool bNaer = G.Naar(H.x, H.y, 9.0); const float Styrke = bNaer ? 1.0f : 0.25f;
		switch (H.hva)
		{
		case Skjer::Hakket: Lyd->Spill(Effekt::Hakk); Sprut(S, 0x7a4c34, 5); Sprut(S, 0x64a03e, 3); break;
		case Skjer::Sadd: Lyd->Spill(Effekt::Saa); Sprut(S, 0xecc890, 3, 0.5); break;
		case Skjer::Vannet: if (!Vannet++) Lyd->Spill(Effekt::Vann, H.antall ? 0.2f : 0.8f); for (int32 I = 0; I < 6; ++I) Fx(EFx::Draape, S + FVector2D(Rnd(-0.4, 0.4), Rnd(-1.0, -0.6)), FVector2D(Rnd(-0.3, 0.3), Rnd(0.0, 0.8)), Rnd(0.2, 0.34), UPensel::Farge(I % 2 ? 0xf0ffff : 0x7cd4f4)); break;
		case Skjer::Fylt: Lyd->Spill(Effekt::Fyll); for (int32 I = 0; I < 12; ++I) Fx(EFx::Draape, S, FVector2D(Rnd(-1.6, 1.6), Rnd(-3.6, -1.6)), Rnd(0.4, 0.7), UPensel::Farge(I % 2 ? 0xf0ffff : 0x7cd4f4)); break;
		case Skjer::Slatt: Lyd->Spill(Effekt::Ljaa); for (int32 I = 0; I < 6; ++I) Fx(EFx::Flis, S + FVector2D(Rnd(-0.4, 0.4), -0.3), FVector2D(Rnd(-1.6, 1.6), Rnd(-3.0, -1.0)), Rnd(0.4, 0.7), UPensel::Farge(I % 3 ? 0x74b048 : 0xd8b858), FString(), TEXT("straa")); break;
		case Skjer::Truffet: Lyd->Spill(H.vare == 's' ? Effekt::Stein : Effekt::Hakk); Rist.Add(F, 0.0); Sprut(S - FVector2D(0.0, 0.3), H.vare == 's' ? 0x9fb0c0 : 0xb88452, 5); break;
		case Skjer::Knust: Lyd->Spill(Effekt::Knus); Sprut(S - FVector2D(0.0, 0.2), H.vare == 's' ? 0x9fb0c0 : 0xb88452, 14, 1.2); Pluss(S - FVector2D(0.0, 0.7), FString::Printf(TEXT("+%d"), H.antall), TEXT("mynt"), GULL); break;
		case Skjer::Host: Lyd->Spill(Effekt::Plukk, Styrke); Sprut(S, 0x3f8c48, 5); Sprut(S, 0x5a3428, 3, 0.7); if (G.Naar(H.x, H.y, REKKE + 0.5)) { for (int32 I = 0; I < FMath::Min(H.antall, 4); ++I) Fly(S - FVector2D(0.0, 0.3), VAREBILDE[H.vare], I * 0.07); Pluss(FVector2D(G.px, G.py - 2.3), FString::Printf(TEXT("+%d"), H.antall), VAREBILDE[H.vare]); } break;
		case Skjer::Solgt: Lyd->Spill(Effekt::Mynt); Pengerist = 0.0; Pluss(FVector2D(G.bodX, G.bodY - 3.7), FString::Printf(TEXT("+%d"), H.antall), TEXT("mynt"), GULL); break;
		case Skjer::Kjopt: Lyd->Spill(Effekt::Kjop); if (H.vare == static_cast<int>(Kjop::Honsehus)) for (int32 I = 0; I < 40; ++I) Fx(EFx::Gnist, FVector2D(G.honsX + Rnd(-3.0, 3.0), G.honsY - Rnd(0.0, 4.0)), FVector2D(0.0, Rnd(-0.8, -0.2)), Rnd(1.0, 3.0), UPensel::Farge(GULL)); break;
		case Skjer::Nivaa: Lyd->Spill(Effekt::Nivaa); Fanfare = 0.0; Fanfareniva = H.vare; break;
		case Skjer::Lagt: if (bNaer) Lyd->Spill(Effekt::Hone, 0.6f); Fx(EFx::Merke, S - FVector2D(0.0, 1.0), FVector2D(0.0, -0.3), 1.0, FLinearColor::White, FString(), TEXT("i_egg")); break;
		case Skjer::Plukket: Lyd->Spill(Effekt::Plukk); Fly(S, TEXT("i_egg"), 0.0); Pluss(FVector2D(G.px, G.py - 2.3), TEXT("+1"), TEXT("i_egg")); break;
		case Skjer::Klappet: Lyd->Spill(Effekt::Hone); if (H.antall) Lyd->Spill(Effekt::Hjerte); Fx(EFx::Merke, S - FVector2D(0.0, 1.1), FVector2D(0.0, -0.4), 1.3, FLinearColor::White, FString(), H.antall ? TEXT("b_hjerte") : TEXT("hjerte")); Fx(EFx::Tekst, S - FVector2D(0.0, 2.2), FVector2D(0.0, -0.3), 1.6, UPensel::Farge(KREM), UTF8_TO_TCHAR(HONENAVN[G.hons[H.vare].navn])); break;
		case Skjer::Matet: Lyd->Spill(Effekt::Ljaa); Pluss(S - FVector2D(0.0, 1.0), FString::Printf(TEXT("+%d"), H.antall), TEXT("i_hoy")); break;
		case Skjer::Satt: Lyd->Spill(Effekt::Stein); Rist.Add(F, 0.0); break;
		case Skjer::Tatt: Lyd->Spill(Effekt::Klikk); break;
		case Skjer::Kasse: if (bNaer) Lyd->Spill(Effekt::Hakk, 0.5f); break;
		case Skjer::Morgen: Panelet = EPanel::Dag; Sovtid = 0.9; bSovet = true; bHolder = false; Effekter.Reset(); Kam = FVector2D(G.px, G.py) * R; bBak = false; Lagre(); break;
		default: break;
		}
	}
}

// ------------------------------------------------ taster og mus
bool AGaardSpill::InputKey(const FInputKeyEventArgs& A)
{
	const FKey K = A.Key;
	if (A.Event == IE_Released) { if (K == EKeys::LeftMouseButton) bHolder = false; return Super::InputKey(A); }
	if (A.Event != IE_Pressed && A.Event != IE_DoubleClick) return Super::InputKey(A);
	if (K == EKeys::Escape) { Esc(); return true; }
	if (K == EKeys::LeftMouseButton) { Trykk(); return Super::InputKey(A); }
	if (Sovtid >= 0.0) { if (Panelet == EPanel::Dag && (K == EKeys::E || K == EKeys::SpaceBar || K == EKeys::Enter)) Esc(); return Super::InputKey(A); }
	if (K == EKeys::E) { if (Panelet == EPanel::Butikk || Panelet == EPanel::Hjelper) Panelet = EPanel::Ingen; else if (Panelet == EPanel::Ingen) { int32 Nr; const ENaer H = Naermest(Nr); Gjor(H, Nr); } }
	if (Panelet != EPanel::Ingen) return Super::InputKey(A);
	if (K == EKeys::RightMouseButton) { if (OverFlaten()) return Super::InputKey(A); int32 Nr; if (const ENaer H = Under(Nr); H != ENaer::Ingen) Gjor(H, Nr); else { const FIntPoint F = Rute(); if (G.TaOpp(F.X, F.Y) == Svar::Langt) Klag(TEXT("Too far away")); } }
	else if (K == EKeys::MouseScrollUp || K == EKeys::MouseScrollDown)
	{
		const int32 D = K == EKeys::MouseScrollUp ? -1 : 1;
		if (Nede(EKeys::LeftControl)) { int32 N = 0; for (int32 I = 0; I < 3; ++I) if (FMath::IsNearlyEqual(ZOOMTRINN[I], Zoommal)) N = I; Zoommal = ZOOMTRINN[FMath::Clamp(N - D, 0, 2)]; }
		else Velg((Valgt + D + VALGENE) % VALGENE);
	}
	else { static const FKey Tall[VALGENE] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven}; for (int32 I = 0; I < VALGENE; ++I) if (K == Tall[I]) Velg(I); }
	return Super::InputKey(A);
}
void AGaardSpill::Velg(int32 N) { if (N == Valgt) return; Valgt = N; bKlaget = false; Lyd->Spill(Effekt::Klikk, 0.6f); }
void AGaardSpill::Apne(EPanel Q) { Panelet = Q; bHolder = false; Lyd->Spill(Effekt::Klikk); }
void AGaardSpill::Esc()
{
	if (Sovtid >= 0.0) { if (Panelet == EPanel::Dag) { Panelet = EPanel::Ingen; Sovtid = 1.4; Lyd->Spill(Effekt::Morgen); } return; }
	if (Panelet == EPanel::Spor) { Panelet = EPanel::Meny; return; }
	if (Panelet != EPanel::Ingen) { Panelet = EPanel::Ingen; return; }
	Apne(EPanel::Meny);
}
void AGaardSpill::SovNaa() { if (!G.KanSove()) { Klag(TEXT("Not tired yet")); return; } Sovtid = 0.0; bSovet = false; bHolder = false; Lyd->Spill(Effekt::Sov); }

void AGaardSpill::Gjor(ENaer H, int32 Nr)
{
	switch (H)
	{
	case ENaer::Butikk: if (G.VedBoden()) Apne(EPanel::Butikk); else Klag(TEXT("Too far away")); break;
	case ENaer::Dor: if (G.VedDora()) SovNaa(); else Klag(TEXT("Too far away")); break;
	case ENaer::Trau: if (!G.Naar(G.trauX, G.trauY, 2.8)) Klag(TEXT("Too far away")); else if (!G.hoy) Klag(TEXT("No hay")); else if (!G.Mat()) Klag(TEXT("The trough is full")); break;
	case ENaer::Hone: if (!G.Klapp(Nr)) Klag(TEXT("Too far away")); break;
	case ENaer::Hjelper: Apne(EPanel::Hjelper); break;
	default: break;
	}
}

void AGaardSpill::Trykk()
{
	if (const FKnapp* K = Knapp()) { Trykket(FKnapp(*K)); return; }
	if (Pause_()) { if ((Panelet == EPanel::Butikk || Panelet == EPanel::Hjelper) && !OverFlaten()) Panelet = EPanel::Ingen; return; }
	if (OverFlaten()) return; int32 Nr; if (const ENaer H = Under(Nr); H != ENaer::Ingen) { Gjor(H, Nr); return; }
	bHolder = true; bKlaget = false; Bruk();
}
void AGaardSpill::Bruk()
{
	if (G.ventetid > 0.0) return; const FIntPoint F = Rute(); const bool bModen = G.Inne(F.X, F.Y) && G.Moden(G.R(F.X, F.Y)), bVann = G.Vann(F.X, F.Y); const Svar S = G.Bruk(static_cast<Valg>(Valgt), F.X, F.Y);
	if (S == Svar::Ja)
	{
		Slagtid = 0.0; Slagvalg = bModen ? -1 : bVann ? 1 : Valgt; Slagrute = F; const FVector2D D(F.X + 0.5 - G.px, F.Y + 0.5 - G.py); if (!bGaar) bBak = D.Y < -0.4 && -D.Y > FMath::Abs(D.X); if (FMath::Abs(D.X) > 0.2) bSpeil = D.X < 0.0; bKlaget = false; return;
	}
	if (bKlaget || S == Svar::Ingenting || S == Svar::Vent) return; bKlaget = true;
	if (S == Svar::Langt) Klag(TEXT("Too far away")); else if (S == Svar::TomKanne) Klag(TEXT("The can is empty")); else if (S == Svar::TomPose) Klag(Valgt == static_cast<int32>(Valg::Spreder) ? TEXT("No sprinklers") : TEXT("Out of seeds"));
}

void AGaardSpill::Trykket(const FKnapp& K)
{
	if (!K.bPaa) { if (K.Hva != EKnapp::Ingen) Lyd->Spill(Effekt::Feil, 0.6f); return; }
	switch (K.Hva)
	{
	case EKnapp::Valg: Velg(K.Nr); return;
	case EKnapp::Kjop: G.Kjop_(static_cast<Kjop>(K.Nr % 100), K.Nr >= 100 ? 5 : 1); return;
	case EKnapp::Selg: G.Selg(K.Nr); return;
	case EKnapp::SelgAlt: G.SelgAlt(); return;
	case EKnapp::Jobb: G.Gi(static_cast<Jobb>(K.Nr)); break;
	case EKnapp::Morgen: Esc(); return;
	case EKnapp::Lukk: case EKnapp::Fortsett: Panelet = EPanel::Ingen; break;
	case EKnapp::NyGaard: Panelet = EPanel::Spor; break;
	case EKnapp::NyJa: NyGaard(); break;
	case EKnapp::Tilbake: Panelet = EPanel::Meny; break;
	case EKnapp::Lyd: Lyd->bStille = !Lyd->bStille; if (!bTest) FFileHelper::SaveStringToFile(Lyd->bStille ? TEXT("0") : TEXT("1"), *Fil(TEXT("lyd.txt")), FFileHelper::EEncodingOptions::ForceAnsi); break;
	case EKnapp::Skjerm: ConsoleCommand(TEXT("togglefullscreen")); break;
	case EKnapp::Avslutt: Lagre(); UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); return;
	default: return;
	}
	Lyd->Spill(Effekt::Klikk);
}

int32 AGaardSpill::Tegn(const FGeometry& Plass, FSlateWindowElementList& Ut, int32 Lag)
{
	if (!P) return Lag; P->Ny(Plass); Vindu = P->Vindu; if (Vindu.X < 16.0 || Vindu.Y < 16.0) return Lag;
	Knapper.Reset(); Flater.Reset(); TegnVerden(); TegnFlaten(); P->Send(Ut, Plass, Lag); return Lag;
}
