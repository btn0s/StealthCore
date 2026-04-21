#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "StealthHUD.generated.h"

/**
 * Minimal Canvas-based debug HUD. The most important tool for tuning the prototype.
 * Shows:
 *  - Exposure bar (player StealthTargetComponent::GetExposure)
 *  - Noise bar   (player StealthNoiseEmitterComponent::GetSmoothedNoiseLevel)
 *  - Per-guard state + detection level
 */
UCLASS()
class STEALTHCORE_API AStealthHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Toggle the HUD on/off. Defaults to true. Bind to a key if you want. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|HUD")
	bool bShowDebug = true;

protected:
	void DrawBar(float X, float Y, float Width, float Height, float FillFraction, FLinearColor FillColor, const FString& Label);
};
