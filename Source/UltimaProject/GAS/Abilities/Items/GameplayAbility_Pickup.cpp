// Fill out your copyright notice in the Description page of Project Settings.

// Game includes
#include "GameplayAbility_Pickup.h"

#include "AbilitySystemComponent.h"
#include "UltimaProject/Characters/UPCharacter.h"
#include "UltimaProject/Common/GameplayTags.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Items/Common/Item.h"
#include "UltimaProject/Items/Containers/Components/InventoryContainerComponent.h"

bool FGameplayAbilityTargetData_PickupOperation::NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
{
	Ar << ItemAmount;
	Ar << TargetContainer;

	return true;
}

bool UGameplayAbility_Pickup::CanPerformPickup()
{
	if (!Data.IsValid())
	{
		return false;
	}

	AItem* Item = InteractionTargetData.ItemDataVariation.Item.Get();
	NULLCHECK_RETURN(Item, false);

	if (const UItemDataAsset* StaticData = Item->GetItemStaticData())
	{
		if (!StaticData->bPickable)
		{
			return false;
		}
	}

	// Check the container is accessible
	IStorageInterface* ContainerOwnerInterface = Data.TargetContainer->GetOwnerInterface();
	NULLCHECK_RETURN(ContainerOwnerInterface, false);

	AUPPlayerController* PC = Cast<AUPPlayerController>(GetActorInfo().PlayerController);
	NULLCHECK_RETURN(PC, false);

	if (!Data.TargetContainer->IsAccessible(PC))
	{
		UGameplayHUDWidget::GameLog(PC, TEXT("Not accessible"), false, UP::LogStyle::Warning);

		return false;
	}

	// Distance check
	float Distance = (GetActorInfo().AvatarActor->GetActorLocation() - Item->GetActorLocation()).Length();
	if (Distance > GetInteractionRadius())
	{
		UGameplayHUDWidget::GameLog(PC, TEXT("Too far"), false, UP::LogStyle::Warning);
		return false;
	}
	
	// Visibility check
	UWorld* World = GetWorld();
	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	NULLCHECK_RETURN(AvatarActor, false);
	NULLCHECK_RETURN(World, false);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(GetAvatarActorFromActorInfo());
	Params.AddIgnoredActor(Item);

	FHitResult Result;
	// move trace a bit up to avoid ground collision
	const FVector TraceEnd = Item->GetActorLocation() + FVector(0, 0, 1.f);
	const bool bHasObstacle = World->LineTraceSingleByChannel(
		Result,
		AvatarActor->GetActorLocation(),
		TraceEnd,
		ECC_Visibility,
		Params
	);
	if (bHasObstacle)
	{
		return false;
	}

	// If item itself is a container, do not allow pickup unless its empty
	if (Item->Implements<UStorageInterface>())
	{
		if (UContainerComponent* ContainerComponent = IStorageInterface::Execute_GetContainerComponent(Item, EContainerNamedSlot::MainItemContainer))
		{
			if (!ContainerComponent->IsEmpty())
			{
				UGameplayHUDWidget::GameLog(PC, TEXT("Empty it first!"), false, UP::LogStyle::Warning);

				return false;
			}
		}
	}

	return true;
}

void UGameplayAbility_Pickup::PickupItemInternal()
{
	check(K2_HasAuthority()); // Server only
	
	AUPPlayerController* PC = Cast<AUPPlayerController>(GetCurrentActorInfo()->PlayerController.Get());

	Data.TargetContainer->StoreItem(
		PC,
		InteractionTargetData.ItemDataVariation.Item.Get(),
		Data.ItemAmount
	);

	// Regardless of the result, end the ability
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

void UGameplayAbility_Pickup::OnInteractionFinished()
{
	Super::OnInteractionFinished();

	// Re-validate everything
	if (!CanPerformPickup())
	{
		CancelAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true);
		return;
	}

	PickupItemInternal();

	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

float UGameplayAbility_Pickup::GetInteractionRadius() const
{
	if (UContainerComponent* ContainerComponent = InteractionTargetData.ItemDataVariation.ContainerComponent.Get())
	{
		// TODO
		if (AItem* OwnerItem = Cast<AItem>(ContainerComponent->GetOwnerInterface()))
		{
			if (const  UItemDataAsset* StaticData = OwnerItem->GetItemStaticData())
			{
				return StaticData->InteractionRadius;
			}
		}
	}

	return Super::GetInteractionRadius();
}

UGameplayAbility_Pickup::UGameplayAbility_Pickup()
{
	SetAssetTags(FGameplayTagContainer(TAG_Ability_Container_Pickup));

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::Type::GameplayEvent;
	TriggerData.TriggerTag = TAG_Ability_Container_Pickup;

	AbilityTriggers.Add(TriggerData);
}

void UGameplayAbility_Pickup::PreActivate(const FGameplayAbilitySpecHandle Handle,
                                          const FGameplayAbilityActorInfo* ActorInfo,
                                          const FGameplayAbilityActivationInfo ActivationInfo,
                                          FOnGameplayAbilityEnded::FDelegate* OnGameplayAbilityEndedDelegate,
                                          const FGameplayEventData* TriggerEventData)
{
	Super::PreActivate(Handle, ActorInfo, ActivationInfo, OnGameplayAbilityEndedDelegate, TriggerEventData);

	if (TriggerEventData == nullptr)
	{
		CancelAbility(Handle, ActorInfo, ActivationInfo, true);
		return;
	}

	const FGameplayAbilityTargetData_PickupOperation* PickupData = static_cast<const
		FGameplayAbilityTargetData_PickupOperation*>(TriggerEventData->TargetData.Get(1));

	if (PickupData == nullptr || !PickupData->IsValid())
	{
		CancelAbility(Handle, ActorInfo, ActivationInfo, true);
		return;
	}

	Data = *PickupData;

	if (!CanPerformPickup())
	{
		CancelAbility(Handle, ActorInfo, ActivationInfo, true);
		return;
	}
}

void UGameplayAbility_Pickup::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                              const FGameplayAbilityActorInfo* ActorInfo,
                                              const FGameplayAbilityActivationInfo ActivationInfo,
                                              const FGameplayEventData* TriggerEventData)
{
	NULLCHECK(TriggerEventData);

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UGameplayAbility_Pickup::EndAbility(const FGameplayAbilitySpecHandle Handle,
                                         const FGameplayAbilityActorInfo* ActorInfo,
                                         const FGameplayAbilityActivationInfo ActivationInfo,
                                         bool bReplicateEndAbility,
                                         bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		ASC->AbilityTargetDataSetDelegate(
			GetCurrentAbilitySpecHandle(),
			GetCurrentActivationInfo().GetActivationPredictionKey()
		).RemoveAll(this);
	}
}

bool UGameplayAbility_Pickup::ValidateContextAction(const AUPPlayerController* PC, const struct FItemDataVariation& ItemVariation) const
{
	return ItemVariation.IsWorldItem();
}
