// Game includes
#include "ContainerComponent.h"
#include "UltimaProject/UI/ContainerWidget.h"
#include <UltimaProject/Items/Common/ItemFactoryHelper.h>
#include "UltimaProject/Common/Globals.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Framework/UPPlayerController.h"

// Engine includes
#include "Engine/AssetManager.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY(LogUPContainers)

int32 FContainerItemData::InvalidHandle = 0;

bool FContainerItemData::operator==(const FContainerItemData& Other) const
{
	return Handle == Other.Handle;
}

FContainerItemData::FContainerItemData(FItemData&& InitData, UContainerComponent* InitContainer)
{
	ItemData = InitData;
	Container = InitContainer;
	Handle = Container->GenerateItemHandle();
}

FContainerItemData::FContainerItemData()
{
	ItemData = FItemData::InvalidItemData;
}

void FContainerItemArray::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
	NULLCHECK_SP(ContainerComponent);

	if (AddedIndices.IsEmpty())
	{
		return;
	}

	// Propagate changes to client
	if (UContainerComponent* ListenContainer = ContainerComponent->GetListenContainer())
	{
		for (int32 Index : AddedIndices)
		{
			ListenContainer->NotifyContainerItemChanged(Items[Index]);
		}

		ListenContainer->NotifyContainerItemsChanged();
	}
}

void FContainerItemArray::PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize)
{
	NULLCHECK_SP(ContainerComponent);

	if (ChangedIndices.IsEmpty())
	{
		return;
	}

	// Propagate changes to client
	if (UContainerComponent* ListenContainer = ContainerComponent->GetListenContainer())
	{
		for (int32 Index : ChangedIndices)
		{
			ListenContainer->NotifyContainerItemChanged(Items[Index]);
		}

		ListenContainer->NotifyContainerItemsChanged();
	}
}

void FContainerItemArray::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
	NULLCHECK_SP(ContainerComponent);
	if (RemovedIndices.IsEmpty())
	{
		return;
	}

	// Propagate changes to the client
	// The replicated prop. ( ContainerItems ) still contains the removed idx., so postpone the update
	// Notify the listen container, same as Add/Change ( GetOriginContainer would target the external container for proxies )
	if (UWorld* World = ContainerComponent->GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(
			[WeakContainerPtr = TWeakObjectPtr(ContainerComponent->GetListenContainer())]
			{
				if (WeakContainerPtr.IsValid())
				{
					WeakContainerPtr->NotifyContainerItemsChanged();
				}
			});
	}
}

void FContainerLiquidArray::PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize)
{
	NULLCHECK_SP(ContainerComponent);

	if (!AddedIndices.IsEmpty())
	{
		// Propagate changes to client
		if (UContainerComponent* ListenContainer = ContainerComponent->GetListenContainer())
		{
			ListenContainer->NotifyLiquidsChanged();
		}
	}
}

void FContainerLiquidArray::PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize)
{
	NULLCHECK_SP(ContainerComponent);

	if (ChangedIndices.IsEmpty())
	{
		return;
	}

	// Propagate changes to client
	if (UContainerComponent* ListenContainer = ContainerComponent->GetListenContainer())
	{
		ListenContainer->NotifyLiquidsChanged();
	}
}

void FContainerLiquidArray::PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize)
{
	NULLCHECK_SP(ContainerComponent);
	if (RemovedIndices.IsEmpty())
	{
		return;
	}

	// Propagate changes to the client
	// The replicated prop. ( LiquidsData ) still contains the removed idx., so postpone the update
	if (UWorld* World = ContainerComponent->GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(
			[WeakContainerPtr = TWeakObjectPtr(ContainerComponent->GetListenContainer())]
			{
				if (WeakContainerPtr.IsValid())
				{
					WeakContainerPtr->NotifyLiquidsChanged();
				}
			});
	}
}

const TCHAR* UContainerComponent::EnumToString(EContainerCategory Category)
{
	switch (Category)
	{
	case EContainerCategory::Inventory:
		return TEXT("Inventory");
	case EContainerCategory::Foraging:
		return TEXT("Foraging");
	case EContainerCategory::ChestBase:
		return TEXT("ChestBase");
	case EContainerCategory::Vat:
		return TEXT("Vat");
	default:
		break;
	}

	UE_LOG(LogUPContainers, Error, TEXT("Invalid category"));
	return TEXT("");
}

uint32 UContainerComponent::GetSlotsInUse() const
{
	// todo cache values?
	int32 Result = 0;
	for (const auto& Item : ContainerItems.Items)
	{
		if (const UItemDataAsset* StaticData = Item.ItemData.GetStaticData())
		{
			Result += FMath::Max(0, StaticData->Slots);
		}
	}

	return Result;
}

