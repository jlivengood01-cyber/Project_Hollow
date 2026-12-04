// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/EQC_HLW_LastKnownLocation.h"
#include "EnvironmentQuery/EnvQueryTypes.h"
#include "EnvironmentQuery/Items/EnvQueryItemType_Point.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"

void UEnvQueryContext_HLW_LastKnownLocation::ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const
{
	UObject* QuerierObject = QueryInstance.Owner.Get();
	APawn* QuerierPawn = Cast<APawn>(QuerierObject);
	if (!QuerierPawn)
	{
		return;
	}

	if (AAIController* AIController = Cast<AAIController>(QuerierPawn->GetController()))
	{
		if (UBlackboardComponent* BlackboardComp = AIController->GetBlackboardComponent())
		{
			const FVector LastKnownLoc = BlackboardComp->GetValueAsVector(TEXT("LastKnownLocation"));
			UEnvQueryItemType_Point::SetContextHelper(ContextData, LastKnownLoc);
		}
	}
}
