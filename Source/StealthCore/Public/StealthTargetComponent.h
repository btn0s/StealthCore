#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"   // FTimerHandle
#include "StealthTargetComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnExposureChanged, float, NewExposure);

/**
 * Player-side component that computes a 0-1 exposure value by sampling nearby StealthLightComponents.
 * Updates on a timer (not every frame) and broadcasts OnExposureChanged when the value changes.
 */
UCLASS(ClassGroup=(Stealth), meta=(BlueprintSpawnableComponent))
class STEALTHCORE_API UStealthTargetComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStealthTargetComponent();

	/** Seconds between recomputes. 0.1 = 10 Hz, plenty for AI. Lower if the meter feels laggy. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth", meta=(ClampMin="0.01", ClampMax="1.0"))
	float UpdateInterval = 0.1f;

	/** Sample point offset from owner location (chest height-ish by default). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth")
	FVector SampleOffset = FVector(0.f, 0.f, 40.f);

	/** Minimum exposure; stand-in for starlight / ambient fill so you're never completely invisible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth", meta=(ClampMin="0.0", ClampMax="1.0"))
	float AmbientExposure = 0.08f;

	/** Additional multiplier when crouched (smaller silhouette). 1.0 = no bonus, 0.5 = half. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth", meta=(ClampMin="0.1", ClampMax="1.0"))
	float CrouchExposureMultiplier = 0.7f;

	/** If true, draws debug lines for each light contributing this frame. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Debug")
	bool bDebugDraw = false;

	UPROPERTY(BlueprintAssignable, Category="Stealth")
	FOnExposureChanged OnExposureChanged;

	/** Latest exposure 0-1. */
	UFUNCTION(BlueprintCallable, Category="Stealth")
	float GetExposure() const { return CurrentExposure; }

	/** World-space sample point (owner loc + SampleOffset). */
	UFUNCTION(BlueprintCallable, Category="Stealth")
	FVector GetSampleLocation() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void Recompute();

	float CurrentExposure = 0.f;
	FTimerHandle TimerHandle;
};
