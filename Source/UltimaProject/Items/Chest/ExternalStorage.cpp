// Fill out your copyright notice in the Description page of Project Settings.

#include "ExternalStorage.h"

// Game includes
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Framework/UPPlayerController.h"

AExternalStorage::AExternalStorage()
{
	bReplicates = true;
}

void AExternalStorage::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

void AExternalStorage::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	UStorageSettingsDataAsset* StorageSettingsAsset = StorageSettings.LoadSynchronous();
	NULLCHECK(StorageSettingsAsset)

	for (const auto& ContainerPair : StorageSettingsAsset->Containers)
	{
		UContainerComponent* ContainerComponent = NewObject<UExternalContainerComponent>(this, ContainerPair.Value.ContainerComponentClass, *ContainerPair.Value.ContainerComponentName);

		ContainerComponent->InitializeSettings(ContainerPair.Key, ContainerPair.Value);

		ContainerComponent->SetIsReplicated(true);
		ContainerComponent->SetNetAddressable();
		ContainerComponent->RegisterComponent();
		
#if UE_WITH_IRIS
		AddReplicatedSubObject(ContainerComponent);
#endif

		ContainerComponents.Add(ContainerComponent);
	}
}

UContainerComponent* AExternalStorage::GetContainerComponent_Implementation(EContainerNamedSlot Slot) const
{
	for (UContainerComponent* ContainerComponent : ContainerComponents)
	{
		if (ContainerComponent && ContainerComponent->GetSlot() == Slot)
		{
			return ContainerComponent;
		}
	}

	return nullptr;
}

const UStorageSettingsDataAsset* AExternalStorage::GetStorageSettingsDataAsset() const
{
	return StorageSettings.LoadSynchronous();
}

bool AExternalStorage::IsStorageAccessible(const AController* AccessInstigator) const
{
	NULLCHECK_RETURN(AccessInstigator, false);

	const APawn* Pawn = AccessInstigator->GetPawn();
	const UItemDataAsset* StaticData = GetItemData().GetStaticData();

	NULLCHECK_RETURN(StaticData, false);
	NULLCHECK_RETURN(Pawn, false);

	const float InteractionRadius = StaticData->InteractionRadius;
	const float Distance = FVector::Distance(Pawn->GetActorLocation(), GetActorLocation());

	if (Distance > InteractionRadius)
	{
		return false;
	}

	return true;
}

TArray<UContainerComponent*> AExternalStorage::GetContainerComponents_Implementation()
{
	TArray<UContainerComponent*> Result;
	GetComponents<UContainerComponent*>(Result);

	return Result;
}
