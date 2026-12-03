// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// Game includes
#include "UltimaProject/Items/Common/Item.h"
#include "UltimaProject/Items/Containers/Components/ExternalContainerComponent.h"
#include "UltimaProject/Items/Containers/Interfaces/StorageInterface.h"

// Generated includes
#include "ExternalStorage.generated.h"

// Base for any in-world container
UCLASS(Blueprintable)
class ULTIMAPROJECT_API AExternalStorage : public AItem,
                                           public IStorageInterface
{
	GENERATED_BODY()

public:
	AExternalStorage();

	// UObject
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	// ~UObject

	// AActor
	virtual void PostInitializeComponents() override;
	virtual UContainerComponent* GetContainerComponent_Implementation(EContainerNamedSlot Slot) const override;
	// ~AActor

	// IStorageActorInterface
	[[nodiscard]] virtual const UStorageSettingsDataAsset* GetStorageSettingsDataAsset() const override;
	virtual bool IsStorageAccessible(const AController* Instigator) const override;
	virtual TArray<UContainerComponent*> GetContainerComponents_Implementation() override;
	// ~IStorageActorInterface
protected:
	UPROPERTY(Replicated)
	TArray<UContainerComponent*> ContainerComponents;

	UPROPERTY(EditAnywhere, Category="UP|Item")
	TSoftObjectPtr<UStorageSettingsDataAsset> StorageSettings;
};
