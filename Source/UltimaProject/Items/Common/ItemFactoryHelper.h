// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Item.h"
#include "ItemData.h"
#include "UltimaProject/Items/Containers/ContainerComponent.h"
#include "ItemFactoryHelper.generated.h"

/**
 * 
 */
UCLASS()
class ULTIMAPROJECT_API UItemFactoryHelper : public UObject
{
	GENERATED_BODY()

public:
	UItemFactoryHelper();

	UFUNCTION(BlueprintCallable)
	static bool SpawnItemInStorageFromDefinition(const FItemDataDefinition& Definition, UObject* Storage);

	UFUNCTION(BlueprintCallable)
	static bool
	SpawnItemInStorage(const UItemDataAsset* ItemDataAsset, UObject* Storage);

	UFUNCTION(BlueprintCallable)
	static AItem* SpawnItem(const UObject* WorldContextObject, const FItemDataDefinition& ItemDefinition,
	                        const FTransform& Transform, bool DuplicateItemData = false);
};
