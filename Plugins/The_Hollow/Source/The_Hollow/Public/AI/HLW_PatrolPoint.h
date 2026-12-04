#pragma once

#include "CoreMinimal.h"
#include "Engine/TargetPoint.h"
#include "Engine/DataAsset.h"
#include "HLW_PatrolPoint.generated.h"

UCLASS()
class THE_HOLLOW_API AHLW_PatrolPoint : public ATargetPoint
{
	GENERATED_BODY()

public:
	// Designers pick the exact same Zone Data Asset used by Cameras/Doors
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Patrol")
	TObjectPtr<UPrimaryDataAsset> AssignedZone;

	// Order in the patrol loop (1, 2, 3, ... X)
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Patrol", meta = (ClampMin = "1"))
	int32 PatrolIndex = 1;
};
