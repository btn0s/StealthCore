#include "StealthTargetComponent.h"
#include "StealthLightComponent.h"
#include "StealthWorldSubsystem.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"
#include "CollisionQueryParams.h"

UStealthTargetComponent::UStealthTargetComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FVector UStealthTargetComponent::GetSampleLocation() const
{
	return GetOwner() ? GetOwner()->GetActorLocation() + SampleOffset : FVector::ZeroVector;
}

void UStealthTargetComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(TimerHandle, this, &UStealthTargetComponent::Recompute, UpdateInterval, true);
	}
}

void UStealthTargetComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void UStealthTargetComponent::Recompute()
{
	UWorld* World = GetWorld();
	if (!World) return;

	UStealthWorldSubsystem* Sub = World->GetSubsystem<UStealthWorldSubsystem>();
	if (!Sub) return;

	const FVector Sample = GetSampleLocation();
	float Total = AmbientExposure;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(StealthLightLOS), false, GetOwner());
	Params.AddIgnoredActor(GetOwner());

	for (const TWeakObjectPtr<UStealthLightComponent>& WeakLight : Sub->GetRegisteredLights())
	{
		UStealthLightComponent* Light = WeakLight.Get();
		if (!Light || !Light->IsActive()) continue;

		const FVector LightLoc = Light->GetLightLocation();
		const float Dist = FVector::Dist(LightLoc, Sample);
		if (Dist > Light->StealthRadius) continue;

		// Quadratic falloff (brighter near center).
		const float T = FMath::Clamp(Dist / FMath::Max(Light->StealthRadius, KINDA_SMALL_NUMBER), 0.f, 1.f);
		const float Atten = (1.f - T) * (1.f - T);

		// Spot cone gate.
		if (Light->bIsSpot)
		{
			const FVector ToSample = (Sample - LightLoc).GetSafeNormal();
			const float CosAngle = FVector::DotProduct(ToSample, Light->GetLightForward());
			const float ConeCos = FMath::Cos(FMath::DegreesToRadians(Light->SpotConeHalfAngleDeg));
			if (CosAngle < ConeCos) continue;
		}

		// Line-of-sight occlusion.
		FHitResult Hit;
		const bool bBlocked = World->LineTraceSingleByChannel(Hit, LightLoc, Sample, ECC_Visibility, Params);
		if (bBlocked && Hit.GetActor() != GetOwner())
		{
			if (bDebugDraw) DrawDebugLine(World, LightLoc, Hit.ImpactPoint, FColor::Red, false, UpdateInterval * 1.1f, 0, 0.5f);
			continue;
		}

		const float Contribution = Light->StealthIntensity * Atten;
		Total += Contribution;

		if (bDebugDraw) DrawDebugLine(World, LightLoc, Sample, FColor::Yellow, false, UpdateInterval * 1.1f, 0, 0.5f);
	}

	// Crouch reduces silhouette (ACharacter exposes bIsCrouched).
	if (const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner()))
	{
		if (OwnerChar->bIsCrouched)
		{
			Total *= CrouchExposureMultiplier;
		}
	}

	const float NewExposure = FMath::Clamp(Total, 0.f, 1.f);
	if (!FMath::IsNearlyEqual(NewExposure, CurrentExposure, 0.001f))
	{
		CurrentExposure = NewExposure;
		OnExposureChanged.Broadcast(CurrentExposure);
	}
}
