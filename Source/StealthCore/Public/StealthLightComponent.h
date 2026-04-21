#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StealthLightComponent.generated.h"

/**
 * Attach to any actor that should count as a light source for stealth gameplay.
 * Note: this is decoupled from the visual ULightComponent so you can tune gameplay independently.
 */
UCLASS(ClassGroup=(Stealth), meta=(BlueprintSpawnableComponent))
class STEALTHCORE_API UStealthLightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStealthLightComponent();

	/** 0-1 contribution weight for the light meter. Typically 0.3-0.8; reserve 1.0 for direct spotlights on the player. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth", meta=(ClampMin="0.0", ClampMax="1.0"))
	float StealthIntensity = 0.6f;

	/** Centimeters. Player outside this radius contributes nothing regardless of visual falloff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth", meta=(ClampMin="0.0"))
	float StealthRadius = 800.f;

	/** If true, we also require the sample point to be within the spot cone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth")
	bool bIsSpot = false;

	/** Half-angle of the spot cone in degrees (ignored unless bIsSpot). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth", meta=(EditCondition="bIsSpot", ClampMin="1.0", ClampMax="89.0"))
	float SpotConeHalfAngleDeg = 30.f;

	/** Master kill-switch: false means this light is ignored entirely by gameplay even when active. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth")
	bool bContributesToDetection = true;

	/** Runtime active state. TurnOff() / TurnOn() / ShootOut() flip this. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stealth")
	bool bActive = true;

	/** World-space origin used for distance + trace. Defaults to owner location; override for weird setups. */
	UFUNCTION(BlueprintCallable, Category="Stealth")
	FVector GetLightLocation() const;

	/** Forward vector for spot cone (owner's X by default). */
	UFUNCTION(BlueprintCallable, Category="Stealth")
	FVector GetLightForward() const;

	UFUNCTION(BlueprintCallable, Category="Stealth")
	void SetActive(bool bNewActive);

	UFUNCTION(BlueprintCallable, Category="Stealth")
	bool IsActive() const { return bActive && bContributesToDetection; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
