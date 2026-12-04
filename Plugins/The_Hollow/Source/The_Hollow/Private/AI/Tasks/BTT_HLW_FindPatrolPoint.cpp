#include "AI/Tasks/BTT_HLW_FindPatrolPoint.h"
#include "AIController.h"
#include "AI/HLW_EnemyBase.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "NavigationSystem.h"

UBTT_HLW_FindPatrolPoint::UBTT_HLW_FindPatrolPoint()
{
	NodeName = TEXT("HLW Find Patrol Point");

	// Restrict the BlackboardKey dropdown in the Behavior Tree to Vector keys only
	BlackboardKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTT_HLW_FindPatrolPoint, BlackboardKey));
}

EBTNodeResult::Type UBTT_HLW_FindPatrolPoint::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!AIController || !BlackboardComp)
	{
		return EBTNodeResult::Failed;
	}

	APawn* ControlledPawn = AIController->GetPawn();
	if (!ControlledPawn)
	{
		return EBTNodeResult::Failed;
	}

	FVector TargetLocation = FVector::ZeroVector;
	bool bFoundLocation = false;

	// 1. Try sorted zone patrol points first
	if (AHLW_EnemyBase* Enemy = Cast<AHLW_EnemyBase>(ControlledPawn))
	{
		bFoundLocation = Enemy->GetNextPatrolPointLocation(TargetLocation);
	}

	// 2. Fallback to random reachable NavMesh point if no zone patrol points exist
	if (!bFoundLocation)
	{
		if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
		{
			FNavLocation RandomNavLocation;
			if (NavSys->GetRandomReachablePointInRadius(ControlledPawn->GetActorLocation(), RandomRoamRadius, RandomNavLocation))
			{
				TargetLocation = RandomNavLocation.Location;
				bFoundLocation = true;
			}
		}
	}

	if (bFoundLocation)
	{
		BlackboardComp->SetValueAsVector(GetSelectedBlackboardKey(), TargetLocation);
		return EBTNodeResult::Succeeded;
	}

	return EBTNodeResult::Failed;
}
