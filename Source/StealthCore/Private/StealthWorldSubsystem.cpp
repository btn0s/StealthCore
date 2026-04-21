#include "StealthWorldSubsystem.h"
#include "StealthLightComponent.h"
#include "StealthHearingComponent.h"

void UStealthWorldSubsystem::RegisterLight(UStealthLightComponent* Light)
{
	if (!Light) return;
	RegisteredLights.AddUnique(Light);
}

void UStealthWorldSubsystem::UnregisterLight(UStealthLightComponent* Light)
{
	if (!Light) return;
	RegisteredLights.RemoveAll([Light](const TWeakObjectPtr<UStealthLightComponent>& Entry)
	{
		return !Entry.IsValid() || Entry.Get() == Light;
	});
}

void UStealthWorldSubsystem::RegisterHearing(UStealthHearingComponent* Listener)
{
	if (!Listener) return;
	RegisteredListeners.AddUnique(Listener);
}

void UStealthWorldSubsystem::UnregisterHearing(UStealthHearingComponent* Listener)
{
	if (!Listener) return;
	RegisteredListeners.RemoveAll([Listener](const TWeakObjectPtr<UStealthHearingComponent>& Entry)
	{
		return !Entry.IsValid() || Entry.Get() == Listener;
	});
}

void UStealthWorldSubsystem::BroadcastNoise(const FStealthNoiseEvent& NoiseEvent)
{
	// Iterate a copy in case listeners Unregister themselves while handling.
	TArray<TWeakObjectPtr<UStealthHearingComponent>> Snapshot = RegisteredListeners;
	for (const TWeakObjectPtr<UStealthHearingComponent>& WeakListener : Snapshot)
	{
		if (UStealthHearingComponent* Listener = WeakListener.Get())
		{
			Listener->OnHear(NoiseEvent);
		}
	}
}
