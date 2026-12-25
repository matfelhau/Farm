#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Kjerne/Gaard.h"

#include "Spill.generated.h"

class SWidget;
class ULyd;
class UPensel;
class FSlateWindowElementList;
struct FGeometry;
struct FStil;
struct FFigur;

UCLASS()
class AGaardModus : public AGameModeBase
{
	GENERATED_BODY()
public:
	AGaardModus();
};

enum class EKnapp : uint8 { Ingen, Valg, Kjop, Selg, SelgAlt, Lukk, Jobb, Morgen, Fortsett, NyGaard, NyJa, Tilbake, Lyd, Skjerm, Avslutt };
struct FKnapp { FVector2D Sted, Maal; EKnapp Hva = EKnapp::Ingen; int32 Nr = 0; bool bPaa = true; };
enum class EFx : uint8 { Flis, Roeyk, Tekst, Fly, Gnist, Draape, Merke };
struct FFx { EFx Art; FVector2D Sted, Fart; double Alder = 0.0, Liv = 1.0; FString Ord; FLinearColor Tone = FLinearColor::White; FString Bilde; FVector2D Til = FVector2D::ZeroVector; };
enum class EPanel : uint8 { Ingen, Butikk, Hjelper, Dag, Meny, Spor };
enum class ENaer : uint8 { Ingen, Butikk, Dor, Trau, Hone, Hjelper };

/** Hele spillet på skjermen: styring, tegning og lyd. Reglene ligger i Kjerne/Gaard. */
UCLASS()
class AGaardSpill : public APlayerController
{
	GENERATED_BODY()

public:
	AGaardSpill();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Grunn) override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual bool InputKey(const FInputKeyEventArgs& A) override;
	int32 Tegn(const FGeometry& Plass, FSlateWindowElementList& Ut, int32 Lag);

private:
	// Spill.cpp
	void Oppdater(double Dt); void Hendelser();
	void Trykk(); void Trykket(const FKnapp& K); void Esc(); void Velg(int32 N); void Apne(EPanel Q); void Bruk(); void SovNaa(); void Gjor(ENaer H, int32 Nr);
	void NyGaard(); bool Lagre(); FString Fil(const TCHAR* Navn) const; void Klag(const FString& Ord);
	bool Nede(const FKey& K) const { return bTest ? Testnede.Contains(K) : IsInputKeyDown(K); }
	double U() const; double Verdensskala() const; FVector2D Peker() const; FIntPoint Rute() const;
	ENaer Under(int32& Nr) const;  // det musa peker på som ikke er jord
	ENaer Naermest(int32& Nr) const; // det E gjør her spilleren står
	const FKnapp* Knapp() const; bool OverFlaten() const; bool Pause_() const { return Panelet != EPanel::Ingen || Sovtid >= 0.0; }
	void Fx(EFx Art, FVector2D Sted, FVector2D Fart, double Liv, const FLinearColor& Tone, const FString& Ord = FString(), const FString& Bilde = FString());
	// Verdenstegn.cpp
	void TegnVerden(); void TegnJord(); void TegnFx(); void TegnLys(); void TegnMerke(); bool Kan(FIntPoint F) const; FVector2D Skjerm(FVector2D Sted) const; void TegnFolk(const FString& Navn, FVector2D Sted, bool bBak, bool bSpeil, double Gangtid, const TCHAR* Stilling); void TegnSpiller();
	// Flate.cpp
	void TegnFlaten(); void TegnMaal(); void TegnKlokke(); void TegnSekk(); void TegnRad(); void TegnButikk(); void TegnHjelper(); void TegnDag(); void TegnMeny(); void TegnFanfare();
	bool Boks(FVector2D Sted, FVector2D Str, EKnapp Hva, int32 Nr, bool bPaa = true, bool bValgt = false); // en knapp. sann når musa er over
	void Flate(FVector2D Sted, FVector2D Str, float Dekning = 0.94f); void Stolpe(FVector2D Sted, double Bredde, double Del, const FLinearColor& Tone);
	// Selvtest.cpp
	void LagTest(); void KjorTest(double Dt); void Sjekk(const TCHAR* Navn, bool bOk);

	gaard::Gaard G; std::string Kart;
	UPROPERTY() TObjectPtr<UPensel> P;
	UPROPERTY() TObjectPtr<ULyd> Lyd;
	TSharedPtr<SWidget> Lerret;
	FVector2D Mus = FVector2D(640.0, 360.0), Vindu = FVector2D(1280.0, 720.0), Kam = FVector2D::ZeroVector;
	double Zoom = 0.75, Zoommal = 0.75, Tid = 0.0, Restlyd = 0.0;
	int32 Valgt = 0; EPanel Panelet = EPanel::Ingen; bool bHolder = false, bKlaget = false, bTomt = false;
	double Slagtid = -1.0; int32 Slagvalg = 0; FIntPoint Slagrute = FIntPoint::ZeroValue;
	bool bBak = false, bSpeil = false, bGaar = false; double Gang = 0.0, Steglyd = 0.0;
	double Sovtid = -1.0; bool bSovet = false; double Fanfare = -1.0; int32 Fanfareniva = 0; double Pengevis = 0.0, Pengerist = 1.0;
	TArray<const FFigur*> Pyntfigur; TArray<FFx> Effekter; TMap<FIntPoint, double> Rist; double Klappet = -1.0, Pratet = -1.0;
	TArray<FKnapp> Knapper; TArray<FBox2D> Flater; double Bredden = 960.0;
	bool bTest = false; TSet<FKey> Testnede; TArray<TFunction<bool()>> Steg; int32 Stegnr = 0, Feil = 0, Antall = 0; double Pause = 0.0; FString Bildemappe; TArray<FString> Testfeil; TArray<double> Bildetid;
};

