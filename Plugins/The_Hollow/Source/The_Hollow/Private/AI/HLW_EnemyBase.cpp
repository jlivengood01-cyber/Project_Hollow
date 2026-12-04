#include "AI/HLW_EnemyBase.h"
#include "AI/HLW_AIController.h"
#include "HLW_Security_Node_Component.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "AI/HLW_PatrolPoint.h"
#include "Animation/AnimInstance.h"

AHLW_EnemyBase::AHLW_EnemyBase()
{
	PrimaryActorTick.bCanEverTick = false;

	SecurityNode = CreateDefaultSubobject<UHLW_Security_Node_Component>(TEXT("SecurityNode"));

	// Smooth rotation toward movement direction (great for AI pathfinding)
	bUseControllerRotationYaw = false;
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->bOrientRotationToMovement = true;
		GetCharacterMovement()->RotationRate = FRotator(0.0f, 360.0f, 0.0f);
		GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed;
	}
}

void AHLW_EnemyBase::BeginPlay()
{
	Super::BeginPlay();

	// Apply initial movement speed
	SetEnemyState(CurrentState);

	if (SecurityNode)
	{
		SecurityNode->OnZoneAlertTriggered.AddDynamic(this, &AHLW_EnemyBase::HandleSecurityZoneAlert);
	}
}

void AHLW_EnemyBase::SetEnemyState(EHLW_EnemyState NewState)
{
	if (CurrentState == NewState)
	{
		return;
	}

	EHLW_EnemyState OldState = CurrentState;
	CurrentState = NewState;

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		switch (CurrentState)
		{
		case EHLW_EnemyState::Idle:
		case EHLW_EnemyState::Attacking:
		case EHLW_EnemyState::StunnedCooldown:
			MoveComp->MaxWalkSpeed = 0.0f;
			break;
		case EHLW_EnemyState::Patrolling:
			MoveComp->MaxWalkSpeed = PatrolSpeed;
			break;
		case EHLW_EnemyState::Investigating:
			MoveComp->MaxWalkSpeed = InvestigateSpeed;
			break;
		case EHLW_EnemyState::Chasing:
			MoveComp->MaxWalkSpeed = ChaseSpeed;
			break;
		}
	}

	OnEnemyStateChanged(NewState, OldState);
}

void AHLW_EnemyBase::PerformStrikeAttack()
{
	if (CurrentState == EHLW_EnemyState::Attacking || CurrentState == EHLW_EnemyState::StunnedCooldown)
	{
		return;
	}

	SetEnemyState(EHLW_EnemyState::Attacking);

	if (AttackMontage && GetMesh())
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Play(AttackMontage);
		}
	}
	else
	{
		// Fallback if no montage is assigned yet so you can still test hit detection
		EvaluateStrikeHit();
	}
}

void AHLW_EnemyBase::EvaluateStrikeHit()
{
	FVector Start = GetActorLocation();
	FVector End = Start + (GetActorForwardVector() * AttackRange);

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);

	FHitResult HitResult;
	bool bHit = UKismetSystemLibrary::SphereTraceSingle(
		GetWorld(),
		Start,
		End,
		StrikeRadius,
		UEngineTypes::ConvertToTraceType(ECC_Pawn),
		false,
		ActorsToIgnore,
		EDrawDebugTrace::ForDuration, // Change to EDrawDebugTrace::None once tuned
		HitResult,
		true
	);

	if (bHit && HitResult.GetActor())
	{
		AActor* HitActor = HitResult.GetActor();

		// Only trigger the strike + cooldown if the hit actor actually implements the interface
		if (HitActor->GetClass()->ImplementsInterface(UHLW_StrikeableInterface::StaticClass()))
		{
			IHLW_StrikeableInterface::Execute_OnReceiveEnemyStrike(HitActor, this);
			OnStrikeLanded(HitActor);

			SetEnemyState(EHLW_EnemyState::StunnedCooldown);
			GetWorldTimerManager().SetTimer(
				PostStrikeTimerHandle,
				this,
				&AHLW_EnemyBase::EndPostStrikeCooldown,
				PostStrikeCooldown,
				false
			);
			return;
		}
	}


	// Missed the swing—resume chasing
	SetEnemyState(EHLW_EnemyState::Chasing);
}

void AHLW_EnemyBase::InitializeZonePatrolPoints()
{
	SortedZonePatrolPoints.Empty();
	CurrentPatrolIndex = 0;
	PatrolDirection = 1;

	if (!SecurityNode)
	{
		return;
	}

	UPrimaryDataAsset* MyZone = SecurityNode->GetAssignedZone();
	if (!MyZone)
	{
		return; // No zone assigned -> GetNextPatrolPointLocation returns false -> random NavMesh roam
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AHLW_PatrolPoint::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		if (AHLW_PatrolPoint* Point = Cast<AHLW_PatrolPoint>(Actor))
		{
			if (Point->AssignedZone == MyZone)
			{
				SortedZonePatrolPoints.Add(Point);
			}
		}
	}

	// Sort ascending by PatrolIndex (1 -> 2 -> 3 -> ... -> X)
	SortedZonePatrolPoints.Sort([](const AHLW_PatrolPoint& A, const AHLW_PatrolPoint& B)
		{
			return A.PatrolIndex < B.PatrolIndex;
		});
}

bool AHLW_EnemyBase::GetNextPatrolPointLocation(FVector& OutLocation)
{
	if (SortedZonePatrolPoints.Num() == 0)
	{
		return false;
	}

	CurrentPatrolIndex = FMath::Clamp(CurrentPatrolIndex, 0, SortedZonePatrolPoints.Num() - 1);

	if (AHLW_PatrolPoint* Target = SortedZonePatrolPoints[CurrentPatrolIndex])
	{
		OutLocation = Target->GetActorLocation();
	}
	else
	{
		return false;
	}

	// Advance 1 -> 2 -> ... -> X
	if (SortedZonePatrolPoints.Num() > 1)
	{
		if (bPingPongPatrol)
		{
			CurrentPatrolIndex += PatrolDirection;
			if (CurrentPatrolIndex >= SortedZonePatrolPoints.Num())
			{
				CurrentPatrolIndex = SortedZonePatrolPoints.Num() - 2;
				PatrolDirection = -1;
			}
			else if (CurrentPatrolIndex < 0)
			{
				CurrentPatrolIndex = 1;
				PatrolDirection = 1;
			}
		}
		else
		{
			CurrentPatrolIndex = (CurrentPatrolIndex + 1) % SortedZonePatrolPoints.Num();
		}
	}

	return true;
}


// Add #include "HLW_AIController.h" at the top of HLW_EnemyBase.cpp
void AHLW_EnemyBase::HandleSecurityZoneAlert(FVector AlertLocation)
{
	if (AHLW_AIController* AIController = Cast<AHLW_AIController>(GetController()))
	{
		AIController->SetInvestigationLocation(AlertLocation);
	}

	OnSecurityAlertReceived(AlertLocation);
}

void AHLW_EnemyBase::EndPostStrikeCooldown()
{
	if (AHLW_AIController* AIController = Cast<AHLW_AIController>(GetController()))
	{
		AIController->SetInvestigationLocation(GetActorLocation());
	}
	else
	{
		SetEnemyState(EHLW_EnemyState::Investigating);
	}
}