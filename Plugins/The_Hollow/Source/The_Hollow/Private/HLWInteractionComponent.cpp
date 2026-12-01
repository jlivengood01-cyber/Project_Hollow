// Fill out your copyright notice in the Description page of Project Settings.


#include "HLWInteractionComponent.h"
#include "HLWInteractableInterface.h"
#include "GameFramework/Pawn.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

UHLWInteractionComponent::UHLWInteractionComponent()
{
    // Disable unnecessary per-frame updates
    PrimaryComponentTick.bCanEverTick = false;
}

void UHLWInteractionComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UHLWInteractionComponent::CheckForInteractable()
{
    // Clear the previous interaction target
    CurrentInteractable.Reset();

    // Get the player who owns this component
    APawn* OwnerPawn = Cast<APawn>(GetOwner());

    if (!OwnerPawn || !GetWorld())
    {
        return;
    }

    // Find the player's camera
    UCameraComponent* Camera =
        OwnerPawn->FindComponentByClass<UCameraComponent>();

    if (!Camera)
    {
        return;
    }

    // Calculate the start and end of the interaction trace
    FVector Start = Camera->GetComponentLocation();
    FVector End = Start +
        Camera->GetForwardVector() * InteractionDistance;

    FHitResult Hit;

    // Prevent the trace from hitting the player
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(OwnerPawn);

    // Trace forward using the Visibility collision channel
    bool bHit = GetWorld()->LineTraceSingleByChannel(
        Hit,
        Start,
        End,
        ECC_Visibility,
        Params
    );

    if (!bHit || !IsValid(Hit.GetActor()))
    {
        return;
    }

    AActor* HitActor = Hit.GetActor();

    // Check whether the object implements our interaction interface
    if (!HitActor->GetClass()->ImplementsInterface(
        UHLWInteractableInterface::StaticClass()))
    {
        return;
    }

    // Verify that the object is currently available for interaction
    if (IHLWInteractableInterface::Execute_CanInteract(HitActor))
    {
        CurrentInteractable = HitActor;
    }
}

void UHLWInteractionComponent::TryInteract()
{
    // Refresh detection to prevent interacting with an old target
    CheckForInteractable();

    // Verify that the detected object still exists
    if (!CurrentInteractable.IsValid())
    {
        return;
    }

    AActor* InteractableActor = CurrentInteractable.Get();

    // Log the interaction for development testing
    UE_LOG(LogTemp, Log, TEXT("Interacting with: %s"),
        *InteractableActor->GetName());

    // Execute the object's interaction behavior
    IHLWInteractableInterface::Execute_Interact(
        InteractableActor,
        GetOwner()
    );

    // Clear the target after interaction
    CurrentInteractable.Reset();
}

