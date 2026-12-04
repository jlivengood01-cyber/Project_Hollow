#include "AI/Tasks/BTT_HLW_ClearInvestigation.h"
#include "AI/HLW_AIController.h"

UBTT_HLW_ClearInvestigation::UBTT_HLW_ClearInvestigation()
{
	NodeName = TEXT("HLW Clear Investigation");
}

EBTNodeResult::Type UBTT_HLW_ClearInvestigation::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AHLW_AIController* HLWController = Cast<AHLW_AIController>(OwnerComp.GetAIOwner()))
	{
		HLWController->ClearInvestigation();
		return EBTNodeResult::Succeeded;
	}

	return EBTNodeResult::Failed;
}
