#include "StealthHearingComponent.h"
#include "StealthWorldSubsystem.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"

UStealthHearingComponent::UStealthHearingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UStealthHearingComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UWorld* World = GetWorld())
	{
		if (UStealthWorldSubsystem* Sub = World->GetSubsystem<UStealthWorldSubsystem>())
		{
			Sub->RegisterHearing(this);
		}
	}
}

void UStealthHearingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UStealthWorldSubsystem* Sub = World->GetSubsystem<UStealthWorldSubsystem>())
		{
			Sub->UnregisterHearing(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void UStealthHearingComponent::AddAmbientNoiseContribution(float Contribution)
{
	AmbientContributions.Add(Contribution);
}

void UStealthHearingComponent::RemoveAmbientNoiseContribution(float Contribution)
{
	// Remove one matching entry; use a small tolerance for float match.
	const int32 Idx = AmbientContributions.IndexOfByPredicate([Contribution](float V)
	{
		return FMath::IsNearlyEqual(V, Contribution, 0.0001f);
	});
	if (Idx != INDEX_NONE)
	{
		AmbientContributions.RemoveAt(Idx);
	}
}

float UStealthHearingComponent::GetAmbientNoiseFloor() const
{
	float Max = 0.f;
	for (float V : AmbientContributions)
	{
		Max = FMath::Max(Max, V);
	}
	return Max;
}

void UStealthHearingComponent::OnHear(const FStealthNoiseEvent& NoiseEvent)
{
	AActor* Owner = GetOwner();
	if (!Owner) return;

	// Self-filter.
	if (bIgnoreSelfInstigatedNoises && NoiseEvent.Instigator.IsValid() && NoiseEvent.Instigator.Get() == Owner)
	{
		return;
	}

	// Threshold: louder than base threshold + current ambient floor.
	const float EffectiveThreshold = FMath::Clamp(BaseHearingThreshold + GetAmbientNoiseFloor(), 0.f, 1.f);
	if (NoiseEvent.Loudness < EffectiveThreshold) return;

	// Straight-line early reject.
	const FVector ListenerLoc = Owner->GetActorLocation();
	const float StraightDist = FVector::Dist(ListenerLoc, NoiseEvent.Location);
	if (StraightDist > StraightLineRejectDistance) return;

	// Navmesh path length (this is the core "sound goes around corners, not through walls" trick).
	UWorld* World = GetWorld();
	if (!World) return;

	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetNavigationSystem(World);
	if (!NavSys)
	{
		// Degrade gracefully: no nav → use straight distance. At least you won't silently fail.
		const float MaxRange = MaxNavPathLengthAtFullLoudness * NoiseEvent.Loudness;
		if (StraightDist > MaxRange) return;
		OnNoiseHeard.Broadcast(NoiseEvent, NoiseEvent.Location);
		return;
	}

	UNavigationPath* Path = NavSys->FindPathToLocationSynchronously(World, NoiseEvent.Location, ListenerLoc);
	if (!Path || !Path->IsValid() || Path->IsPartial())
	{
		// No path = no sound path. (Partial = couldn't reach target; treat as unheard.)
		return;
	}

	const float PathLen = Path->GetPathLength();
	const float MaxRange = MaxNavPathLengthAtFullLoudness * NoiseEvent.Loudness;
	if (PathLen > MaxRange) return;

	// Heard. The "investigate location" is the noise origin; some games jitter this to simulate imprecise localization.
	OnNoiseHeard.Broadcast(NoiseEvent, NoiseEvent.Location);
}
