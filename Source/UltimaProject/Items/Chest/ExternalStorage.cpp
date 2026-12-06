// Fill out your copyright notice in the Description page of Project Settings.

#include "ExternalStorage.h"

// Game includes
#include "Engine/ActorChannel.h"
#include "Net/UnrealNetwork.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Framework/UPPlayerController.h"

AExternalStorage::AExternalStorage()
{
	bReplicates = true;

	// Components are replicated manually, per connection
	bReplicateUsingRegisteredSubObjectList = false;
}

void AExternalStorage::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ContainerComponents);
}

void AExternalStorage::BeginPlay()
{
	Super::BeginPlay();

	// Server only
	SpawnDefaultItems();
}

void AExternalStorage::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	UStorageSettingsDataAsset* StorageSettingsAsset = StorageSettings.LoadSynchronous();
	NULLCHECK(StorageSettingsAsset)

	for (const auto& ContainerPair : StorageSettingsAsset->Containers)
	{
		if (!ensureAlways(ContainerPair.Value.ContainerComponentClass))
		{
			continue;
		}

		UContainerComponent* ContainerComponent = NewObject<UContainerComponent>(this, ContainerPair.Value.ContainerComponentClass, *ContainerPair.Value.ContainerComponentName);

		ContainerComponent->InitializeSettings(ContainerPair.Key, ContainerPair.Value);

		ContainerComponent->SetIsReplicated(true);
		ContainerComponent->SetNetAddressable();
		ContainerComponent->RegisterComponent();

		ContainerComponents.Add(ContainerComponent);
	}
}

UContainerComponent* AExternalStorage::GetContainerComponent_Implementation(EContainerNamedSlot Slot) const
{
	for (UContainerComponent* ContainerComponent : ContainerComponents)
	{
		if (!ensureAlways(ContainerComponent))
		{
			continue;
		}

		// Return container on exact match
		if (ContainerComponent->GetSlot() == Slot)
		{
			return ContainerComponent;
		}

		// Handle special slot names (Any*)
		switch (Slot)
		{
		case EContainerNamedSlot::AnyContainer:
			return ContainerComponent;
		case EContainerNamedSlot::AnyItemContainer:
			{
				if (ContainerComponent->GetSlotsTotal() > 0)
				{
					return ContainerComponent;
				}
			}
		case EContainerNamedSlot::AnyLiquidContainer:
			{
				if (ContainerComponent->GetLiquidCapacity() > 0)
				{
					return ContainerComponent;
				}
			}
		default:
			return nullptr;
		}
	}

	return nullptr;
}

bool AExternalStorage::ReplicateSubobjects(class UActorChannel* Channel, class FOutBunch* Bunch, FReplicationFlags* RepFlags)
{
	bool bWrote = Super::ReplicateSubobjects(Channel, Bunch, RepFlags);

	if (OpenedConnections.Contains(Channel->Connection))
	{
		for (UContainerComponent* Comp : ContainerComponents)
		{
			bWrote |= Channel->ReplicateSubobject(Comp, *Bunch, *RepFlags);
		}
	}
	return bWrote;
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
	return ContainerComponents;
}

void AExternalStorage::OnOpened(AController* AccessInstigator)
{
	NULLCHECK(AccessInstigator);

	if (HasAuthority())
	{
		OpenedConnections.Add(AccessInstigator->GetNetConnection());

		// bypasses NetUpdateFrequency, so initial state arrives next tick
		FlushNetDormancy();
		ForceNetUpdate();
	}
	else
	{
		if (AUPPlayerController* Controller = Cast<AUPPlayerController>(AccessInstigator))
		{
			if (UGameplayHUDWidget* HUD = Controller->GetGameplayHUD())
			{
				HUD->AddStorageWidget(this);
			}
		}
	}
}

void AExternalStorage::OnClosed(AController* AccessInstigator)
{
	NULLCHECK(AccessInstigator);

	if (HasAuthority())
	{
		OpenedConnections.Remove(AccessInstigator->GetNetConnection());
	}
}

void AExternalStorage::SpawnDefaultItems()
{
	if (!HasAuthority())
	{
		return;
	}

	UContainerComponent* ItemContainer = IStorageInterface::Execute_GetContainerComponent(this, EContainerNamedSlot::AnyItemContainer);

	if (ItemContainer)
	{
		for (const auto& Data : DefaultItems)
		{
			ItemContainer->SpawnItem(Data);
		}
	}

	UContainerComponent* LiquidContainer = IStorageInterface::Execute_GetContainerComponent(this, EContainerNamedSlot::AnyLiquidContainer);

	if (LiquidContainer)
	{
		for (const auto& DefaultLiquidPair : DefaultLiquids)
		{
			float Amount = DefaultLiquidPair.Value * LiquidContainer->GetLiquidCapacity();
			LiquidContainer->SpawnLiquid(DefaultLiquidPair.Key, Amount, false);
		}
	}
}
