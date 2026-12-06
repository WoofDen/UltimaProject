// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// Game includes
#include "UltimaProject/Items/Common/Item.h"
#include "UltimaProject/Items/Containers/Interfaces/StorageInterface.h"

// Generated includes
#include "ExternalStorage.generated.h"

// Base for any in-world container
UCLASS(Blueprintable, BlueprintType)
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
	virtual void BeginPlay() override;
	virtual void PostInitializeComponents() override;
	virtual UContainerComponent* GetContainerComponent_Implementation(EContainerNamedSlot Slot) const override;
	virtual bool ReplicateSubobjects(class UActorChannel* Channel, class FOutBunch* Bunch, FReplicationFlags* RepFlags) override;
	// ~AActor

	// IStorageActorInterface
	[[nodiscard]] virtual const UStorageSettingsDataAsset* GetStorageSettingsDataAsset() const override;
	virtual bool IsStorageAccessible(const AController* Instigator) const override;
	virtual TArray<UContainerComponent*> GetContainerComponents_Implementation() override;
	virtual void OnOpened(AController* AccessInstigator) override;
	virtual void OnClosed(AController* AccessInstigator) override;
	// ~IStorageActorInterface
protected:
	UPROPERTY(Replicated)
	TArray<UContainerComponent*> ContainerComponents;

	UPROPERTY(EditAnywhere, Category="UP|Storage")
	TSoftObjectPtr<UStorageSettingsDataAsset> StorageSettings;

	UPROPERTY(EditAnywhere, Category="UP|Storage")
	TArray<FItemDataDefinition> DefaultItems;

	// Default liquids, value is percentage of the capacity
	UPROPERTY(EditAnywhere, meta=(ClampMin=0, ClampMax=1), Category="UP|Storage")
	TMap<FLiquidDescriptor, float> DefaultLiquids;

private:
	UPROPERTY()
	TSet<UNetConnection*> OpenedConnections;
	
	void SpawnDefaultItems();
};
