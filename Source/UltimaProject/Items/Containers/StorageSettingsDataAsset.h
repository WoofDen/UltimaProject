// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "ContainerTypes.h"
#include "Engine/DataAsset.h"
#include "StorageSettingsDataAsset.generated.h"

class UStorageWidget;

UCLASS()
class ULTIMAPROJECT_API UStorageSettingsDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere)
	TMap<EContainerNamedSlot, FContainerSettings> Containers;
	
	UPROPERTY(EditAnywhere)
	TSubclassOf<UStorageWidget> StorageWidgetClass;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
	
	const FContainerSettings* GetContainerSettings(EContainerNamedSlot Slot) const;
};