uint32 UContainerComponent::GetSlotsAvailable() const
{
	// Clamp: an over-filled container must not underflow into a huge unsigned value
	return static_cast<uint32>(FMath::Max(0, GetSlotsTotal() - static_cast<int32>(GetSlotsInUse())));
}

UContainerComponent::UContainerComponent()
{
}

FItemTransactionResult::FItemTransactionResult(uint32 InRequestedAmount, uint32 InMovedAmount)
	: RequestedAmount(InRequestedAmount)
	  , MovedAmount(InMovedAmount)
{
}

FItemTransactionResult UContainerComponent::AddItem(FItemDataDefinition& ItemDataDefinition)
{
	FItemData NewItem(ItemDataDefinition);
	return AddItem(MoveTemp(NewItem));
}

FContainerItemData& UContainerComponent::GetItemMutable(int32 Handle) const
{
	return const_cast<FContainerItemData&>(GetItem(Handle));
}

void UContainerComponent::OnRep_Category()
{
	ensureAlways(Category != EContainerCategory::None);
	OnClientReady();
}

void UContainerComponent::OnClientReady()
{
}

void UContainerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	{
		FDoRepLifetimeParams Params;
		Params.bIsPushBased = true;
		Params.Condition = COND_OwnerOnly;

		DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ContainerItems, Params);
	}

	{
		// Liquids are public (e.g. visible vat fill level of in-world containers), so replicate to everyone.
		// NOTE: must stay COND_None - in-world containers have no owning connection, COND_OwnerOnly would replicate to nobody
		FDoRepLifetimeParams Params;
		Params.bIsPushBased = true; // FastArray MarkItemDirty/MarkArrayDirty mark the push-model state
		Params.Condition = COND_None;

		DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, LiquidsData, Params);
	}

	DOREPLIFETIME_CONDITION(ThisClass, Category, COND_InitialOnly);
}

bool UContainerComponent::ReplicateSubobjects(UActorChannel* Channel, FOutBunch* Bunch, FReplicationFlags* RepFlags)
{
	bool WroteSomething = Super::ReplicateSubobjects(Channel, Bunch, RepFlags);
	return WroteSomething;
}

UContainerCategoriesDataAsset* UContainerComponent::GetCategoryData() const
{
	UAssetManager& AssetManager = UAssetManager::Get();

	// Load if not in memory
	const FPrimaryAssetId PrimaryAssetId("ContainerCategory", EnumToString(Category));
	if (TSharedPtr<FStreamableHandle> StreamHandle = AssetManager.LoadPrimaryAsset(PrimaryAssetId))
	{
		StreamHandle->WaitUntilComplete();
	}

	return UAssetManager::Get().GetPrimaryAssetObject<UContainerCategoriesDataAsset>(PrimaryAssetId);
}

void UContainerComponent::BeginPlay()
{
	Super::BeginPlay();

	ContainerItems.ContainerComponent = this;
	LiquidsData.ContainerComponent = this;

	if (AActor* Owner = GetOwner())
	{
		if (Owner->GetNetMode() == NM_Client && Category != EContainerCategory::None)
		{
			OnClientReady();
		}
	}
}

void UContainerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (AUPPlayerController* UPPC = Cast<AUPPlayerController>(PC); UPPC && UPPC->GetNetMode() == NM_Client)
		{
			UPPC->TryCloseContainer(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

bool UContainerComponent::FindDropTransform(FTransform& Result) const
{
	AActor* Owner = GetOwner();
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Result.SetLocation(Pawn->GetNavAgentLocation());
		return true;
	}

	// Get player pawn
	// TODO review this later
	UWorld* World = GetWorld();
	NULLCHECK_RETURN(World, false);

	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		if (TObjectPtr<APawn> Pawn = PC->GetPawn())
		{
			Result.SetLocation(Pawn->GetNavAgentLocation());
			return true;
		}
	}

	// TODO for chests or etc traces will be needed
	return false;
}

TSubclassOf<UContainerWidget> UContainerComponent::GetContainerWidgetClass() const
{
	if (UContainerCategoriesDataAsset* DataAsset = GetCategoryData())
	{
		return DataAsset->ContainerWidgetClass;
	}

	return nullptr;
}

float UContainerComponent::GetInteractionRadius() const
{
	// Retrieve interaction data from Item
	// TODO doesn't handle character and non-item cases
	if (AItem* ItemOwner = GetOwner<AItem>())
	{
		if (const UItemDataAsset* ItemData = ItemOwner->GetItemData().GetStaticData())
		{
			return ItemData->InteractionRadius;
		};
	}


	return 0;
}

