// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HLW_AdaptiveMemoryComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class THE_HOLLOW_API UHLW_AdaptiveMemoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UHLW_AdaptiveMemoryComponent();

	// --- Alien: Isolation Style Adaptive Memory ---

	// Call when the player enters/exits a locker, desk, or vent (or when spotted near one)
	UFUNCTION(BlueprintCallable, Category = "AI|AdaptiveMemory")
	void RecordPlayerHidingHabit(float Weight = 0.25f);

	// Increments noise alert counter when the Hunter hears the player
	UFUNCTION(BlueprintCallable, Category = "AI|AdaptiveMemory")
	void RecordNoiseAlert();

	// Returns 0.0 (never hides) to 1.0 (frequently hides in lockers/vents)
	UFUNCTION(BlueprintPure, Category = "AI|AdaptiveMemory")
	float GetHidingSpotAffinity() const { return HidingSpotAffinity; }

	// Returns the zone Data Asset where the player has triggered the most alerts/sightings (or nullptr)
	UFUNCTION(BlueprintPure, Category = "AI|AdaptiveMemory")
	UPrimaryDataAsset* GetMostActivePlayerZone() const;

	// Returns true if the player frequently makes noise (sprinting/dropping items)
	UFUNCTION(BlueprintPure, Category = "AI|AdaptiveMemory")
	bool IsPlayerNoisy() const { return NoiseAlertCount >= NoisyPlayerThreshold; }

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	// Number of hearing triggers before the Hunter switches to faster, tighter sweeps
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|AdaptiveMemory")
	int32 NoisyPlayerThreshold = 3;

	// How fast hiding/zone memory decays per minute so the AI adapts if the player changes tactics
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI|AdaptiveMemory")
	float MemoryDecayPerMinute = 0.1f;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void RecordZoneHeat(UPrimaryDataAsset* Zone, float Amount);

private:
	float HidingSpotAffinity = 0.0f;
	int32 NoiseAlertCount = 0;

	// Tracks heat per UPrimaryDataAsset* zone
	UPROPERTY()
	TMap<TObjectPtr<UPrimaryDataAsset>, float> ZoneHeatMap;
};
