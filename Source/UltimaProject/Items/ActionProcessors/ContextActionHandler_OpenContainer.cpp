// Fill out your copyright notice in the Description page of Project Settings.

#include "ContextActionHandler_OpenContainer.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Framework/UPPlayerController.h"

bool UContextActionHandler_OpenContainer::HandleAction(AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	NULLCHECK_RETURN(PC, false);

	if (!ItemVariation.IsWorldItem())
	{
		return false;
	}

	IStorageInterface* StorageInterface = Cast<IStorageInterface>(ItemVariation.Item.Get());

	if (PC->IsStorageOpened(StorageInterface))
	{
		PC->TryCloseStorage(StorageInterface);
	}
	else
	{
		PC->TryOpenStorage(StorageInterface, EStorageRelation::InWorldContainer);
	}

	return true;
}

bool UContextActionHandler_OpenContainer::IsAvailable(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	if (!ItemVariation.IsWorldItem())
	{
		return false;
	}

	UContainerComponent* ContainerComponent = ItemVariation.ContainerComponent.Get();
	NULLCHECK_RETURN(ContainerComponent, false);
	
	IStorageInterface* StorageInterface = ContainerComponent->GetOwnerInterface();
	NULLCHECK_RETURN(ContainerComponent, false);

	return StorageInterface->IsStorageAccessible(PC);
}
