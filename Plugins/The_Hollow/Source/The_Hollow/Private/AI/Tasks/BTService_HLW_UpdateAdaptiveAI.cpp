// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Tasks/BTService_HLW_UpdateAdaptiveAI.h"
#include "AIController.h"
#include "HLW_AdaptiveMemoryComponent.h"
#include "HLW_Security_Node_Component.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTService_HLW_UpdateAdaptiveAI::UBTService_HLW_UpdateAdaptiveAI()
{
	NodeName = TEXT("HLW Update Adaptive AI");
	Interval = 1.0f; // Runs once per second—plenty fast with zero performance overhead
	RandomDeviation = 0.2f;
}

void UBTService_HLW_UpdateAdaptiveAI::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!AIController || !BlackboardComp)
	{
		return;
	}

	UHLW_AdaptiveMemoryComponent* AdaptiveMemory = AIController->FindComponentByClass<UHLW_AdaptiveMemoryComponent>();
	if (!AdaptiveMemory)
	{
		return;
	}

	// 1. Sync HidingSpotAffinity & bAggressiveSweep to Blackboard
	BlackboardComp->SetValueAsFloat(HidingSpotAffinityKey, AdaptiveMemory->GetHidingSpotAffinity());
	BlackboardComp->SetValueAsBool(AggressiveSweepKey, AdaptiveMemory->IsPlayerNoisy());

	// 2. Dynamically shift patrol zone to the player's most active room when not actively chasing
	if (bMigrateToHottestZone && BlackboardComp->GetValueAsObject(TEXT("TargetActor")) == nullptr)
	{
		if (UPrimaryDataAsset* HottestZone = AdaptiveMemory->GetMostActivePlayerZone())
		{
			if (APawn* ControlledPawn = AIController->GetPawn())
			{
				if (UHLW_Security_Node_Component* SecurityNode = ControlledPawn->FindComponentByClass<UHLW_Security_Node_Component>())
				{
					if (SecurityNode->GetAssignedZone() != HottestZone)
					{
						// Automatically re-sorts AHLW_PatrolPoint actors for the new zone!
						SecurityNode->SetAssignedZone(HottestZone);
					}
				}
			}
		}
	}
}