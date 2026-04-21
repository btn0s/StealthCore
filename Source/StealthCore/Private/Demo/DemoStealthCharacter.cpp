#include "Demo/DemoStealthCharacter.h"
#include "StealthTargetComponent.h"
#include "StealthNoiseEmitterComponent.h"
#include "StealthLight.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

ADemoStealthCharacter::ADemoStealthCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	bUseControllerRotationYaw = false;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 300.f;
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->SocketOffset = FVector(0.f, 40.f, 60.f);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);

	StealthTarget = CreateDefaultSubobject<UStealthTargetComponent>(TEXT("StealthTarget"));
	NoiseEmitter  = CreateDefaultSubobject<UStealthNoiseEmitterComponent>(TEXT("NoiseEmitter"));

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bOrientRotationToMovement = true;
		Move->RotationRate = FRotator(0.f, 540.f, 0.f);
		Move->MaxWalkSpeed = WalkSpeed;
		Move->MaxWalkSpeedCrouched = CrouchSpeed;
		Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	}

	GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
}

void ADemoStealthCharacter::BeginPlay()
{
	Super::BeginPlay();
}

void ADemoStealthCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (!PlayerInputComponent) return;

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ADemoStealthCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"),   this, &ADemoStealthCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"),        this, &APawn::AddControllerYawInput);
	PlayerInputComponent->BindAxis(TEXT("LookUp"),      this, &APawn::AddControllerPitchInput);

	PlayerInputComponent->BindAction(TEXT("Sprint"),   IE_Pressed,  this, &ADemoStealthCharacter::StartSprint);
	PlayerInputComponent->BindAction(TEXT("Sprint"),   IE_Released, this, &ADemoStealthCharacter::StopSprint);
	PlayerInputComponent->BindAction(TEXT("Crouch"),   IE_Pressed,  this, &ADemoStealthCharacter::ToggleCrouch);
	PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed,  this, &ADemoStealthCharacter::DoInteract);
	PlayerInputComponent->BindAction(TEXT("Fire"),     IE_Pressed,  this, &ADemoStealthCharacter::DoFire);
}

void ADemoStealthCharacter::MoveForward(float Value)
{
	if (FMath::IsNearlyZero(Value) || !Controller) return;
	const FRotator YawRot(0, Controller->GetControlRotation().Yaw, 0);
	const FVector Dir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	AddMovementInput(Dir, Value);
}

void ADemoStealthCharacter::MoveRight(float Value)
{
	if (FMath::IsNearlyZero(Value) || !Controller) return;
	const FRotator YawRot(0, Controller->GetControlRotation().Yaw, 0);
	const FVector Dir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
	AddMovementInput(Dir, Value);
}

void ADemoStealthCharacter::StartSprint()
{
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		if (bIsCrouched) UnCrouch();
		Move->MaxWalkSpeed = SprintSpeed;
	}
}

void ADemoStealthCharacter::StopSprint()
{
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = WalkSpeed;
	}
}

void ADemoStealthCharacter::ToggleCrouch()
{
	if (bIsCrouched) UnCrouch();
	else Crouch();
}

void ADemoStealthCharacter::DoInteract()
{
	UWorld* World = GetWorld();
	if (!World || !Camera) return;

	const FVector Start = Camera->GetComponentLocation();
	const FVector End   = Start + Camera->GetForwardVector() * InteractRange;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DemoInteract), false, this);
	Params.AddIgnoredActor(this);
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (AStealthLight* Light = Cast<AStealthLight>(Hit.GetActor()))
		{
			Light->Toggle();
			if (NoiseEmitter) NoiseEmitter->EmitNoiseAtSelf(0.25f, EStealthNoiseTag::Generic);
		}
	}
}

void ADemoStealthCharacter::DoFire()
{
	UWorld* World = GetWorld();
	if (!World || !Camera) return;

	const FVector Start = Camera->GetComponentLocation();
	const FVector End   = Start + Camera->GetForwardVector() * FireRange;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DemoFire), false, this);
	Params.AddIgnoredActor(this);
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		// Deal damage so AStealthLight::TakeDamage can decrement BulbHP.
		if (AActor* Target = Hit.GetActor())
		{
			UGameplayStatics::ApplyDamage(Target, 1.f, GetController(), this, nullptr);
		}
	}

	// Gunshot noise even if we hit nothing. This is the big one — designed to be louder than hearing range
	// at short distances so guards around a corner will react.
	if (NoiseEmitter) NoiseEmitter->EmitNoiseAtSelf(1.f, EStealthNoiseTag::Gunshot);

#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	DrawDebugLine(World, Start, End, FColor::Red, false, 0.3f, 0, 1.f);
#endif
}
