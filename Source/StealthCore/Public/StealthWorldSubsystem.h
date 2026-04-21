#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "StealthNoiseTypes.h"
#include "StealthWorldSubsystem.generated.h"

class UStealthLightComponent;
class UStealthHearingComponent;

/**
 * World subsystem holding registries of stealth-relevant components.
 * - Lights register so StealthTargetComponent can query them for exposure.
 * - Hearing components register so noise emitters can dispatch events to them.
 */
UCLASS()
class STEALTHCORE_API UStealthWorldSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// --- Lights ---
	void RegisterLight(UStealthLightComponent* Light);
	void UnregisterLight(UStealthLightComponent* Light);
	const TArray<TWeakObjectPtr<UStealthLightComponent>>& GetRegisteredLights() const { return RegisteredLights; }

	// --- Hearing ---
	void RegisterHearing(UStealthHearingComponent* Listener);
	void UnregisterHearing(UStealthHearingComponent* Listener);

	/** Dispatch a noise event to every registered hearing component. Listeners decide whether to react. */
	void BroadcastNoise(const FStealthNoiseEvent& NoiseEvent);

private:
	UPROPERTY()
	TArray<TWeakObjectPtr<UStealthLightComponent>> RegisteredLights;

	UPROPERTY()
	TArray<TWeakObjectPtr<UStealthHearingComponent>> RegisteredListeners;
};
