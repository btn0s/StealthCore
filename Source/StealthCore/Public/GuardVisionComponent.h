#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GuardVisionComponent.generated.h"

class UStealthTargetComponent;

UENUM(BlueprintType)
enum class EGuardAlertState : uint8
{
	Patrol        UMETA(DisplayName="Patrol"),
	Suspicious    UMETA(DisplayName="Suspicious"),   // detection rising but not sure yet
	Investigating UMETA(DisplayName="Investigating"), // driven by sound, a point to check
	Alerted       UMETA(DisplayName="Alerted"),      // detection maxed, knows where player is
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGuardStateChanged, EGuardAlertState, OldState, EGuardAlertState, NewState);

/**
 * Vision cone + distance + LOS + exposure-weighted detection.
 * Maintains a 0-1 DetectionLevel that rises while the player is visible and decays otherwise.
 */
UCLASS(ClassGroup=(Stealth), meta=(BlueprintSpawnableComponent))
class STEALTHCORE_API UGuardVisionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGuardVisionComponent();

	/** Eye offset from owner location (head height roughly). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Vision")
	FVector EyeOffset = FVector(0.f, 0.f, 80.f);

	/** Half-angle of the sight cone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Vision", meta=(ClampMin="5.0", ClampMax="89.0"))
	float SightConeHalfAngleDeg = 45.f;

	/** Sight range when player exposure = 0. How far you can spot a shadow-hugger. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Vision", meta=(ClampMin="100.0"))
	float MinSightRange = 300.f;

	/** Sight range when player exposure = 1.0 (fully lit). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Vision", meta=(ClampMin="100.0"))
	float MaxSightRange = 2500.f;

	/** Detection rate per second at point-blank, fully lit. Lower = more forgiving. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Vision", meta=(ClampMin="0.0"))
	float DetectionRateBase = 1.2f;

	/** Decay rate per second when not visible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Vision", meta=(ClampMin="0.0"))
	float DetectionDecayRate = 0.5f;

	/** Threshold to transition into Suspicious. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Vision", meta=(ClampMin="0.0", ClampMax="1.0"))
	float SuspiciousThreshold = 0.3f;

	UPROPERTY(BlueprintAssignable, Category="Stealth|Vision")
	FOnGuardStateChanged OnStateChanged;

	UFUNCTION(BlueprintCallable, Category="Stealth|Vision")
	float GetDetectionLevel() const { return DetectionLevel; }

	UFUNCTION(BlueprintCallable, Category="Stealth|Vision")
	EGuardAlertState GetState() const { return State; }

	UFUNCTION(BlueprintCallable, Category="Stealth|Vision")
	bool IsPlayerCurrentlyVisible() const { return bPlayerVisibleLastTick; }

	/** Called by the guard when it wants to externally force a state (e.g., from sound -> Investigating). */
	UFUNCTION(BlueprintCallable, Category="Stealth|Vision")
	void ForceState(EGuardAlertState NewState);

	UFUNCTION(BlueprintCallable, Category="Stealth|Vision")
	FVector GetEyeLocation() const;

	UFUNCTION(BlueprintCallable, Category="Stealth|Vision")
	FVector GetEyeForward() const;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Returns the player's exposure 0-1, or 0 if no target component found. */
	float GetPlayerExposure(AActor* PlayerActor) const;

	float DetectionLevel = 0.f;
	EGuardAlertState State = EGuardAlertState::Patrol;
	bool bPlayerVisibleLastTick = false;

	void SetState(EGuardAlertState NewState);
};
