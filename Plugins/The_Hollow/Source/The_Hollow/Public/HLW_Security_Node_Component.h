#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "HLW_Security_Node_Component.generated.h"

class AHLW_Security_System_Manager;

// Local delegates fired ONLY when this node's zone matches (or global alert)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNodeZoneAlertSignature, FVector, AlertLocation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNodeSystemPowerChangedSignature, bool, bIsActive);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class THE_HOLLOW_API UHLW_Security_Node_Component : public UActorComponent
{
	GENERATED_BODY()

public:
	UHLW_Security_Node_Component();

	// --- Local Events (Doors, Cameras, & Consoles bind to these) ---

	UPROPERTY(BlueprintAssignable, Category = "Security|Events")
	FOnNodeZoneAlertSignature OnZoneAlertTriggered;

	UPROPERTY(BlueprintAssignable, Category = "Security|Events")
	FOnNodeSystemPowerChangedSignature OnSystemPowerChanged;

	// Outgoing Actions (Cameras & Consoles call these) 

	// Called by Cameras / AI when spotting the player; automatically passes this node's AssignedZone
	UFUNCTION(BlueprintCallable, Category = "Security")
	void ReportPlayerSpotted(FVector PlayerLocation);

	// Called by Consoles / Switches to disable the security system
	UFUNCTION(BlueprintCallable, Category = "Security")
	void RequestDisableSystem(float OverrideDuration = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Security")
	void RequestEnableSystem();

	// Allows Spawn Closets or triggers to assign/switch this node's zone at runtime
	UFUNCTION(BlueprintCallable, Category = "Security")
	void SetAssignedZone(UPrimaryDataAsset* NewZone);

	// Getters 

	UFUNCTION(BlueprintPure, Category = "Security")
	UPrimaryDataAsset* GetAssignedZone() const { return AssignedZone; }

	UFUNCTION(BlueprintPure, Category = "Security")
	bool IsSystemActive() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// Set per instance in the level viewport to assign this Door/Camera/Console to a room/zone
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Security")
	TObjectPtr<UPrimaryDataAsset> AssignedZone;

	// If true and AssignedZone is null on BeginPlay, finds the nearest SecurityNode in the level and copies its zone
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Security")
	bool bAutoDetectNearestZoneIfNull = true;


	// If true, this node reacts to alerts from ANY zone (useful for master alarm lights or central consoles)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Security")
	bool bListenToAllZones = false;

private:
	UPROPERTY()
	TObjectPtr<AHLW_Security_System_Manager> SecurityManager;

	UFUNCTION()
	void HandleSecurityAlert(FVector AlertLocation, UPrimaryDataAsset* AlertZone);

	UFUNCTION()
	void HandleSystemStateChanged(bool bNewSystemActive);
};
