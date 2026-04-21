#include "StealthNoiseMaskVolume.h"
#include "StealthHearingComponent.h"
#include "Components/BoxComponent.h"

AStealthNoiseMaskVolume::AStealthNoiseMaskVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetBoxExtent(FVector(400.f, 400.f, 200.f));
	Box->SetCollisionProfileName(TEXT("OverlapAll"));
	Box->SetGenerateOverlapEvents(true);

	Box->OnComponentBeginOverlap.AddDynamic(this, &AStealthNoiseMaskVolume::HandleBeginOverlap);
	Box->OnComponentEndOverlap.AddDynamic(this, &AStealthNoiseMaskVolume::HandleEndOverlap);
}

UStealthHearingComponent* AStealthNoiseMaskVolume::FindHearing(AActor* Actor) const
{
	if (!Actor) return nullptr;
	return Actor->FindComponentByClass<UStealthHearingComponent>();
}

void AStealthNoiseMaskVolume::HandleBeginOverlap(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (UStealthHearingComponent* H = FindHearing(OtherActor))
	{
		H->AddAmbientNoiseContribution(AmbientContribution);
	}
}

void AStealthNoiseMaskVolume::HandleEndOverlap(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32)
{
	if (UStealthHearingComponent* H = FindHearing(OtherActor))
	{
		H->RemoveAmbientNoiseContribution(AmbientContribution);
	}
}
