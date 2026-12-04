// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/HLW_AIController.h"
#include "AI/HLW_EnemyBase.h"
#include "AI/HLW_AdaptiveMemoryComponent.h"
#include "HLW_Security_Node_Component.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"

AHLW_AIController::AHLW_AIController()
{
	AIPerceptionComp = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerceptionComp"));
	SetPerceptionComponent(*AIPerceptionComp);

	// --- Sight Configuration ---
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	if (SightConfig)
	{
		SightConfig->SightRadius = 1800.0f;
		SightConfig->LoseSightRadius = 2200.0f;
		SightConfig->PeripheralVisionAngleDegrees = 65.0f;
		SightConfig->SetMaxAge(5.0f);
		SightConfig->DetectionByAffiliation.bDetectEnemies = true;
		SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
		SightConfig->DetectionByAffiliation.bDetectFriendlies = false;

		AIPerceptionComp->ConfigureSense(*SightConfig);
		AIPerceptionComp->SetDominantSense(SightConfig->GetSenseImplementation());
	}

	// --- Hearing Configuration ---
	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	if (HearingConfig)
	{
		HearingConfig->HearingRange = 1400.0f;
		HearingConfig->SetMaxAge(4.0f);
		HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
		HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
		HearingConfig->DetectionByAffiliation.bDetectFriendlies = false;

		AIPerceptionComp->ConfigureSense(*HearingConfig);
	}
}

void AHLW_AIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ControlledEnemy = Cast<AHLW_EnemyBase>(InPawn);

	if (AIPerceptionComp)
	{
		AIPerceptionComp->OnTargetPerceptionUpdated.AddDynamic(this, &AHLW_AIController::HandleTargetPerceptionUpdated);
	}

	if (BehaviorTreeAsset)
	{
		RunBehaviorTree(BehaviorTreeAsset);
	}
}

void AHLW_AIController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Actor || !GetBlackboardComponent())
	{
		return;
	}

	// Ignore other enemies—only react to the Player (using "Player" Actor Tag for clean decoupling)
	if (!Actor->ActorHasTag(TEXT("Player")))
	{
		return;
	}

	// Grab AdaptiveMemoryComponent if this controller has one(Hunter = valid, Lumberer = nullptr)
	UHLW_AdaptiveMemoryComponent* AdaptiveMemory = FindComponentByClass<UHLW_AdaptiveMemoryComponent>();

	if (Stimulus.WasSuccessfullySensed())
	{
		// --- 1. SIGHT TRIGGERED ---
		if (Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
		{
			GetBlackboardComponent()->SetValueAsObject(TargetActorKey, Actor);
			GetBlackboardComponent()->SetValueAsVector(LastKnownLocationKey, Stimulus.StimulusLocation);

			if (ControlledEnemy && ControlledEnemy->GetEnemyState() != EHLW_EnemyState::StunnedCooldown)
			{
				ControlledEnemy->SetEnemyState(EHLW_EnemyState::Chasing);
			}

			// [HOOK 1] Record Zone Heat where the player was spotted
			if (AdaptiveMemory && ControlledEnemy)
			{
				if (UHLW_Security_Node_Component* Node = ControlledEnemy->FindComponentByClass<UHLW_Security_Node_Component>())
				{
					AdaptiveMemory->RecordZoneHeat(Node->GetAssignedZone(), 1.0f);
				}
			}
		}
		// --- 2. HEARING TRIGGERED ---
		else if (Stimulus.Type == UAISense::GetSenseID<UAISense_Hearing>())
		{
			// [HOOK 2] Increment noise counter whenever the player makes an audible sound
			if (AdaptiveMemory)
			{
				AdaptiveMemory->RecordNoiseAlert();
			}

			if (GetBlackboardComponent()->GetValueAsObject(TargetActorKey) == nullptr)
			{
				SetInvestigationLocation(Stimulus.StimulusLocation);
			}
		}
	}
	else
	{
		// --- 3. SIGHT LOST (Player broke line of sight) ---
		if (Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
		{
			GetBlackboardComponent()->ClearValue(TargetActorKey);
			GetBlackboardComponent()->SetValueAsVector(LastKnownLocationKey, Stimulus.StimulusLocation);

			if (ControlledEnemy && ControlledEnemy->GetEnemyState() == EHLW_EnemyState::Chasing)
			{
				ControlledEnemy->SetEnemyState(EHLW_EnemyState::Investigating);
			}

			// [HOOK 3] Check if the player vanished right next to a HidingSpot (locker/desk/vent)
			if (AdaptiveMemory)
			{
				TArray<AActor*> OverlappedActors;
				TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
				ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
				ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));

				UKismetSystemLibrary::SphereOverlapActors(
					GetWorld(),
					Stimulus.StimulusLocation,
					350.0f, // Check within 3.5 meters of where the player disappeared
					ObjectTypes,
					nullptr,
					TArray<AActor*>(),
					OverlappedActors
				);

				for (AActor* Overlapped : OverlappedActors)
				{
					if (Overlapped && Overlapped->ActorHasTag(TEXT("HidingSpot")))
					{
						AdaptiveMemory->RecordPlayerHidingHabit(0.25f);
						break; // Count once per escape
					}
				}
			}
		}
	}
}

void AHLW_AIController::SetInvestigationLocation(FVector Location)
{
	if (GetBlackboardComponent())
	{
		GetBlackboardComponent()->SetValueAsVector(LastKnownLocationKey, Location);
	}

	// [HOOK 4] Add zone heat when a security camera or noise draws the Hunter to this zone
	if (UHLW_AdaptiveMemoryComponent* AdaptiveMemory = FindComponentByClass<UHLW_AdaptiveMemoryComponent>())
	{
		if (ControlledEnemy)
		{
			if (UHLW_Security_Node_Component* Node = ControlledEnemy->FindComponentByClass<UHLW_Security_Node_Component>())
			{
				AdaptiveMemory->RecordZoneHeat(Node->GetAssignedZone(), 0.75f);
			}
		}
	}

	if (ControlledEnemy && ControlledEnemy->GetEnemyState() != EHLW_EnemyState::Chasing && ControlledEnemy->GetEnemyState() != EHLW_EnemyState::StunnedCooldown)
	{
		ControlledEnemy->SetEnemyState(EHLW_EnemyState::Investigating);
	}
}


void AHLW_AIController::ClearInvestigation()
{
	if (GetBlackboardComponent())
	{
		GetBlackboardComponent()->ClearValue(LastKnownLocationKey);
	}

	if (ControlledEnemy && ControlledEnemy->GetEnemyState() == EHLW_EnemyState::Investigating)
	{
		ControlledEnemy->SetEnemyState(EHLW_EnemyState::Patrolling);
	}
}

void AHLW_AIController::SyncEnemyStateToBlackboard(EHLW_EnemyState NewState)
{
	if (GetBlackboardComponent())
	{
		GetBlackboardComponent()->SetValueAsEnum(EnemyStateKey, static_cast<uint8>(NewState));
	}
}



