// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// Game includes
#include "UltimaProject/Items/Containers/Components/ExternalContainerComponent.h"
#include "UltimaProject/Items/Containers/Interfaces/StorageInterface.h"

// Generated includes
#include "ChestBase.generated.h"

// Base for any in-world container
UCLASS(Blueprintable)
class ULTIMAPROJECT_API AChestBase : public AItem,
                                     public IStorageInterface
{
	GENERATED_BODY()
	
public:
	AChestBase();
	
	// AActor
	virtual void PostInitializeComponents() override;
	// ~AActor

	// IStorageActorInterface
	virtual UContainerComponent* GetContainerComponent_Implementation(EContainerNamedSlot Slot) const override;
	virtual UStorageSettingsDataAsset* GetStorageSettingsDataAsset() const override;
	virtual bool IsStorageAccessible(const AController* Instigator) const override;
	// ~IStorageActorInterface

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="UP")
	TObjectPtr<UExternalContainerComponent> ContainerComponent;

	UPROPERTY(EditAnywhere, Category="UP|Item")
	TSoftObjectPtr<UStorageSettingsDataAsset> StorageSettings;
};
