#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class AActor;

#include "StealthNoiseTypes.generated.h"

/** Lightweight tag for categorizing noise events. Extend freely. */
UENUM(BlueprintType)
enum class EStealthNoiseTag : uint8
{
	Footstep      UMETA(DisplayName="Footstep"),
	Door          UMETA(DisplayName="Door"),
	Bottle        UMETA(DisplayName="Bottle / distraction"),
	Gunshot       UMETA(DisplayName="Gunshot"),
	Melee         UMETA(DisplayName="Melee"),
	Generic       UMETA(DisplayName="Generic"),
};

/** A one-shot noise. Loudness is dimensionless; compare against hearing thresholds. */
USTRUCT(BlueprintType)
struct STEALTHCORE_API FStealthNoiseEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	float Loudness = 0.f;

	UPROPERTY(BlueprintReadOnly)
	EStealthNoiseTag Tag = EStealthNoiseTag::Generic;

	/** Actor that caused the noise (may be null). Useful so guards don't investigate their own footsteps. */
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<AActor> Instigator = nullptr;

	/** World time when the noise was emitted. */
	UPROPERTY(BlueprintReadOnly)
	float TimeSeconds = 0.f;
};
