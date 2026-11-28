// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "ContextActionHandler_UseInteractAbility.h"
#include "ContextActionHandler_Drop.generated.h"

UCLASS()
class ULTIMAPROJECT_API UContextActionHandler_Drop : public UContextActionHandler_UseInteractAbility
{
	GENERATED_BODY()
	
public:
	UContextActionHandler_Drop();
	
	// UContextActionHandler_UseInteractAbility
	virtual FGameplayEventData PrepareAbilityTargetData(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation) override;
	// ~UContextActionHandler_UseInteractAbility
};
