#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTT_HLW_ClearInvestigation.generated.h"

UCLASS()
class THE_HOLLOW_API UBTT_HLW_ClearInvestigation : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTT_HLW_ClearInvestigation();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
