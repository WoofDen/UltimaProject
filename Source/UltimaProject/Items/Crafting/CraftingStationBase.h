// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "UltimaProject/Items/Common/Item.h"
#include "UltimaProject/Items/Containers/Interfaces/StorageActorInterface.h"
#include "CraftingStationBase.generated.h"

UCLASS(BlueprintType, Abstract)
class ULTIMAPROJECT_API ACraftingStationBase : public AItem, public IStorageActorInterface
{
	GENERATED_BODY()

public:
	ACraftingStationBase();

	// IContainerOwnerInterface
	virtual TArray<UContainerComponent*> GetContainerComponents_Implementation() const override;
	virtual UContainerComponent* GetMainContainerComponent_Implementation() const override;
	// ~IContainerOwnerInterface

private:
};
