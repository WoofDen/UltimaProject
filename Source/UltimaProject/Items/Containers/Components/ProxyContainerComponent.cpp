// Fill out your copyright notice in the Description page of Project Settings.

#include "ProxyContainerComponent.h"
#include "Net/UnrealNetwork.h"
#include "UltimaProject/Common/Globals.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Framework/UPPlayerController.h"

void UProxyContainerComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ProxyContainerItems);
	DOREPLIFETIME(ThisClass, ProxyLiquidsData);

	DOREPLIFETIME_CONDITION(ThisClass, OriginContainer, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ThisClass, OwnerController, COND_InitialOnly);
}

void UProxyContainerComponent::OnRep_OriginContainer()
{
	InitializeClient();
}

void UProxyContainerComponent::OnRep_OwnerController()
{
	InitializeClient();
}

void UProxyContainerComponent::OnOriginContainerItemsChanged()
{
	NULLCHECK_SP(OriginContainer);

	AActor* Owner = GetOwner();
	NULLCHECK(Owner);

	// Origin container items have been changed
	// Multiply players can simultaneously change the container so per-item update looks complicated for now
	// Update the whole proxy array and push it to clients
	if (Owner->HasAuthority())
	{
		// NOTE: this also copies FFastArraySerializerItem::ReplicationID/Key of the origin items.
		// This is intentional: unchanged items keep their IDs/keys, so only real changes are sent.
		// Never call MarkItemDirty on ProxyContainerItems directly - its own IDCounter could collide with the copied IDs.
		ProxyContainerItems.Items = OriginContainer->ContainerItems.Items;
		ProxyContainerItems.MarkArrayDirty(); // Handles push model state

		// Clients are notified by FastArray callbacks once the change is replicated
	}
}

void UProxyContainerComponent::OnOriginContainerItemChanged(int32 Handle)
{
	// TODO Too lazy to write per-item update at this point
	OnOriginContainerItemsChanged();
}

void UProxyContainerComponent::OnOriginLiquidsChanged()
{
	NULLCHECK_SP(OriginContainer);

	AActor* Owner = GetOwner();
	NULLCHECK(Owner);

	if (Owner->HasAuthority())
	{
		// Same ID-copy considerations as for items
		ProxyLiquidsData.Liquids = OriginContainer->LiquidsData.Liquids;
		ProxyLiquidsData.MarkArrayDirty();
	}
}

UProxyContainerComponent::UProxyContainerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// Set early so FastArray callbacks work from the very first replicated bunch
	ProxyContainerItems.ContainerComponent = this;
	ProxyLiquidsData.ContainerComponent = this;

	// Replication will be enabled once the container is properly initialized
	SetIsReplicatedByDefault(false);
}

void UProxyContainerComponent::BindOriginContainer()
{
	NULLCHECK_SP(OriginContainer);

	OriginContainer->OnContainerItemsChanged.AddUniqueDynamic(this, &ThisClass::OnOriginContainerItemsChanged);
	OriginContainer->OnContainerItemChanged.AddUniqueDynamic(this, &ThisClass::OnOriginContainerItemChanged);
	OriginContainer->OnLiquidsChanged.AddUniqueDynamic(this, &ThisClass::OnOriginLiquidsChanged);
}

void UProxyContainerComponent::UnbindOriginContainer()
{
	if (UContainerComponent* Origin = OriginContainer.Get())
	{
		Origin->OnContainerItemsChanged.RemoveDynamic(this, &ThisClass::OnOriginContainerItemsChanged);
		Origin->OnContainerItemChanged.RemoveDynamic(this, &ThisClass::OnOriginContainerItemChanged);
		Origin->OnLiquidsChanged.RemoveDynamic(this, &ThisClass::OnOriginLiquidsChanged);
	}
}

void UProxyContainerComponent::InitializeServer(AUPPlayerController* InOwner, UContainerComponent* InContainerComponent)
{
	if (bInitialized)
	{
		return;
	}

	// The component designed exclusively for PC
	check(GetOwner() == InOwner);
	check(GetOwner()->HasAuthority()); // Server only, all the essential data will be replicated

	VALIDCHECK_LOG(InOwner, Error, "Proxy container - invalid controller");
	VALIDCHECK_LOG(InContainerComponent, Error, "Proxy container - invalid container");

	OwnerController = InOwner;
	OriginContainer = InContainerComponent;

	// Do a copy of items/liquids into proxy. Items still refer to their original container
	ProxyContainerItems.Items = OriginContainer->ContainerItems.Items;
	ProxyContainerItems.MarkArrayDirty();

	ProxyLiquidsData.Liquids = OriginContainer->LiquidsData.Liquids;
	ProxyLiquidsData.MarkArrayDirty();

	// Track origin container changes and reflect them to the proxy
	BindOriginContainer();

	// Send to client
	SetIsReplicated(true);
	bInitialized = true;
}

