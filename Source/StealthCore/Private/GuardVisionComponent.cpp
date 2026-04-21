#include "GuardVisionComponent.h"
#include "StealthTargetComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

UGuardVisionComponent::UGuardVisionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f; // 20 Hz is plenty for vision.
}

FVector UGuardVisionComponent::GetEyeLocation() const
{
	return GetOwner() ? GetOwner()->GetActorLocation() + EyeOffset : FVector::ZeroVector;
}

FVector UGuardVisionComponent::GetEyeForward() const
{
	return GetOwner() ? GetOwner()->GetActorForwardVector() : FVector::ForwardVector;
}

float UGuardVisionComponent::GetPlayerExposure(AActor* PlayerActor) const
{
	if (!PlayerActor) return 0.f;
	if (const UStealthTargetComponent* Target = PlayerActor->FindComponentByClass<UStealthTargetComponent>())
	{
		return Target->GetExposure();
	}
	// No target component = fully exposed (conservative for AI).
	return 1.f;
}

void UGuardVisionComponent::SetState(EGuardAlertState NewState)
{
	if (NewState == State) return;
	const EGuardAlertState Old = State;
	State = NewState;
	OnStateChanged.Broadcast(Old, NewState);
}

void UGuardVisionComponent::ForceState(EGuardAlertState NewState)
{
	// Investigating is only entered externally (from sound); don't let vision-tick override it instantly.
	SetState(NewState);
}

void UGuardVisionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UWorld* World = GetWorld();
	if (!World) return;

	APawn* Player = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!Player) return;

	const float Exposure = GetPlayerExposure(Player);
	const float EffectiveRange = FMath::Lerp(MinSightRange, MaxSightRange, Exposure);

	const FVector Eye = GetEyeLocation();
	const FVector PlayerLoc = Player->GetActorLocation();
	const FVector ToPlayer = PlayerLoc - Eye;
	const float Dist = ToPlayer.Size();

	bool bVisible = false;
	if (Dist <= EffectiveRange && Dist > KINDA_SMALL_NUMBER)
	{
		const float Cos = FVector::DotProduct(ToPlayer / Dist, GetEyeForward());
		const float ConeCos = FMath::Cos(FMath::DegreesToRadians(SightConeHalfAngleDeg));
		if (Cos >= ConeCos)
		{
			// LOS.
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(GuardLOS), false, GetOwner());
			Params.AddIgnoredActor(GetOwner());
			const bool bBlocked = World->LineTraceSingleByChannel(Hit, Eye, PlayerLoc, ECC_Visibility, Params);
			bVisible = !bBlocked || (Hit.GetActor() == Player);
		}
	}
	bPlayerVisibleLastTick = bVisible;

	// Update detection level.
	if (bVisible)
	{
		// Close + fully lit = fast spot. Far + dark = slow.
		const float ProximityFactor = FMath::Clamp(1.f - (Dist / FMath::Max(EffectiveRange, 1.f)), 0.1f, 1.f);
		const float ExposureFactor = FMath::Max(Exposure, 0.1f);
		const float Rate = DetectionRateBase * ProximityFactor * ExposureFactor;
		DetectionLevel = FMath::Clamp(DetectionLevel + Rate * DeltaTime, 0.f, 1.f);
	}
	else
	{
		DetectionLevel = FMath::Clamp(DetectionLevel - DetectionDecayRate * DeltaTime, 0.f, 1.f);
	}

	// Vision-driven state transitions. Do NOT clobber Investigating (driven by sound); the guard class manages that.
	if (State != EGuardAlertState::Investigating)
	{
		if (DetectionLevel >= 1.f)
		{
			SetState(EGuardAlertState::Alerted);
		}
		else if (DetectionLevel >= SuspiciousThreshold)
		{
			SetState(EGuardAlertState::Suspicious);
		}
		else if (State == EGuardAlertState::Suspicious || State == EGuardAlertState::Alerted)
		{
			// Only drop back to Patrol once detection has fully decayed.
			if (DetectionLevel <= 0.01f)
			{
				SetState(EGuardAlertState::Patrol);
			}
		}
	}
}
