#include "StealthLight.h"
#include "StealthLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"

AStealthLight::AStealthLight()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BulbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BulbMesh"));
	BulbMesh->SetupAttachment(Root);
	BulbMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BulbMesh->SetCollisionResponseToAllChannels(ECR_Block);
	BulbMesh->SetGenerateOverlapEvents(false);

	PointLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PointLight"));
	PointLight->SetupAttachment(Root);
	PointLight->SetIntensity(5000.f);
	PointLight->SetAttenuationRadius(800.f);

	SpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("SpotLight"));
	SpotLight->SetupAttachment(Root);
	SpotLight->SetIntensity(8000.f);
	SpotLight->SetAttenuationRadius(1000.f);
	SpotLight->SetInnerConeAngle(20.f);
	SpotLight->SetOuterConeAngle(35.f);
	SpotLight->SetVisibility(false); // default off; toggled in BeginPlay based on bUseSpotLight

	StealthLightComp = CreateDefaultSubobject<UStealthLightComponent>(TEXT("StealthLightComp"));

	// Enable damage so bullet traces that do damage can shoot out the bulb.
	// The actual "can be hit" is handled by the bulb mesh's collision.
}

void AStealthLight::BeginPlay()
{
	Super::BeginPlay();

	// Resolve which visual light to use.
	if (PointLight) PointLight->SetVisibility(!bUseSpotLight);
	if (SpotLight) SpotLight->SetVisibility(bUseSpotLight);

	// Tell the stealth component about spot vs point cone so its math matches visuals.
	if (StealthLightComp)
	{
		StealthLightComp->bIsSpot = bUseSpotLight;
		if (bUseSpotLight && SpotLight)
		{
			StealthLightComp->SpotConeHalfAngleDeg = SpotLight->OuterConeAngle;
		}
	}

	ApplyVisualState(StealthLightComp ? StealthLightComp->bActive : true);
}

void AStealthLight::ApplyVisualState(bool bOn)
{
	if (PointLight) PointLight->SetVisibility(bOn && !bUseSpotLight);
	if (SpotLight) SpotLight->SetVisibility(bOn && bUseSpotLight);
}

void AStealthLight::TurnOn()
{
	if (StealthLightComp) StealthLightComp->SetActive(true);
	ApplyVisualState(true);
}

void AStealthLight::TurnOff()
{
	if (StealthLightComp) StealthLightComp->SetActive(false);
	ApplyVisualState(false);
}

void AStealthLight::Toggle()
{
	const bool bCurrent = StealthLightComp ? StealthLightComp->bActive : true;
	if (bCurrent) TurnOff();
	else TurnOn();
}

void AStealthLight::ShootOut()
{
	// Distinct from TurnOff: also make it permanently un-togglable for the session.
	if (StealthLightComp)
	{
		StealthLightComp->SetActive(false);
		StealthLightComp->bContributesToDetection = false;
	}
	ApplyVisualState(false);
	if (BulbMesh)
	{
		BulbMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

float AStealthLight::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (BulbHP > 0.f)
	{
		BulbHP -= DamageAmount;
		if (BulbHP <= 0.f)
		{
			ShootOut();
		}
	}
	return Applied;
}