FVector UContainerComponent::GetContainerOrigin() const
{
	if (const AActor* Owner = GetOwner())
	{
		return Owner->GetActorLocation();
	}

	return UPGlobals::InvalidLocation;
}

void UContainerComponent::NotifyContainerItemsChanged_Implementation()
{
	if (AActor* Owner = GetOwner(); Owner && Owner->HasAuthority())
	{
		Owner->ForceNetUpdate();
	}

	if (UContainerComponent* ListenContainer = GetListenContainer())
	{
		ListenContainer->OnContainerItemsChanged.Broadcast();
	}
}

void UContainerComponent::NotifyContainerItemChanged_Implementation(const FContainerItemData& Item)
{
	if (UContainerComponent* ListenContainer = GetListenContainer())
	{
		int32 Handle = Item.GetHandle();
		ListenContainer->OnContainerItemChanged.Broadcast(Handle);
	}
}

void UContainerComponent::OnClientOpened(AUPPlayerController* Instigator)
{
}

void UContainerComponent::OnClientContainerClosed(AUPPlayerController* Instigator)
{
}

void UContainerComponent::OnExternalItemChange(int32 ContainerItemHandle)
{
	FContainerItemData& Item = GetItemMutable(ContainerItemHandle);
	if (Item.IsValid())
	{
		ContainerItems.MarkItemDirty(Item);
		NotifyContainerItemChanged(Item);
	}
}

void UContainerComponent::OnExternalLiquidChange(FContainerLiquidData& LiquidData)
{
	LiquidsData.MarkItemDirty(LiquidData);
	NotifyLiquidsChanged();
}

void UContainerComponent::OnExternalItemsChange()
{
	ContainerItems.MarkArrayDirty();
	NotifyContainerItemsChanged();
}

void UContainerComponent::OnExternalLiquidsChange()
{
	LiquidsData.MarkArrayDirty();
	NotifyLiquidsChanged();
}

int32 UContainerComponent::GetSlotsTotal() const
{
	if (UContainerCategoriesDataAsset* DataAsset = GetCategoryData())
	{
		return SlotsCapacityMod + DataAsset->DefaultSlotCapacity;
	}

	return SlotsCapacityMod;
}

float UContainerComponent::GetLiquidCapacity()
{
	if (UContainerCategoriesDataAsset* DataAsset = GetCategoryData())
	{
		return DataAsset->DefaultLiquidCapacity + LiquidCapacityMod;
	}

	return LiquidCapacityMod;
}

float UContainerComponent::GetLiquidCapacityUsed(bool bNormalized)
{
	float Result = 0;
	// Through the virtual accessor so proxies report the mirrored liquids
	for (const auto& LiquidData : GetLiquids())
	{
		Result += LiquidData.GetAmount();
	}

	if (bNormalized)
	{
		const float Capacity = GetLiquidCapacity();
		Result = Capacity > 0.f ? Result / Capacity : 0.f;
	}

	return Result;
}

bool UContainerComponent::HasItem(const int32 ItemHandle) const
{
	return ContainerItems.Items.ContainsByPredicate([&ItemHandle](const FContainerItemData& ContainerItemData)
	{
		return ContainerItemData.GetHandle() == ItemHandle;
	});
}

const FContainerItemData& UContainerComponent::GetItem(int32 Handle) const
{
	static FContainerItemData InvalidItem;

	for (const auto& Item : ContainerItems.Items)
	{
		if (Item.GetHandle() == Handle)
		{
			return Item;
		}
	}

	return InvalidItem;
}

FItemTransactionResult UContainerComponent::AddItem(FItemData&& ItemData)
{
	int32 Handle;
	return AddItem(MoveTemp(ItemData), Handle);
}

FItemTransactionResult UContainerComponent::AddItem(FItemData&& ItemData, int32& ResultHandle)
{
	ensureAlways(GetOwner() && GetOwner()->HasAuthority());

	const int32 SlotIndex = GetSlotsInUse();
	ensureAlways(SlotIndex < GetSlotsTotal());
	// todo ensure get item at slot == null

	FContainerItemData ContainerItemData(MoveTemp(ItemData), this);
	FContainerItemData& AddedItem = ContainerItems.Items.Add_GetRef(MoveTemp(ContainerItemData));

	ContainerItems.MarkItemDirty(AddedItem);
	NotifyContainerItemsChanged();

	ResultHandle = AddedItem.GetHandle();

	FItemTransactionResult Result(1, 1);
	return Result;
}

