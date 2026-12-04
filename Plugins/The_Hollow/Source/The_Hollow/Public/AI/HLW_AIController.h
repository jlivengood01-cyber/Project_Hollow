#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "HLW_AIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;
class UBehaviorTree;
class AHLW_EnemyBase;

UCLASS()
class THE_HOLLOW_API AHLW_AIController : public AAIController
{
	GENERATED_BODY()

public:
	AHLW_AIController();

	// Called by AHLW_EnemyBase when a security camera alerts this enemy's zone
	UFUNCTION(BlueprintCallable, Category = "AI|Perception")
	void SetInvestigationLocation(FVector Location);

	// Clears target/investigation keys so the Behavior Tree returns to Patrol
	UFUNCTION(BlueprintCallable, Category = "AI|Perception")
	void ClearInvestigation();

	// Syncs C++ EHLW_EnemyState to the Blackboard Enum key
	UFUNCTION(BlueprintCallable, Category = "AI|Blackboard")
	void SyncEnemyStateToBlackboard(EHLW_EnemyState NewState);

	// --- Alien: Isolation Style Adaptive Memory ---

	// Returns 0.0 (never hides) to 1.0 (frequently hides in lockers/vents)
	UFUNCTION(BlueprintPure, Category = "AI|AdaptiveMemory")
	float GetHidingSpotAffinity() const { return HidingSpotAffinity; }

	// Returns true if the player frequently makes noise (sprinting/dropping items)
	UFUNCTION(BlueprintPure, Category = "AI|AdaptiveMemory")
	bool IsPlayerNoisy() const { return NoiseAlertCount >= NoisyPlayerThreshold; }

protected:
	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UAIPerceptionComponent> AIPerceptionComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	// Assign your Behavior Tree asset in the Blueprint child of this AIController
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	// --- Blackboard Key Names (Must match your Blackboard asset exactly) ---

	UPROPERTY(EditDefaultsOnly, Category = "AI|Blackboard")
	FName TargetActorKey = TEXT("TargetActor");

	UPROPERTY(EditDefaultsOnly, Category = "AI|Blackboard")
	FName LastKnownLocationKey = TEXT("LastKnownLocation");

	UPROPERTY(EditDefaultsOnly, Category = "AI|Blackboard")
	FName EnemyStateKey = TEXT("EnemyState");

	// Number of hearing triggers before the Hunter switches to faster, tighter sweeps
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|AdaptiveMemory")
	int32 NoisyPlayerThreshold = 3;

	// How fast hiding/zone memory decays per minute so the AI adapts if the player changes tactics
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|AdaptiveMemory")
	float MemoryDecayPerMinute = 0.1f;

private:
	UPROPERTY()
	TObjectPtr<AHLW_EnemyBase> ControlledEnemy;

	UFUNCTION()
	void HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	float HidingSpotAffinity = 0.0f;
	int32 NoiseAlertCount = 0;

	// Tracks heat per UPrimaryDataAsset* zone
	UPROPERTY()
	TMap<TObjectPtr<UPrimaryDataAsset>, float> ZoneHeatMap;

	void RecordZoneHeat(UPrimaryDataAsset* Zone, float Amount);
};
