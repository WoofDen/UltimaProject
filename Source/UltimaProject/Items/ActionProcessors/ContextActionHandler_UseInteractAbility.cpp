// Fill out your copyright notice in the Description page of Project Settings.

#include "ContextActionHandler_UseInteractAbility.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Framework/UPPlayerController.h"
#include "UltimaProject/GAS/UPAbilitySystemComponent.h"
#include "UltimaProject/GAS/Abilities/Items/GameplayAbility_Interaction.h"

bool UContextActionHandler_UseInteractAbility::HandleAction(AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	if (!IsAvailable(PC, ItemVariation))
	{
		return false;
	}

	UUPAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent();
	NULLCHECK_RETURN(ASC, false);

	FGameplayEventData EventData = PrepareAbilityTargetData(PC, ItemVariation);

	return ASC->HandleGameplayEvent(AbilityTag, &EventData) > 0;
}

bool UContextActionHandler_UseInteractAbility::IsAvailable(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	UAbilitySystemComponent* ASC = PC->GetAbilitySystemComponent();
	NULLCHECK_RETURN(ASC, false);

	TArray<FGameplayAbilitySpec*> MatchingGameplayAbilities;

	ASC->GetActivatableGameplayAbilitySpecsByAllMatchingTags(FGameplayTagContainer(AbilityTag), MatchingGameplayAbilities, true);

	if (MatchingGameplayAbilities.IsEmpty())
	{
		return false;
	}

	const FGameplayAbilitySpec* AbilitySpec = MatchingGameplayAbilities[0];
	NULLCHECK_RETURN(AbilitySpec, false);

	UGameplayAbility_Interaction* Ability = Cast<UGameplayAbility_Interaction>(AbilitySpec->GetPrimaryInstance());
	NULLCHECK_RETURN(Ability, false);

	if (!Ability->ValidateContextAction(PC, ItemVariation))
	{
		return false;
	}

	return true;
}

FGameplayEventData UContextActionHandler_UseInteractAbility::PrepareAbilityTargetData(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	FGameplayEventData EventData;

	FGameplayAbilityTargetData_Interaction* InteractDataPtr = new FGameplayAbilityTargetData_Interaction();
	InteractDataPtr->ItemDataVariation = ItemVariation;

	EventData.Instigator = PC;
	EventData.TargetData = FGameplayAbilityTargetDataHandle(InteractDataPtr);
	
	return EventData;
}