namespace tegning
{
inline const TCHAR* const VARENAVN[gaard::VARER] = {TEXT("Carrots"), TEXT("Potatoes"), TEXT("Cabbages"), TEXT("Eggs")};
inline const TCHAR* const VAREBILDE[gaard::VARER] = {TEXT("v_gulrot"), TEXT("v_potet"), TEXT("v_kal"), TEXT("i_egg")};
inline const TCHAR* const VALGBILDE[gaard::VALGENE] = {TEXT("hakke"), TEXT("r_kanne"), TEXT("r_ljaa"), TEXT("fro_gulrot"), TEXT("fro_potet"), TEXT("fro_kaal"), TEXT("spreder0")};
inline const TCHAR* const VALGNAVN[gaard::VALGENE] = {TEXT("Hoe"), TEXT("Watering can"), TEXT("Scythe"), TEXT("Carrot seeds"), TEXT("Potato seeds"), TEXT("Cabbage seeds"), TEXT("Sprinkler")};
inline const TCHAR* const KJOPBILDE[gaard::KJOPENE] = {TEXT("fro_gulrot"), TEXT("fro_potet"), TEXT("r_kanne"), TEXT("honsehus"), TEXT("hone_brun"), TEXT("fro_kaal"), TEXT("hakke"), TEXT("wren"), TEXT("spreder0"), TEXT("r_kanne")};
inline const TCHAR* const PLANTE[gaard::AVLINGER] = {TEXT("gulrot"), TEXT("potet"), TEXT("kaal")};
inline const TCHAR* const HONEBILDE[3] = {TEXT("hone_hvit"), TEXT("hone_brun"), TEXT("hone_svart")};
constexpr double R = 32.0, SLAGTID = 0.28, SOVETID = 2.4;
constexpr uint32 MORKT = 0x18213f, PANEL = 0x2b3d68, OVER = 0x3a4f86, GULL = 0xffc83d, KREM = 0xfff6dc, SVAK = 0x8f9cc4, DELE = 0x3a4a78, GOD = 0x8ff0b4, DAARLIG = 0xff8a7c, GRONT = 0x3fbf7a, ROEDT = 0xf4554a;
inline FString Tall(int32 N) { FString T = FString::FromInt(N); for (int32 I = T.Len() - 3; I > 0; I -= 3) T.InsertAt(I, TEXT(",")); return T; }
}
