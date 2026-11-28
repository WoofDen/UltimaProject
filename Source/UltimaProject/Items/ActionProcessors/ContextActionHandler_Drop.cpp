// Fill out your copyright notice in the Description page of Project Settings.

#include "ContextActionHandler_Drop.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "UltimaProject/Common/GameplayTags.h"
#include "UltimaProject/GAS/Abilities/Items/GameplayAbility_Drop.h"

UContextActionHandler_Drop::UContextActionHandler_Drop()
{
	AbilityTag = TAG_Ability_Container_Drop;
}

FGameplayEventData UContextActionHandler_Drop::PrepareAbilityTargetData(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	FGameplayEventData Result = Super::PrepareAbilityTargetData(PC, ItemVariation);

	FGameplayAbilityTargetData_DropOperation* DropDataPtr = new FGameplayAbilityTargetData_DropOperation();
	DropDataPtr->ItemAmount = INT32_MAX;

	Result.TargetData.Add(DropDataPtr);

	return Result;
}
