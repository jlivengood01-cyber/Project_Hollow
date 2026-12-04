#include "HLW_Security_Node_Component.h"
#include "HLW_Security_System_Manager.h"
#include "AI/HLW_EnemyBase.h"
#include "Kismet/GameplayStatics.h"


/*		Instructions for Use

How to Set It Up in Blueprints

If Your Door / Camera / Console is a Blueprint:

1. Click Add in the Components panel and add HLW Security Node.
2. Select the component in the list, go to the Details panel on 
the right, scroll down to Events, and click the + button next to:
	• On Zone Alert Triggered (for Doors/Alarms)
	• On System Power Changed (for Doors/Cameras/Consoles)
3. To send a signal (e.g., inside a Camera or Console Blueprint),
drag the HLW Security Node component into the Event Graph and call 
Report Player Spotted or Request Disable System.

*/

UHLW_Security_Node_Component::UHLW_Security_Node_Component()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHLW_Security_Node_Component::BeginPlay()
{
	Super::BeginPlay();

	// Locate the Security Manager in the level
	AActor* FoundActor = UGameplayStatics::GetActorOfClass(GetWorld(), AHLW_Security_System_Manager::StaticClass());
	SecurityManager = Cast<AHLW_Security_System_Manager>(FoundActor);

	if (SecurityManager)
	{
		SecurityManager->OnSecurityAlert.AddDynamic(this, &UHLW_Security_Node_Component::HandleSecurityAlert);
		SecurityManager->OnSecuritySystemStateChanged.AddDynamic(this, &UHLW_Security_Node_Component::HandleSystemStateChanged);

		// Sync initial power state on startup
		OnSystemPowerChanged.Broadcast(SecurityManager->IsSecuritySystemActive());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("%s could not find AHLW_Security_System_Manager in the level!"), *GetOwner()->GetName());
	}

	if (!AssignedZone && bAutoDetectNearestZoneIfNull && !bListenToAllZones)
	{
		TArray<AActor*> AllActors;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActor::StaticClass(), AllActors);

		float ClosestDistSq = FLT_MAX;
		UPrimaryDataAsset* NearestZone = nullptr;
		const FVector MyLoc = GetOwner()->GetActorLocation();

		for (AActor* Actor : AllActors)
		{
			if (Actor == GetOwner()) continue;

			if (UHLW_Security_Node_Component* OtherNode = Actor->FindComponentByClass<UHLW_Security_Node_Component>())
			{
				if (OtherNode->GetAssignedZone())
				{
					const float DistSq = FVector::DistSquared(MyLoc, Actor->GetActorLocation());
					if (DistSq < ClosestDistSq)
					{
						ClosestDistSq = DistSq;
						NearestZone = OtherNode->GetAssignedZone();
					}
				}
			}
		}

		if (NearestZone)
		{
			AssignedZone = NearestZone;
		}
	}
}

void UHLW_Security_Node_Component::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (SecurityManager)
	{
		SecurityManager->OnSecurityAlert.RemoveDynamic(this, &UHLW_Security_Node_Component::HandleSecurityAlert);
		SecurityManager->OnSecuritySystemStateChanged.RemoveDynamic(this, &UHLW_Security_Node_Component::HandleSystemStateChanged);
	}

	Super::EndPlay(EndPlayReason);
}

void UHLW_Security_Node_Component::ReportPlayerSpotted(FVector PlayerLocation)
{
	if (SecurityManager)
	{
		// Automatically passes AssignedZone and GetOwner() as the SourceSensor
		SecurityManager->ReportPlayerSpotted(PlayerLocation, AssignedZone, GetOwner());
	}
}

void UHLW_Security_Node_Component::RequestDisableSystem(float OverrideDuration)
{
	if (SecurityManager)
	{
		SecurityManager->DisableSecuritySystem(OverrideDuration);
	}
}

void UHLW_Security_Node_Component::RequestEnableSystem()
{
	if (SecurityManager)
	{
		SecurityManager->EnableSecuritySystem();
	}
}

void UHLW_Security_Node_Component::SetAssignedZone(UPrimaryDataAsset* NewZone)
{
	AssignedZone = NewZone;

	// If attached to an enemy, refresh its sorted patrol points for the new zone
	if (AHLW_EnemyBase* OwnerEnemy = Cast<AHLW_EnemyBase>(GetOwner()))
	{
		OwnerEnemy->InitializeZonePatrolPoints();
	}
}


bool UHLW_Security_Node_Component::IsSystemActive() const
{
	return SecurityManager ? SecurityManager->IsSecuritySystemActive() : false;
}

void UHLW_Security_Node_Component::HandleSecurityAlert(FVector AlertLocation, UPrimaryDataAsset* AlertZone)
{
	// Filter: Trigger if listening globally, if AlertZone is null (facility-wide), or if zones match
	if (bListenToAllZones || AlertZone == nullptr || AlertZone == AssignedZone)
	{
		OnZoneAlertTriggered.Broadcast(AlertLocation);
	}
}

void UHLW_Security_Node_Component::HandleSystemStateChanged(bool bNewSystemActive)
{
	OnSystemPowerChanged.Broadcast(bNewSystemActive);
}