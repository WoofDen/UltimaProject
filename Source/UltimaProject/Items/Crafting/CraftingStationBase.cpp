// Fill out your copyright notice in the Description page of Project Settings.

#include "CraftingStationBase.h"
#include "UltimaProject/Items/Containers/Components/ExternalContainerComponent.h"

ACraftingStationBase::ACraftingStationBase()
{
	PrimaryActorTick.bCanEverTick = true;
	
	// Most of the logic should be triggered by trigger input or heartbeat system
	PrimaryActorTick.bStartWithTickEnabled = false;
}

TArray<UContainerComponent*> ACraftingStationBase::GetContainerComponents_Implementation() const
{
	TArray<UContainerComponent*> Components;
	GetComponents(UContainerComponent::StaticClass(), Components);

	return Components;
}

UContainerComponent* ACraftingStationBase::GetMainContainerComponent_Implementation() const
{
	// For crafting station there is no concept of main container
	return nullptr;
}
