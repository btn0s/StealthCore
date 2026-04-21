#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StealthNoiseTypes.h"
#include "StealthNoiseEmitterComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNoiseLevelChanged, float, NewNoiseLevel);

/**
 * Put on any actor that makes stealth-relevant noise (player, guards, props).
 * Call EmitNoise for one-shots. On a Character owner, automatically emits footsteps based on velocity
 * (cheap stand-in for anim notifies; replace with notifies once you have them).
 */
UCLASS(ClassGroup=(Stealth), meta=(BlueprintSpawnableComponent))
class STEALTHCORE_API UStealthNoiseEmitterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStealthNoiseEmitterComponent();

	/** Emit a one-shot noise at a world location. */
	UFUNCTION(BlueprintCallable, Category="Stealth|Noise")
	void EmitNoise(float Loudness, EStealthNoiseTag Tag, FVector Location);

	/** Emit at this actor's location. */
	UFUNCTION(BlueprintCallable, Category="Stealth|Noise")
	void EmitNoiseAtSelf(float Loudness, EStealthNoiseTag Tag);

	// --- Automatic footstep emission (Character owners) ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Footsteps")
	bool bAutoFootsteps = true;

	/** Ground speed below which we don't emit footsteps (idle / strafe wobble). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Footsteps", meta=(ClampMin="0.0"))
	float FootstepMinSpeed = 10.f;

	/** Loudness at walk speed (~300 uu/s). Scales linearly with speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Footsteps", meta=(ClampMin="0.0", ClampMax="1.0"))
	float FootstepLoudnessAtWalk = 0.35f;

	/** Loudness at sprint speed (~600 uu/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Footsteps", meta=(ClampMin="0.0", ClampMax="1.0"))
	float FootstepLoudnessAtSprint = 0.85f;

	/** Loudness multiplier while crouched. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Footsteps", meta=(ClampMin="0.0", ClampMax="1.0"))
	float CrouchLoudnessMultiplier = 0.25f;

	/** Seconds between auto footsteps at walk speed. Scales inversely with speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Footsteps", meta=(ClampMin="0.05"))
	float WalkFootstepIntervalSeconds = 0.55f;

	/** Current "noise level" 0-1 for the player HUD, decays smoothly. Not what guards hear — that's per-event. */
	UFUNCTION(BlueprintCallable, Category="Stealth|Noise")
	float GetSmoothedNoiseLevel() const { return SmoothedNoiseLevel; }

	UPROPERTY(BlueprintAssignable, Category="Stealth|Noise")
	FOnNoiseLevelChanged OnNoiseLevelChanged;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	float FootstepAccumulator = 0.f;
	float SmoothedNoiseLevel = 0.f;
};
