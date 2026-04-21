#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StealthNoiseMaskVolume.generated.h"

class UBoxComponent;
class UStealthHearingComponent;

/**
 * Trigger volume that raises the ambient noise floor for every StealthHearingComponent inside it.
 * Place over running generators, showers, rain-soaked courtyards, etc. Gives the player "safe to creep" pockets.
 */
UCLASS()
class STEALTHCORE_API AStealthNoiseMaskVolume : public AActor
{
	GENERATED_BODY()

public:
	AStealthNoiseMaskVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stealth|Mask")
	TObjectPtr<UBoxComponent> Box;

	/** Ambient contribution while a listener is inside this volume. 0.2 masks most crouch-walks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth|Mask", meta=(ClampMin="0.0", ClampMax="1.0"))
	float AmbientContribution = 0.2f;

protected:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UStealthHearingComponent* FindHearing(AActor* Actor) const;
};
