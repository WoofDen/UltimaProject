// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// Game includes
#include "UltimaProject/Items/Containers/Components/ExternalContainerComponent.h"
#include "UltimaProject/Items/Containers/Interfaces/StorageActorInterface.h"

// Generated includes
#include "ChestBase.generated.h"

// Base for any in-world container
UCLASS(Blueprintable)
class ULTIMAPROJECT_API AChestBase : public AItem,
                                     public IStorageActorInterface
{
	GENERATED_BODY()
	
public:
	AChestBase();
	
	// AActor
	virtual void PostInitializeComponents() override;
	// ~AActor

	// IContainerInterface
	virtual UContainerComponent* GetContainerComponent_Implementation(EContainerNamedSlot Slot) const override;
	// ~IContainerInterface

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="UP")
	TObjectPtr<UExternalContainerComponent> ContainerComponent;

	UPROPERTY(EditAnywhere, Category="UP|Item")
	TSoftObjectPtr<UStorageSettingsDataAsset> StorageSettings;
};
