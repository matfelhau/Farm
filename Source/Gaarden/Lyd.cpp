#include "Lyd.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Sound/SoundWaveProcedural.h"

namespace { constexpr int32 STEMMER = 12; } // den siste er bakgrunnen, i stereo

void ULyd::Start()
{
	UWorld* Verden = GetWorld(); if (!Stemmer.IsEmpty() || !GetOwner() || !Verden || !Verden->GetAudioDeviceRaw()) return; // uten lydkort er alt stille
	constexpr int32 Antall = static_cast<int32>(klang::Effekt::Antall); Ferdige.SetNum(Antall); Sist.Init(-1.0, Antall);
	for (int32 N = 0; N < Antall; ++N) for (int32 U = 0; U < klang::Utgaver(static_cast<klang::Effekt>(N)); ++U) { TArray<int16>& Ut = Ferdige[N].AddDefaulted_GetRef(); for (const float V : klang::Lag(static_cast<klang::Effekt>(N), U)) Ut.Add(static_cast<int16>(V * 30000.0f)); }
	Stemmer.SetNum(STEMMER); Bolger.SetNum(STEMMER);
	for (int32 N = 0; N < STEMMER; ++N)
	{
		USoundWaveProcedural* B = NewObject<USoundWaveProcedural>(this); Bolger[N] = B; B->SetSampleRate(klang::TAKT); B->NumChannels = N == STEMMER - 1 ? 2 : 1; B->Duration = INDEFINITELY_LOOPING_DURATION; B->SoundGroup = SOUNDGROUP_UI; B->bLooping = false; B->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		UAudioComponent* S = NewObject<UAudioComponent>(GetOwner()); Stemmer[N] = S; S->bAutoActivate = false; S->bAutoDestroy = false; S->bAllowSpatialization = false; S->bIsUISound = true; S->SetSound(B); S->RegisterComponent(); S->Play();
	}
	Bakgrunn = MakeShared<klang::Bakgrunn>();
}

void ULyd::Spill(klang::Effekt E, float Styrke)
{
	const int32 N = static_cast<int32>(E); if (bStille || !Bakgrunn || !Ferdige.IsValidIndex(N)) return;
	const double Naa = FPlatformTime::Seconds(); if (Naa - Sist[N] < 0.045) return; Sist[N] = Naa; // like lyder på én gang høres bare én gang
	TArray<int16> P = Ferdige[N][++Teller % Ferdige[N].Num()]; for (int16& V : P) V = static_cast<int16>(FMath::Clamp(V * Styrke, -32767.0f, 32767.0f));
	Neste = (Neste + 1) % (STEMMER - 1); Bolger[Neste]->ResetAudio(); if (!Stemmer[Neste]->IsPlaying()) Stemmer[Neste]->Play(); Bolger[Neste]->QueueAudio(reinterpret_cast<const uint8*>(P.GetData()), P.Num() * static_cast<int32>(sizeof(int16)));
}

void ULyd::Folg(float Natt)
{
	if (!Bakgrunn) return; USoundWaveProcedural* B = Bolger[STEMMER - 1]; if (bStille) { if (B->GetAvailableAudioByteCount() > 0) B->ResetAudio(); return; }
	if (!Stemmer[STEMMER - 1]->IsPlaying()) Stemmer[STEMMER - 1]->Play(); Bakgrunn->natt = Natt;
	constexpr int32 Bit = 512; float L[Bit * 2]; int16 P[Bit * 2]; // holder et kvart sekund klart
	for (int32 Igjen = klang::TAKT / 4 - B->GetAvailableAudioByteCount() / 4; Igjen > 0; Igjen -= Bit) { Bakgrunn->Fyll(L, Bit); for (int32 N = 0; N < Bit * 2; ++N) P[N] = static_cast<int16>(FMath::Clamp(L[N], -1.0f, 1.0f) * 28000.0f); B->QueueAudio(reinterpret_cast<const uint8*>(P), sizeof(P)); }
}
