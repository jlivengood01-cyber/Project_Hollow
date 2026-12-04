// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Tasks/BTT_HLW_PerformStrike.h"
#include "AIController.h"
#include "AI/HLW_EnemyBase.h"

UBTT_HLW_PerformStrike::UBTT_HLW_PerformStrike()
{
	NodeName = TEXT("HLW Perform Strike");
}

EBTNodeResult::Type UBTT_HLW_PerformStrike::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController)
	{
		return EBTNodeResult::Failed;
	}

	if (AHLW_EnemyBase* Enemy = Cast<AHLW_EnemyBase>(AIController->GetPawn()))
	{
		Enemy->PerformStrikeAttack();
		return EBTNodeResult::Succeeded;
	}

	return EBTNodeResult::Failed;
}
