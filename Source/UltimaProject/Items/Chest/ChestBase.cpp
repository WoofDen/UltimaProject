// Fill out your copyright notice in the Description page of Project Settings.

#include "ChestBase.h"

// Game includes
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Framework/UPPlayerController.h"
#include "UltimaProject/Items/Containers/Components/ExternalContainerComponent.h"

AChestBase::AChestBase()
{
	bReplicates = true;
}

void AChestBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	UStorageSettingsDataAsset* StorageSettingsAsset = StorageSettings.LoadSynchronous();
	NULLCHECK(StorageSettingsAsset)

	const FContainerSettings* Settings = StorageSettingsAsset->GetContainerSettings(EContainerNamedSlot::AnyContainer);

	NULLCHECK(Settings);

	ContainerComponent = NewObject<UExternalContainerComponent>(this, Settings->ContainerComponentClass, *Settings->ContainerComponentName);
	ContainerComponent->InitializeSettings(*Settings);

	ContainerComponent->SetIsReplicated(true);
	ContainerComponent->SetNetAddressable();
	ContainerComponent->RegisterComponent();
}

UContainerComponent* AChestBase::GetContainerComponent_Implementation(EContainerNamedSlot Slot) const
{
	switch (Slot)
	{
	case EContainerNamedSlot::MainItemContainer:
	case EContainerNamedSlot::AnyItemContainer:
		return ContainerComponent;
	default:
		return nullptr;
	}
}

UStorageSettingsDataAsset* AChestBase::GetStorageSettingsDataAsset() const
{
	return StorageSettings.LoadSynchronous();
}

bool AChestBase::IsStorageAccessible(const AController* Instigator) const
{
	NULLCHECK_RETURN(Instigator, false);

	const APawn* Pawn = Instigator->GetPawn();
	const UItemDataAsset* ItemData = GetItemData().GetStaticData();

	NULLCHECK_RETURN(ItemData, false);
	NULLCHECK_RETURN(Pawn, false);
	
	const float InteractionRadius = ItemData->InteractionRadius;
	const float Distance = FVector::Distance(Pawn->GetActorLocation(), GetActorLocation());

	if (Distance > InteractionRadius)
	{
		return false;
	}

	return true;
}
