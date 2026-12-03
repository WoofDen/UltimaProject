// Fill out your copyright notice in the Description page of Project Settings.

#include "ItemFactoryHelper.h"
#include "Item.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Items/Containers/ContainerComponent.h"

UItemFactoryHelper::UItemFactoryHelper()
{
}

bool UItemFactoryHelper::SpawnItemInStorageFromDefinition(const FItemDataDefinition& Definition, UObject* Storage)
{
	IStorageInterface* StorageInterface = Cast<IStorageInterface>(Storage);
	NULLCHECK_RETURN(StorageInterface, false);

	FItemData ItemData = FItemData(Definition);

	UContainerComponent* ContainerComponent = IStorageInterface::Execute_GetContainerComponent(Storage, EContainerNamedSlot::AnyItemContainer);
	NULLCHECK_RETURN(ContainerComponent, false);

	if (!ContainerComponent->AddItem(MoveTemp(ItemData)).IsSuccess(true))
	{
		return false;
	}

	return true;
}

bool UItemFactoryHelper::SpawnItemInStorage(const UItemDataAsset* ItemDataAsset, UObject* Storage)
{
	NULLCHECK_RETURN(ItemDataAsset, false);

	IStorageInterface* StorageInterface = Cast<IStorageInterface>(Storage);
	NULLCHECK_RETURN(StorageInterface, false);

	FItemData ItemData;

	ItemData.SetStaticData(ItemDataAsset);
	ItemData.PreInitialize();
	ItemData.SetAmount(1);

	UContainerComponent* ContainerComponent = IStorageInterface::Execute_GetContainerComponent(Storage, EContainerNamedSlot::AnyItemContainer);

	NULLCHECK_RETURN(StorageInterface, false);

	if (!ContainerComponent->AddItem(MoveTemp(ItemData)).IsSuccess(true))
	{
		return false;
	}

	return true;
}

AItem* UItemFactoryHelper::SpawnItem(const UObject* WorldContextObject,
                                     const FItemDataDefinition& ItemData,
                                     const FTransform& Transform,
                                     bool DuplicateItemData/* = false*/)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	if (!World)
	{
		return nullptr;
	}

	TSubclassOf<AItem> Actorclass = ItemData.StaticDataSoftPtr->ActorClass;
	if (!ensureAlways(Actorclass))
	{
		return nullptr;
	}

	FActorSpawnParameters Parameters;
	AItem* Item = World->SpawnActorDeferred<AItem>(
		Actorclass,
		Transform,
		nullptr
	);

	if (!ensure(Item))
	{
		return nullptr;
	}

	FItemData NewItemData(ItemData);
	if (!Item->SetItemData(MoveTemp(NewItemData)))
	{
		Item->Destroy();
		return nullptr;
	}

	Item->FinishSpawning(Transform);

	return Item;
}