FItemTransactionResult UContainerComponent::MoveItem(UContainerComponent* SourceContainer,
                                                     int32 Handle,
                                                     uint32 AmountToMove)
{
	// Container->Container move
	check(GetOwner() && GetOwner()->HasAuthority());
	NULLCHECK_RETURN(SourceContainer, InvalidItemTransactionResult);

	// Always operate on the real storage, never on a proxy (proxy's own ContainerItems is empty)
	SourceContainer = SourceContainer->GetOriginContainer();
	NULLCHECK_RETURN(SourceContainer, InvalidItemTransactionResult);

	// IMPORTANT: references into ContainerItems.Items are invalidated by any Add/Remove on that container
	// (the array may shift or reallocate). The source item is therefore re-resolved by handle after mutations.
	auto ResolveSourceItem = [SourceContainer, Handle]() -> FContainerItemData*
	{
		if (!SourceContainer->HasItem(Handle))
		{
			return nullptr;
		}

		FContainerItemData& Item = SourceContainer->GetItemMutable(Handle);
		return Item.IsValid() ? &Item : nullptr;
	};

	FContainerItemData* SourceItem = ResolveSourceItem();
	if (!ensureAlways(SourceItem) || AmountToMove == 0)
	{
		return InvalidItemTransactionResult;
	}

	// Clamp to items real amount
	AmountToMove = FMath::Min(AmountToMove, SourceItem->GetAmount());

	const bool bSameContainer = SourceContainer == this;
	const bool bMoveWholeStack = AmountToMove >= SourceItem->GetAmount();

	if (bSameContainer && bMoveWholeStack)
	{
		return FItemTransactionResult(AmountToMove, AmountToMove);
	}

	FItemTransactionResult Result(AmountToMove);

	// 1. Try to stack into existing items. No Add/Remove happens here, so SourceItem stays valid
	if (!bSameContainer)
	{
		for (FContainerItemData& Item : ContainerItems.Items)
		{
			const int32 Remaining = static_cast<int32>(AmountToMove - Result.MovedAmount);
			if (Remaining <= 0)
			{
				break;
			}

			// How much we can put in this stack
			const int32 StackableAmount = FMath::Min(Remaining, SourceItem->ItemData.GetStackableAmount(Item.ItemData));
			if (StackableAmount <= 0)
			{
				continue;
			}

			Item.ModifyAmount(StackableAmount);
			SourceItem->ModifyAmount(-StackableAmount);

			ContainerItems.MarkItemDirty(Item);
			NotifyContainerItemChanged(Item);

			Result.MovedAmount += StackableAmount;
		}
	}

	// 2. Put what's left as new stacks
	const UItemDataAsset* StaticData = SourceItem->ItemData.GetStaticData();
	NULLCHECK_RETURN(StaticData, Result);

	// Capture a template now: SourceItem may be invalidated by AddItem (same container split)
	const FItemDataDefinition ItemTemplate(SourceItem->ItemData);
	const uint32 MaxPerStack = static_cast<uint32>(FMath::Max(1, StaticData->MaxAmountPerStack));
	const uint32 SlotsPerStack = static_cast<uint32>(FMath::Max(0, StaticData->Slots));

	while (Result.MovedAmount < AmountToMove && GetSlotsAvailable() >= SlotsPerStack)
	{
		SourceItem = ResolveSourceItem();
		if (!SourceItem || SourceItem->GetAmount() == 0)
		{
			break;
		}

		const uint32 NewItemAmount = FMath::Min3(AmountToMove - Result.MovedAmount, SourceItem->GetAmount(), MaxPerStack);

		FItemDataDefinition NewItemDefinition = ItemTemplate;
		NewItemDefinition.InstanceData.Amount = NewItemAmount;
		ensureAlways(NewItemDefinition.IsValid());

		// Deduct first (the item is never removed inside the loop), then add
		SourceItem->ModifyAmount(-static_cast<int32>(NewItemAmount));

		if (!ensureAlways(AddItem(NewItemDefinition).IsSuccess(false)))
		{
			// Revert. Re-resolve: AddItem might have touched the source array
			if (FContainerItemData* RevertItem = ResolveSourceItem())
			{
				RevertItem->ModifyAmount(static_cast<int32>(NewItemAmount));
			}
			break;
		}

		Result.MovedAmount += NewItemAmount;
	}

	// 3. Finalize the source item: remove if depleted, replicate & notify otherwise
	if (Result.MovedAmount > 0)
	{
		if (FContainerItemData* FinalSourceItem = ResolveSourceItem())
		{
			if (FinalSourceItem->GetAmount() == 0)
			{
				if (SourceContainer->RemoveItem(*FinalSourceItem))
				{
					Result.SourceRecordsRemoved++;
				}
			}
			else
			{
				SourceContainer->ContainerItems.MarkItemDirty(*FinalSourceItem);
				SourceContainer->NotifyContainerItemChanged(*FinalSourceItem);
			}
		}
	}

	return Result;
}

