#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StealthNoiseTypes.h"
#include "StealthHearingComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNoiseHeard, FStealthNoiseEvent, NoiseEvent, FVector, InvestigateLocation);

/**
 * Put on AI characters that react to sound. Registers with UStealthWorldSubsystem; noise emitters dispatch
 * events here, we decide whether the AI actually heard it (distance, navmesh path length, threshold).
 */
UCLASS(ClassGroup=(Stealth), meta=(BlueprintSpawnableComponent))
class STEALTHCORE_API UStealthHearingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStealthHearingComponent();

	/** Minimum loudness this listener notices under zero ambient noise. 0.1 = good hearing, 0.3 = distracted. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Hearing", meta=(ClampMin="0.0", ClampMax="1.0"))
	float BaseHearingThreshold = 0.15f;

	/** Cheap fast-reject. Straight-line distance beyond this: never heard, no nav query. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Hearing", meta=(ClampMin="100.0"))
	float StraightLineRejectDistance = 4000.f;

	/** Maximum navmesh path length at full loudness (1.0). Scales linearly with loudness. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Hearing", meta=(ClampMin="100.0"))
	float MaxNavPathLengthAtFullLoudness = 3500.f;

	/** If true, ignore noises whose instigator is our own owner (no self-hearing). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Hearing")
	bool bIgnoreSelfInstigatedNoises = true;

	UPROPERTY(BlueprintAssignable, Category="Stealth|Hearing")
	FOnNoiseHeard OnNoiseHeard;

	/** Called by the subsystem for every broadcast noise. */
	void OnHear(const FStealthNoiseEvent& NoiseEvent);

	// --- Noise mask volumes raise this floor while the listener is inside them ---

	/** Mask volumes call this on Enter. */
	UFUNCTION(BlueprintCallable, Category="Stealth|Hearing")
	void AddAmbientNoiseContribution(float Contribution);

	/** Mask volumes call this on Exit. */
	UFUNCTION(BlueprintCallable, Category="Stealth|Hearing")
	void RemoveAmbientNoiseContribution(float Contribution);

	/** Current total ambient floor (max of active contributions). Raises the effective threshold. */
	UFUNCTION(BlueprintCallable, Category="Stealth|Hearing")
	float GetAmbientNoiseFloor() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Active ambient noise contributions (one entry per overlapping volume). Floor = max. */
	TArray<float> AmbientContributions;
};
