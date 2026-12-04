#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HLW_StrikeableInterface.h"
#include "HLW_PatrolPoint.h"
#include "HLW_EnemyBase.generated.h"

class UHLW_Security_Node_Component;
class UAnimMontage;

UENUM(BlueprintType)
enum class EHLW_EnemyState : uint8
{
	Idle,
	Patrolling,
	Investigating,
	Chasing,
	Attacking,
	StunnedCooldown
};

UCLASS()
class THE_HOLLOW_API AHLW_EnemyBase : public ACharacter
{
	GENERATED_BODY()

public:
	AHLW_EnemyBase();

	// Movement & State

	UFUNCTION(BlueprintCallable, Category = "Enemy|AI")
	void SetEnemyState(EHLW_EnemyState NewState);

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	EHLW_EnemyState GetEnemyState() const { return CurrentState; }

	// Called by AI Controller / Behavior Tree or AnimNotify to execute the SOMA-style strike
	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void PerformStrikeAttack();

	// Called via AnimNotify at the exact frame the enemy's hand/weapon connects
	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void EvaluateStrikeHit();

	// Gathers all AHLW_PatrolPoint actors matching SecurityNode->GetAssignedZone() and sorts them 1..X
	UFUNCTION(BlueprintCallable, Category = "Enemy|Patrol")
	void InitializeZonePatrolPoints();

	// Returns the next sorted patrol point (or false if this zone has no patrol points -> fallback to random roam)
	UFUNCTION(BlueprintCallable, Category = "Enemy|Patrol")
	bool GetNextPatrolPointLocation(FVector& OutLocation);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Security")
	TObjectPtr<UHLW_Security_Node_Component> SecurityNode;

	// Movement Speeds

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Movement")
	float PatrolSpeed = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Movement")
	float InvestigateSpeed = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Movement")
	float ChaseSpeed = 450.0f;

	// Strike / Attack Settings

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
	float AttackRange = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
	float StrikeRadius = 75.0f;

	// Brief pause after a non-lethal 1st hit so the enemy doesn't immediately land a 2nd hit
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
	float PostStrikeCooldown = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
	TObjectPtr<UAnimMontage> AttackMontage;

	// Blueprint hooks for audio, VFX, screen shake, or AI Blackboard updates
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|AI")
	void OnEnemyStateChanged(EHLW_EnemyState NewState, EHLW_EnemyState OldState);

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|AI")
	void OnSecurityAlertReceived(FVector AlertLocation);

	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Combat")
	void OnStrikeLanded(AActor* HitPlayer);

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Enemy|Patrol")
	bool bPingPongPatrol = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Patrol")
	TArray<TObjectPtr<AHLW_PatrolPoint>> SortedZonePatrolPoints;

private:
	UPROPERTY(VisibleAnywhere, Category = "Enemy|AI")
	EHLW_EnemyState CurrentState = EHLW_EnemyState::Patrolling;

	FTimerHandle PostStrikeTimerHandle;

	UFUNCTION()
	void HandleSecurityZoneAlert(FVector AlertLocation);

	void EndPostStrikeCooldown();

	int32 CurrentPatrolIndex = 0;
	int32 PatrolDirection = 1;
};