FItemTransactionResult UContainerComponent::MoveItem(int32 ContainerItemHandle,
                                                     AItem*& OutItem,
                                                     uint32 AmountToMove)
{
	// Container->World
	check(GetOwner() && GetOwner()->HasAuthority());
	OutItem = nullptr;

	if (!HasItem(ContainerItemHandle))
	{
		return InvalidItemTransactionResult;
	}

	FContainerItemData& SourceItem = GetItemMutable(ContainerItemHandle);
	if (!SourceItem.IsValid() || AmountToMove == 0)
	{
		return InvalidItemTransactionResult;
	}

	FTransform Transform;
	if (!FindDropTransform(Transform))
	{
		return InvalidItemTransactionResult;
	}

	AmountToMove = FMath::Min(AmountToMove, SourceItem.GetAmount());
	const bool bMoveWholeStack = SourceItem.GetAmount() == AmountToMove;

	FItemTransactionResult Result(AmountToMove);

	FItemDataDefinition DataDefinition(SourceItem.ItemData);
	DataDefinition.InstanceData.Amount = AmountToMove;

	// Spawn first, then update the container: no revert needed and no reference into the array is held across a removal
	AItem* ResultItem = UItemFactoryHelper::SpawnItem(GetWorld(), DataDefinition, Transform);
	if (!ResultItem)
	{
		return Result;
	}

	if (bMoveWholeStack)
	{
		// SourceItem reference is invalid after this call
		if (!RemoveItem(SourceItem))
		{
			// Should never happen, but don't leave a duplicate in the world
			ResultItem->RemoveFromWorld();
			return InvalidItemTransactionResult;
		}

		Result.SourceRecordsRemoved++;
	}
	else
	{
		SourceItem.ModifyAmount(-static_cast<int32>(AmountToMove));
		ContainerItems.MarkItemDirty(SourceItem);
		NotifyContainerItemChanged(SourceItem);
	}

	OutItem = ResultItem;
	Result.MovedAmount = AmountToMove;

	return Result;
}

FItemTransactionResult UContainerComponent::MoveItem(AItem* WorldItem, uint32 AmountToMove)
{
	// World->Container move. 
	check(GetOwner()->HasAuthority());
	NULLCHECK_RETURN(WorldItem, InvalidItemTransactionResult);

	FItemData& SourceItemData = WorldItem->GetItemDataMutable();
	if (!ensureAlways(SourceItemData.IsValid()))
	{
		return InvalidItemTransactionResult;
	}

	const UItemDataAsset* ItemData = SourceItemData.GetStaticData();
	if (!ItemData || !SourceItemData.GetStaticData()->bPickable)
	{
		return InvalidItemTransactionResult;
	}

	AmountToMove = FMath::Min(AmountToMove, SourceItemData.GetAmount());
	if (AmountToMove == 0)
	{
		return InvalidItemTransactionResult;
	}

	FItemTransactionResult Result(AmountToMove);

	// 1. Stack into existing items as much as possible
	for (FContainerItemData& Item : ContainerItems.Items)
	{
		const int32 Remaining = static_cast<int32>(AmountToMove - Result.MovedAmount);
		if (Remaining <= 0)
		{
			break;
		}

		const int32 StackableAmount = FMath::Min(Remaining, SourceItemData.GetStackableAmount(Item.ItemData));
		if (StackableAmount <= 0)
		{
			continue;
		}

		SourceItemData.ModifyAmount(-StackableAmount);
		Item.ItemData.ModifyAmount(StackableAmount);

		ContainerItems.MarkItemDirty(Item);
		NotifyContainerItemChanged(Item);

		Result.MovedAmount += StackableAmount;
	}

	// 2. Remains are added as new stacks
	// RemainingAmount is always derived from what is actually left, so it can't exceed the source amount or underflow
	const uint32 SlotsPerStack = static_cast<uint32>(FMath::Max(0, ItemData->Slots));
	const uint32 ItemsPerStack = static_cast<uint32>(FMath::Max(1, ItemData->MaxAmountPerStack));

	while (Result.MovedAmount < AmountToMove && SourceItemData.GetAmount() > 0 && GetSlotsAvailable() >= SlotsPerStack)
	{
		const uint32 CurrentIterationAmount = FMath::Min3(AmountToMove - Result.MovedAmount, SourceItemData.GetAmount(), ItemsPerStack);

		FItemDataDefinition ItemDefinition(SourceItemData);
		ItemDefinition.InstanceData.Amount = CurrentIterationAmount;

		if (!AddItem(ItemDefinition).IsSuccess(false))
		{
			break;
		}

		SourceItemData.ModifyAmount(-static_cast<int32>(CurrentIterationAmount));
		Result.MovedAmount += CurrentIterationAmount;
	}

	if (SourceItemData.GetAmount() == 0)
	{
		WorldItem->RemoveFromWorld();
	}

	return Result;
}

