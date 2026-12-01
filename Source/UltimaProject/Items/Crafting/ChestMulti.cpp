// Fill out your copyright notice in the Description page of Project Settings.

#include "ChestMulti.h"
#include "UltimaProject/Items/Containers/Components/ExternalContainerComponent.h"

AChestMulti::AChestMulti()
{
	PrimaryActorTick.bCanEverTick = true;
	
	// Most of the logic should be triggered by trigger input or heartbeat system
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void AChestMulti::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
}

UContainerComponent* AChestMulti::GetContainerComponent_Implementation(EContainerNamedSlot Slot) const
{
	switch (Slot)
	{
	case EContainerNamedSlot::MainItemContainer:
	case EContainerNamedSlot::AnyItemContainer:
		return nullptr;
	default:
		return nullptr;
	}
}
