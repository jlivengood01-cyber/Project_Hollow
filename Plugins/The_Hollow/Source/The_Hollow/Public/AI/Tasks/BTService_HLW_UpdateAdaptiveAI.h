// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_HLW_UpdateAdaptiveAI.generated.h"

/**
 * 
 */
UCLASS()
class THE_HOLLOW_API UBTService_HLW_UpdateAdaptiveAI : public UBTService
{
	GENERATED_BODY()

public:
	UBTService_HLW_UpdateAdaptiveAI();

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FName HidingSpotAffinityKey = TEXT("HidingSpotAffinity");

	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FName AggressiveSweepKey = TEXT("bAggressiveSweep");

	// If true, migrates the Hunter's patrol zone to the player's highest-heat zone when calm
	UPROPERTY(EditAnywhere, Category = "AdaptiveAI")
	bool bMigrateToHottestZone = true;
	
};
