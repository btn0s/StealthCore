#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GuardVisionComponent.h"
#include "StealthNoiseTypes.h"   // FStealthNoiseEvent used in HandleNoiseHeard signature
#include "StealthGuard.generated.h"

class UGuardVisionComponent;
class UStealthHearingComponent;
class UStealthNoiseEmitterComponent;

/**
 * Minimal patrolling guard. Uses default AAIController for MoveToLocation.
 * Reacts to both vision (via UGuardVisionComponent) and sound (via UStealthHearingComponent).
 */
UCLASS()
class STEALTHCORE_API AStealthGuard : public ACharacter
{
	GENERATED_BODY()

public:
	AStealthGuard();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stealth|Guard")
	TObjectPtr<UGuardVisionComponent> Vision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stealth|Guard")
	TObjectPtr<UStealthHearingComponent> Hearing;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stealth|Guard")
	TObjectPtr<UStealthNoiseEmitterComponent> Noise;

	/** Waypoint actors (any AActor, we read its location). Guard cycles through them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Guard")
	TArray<TObjectPtr<AActor>> PatrolPoints;

	/** How close (cm) counts as "arrived at" a waypoint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Guard")
	float ArriveRadius = 150.f;

	/** Seconds the guard pokes around after reaching an investigate location before giving up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Guard")
	float InvestigateLookAroundSeconds = 4.f;

	/** Walk speed multiplier in Investigating state (a bit faster than patrol). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Guard")
	float InvestigateSpeedMultiplier = 1.3f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION()
	void HandleNoiseHeard(FStealthNoiseEvent NoiseEvent, FVector InvestigateLocation);

	UFUNCTION()
	void HandleStateChanged(EGuardAlertState OldState, EGuardAlertState NewState);

	void MoveToCurrentGoal();
	void AdvancePatrol();

	int32 CurrentPatrolIndex = 0;
	FVector CurrentGoal = FVector::ZeroVector;
	bool bHasGoal = false;

	/** World time when we arrived at the investigate location; used to time out the look-around. */
	float InvestigateArriveTime = -1.f;
	FVector InvestigateLocation = FVector::ZeroVector;

	/** Base walk speed captured at BeginPlay so we can restore after modifying. */
	float BaseWalkSpeed = 200.f;
};
