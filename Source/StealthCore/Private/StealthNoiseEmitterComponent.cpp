#include "StealthNoiseEmitterComponent.h"
#include "StealthWorldSubsystem.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

UStealthNoiseEmitterComponent::UStealthNoiseEmitterComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f; // 20 Hz is plenty for the smoothed meter + footstep timer.
}

void UStealthNoiseEmitterComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UStealthNoiseEmitterComponent::EmitNoise(float Loudness, EStealthNoiseTag Tag, FVector Location)
{
	UWorld* World = GetWorld();
	if (!World) return;

	FStealthNoiseEvent Event;
	Event.Location = Location;
	Event.Loudness = FMath::Clamp(Loudness, 0.f, 1.f);
	Event.Tag = Tag;
	Event.Instigator = GetOwner();
	Event.TimeSeconds = World->GetTimeSeconds();

	if (UStealthWorldSubsystem* Sub = World->GetSubsystem<UStealthWorldSubsystem>())
	{
		Sub->BroadcastNoise(Event);
	}

	// Feed the smoothed meter with this one-shot so the HUD spikes.
	SmoothedNoiseLevel = FMath::Max(SmoothedNoiseLevel, Event.Loudness);
	OnNoiseLevelChanged.Broadcast(SmoothedNoiseLevel);
}

void UStealthNoiseEmitterComponent::EmitNoiseAtSelf(float Loudness, EStealthNoiseTag Tag)
{
	const FVector Loc = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	EmitNoise(Loudness, Tag, Loc);
}

void UStealthNoiseEmitterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Decay the smoothed meter.
	if (SmoothedNoiseLevel > 0.f)
	{
		const float DecayPerSec = 1.5f; // tune: full bar drops to zero in ~0.66s.
		const float Old = SmoothedNoiseLevel;
		SmoothedNoiseLevel = FMath::Max(0.f, SmoothedNoiseLevel - DecayPerSec * DeltaTime);
		if (!FMath::IsNearlyEqual(Old, SmoothedNoiseLevel, 0.005f))
		{
			OnNoiseLevelChanged.Broadcast(SmoothedNoiseLevel);
		}
	}

	// Auto footsteps (Character owners only).
	if (!bAutoFootsteps) return;
	ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	if (!OwnerChar) return;
	UCharacterMovementComponent* Move = OwnerChar->GetCharacterMovement();
	if (!Move || !Move->IsMovingOnGround()) return;

	const float Speed = Move->Velocity.Size2D();
	if (Speed < FootstepMinSpeed) return;

	// Footstep cadence: faster when moving faster. Baseline at 300 uu/s (walk).
	const float CadenceScale = FMath::Clamp(Speed / 300.f, 0.4f, 2.5f);
	const float Interval = WalkFootstepIntervalSeconds / CadenceScale;

	FootstepAccumulator += DeltaTime;
	if (FootstepAccumulator >= Interval)
	{
		FootstepAccumulator = 0.f;

		// Loudness: lerp walk -> sprint by (speed - 300)/(600 - 300).
		const float T = FMath::Clamp((Speed - 300.f) / 300.f, 0.f, 1.f);
		float Loudness = FMath::Lerp(FootstepLoudnessAtWalk, FootstepLoudnessAtSprint, T);
		if (OwnerChar->bIsCrouched)
		{
			Loudness *= CrouchLoudnessMultiplier;
		}

		// Emit at feet, roughly.
		const FVector Foot = OwnerChar->GetActorLocation() - FVector(0, 0, OwnerChar->GetDefaultHalfHeight());
		EmitNoise(Loudness, EStealthNoiseTag::Footstep, Foot);
	}
}
