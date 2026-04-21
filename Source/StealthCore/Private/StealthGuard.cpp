#include "StealthGuard.h"
#include "GuardVisionComponent.h"
#include "StealthHearingComponent.h"
#include "StealthNoiseEmitterComponent.h"
#include "AIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

AStealthGuard::AStealthGuard()
{
	PrimaryActorTick.bCanEverTick = true;

	Vision  = CreateDefaultSubobject<UGuardVisionComponent>(TEXT("Vision"));
	Hearing = CreateDefaultSubobject<UStealthHearingComponent>(TEXT("Hearing"));
	Noise   = CreateDefaultSubobject<UStealthNoiseEmitterComponent>(TEXT("Noise"));

	// Auto-possess with default AAIController so MoveToLocation works.
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();

	// Slow default walk — patrolling, not chasing.
	GetCharacterMovement()->MaxWalkSpeed = 200.f;
}

void AStealthGuard::BeginPlay()
{
	Super::BeginPlay();

	BaseWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;

	if (Vision)
	{
		Vision->OnStateChanged.AddDynamic(this, &AStealthGuard::HandleStateChanged);
	}
	if (Hearing)
	{
		Hearing->OnNoiseHeard.AddDynamic(this, &AStealthGuard::HandleNoiseHeard);
	}

	// Start patrolling if we have points.
	if (PatrolPoints.Num() > 0 && PatrolPoints[0])
	{
		CurrentGoal = PatrolPoints[0]->GetActorLocation();
		bHasGoal = true;
		MoveToCurrentGoal();
	}
}

void AStealthGuard::HandleStateChanged(EGuardAlertState OldState, EGuardAlertState NewState)
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move) return;

	switch (NewState)
	{
	case EGuardAlertState::Patrol:
		Move->MaxWalkSpeed = BaseWalkSpeed;
		// Resume patrol from current index.
		if (PatrolPoints.IsValidIndex(CurrentPatrolIndex) && PatrolPoints[CurrentPatrolIndex])
		{
			CurrentGoal = PatrolPoints[CurrentPatrolIndex]->GetActorLocation();
			bHasGoal = true;
			MoveToCurrentGoal();
		}
		break;

	case EGuardAlertState::Suspicious:
		// Stop, face player direction.
		if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
		bHasGoal = false;
		break;

	case EGuardAlertState::Investigating:
		Move->MaxWalkSpeed = BaseWalkSpeed * InvestigateSpeedMultiplier;
		CurrentGoal = InvestigateLocation;
		bHasGoal = true;
		MoveToCurrentGoal();
		InvestigateArriveTime = -1.f; // set once we arrive
		break;

	case EGuardAlertState::Alerted:
		if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
		bHasGoal = false;
		UE_LOG(LogTemp, Warning, TEXT("[Guard %s] ALERTED"), *GetName());
		break;
	}
}

void AStealthGuard::HandleNoiseHeard(FStealthNoiseEvent NoiseEvent, FVector InInvestigateLocation)
{
	if (!Vision) return;

	// Don't let sound interrupt Alerted (you already know where they are).
	if (Vision->GetState() == EGuardAlertState::Alerted) return;

	InvestigateLocation = InInvestigateLocation;
	Vision->ForceState(EGuardAlertState::Investigating);
}

void AStealthGuard::MoveToCurrentGoal()
{
	if (!bHasGoal) return;
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->MoveToLocation(CurrentGoal, ArriveRadius, /*bStopOnOverlap*/true);
	}
}

void AStealthGuard::AdvancePatrol()
{
	if (PatrolPoints.Num() == 0) return;
	CurrentPatrolIndex = (CurrentPatrolIndex + 1) % PatrolPoints.Num();
	if (PatrolPoints[CurrentPatrolIndex])
	{
		CurrentGoal = PatrolPoints[CurrentPatrolIndex]->GetActorLocation();
		bHasGoal = true;
		MoveToCurrentGoal();
	}
}

void AStealthGuard::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Vision) return;

	const FVector Loc = GetActorLocation();

	switch (Vision->GetState())
	{
	case EGuardAlertState::Patrol:
	{
		if (bHasGoal && FVector::DistXY(Loc, CurrentGoal) <= ArriveRadius)
		{
			AdvancePatrol();
		}
		break;
	}

	case EGuardAlertState::Investigating:
	{
		// Arrived: start timer; look around for N seconds, then drop back to Patrol.
		if (bHasGoal && FVector::DistXY(Loc, CurrentGoal) <= ArriveRadius)
		{
			if (InvestigateArriveTime < 0.f)
			{
				InvestigateArriveTime = GetWorld()->GetTimeSeconds();
				if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
			}
			// Look around: rotate over time.
			const float Phase = (GetWorld()->GetTimeSeconds() - InvestigateArriveTime) * 90.f; // deg/sec
			const float Yaw  = FMath::Sin(FMath::DegreesToRadians(Phase)) * 60.f;               // +/-60 deg swing
			FRotator New = GetActorRotation();
			New.Yaw += Yaw * DeltaTime;
			SetActorRotation(New);

			if (GetWorld()->GetTimeSeconds() - InvestigateArriveTime >= InvestigateLookAroundSeconds)
			{
				Vision->ForceState(EGuardAlertState::Patrol);
			}
		}
		break;
	}

	case EGuardAlertState::Suspicious:
	case EGuardAlertState::Alerted:
	{
		// Face player (crude but readable).
		if (APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			const FRotator Look = UKismetMathLibrary::FindLookAtRotation(Loc, Player->GetActorLocation());
			FRotator New = GetActorRotation();
			New.Yaw = FMath::FInterpTo(New.Yaw, Look.Yaw, DeltaTime, 5.f);
			SetActorRotation(New);
		}
		break;
	}
	}
}
