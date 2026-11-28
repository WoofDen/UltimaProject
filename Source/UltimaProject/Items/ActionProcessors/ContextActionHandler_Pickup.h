// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "ContextActionHandler_UseInteractAbility.h"
#include "ContextActionHandler_Pickup.generated.h"

UCLASS()
class ULTIMAPROJECT_API UContextActionHandler_Pickup : public UContextActionHandler_UseInteractAbility
{
	GENERATED_BODY()
	
public:
	UContextActionHandler_Pickup();
	
	// UContextActionHandler_UseInteractAbility
	virtual struct FGameplayEventData PrepareAbilityTargetData(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation) override;
	// ~UContextActionHandler_UseInteractAbility
};
