#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTT_HLW_FindPatrolPoint.generated.h"

UCLASS()
class THE_HOLLOW_API UBTT_HLW_FindPatrolPoint : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTT_HLW_FindPatrolPoint();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

	// Fallback radius when the enemy's zone has 0 AHLW_PatrolPoint actors
	UPROPERTY(EditAnywhere, Category = "Patrol", meta = (ClampMin = "100.0"))
	float RandomRoamRadius = 1200.0f;
};
