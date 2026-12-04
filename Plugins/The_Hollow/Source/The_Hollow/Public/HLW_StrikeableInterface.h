#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HLW_StrikeableInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UHLW_StrikeableInterface : public UInterface
{
	GENERATED_BODY()
};

class THE_HOLLOW_API IHLW_StrikeableInterface
{
	GENERATED_BODY()

public:
	// BlueprintNativeEvent lets either C++ or Blueprint Player classes implement the 2-hit SOMA logic
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat")
	void OnReceiveEnemyStrike(AActor* Attacker);
};
