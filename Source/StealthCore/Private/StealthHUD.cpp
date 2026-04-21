#include "StealthHUD.h"
#include "StealthTargetComponent.h"
#include "StealthNoiseEmitterComponent.h"
#include "StealthGuard.h"
#include "GuardVisionComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

void AStealthHUD::DrawBar(float X, float Y, float Width, float Height, float FillFraction, FLinearColor FillColor, const FString& Label)
{
	if (!Canvas) return;

	FillFraction = FMath::Clamp(FillFraction, 0.f, 1.f);

	// Frame (dark).
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - 2, Y - 2, Width + 4, Height + 4);
	// Background (empty).
	DrawRect(FLinearColor(0.15f, 0.15f, 0.15f, 0.9f), X, Y, Width, Height);
	// Fill.
	DrawRect(FillColor, X, Y, Width * FillFraction, Height);
	// Label.
	DrawText(Label, FLinearColor::White, X, Y - 18, GEngine ? GEngine->GetSmallFont() : nullptr, 1.f, false);
}

static FLinearColor ExposureColor(float E)
{
	// green -> yellow -> red
	if (E < 0.5f) return FMath::Lerp(FLinearColor(0.2f, 0.8f, 0.2f), FLinearColor(0.9f, 0.9f, 0.2f), E * 2.f);
	return FMath::Lerp(FLinearColor(0.9f, 0.9f, 0.2f), FLinearColor(0.9f, 0.2f, 0.2f), (E - 0.5f) * 2.f);
}

static FLinearColor NoiseColor(float N)
{
	return FLinearColor(0.3f + 0.6f * N, 0.5f, 0.9f - 0.5f * N);
}

static FString StateToString(EGuardAlertState S)
{
	switch (S)
	{
	case EGuardAlertState::Patrol:        return TEXT("Patrol");
	case EGuardAlertState::Suspicious:    return TEXT("Suspicious");
	case EGuardAlertState::Investigating: return TEXT("Investigating");
	case EGuardAlertState::Alerted:       return TEXT("ALERTED");
	}
	return TEXT("?");
}

void AStealthHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!bShowDebug || !Canvas) return;

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);

	const float X = 30.f;
	float Y = 40.f;
	const float BarW = 280.f;
	const float BarH = 18.f;

	// Exposure
	float Exposure = 0.f;
	if (Player)
	{
		if (const UStealthTargetComponent* T = Player->FindComponentByClass<UStealthTargetComponent>())
		{
			Exposure = T->GetExposure();
		}
	}
	DrawBar(X, Y, BarW, BarH, Exposure, ExposureColor(Exposure),
		FString::Printf(TEXT("EXPOSURE  %.2f"), Exposure));
	Y += BarH + 28.f;

	// Noise
	float Noise = 0.f;
	if (Player)
	{
		if (const UStealthNoiseEmitterComponent* N = Player->FindComponentByClass<UStealthNoiseEmitterComponent>())
		{
			Noise = N->GetSmoothedNoiseLevel();
		}
	}
	DrawBar(X, Y, BarW, BarH, Noise, NoiseColor(Noise),
		FString::Printf(TEXT("NOISE     %.2f"), Noise));
	Y += BarH + 36.f;

	// Guards
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AStealthGuard> It(World); It; ++It)
		{
			AStealthGuard* G = *It;
			if (!G || !G->Vision) continue;

			const float Det = G->Vision->GetDetectionLevel();
			const EGuardAlertState State = G->Vision->GetState();

			const FLinearColor DetColor = State == EGuardAlertState::Alerted
				? FLinearColor(0.9f, 0.1f, 0.1f)
				: FLinearColor(0.9f, 0.6f, 0.1f);

			const FString Label = FString::Printf(TEXT("%s  [%s]"),
				*G->GetName(), *StateToString(State));

			DrawBar(X, Y, BarW, BarH, Det, DetColor, Label);
			Y += BarH + 28.f;
		}
	}
}
