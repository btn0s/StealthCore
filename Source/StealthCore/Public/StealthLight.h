#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StealthLight.generated.h"

class UPointLightComponent;
class USpotLightComponent;
class UStealthLightComponent;
class UStaticMeshComponent;
class USceneComponent;

/**
 * A gameplay-integrated light. Wraps a point or spot light, a bulb mesh, and a StealthLightComponent.
 * Supports toggle (light switch) and shoot-out (bullet trace kills the bulb).
 */
UCLASS()
class STEALTHCORE_API AStealthLight : public AActor
{
	GENERATED_BODY()

public:
	AStealthLight();

	/** Set in defaults: true for a spot, false for a point light. Picked up once at BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stealth Light")
	bool bUseSpotLight = false;

	/** Cosmetic bulb mesh (optional, purely visual). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stealth Light")
	TObjectPtr<UStaticMeshComponent> BulbMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stealth Light")
	TObjectPtr<UPointLightComponent> PointLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stealth Light")
	TObjectPtr<USpotLightComponent> SpotLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stealth Light")
	TObjectPtr<UStealthLightComponent> StealthLightComp;

	/** HP for the "shoot out" behavior. <=0 means unshootable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stealth Light")
	float BulbHP = 1.f;

	UFUNCTION(BlueprintCallable, Category="Stealth Light")
	void TurnOn();

	UFUNCTION(BlueprintCallable, Category="Stealth Light")
	void TurnOff();

	UFUNCTION(BlueprintCallable, Category="Stealth Light")
	void Toggle();

	/** Permanently disable (visually and for gameplay). Called from damage path. */
	UFUNCTION(BlueprintCallable, Category="Stealth Light")
	void ShootOut();

	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;

	/** Syncs the visual light's enabled state with our desired state. */
	void ApplyVisualState(bool bOn);
};
