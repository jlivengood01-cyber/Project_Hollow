// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/HLW_AdaptiveMemoryComponent.h"

// Sets default values for this component's properties
UHLW_AdaptiveMemoryComponent::UHLW_AdaptiveMemoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}

void UHLW_AdaptiveMemoryComponent::RecordPlayerHidingHabit(float Weight)
{
	HidingSpotAffinity = FMath::Clamp(HidingSpotAffinity + Weight, 0.0f, 1.0f);
}

void UHLW_AdaptiveMemoryComponent::RecordNoiseAlert()
{
	NoiseAlertCount++;
}

UPrimaryDataAsset* UHLW_AdaptiveMemoryComponent::GetMostActivePlayerZone() const
{
	UPrimaryDataAsset* HottestZone = nullptr;
	float HighestHeat = 0.5f; // Minimum threshold before biasing patrol zones

	for (const auto& Pair : ZoneHeatMap)
	{
		if (Pair.Key && Pair.Value > HighestHeat)
		{
			HighestHeat = Pair.Value;
			HottestZone = Pair.Key;
		}
	}

	return HottestZone;
}

// Called when the game starts
void UHLW_AdaptiveMemoryComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}

// Called every frame
void UHLW_AdaptiveMemoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UHLW_AdaptiveMemoryComponent::RecordZoneHeat(UPrimaryDataAsset* Zone, float Amount)
{
	if (!Zone)
	{
		return;
	}

	float& CurrentHeat = ZoneHeatMap.FindOrAdd(Zone);
	CurrentHeat += Amount;
}