FItemTransactionResult UContainerComponent::MoveLiquid(UContainerComponent* SourceContainer, float SourceAmountReal)
{
	// Container -> Container move
	check(GetOwner()->HasAuthority());
	NULLCHECK_RETURN(SourceContainer, InvalidItemTransactionResult);

	// Operate on the real storage, never on a proxy copy
	SourceContainer = SourceContainer->GetOriginContainer();
	NULLCHECK_RETURN(SourceContainer, InvalidItemTransactionResult);

	const float TargetCapacityTotal = GetLiquidCapacity();

	const float TargetCapacityAvailable = TargetCapacityTotal - GetLiquidCapacityUsed(false); // how much can fit
	const float SourceCapacityUsed = SourceContainer->GetLiquidCapacityUsed(false); // how much the source has

	const float SafeAmountReal = FMath::Min3(TargetCapacityAvailable, SourceAmountReal, SourceCapacityUsed);

	const float SourceCapacityTotal = SourceContainer->GetLiquidCapacity();
	if (SourceCapacityTotal <= 0 || SafeAmountReal <= 0.f)
	{
		return InvalidItemTransactionResult;
	}

	FItemTransactionResult Result(SafeAmountReal);

	// Remove liquid from source
	TMap<FLiquidDescriptor, float> ExtractedLiquids;
	SourceContainer->RemoveLiquid(SafeAmountReal, ExtractedLiquids);

	for (const auto ExtractedLiquid : ExtractedLiquids)
	{
		// All cuts and checks have to be done at this point and we assume this addition will always succeed
		MoveLiquid(ExtractedLiquid.Key, ExtractedLiquid.Value);
		Result.MovedAmount += ExtractedLiquid.Value;
	}

	NotifyLiquidsChanged();

	return Result;
}

FItemTransactionResult UContainerComponent::MoveLiquid(const FLiquidDescriptor& LiquidDescriptor, float SafeAmount)
{
	// Try merge existing liquid
	for (FContainerLiquidData& ExistingLiquid : LiquidsData.Liquids)
	{
		if (ExistingLiquid.Descriptor == LiquidDescriptor)
		{
			ExistingLiquid.AddAmount(SafeAmount);
			LiquidsData.MarkItemDirty(ExistingLiquid);

			return FItemTransactionResult(SafeAmount, SafeAmount);
		}
	}

	// If no existing liquid with the same props, add a new one
	// Hardcore liquids limit
	constexpr int32 LiquidsLimit = 100;
	if (LiquidsData.Liquids.Num() >= LiquidsLimit)
	{
		// Destroy the smallest one
		int32 SmallestIdx = 0;
		float SmallestAmount = TNumericLimits<float>::Max();
		for (int32 i = 0; i < LiquidsData.Liquids.Num(); i++)
		{
			if (LiquidsData.Liquids[i].GetAmount() < SmallestAmount)
			{
				SmallestIdx = i;
				SmallestAmount = LiquidsData.Liquids[i].GetAmount();
			}
		}

		LiquidsData.Liquids.RemoveAt(SmallestIdx);
		LiquidsData.MarkArrayDirty();
	}

	FContainerLiquidData Data;
	Data.SetAmount(SafeAmount);
	Data.Descriptor = LiquidDescriptor;

	FContainerLiquidData& AddedItem = LiquidsData.Liquids.Add_GetRef(Data);
	LiquidsData.MarkItemDirty(AddedItem);

	FItemTransactionResult Result(SafeAmount, SafeAmount);
	return Result;
}

bool UContainerComponent::RemoveItem(FContainerItemData& ItemData)
{
	ensureAlways(GetOwner() && GetOwner()->HasAuthority());

	// NOTE: ItemData usually references an element of ContainerItems.Items. After the removal below
	// that reference (and any other reference into the array) is invalid and must not be used.
	const int32 Handle = ItemData.GetHandle();
	const int32 Index = ContainerItems.Items.IndexOfByPredicate([Handle](const FContainerItemData& Item)
	{
		return Item.GetHandle() == Handle;
	});

	if (Index == INDEX_NONE)
	{
		return false;
	}

	ContainerItems.Items.RemoveAt(Index);
	ContainerItems.MarkArrayDirty();
	NotifyContainerItemsChanged();

	return true;
}

