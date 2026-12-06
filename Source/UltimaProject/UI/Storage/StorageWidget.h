// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/CanvasPanel.h"
#include "UltimaProject/Items/Containers/StorageSettingsDataAsset.h"
#include "StorageWidget.generated.h"

class IStorageInterface;

/**
 * A widget that represents IStorageActorInterface actor
 * Consists of a single or multiple container widgets
 */
UCLASS()
class ULTIMAPROJECT_API UStorageWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void InitializeFromStorage(IStorageInterface* InStorageActor);

	// Get all container widgets within the storage.
	// Has to be set on BP side
	UFUNCTION(BlueprintImplementableEvent)
	TArray<UContainerWidget*> GetContainerWidgets() const;

	UFUNCTION(BlueprintPure)
	UObject* GetStorageInterfaceObject() const
	{
		return Cast<UObject>(StorageInterface.Get());
	}
	
protected:
	TWeakInterfacePtr<IStorageInterface> StorageInterface;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCanvasPanel> StorageCanvas;
};
