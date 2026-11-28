// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ContextActionHandler.h"
#include "ContextActionHandler_OpenContainer.generated.h"

/**
 * 
 */
UCLASS()
class ULTIMAPROJECT_API UContextActionHandler_OpenContainer : public UContextActionHandler
{
	GENERATED_BODY()
	
public:
	//~UContextActionHandler
	virtual bool HandleAction(AUPPlayerController* PC, const FItemDataVariation& ItemVariation) override;
	virtual bool IsAvailable(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation) override;
	//~UContextActionHandler End
};
