#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DemoStealthCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStealthTargetComponent;
class UStealthNoiseEmitterComponent;

/**
 * Minimal third-person character used to demo the plugin without any external locomotion dependency.
 * NOT meant to be the final player character in a real project — for that, attach
 * UStealthTargetComponent + UStealthNoiseEmitterComponent to your ALS / GAS / custom character.
 *
 * Uses the legacy axis/action input system for zero-setup; add mappings in Project Settings → Input:
 *   Axis:   MoveForward (W +1, S -1), MoveRight (D +1, A -1), Turn (MouseX 1), LookUp (MouseY -1)
 *   Action: Crouch (LeftShift... pick your bindings), Sprint, Interact, Fire
 */
UCLASS()
class STEALTHCORE_API ADemoStealthCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ADemoStealthCharacter();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Demo")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Demo")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Demo|Stealth")
	TObjectPtr<UStealthTargetComponent> StealthTarget;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Demo|Stealth")
	TObjectPtr<UStealthNoiseEmitterComponent> NoiseEmitter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Demo|Movement")
	float WalkSpeed = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Demo|Movement")
	float SprintSpeed = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Demo|Movement")
	float CrouchSpeed = 150.f;

	/** Range (cm) of the interact trace. Used by E-to-toggle lights. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Demo|Interact")
	float InteractRange = 250.f;

	/** Range (cm) of the fire trace. Used by LMB-to-shoot bulbs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Demo|Interact")
	float FireRange = 5000.f;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void MoveForward(float Value);
	void MoveRight(float Value);

	void StartSprint();
	void StopSprint();
	void ToggleCrouch();

	void DoInteract();
	void DoFire();
};