void UProxyContainerComponent::InitializeClient()
{
	if (bInitialized)
	{
		return;
	}

	NULLCHECK_SP(OriginContainer);
	NULLCHECK_SP(OwnerController);

	UGameplayHUDWidget* HUD = OwnerController->GetGameplayHUD();
	NULLCHECK(HUD);

	// Show proxy container UI to the client
	HUD->AddContainerWidget(this);

	BindOriginContainer();

	SetIsReplicated(true);
	bInitialized = true;
}

void UProxyContainerComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UProxyContainerComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	// Unbind immediately: BeginDestroy only runs on GC, until then a destroyed proxy would keep receiving updates
	UnbindOriginContainer();

	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

TArray<FContainerItemData> UProxyContainerComponent::GetItemsForDisplay(AController* InstigatorController)
{
	return ProxyContainerItems.Items;
}

const TArray<FContainerLiquidData>& UProxyContainerComponent::GetLiquids() const
{
	return ProxyLiquidsData.Liquids;
}

float UProxyContainerComponent::GetLiquidCapacity()
{
	NULLCHECK_SP_RETURN(OriginContainer, 0.f);
	return OriginContainer->GetLiquidCapacity();
}

bool UProxyContainerComponent::CanStoreLiquids() const
{
	NULLCHECK_SP_RETURN(OriginContainer, false);
	return OriginContainer->CanStoreLiquids();
}

UContainerComponent* UProxyContainerComponent::GetOriginContainer()
{
	return OriginContainer.Get();
}

TSubclassOf<UContainerWidget> UProxyContainerComponent::GetContainerWidgetClass() const
{
	NULLCHECK_SP_RETURN(OriginContainer, nullptr);
	return OriginContainer->GetContainerWidgetClass();
}

FVector UProxyContainerComponent::GetContainerOrigin() const
{
	NULLCHECK_SP_RETURN(OriginContainer, UPGlobals::InvalidLocation);
	return OriginContainer->GetContainerOrigin();
}

int32 UProxyContainerComponent::GetSlotsTotal() const
{
	NULLCHECK_SP_RETURN(OriginContainer, 0);
	return OriginContainer->GetSlotsTotal();
}

FItemTransactionResult UProxyContainerComponent::MoveItem(AItem* WorldItem, uint32 AmountToMove)
{
	// World->Container move
	NULLCHECK_SP_RETURN(OriginContainer, InvalidItemTransactionResult);
	return OriginContainer->MoveItem(WorldItem, AmountToMove);
}

FItemTransactionResult UProxyContainerComponent::MoveItem(UContainerComponent* SourceContainer, int32 Handle, uint32 AmountToMove)
{
	NULLCHECK_SP_RETURN(OriginContainer, InvalidItemTransactionResult);
	return OriginContainer->MoveItem(SourceContainer, Handle, AmountToMove);
}

FItemTransactionResult UProxyContainerComponent::MoveItem(int32 Handle, AItem*& OutItem, uint32 AmountToMove)
{
	OutItem = nullptr;
	NULLCHECK_SP_RETURN(OriginContainer, InvalidItemTransactionResult);
	return OriginContainer->MoveItem(Handle, OutItem, AmountToMove);
}

FItemTransactionResult UProxyContainerComponent::MoveLiquid(UContainerComponent* SourceContainer, float SourceAmountReal)
{
	NULLCHECK_SP_RETURN(OriginContainer, InvalidItemTransactionResult);
	return OriginContainer->MoveLiquid(SourceContainer, SourceAmountReal);
}

bool UProxyContainerComponent::HasItem(int32 Handle) const
{
	NULLCHECK_SP_RETURN(OriginContainer, false);

	// Client has a copy of the origin items as ProxyContainerItems
	if (GetNetMode() == NM_Client)
	{
		return ProxyContainerItems.Items.ContainsByPredicate([&Handle](const FContainerItemData& ContainerItemData)
		{
			return ContainerItemData.GetHandle() == Handle;
		});
	}

	// Server has access to the origin container
	return OriginContainer->HasItem(Handle);
}

const FContainerItemData& UProxyContainerComponent::GetItem(int32 Handle) const
{
	static FContainerItemData InvalidItem;

	// Client has a copy of the origin items as ProxyContainerItems
	if (GetNetMode() == NM_Client)
	{
		for (const FContainerItemData& ContainerItemData : ProxyContainerItems.Items)
		{
			if (ContainerItemData.GetHandle() == Handle)
			{
				return ContainerItemData;
			}
		}

		return InvalidItem;
	}

	// Server has access to the origin container
	NULLCHECK_SP_RETURN(OriginContainer, InvalidItem);
	return OriginContainer->GetItem(Handle);
}