void UContainerComponent::NotifyLiquidsChanged_Implementation()
{
	if (UContainerComponent* ListenContainer = GetListenContainer())
	{
		ListenContainer->OnLiquidsChanged.Broadcast();
	}
}

void UContainerComponent::SetCategory(EContainerCategory InCategory)
{
	Category = InCategory;
}

int32 UContainerComponent::GenerateItemHandle()
{
	// Never reuse handles: keep the counter ahead of any existing handle (e.g. items copied in by other means)
	for (const FContainerItemData& Item : ContainerItems.Items)
	{
		LastItemHandle = FMath::Max(LastItemHandle, Item.GetHandle());
	}

	check(LastItemHandle < MAX_int32);
	return ++LastItemHandle;
}

FItemTransactionResult UContainerComponent::RemoveLiquid(const float Amount)
{
	TMap<FLiquidDescriptor, float> Result;
	return RemoveLiquid(Amount, Result);
}

FItemTransactionResult UContainerComponent::RemoveLiquid(const float Amount, TMap<FLiquidDescriptor, float>& RemovedLiquids)
{
	if (Amount <= 0 || LiquidsData.Liquids.Num() == 0)
	{
		return InvalidItemTransactionResult;
	}

	FItemTransactionResult Result(Amount);

	double AmountNormalizedUnsafe = static_cast<double>(Amount) / static_cast<double>(GetLiquidCapacityUsed(false));

	// At least 1/1000
	float AmountNormalized = FMath::Clamp(AmountNormalizedUnsafe, 0.001f, 1.0f);

	for (auto It = LiquidsData.Liquids.CreateIterator(); It; ++It)
	{
		const float ExtractAmountReal = It->GetAmount() * AmountNormalized;
		It->AddAmount(-ExtractAmountReal);

		// Store removed liquid and amount(ml)
		// If there was a round up, extract no more than requested
		const float ExtractedAmountReturn = FMath::Min(Amount, ExtractAmountReal);
		RemovedLiquids.Add(It->Descriptor, ExtractedAmountReturn);

		if (It->GetAmount() < KINDA_SMALL_NUMBER)
		{
			It.RemoveCurrent();
			Result.TargetRecordsRemoved++;

			LiquidsData.MarkArrayDirty();
		}
		else
		{
			LiquidsData.MarkItemDirty(*It);
		}

		Result.MovedAmount += ExtractedAmountReturn;
	}

	NotifyLiquidsChanged();
	return Result;
}

UContainerComponent* UContainerComponent::GetOriginContainer()
{
	return this;
}

UContainerComponent* UContainerComponent::GetListenContainer()
{
	return this;
}

TArray<FContainerItemData> UContainerComponent::GetItems()
{
	return ContainerItems.Items;
}

TArray<FContainerItemData> UContainerComponent::GetItemsForDisplay(AController* InstigatorController)
{
	if (!IsAccessible(InstigatorController))
	{
		// Anti-cheat check
		return {};
	}

	for (auto& Item : ContainerItems.Items)
	{
		Item.ItemData.LoadStaticData();
	}

	// There we may differ results, based on the instigator.
	return GetItems();
}

const TArray<FContainerLiquidData>& UContainerComponent::GetLiquids() const
{
	return LiquidsData.Liquids;
}

IContainerOwnerInterface* UContainerComponent::GetOwnerInterface() const
{
	return Cast<IContainerOwnerInterface>(GetOwner());
}

bool UContainerComponent::CanStoreItem(const AController* Instigator, const AItem* Item) const
{
	NULLCHECK_RETURN(Instigator, false);
	NULLCHECK_RETURN(Item, false);

	APawn* Pawn = Instigator->GetPawn();
	UWorld* World = GetWorld();
	NULLCHECK_RETURN(Pawn, false);
	NULLCHECK_RETURN(World, false);

	// Visibility check
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Pawn);
	Params.AddIgnoredActor(Item);

	FHitResult Result;
	// move trace a bit up to avoid ground collision
	const FVector TraceEnd = Item->GetActorLocation() + FVector(0, 0, 1.f);
	const bool bHasObstacle = World->LineTraceSingleByChannel(
		Result,
		Pawn->GetActorLocation(),
		TraceEnd,
		ECC_Visibility,
		Params
	);
	if (bHasObstacle)
	{
		return false;
	}

	return true;
}

bool UContainerComponent::CanStoreLiquids() const
{
	UContainerCategoriesDataAsset* ContainerSettings = GetCategoryData();
	return ContainerSettings && ContainerSettings->bSupportLiquids;
}

