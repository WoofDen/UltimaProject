// Fill out your copyright notice in the Description page of Project Settings.

#include "ContextActionHandler_Pickup.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "UltimaProject/Characters/UPCharacter.h"
#include "UltimaProject/Common/GameplayTags.h"
#include "UltimaProject/Framework/UPPlayerController.h"
#include "UltimaProject/GAS/Abilities/Items/GameplayAbility_Pickup.h"
#include "UltimaProject/Items/Containers/Components/InventoryContainerComponent.h"

UContextActionHandler_Pickup::UContextActionHandler_Pickup()
{
	AbilityTag = TAG_Ability_Container_Pickup;
}

FGameplayEventData UContextActionHandler_Pickup::PrepareAbilityTargetData(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	FGameplayEventData Result = Super::PrepareAbilityTargetData(PC, ItemVariation);

	FGameplayAbilityTargetData_PickupOperation* DataPtr = new FGameplayAbilityTargetData_PickupOperation();

	if (AUPCharacter* Character = PC->GetPawn<AUPCharacter>())
	{
		DataPtr->ItemAmount = INT32_MAX;
		
		UContainerComponent* ContainerComponent = Character->GetInventoryComponent();
		DataPtr->TargetContainer = ContainerComponent;
	}

	Result.TargetData.Add(DataPtr);

	return Result;
}
