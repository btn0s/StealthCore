#include "StealthLightComponent.h"
#include "StealthWorldSubsystem.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"

UStealthLightComponent::UStealthLightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FVector UStealthLightComponent::GetLightLocation() const
{
	return GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
}

FVector UStealthLightComponent::GetLightForward() const
{
	return GetOwner() ? GetOwner()->GetActorForwardVector() : FVector::ForwardVector;
}

void UStealthLightComponent::SetActive(bool bNewActive)
{
	bActive = bNewActive;
}

void UStealthLightComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UWorld* World = GetWorld())
	{
		if (UStealthWorldSubsystem* Sub = World->GetSubsystem<UStealthWorldSubsystem>())
		{
			Sub->RegisterLight(this);
		}
	}
}

void UStealthLightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UStealthWorldSubsystem* Sub = World->GetSubsystem<UStealthWorldSubsystem>())
		{
			Sub->UnregisterLight(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}