bool UContainerComponent::IsAccessible(const AController* Instigator) const
{
	NULLCHECK_RETURN(Instigator, false);

	const APawn* Pawn = Instigator->GetPawn();
	const AActor* Owner = GetOwner();
	NULLCHECK_RETURN(Pawn, false);
	NULLCHECK_RETURN(Owner, false);

	const float InteractionRadius = GetInteractionRadius();
	const float Distance = FVector::Distance(Pawn->GetActorLocation(), GetContainerOrigin());

	if (Distance > InteractionRadius)
	{
		return false;
	}

	return true;
}

uint32 UContainerComponent::GetNumItems() const
{
	return ContainerItems.Items.Num();
}

bool UContainerComponent::IsEmpty() const
{
	return GetNumItems() == 0;
}

void UContainerComponent::StoreItem(AItem* WorldItem, uint32 Amount)
{
	check(GetOwner() && GetOwner()->HasAuthority());

	MoveItem(WorldItem, Amount);
}

void UContainerComponent::RelocateItem(UContainerComponent* SourceContainer, int32 Handle, uint32 Amount)
{
	check(GetOwner() && GetOwner()->HasAuthority());

	MoveItem(SourceContainer, Handle, Amount);
}

AItem* UContainerComponent::DropItem(int32 Handle, int32 Amount)
{
	check(GetOwner() && GetOwner()->HasAuthority());

	AItem* Result = nullptr;
	MoveItem(Handle, Result, Amount);

	return Result;
}

int32 UContainerComponent::SpawnItem(const FItemDataDefinition& ItemDataDefinition)
{
	check(GetOwner() && GetOwner()->HasAuthority());

	int32 ResultHandle = FContainerItemData::InvalidHandle;
	AddItem(ItemDataDefinition, ResultHandle);

	return ResultHandle;
}

bool UContainerComponent::DestroyItem(int32 Handle)
{
	if (FContainerItemData& ContainerItemData = GetItemMutable(Handle); ContainerItemData.IsValid())
	{
		return RemoveItem(ContainerItemData);
	}

	return false;
}

void UContainerComponent::StoreLiquid(UContainerComponent* ContainerComponent, float Amount)
{
	check(GetOwner() && GetOwner()->HasAuthority());

	if (!CanStoreLiquids())
	{
		return;
	}

	Amount = FMath::Clamp(Amount, 0, FLT_MAX);

	FItemTransactionResult Result = MoveLiquid(ContainerComponent, Amount);
	if (Result.MovedAmount != 0)
	{
		// Server notification
		NotifyLiquidsChanged();
	}
}

void UContainerComponent::SpawnLiquid(const FLiquidDescriptor& LiquidDescriptor, float Amount, bool bForceOverflow)
{
	check(GetOwner() && GetOwner()->HasAuthority());

	if (Amount <= 0)
	{
		return;
	}

	if (!CanStoreLiquids())
	{
		return;
	}

	const float TargetCapacityTotal = GetLiquidCapacity();
	const float TargetCapacityAvailable = TargetCapacityTotal - GetLiquidCapacityUsed(false);

	float SafeAmount;
	// Resolve container liquids overflow
	if (bForceOverflow)
	{
		// Store all the amount. If not enough space, free it by removing the origin liquid
		SafeAmount = Amount;

		if (SafeAmount > TargetCapacityAvailable)
		{
			const float FreeAmount = Amount - TargetCapacityAvailable;
			RemoveLiquid(FreeAmount);
		}
	}
	else
	{
		// Store as much as possible without overflowing the container
		SafeAmount = FMath::Min(TargetCapacityAvailable, Amount);
	}

	FItemTransactionResult Result = MoveLiquid(LiquidDescriptor, SafeAmount);
	if (Result.IsSuccess(true))
	{
		// Server notification
		NotifyLiquidsChanged();
	}
}

void UContainerComponent::ConsumeLiquid(const float Amount)
{
	check(GetOwner() && GetOwner()->HasAuthority());
	FItemTransactionResult Result = RemoveLiquid(Amount);

	if (Result.IsSuccess(true))
	{
		// Server notification
		NotifyLiquidsChanged();
	}
}

TMap<FLiquidDescriptor, float> UContainerComponent::ExtractLiquid(const float Amount)
{
	check(GetOwner() && GetOwner()->HasAuthority());

	TMap<FLiquidDescriptor, float> ExtractedLiquids;

	FItemTransactionResult Result = RemoveLiquid(Amount, ExtractedLiquids);

	if (Result.IsSuccess(true))
	{
		// Server notification
		NotifyLiquidsChanged();
	}

	return ExtractedLiquids;
}
