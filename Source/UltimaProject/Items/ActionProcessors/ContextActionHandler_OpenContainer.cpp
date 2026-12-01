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

	UContainerComponent* ContainerComponent = IStorageActorInterface::Execute_GetContainerComponent(ItemVariation.Item.Get(), EContainerNamedSlot::MainItemContainer);

	if (PC->IsContainerOpened(ContainerComponent))
	{
		PC->TryCloseContainer(ContainerComponent);
	}
	else
	{
		PC->TryOpenContainer(ContainerComponent, EContainerRelationType::InWorldContainer);
	}

	return true;
}

bool UContextActionHandler_OpenContainer::IsAvailable(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	if (!ItemVariation.IsWorldItem())
	{
		return false;
	}

	UContainerComponent* ContainerComponent = IStorageActorInterface::Execute_GetContainerComponent(ItemVariation.Item.Get(), EContainerNamedSlot::MainItemContainer);
	NULLCHECK_RETURN(ContainerComponent, false);

	return ContainerComponent->IsAccessible(PC);
}
