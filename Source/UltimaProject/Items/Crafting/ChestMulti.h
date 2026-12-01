// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "UltimaProject/Items/Common/Item.h"
#include "UltimaProject/Items/Containers/Interfaces/StorageActorInterface.h"
#include "ChestMulti.generated.h"

class UExternalContainerComponent;
class UStorageSettingsDataAsset;

/**
 * A base class for multi-container storage actors (craft station with multiply in/out slots, a chest with a hidden box, a bookshelf).
 */
UCLASS(BlueprintType, Abstract)
class ULTIMAPROJECT_API AChestMulti : public AItem, public IStorageActorInterface
{
	GENERATED_BODY()

public:
	AChestMulti();

	// AActor
	virtual void OnConstruction(const FTransform& Transform) override;
	// ~AActor

	// IContainerOwnerInterface
	virtual UContainerComponent* GetContainerComponent_Implementation(EContainerNamedSlot Slot) const override;
	// ~IContainerOwnerInterface

protected:
	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UStorageSettingsDataAsset> StorageSettingsSoftPtr;

private:
	UPROPERTY()
	TMap<EContainerNamedSlot, UExternalContainerComponent*> ContainerComponents;
};
