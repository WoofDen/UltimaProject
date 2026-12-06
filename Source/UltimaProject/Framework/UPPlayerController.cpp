// Fill out your copyright notice in the Description page of Project Settings.

// Game includes
#include "UPPlayerController.h"
#include "UPPlayerState.h"
#include "UltimaProject/Characters/UPCharacter.h"
#include "UltimaProject/Common/GameplayTags.h"
#include "UltimaProject/Common/Globals.h"
#include "UltimaProject/Common/InputHelpersFunctionLibrary.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/GAS/UPAbilitySystemComponent.h"
#include "UltimaProject/GAS/Abilities/Items/GameplayAbility_Drop.h"
#include "UltimaProject/GAS/Abilities/Items/GameplayAbility_Pickup.h"
#include "UltimaProject/GAS/Abilities/Items/GameplayAbility_Relocate.h"
#include "UltimaProject/Items/ActionProcessors/ContextActionHandler.h"
#include "UltimaProject/Items/Containers/ContainerComponent.h"
#include "UltimaProject/Items/Containers/Interfaces/StorageInterface.h"
#include "UltimaProject/UI/HUD/CursorWidget.h"
#include "UltimaProject/UI/HUD/GameplayHUDWidget.h"
#include "UltimaProject/UI/Interfaces/HoverListenerInterface.h"

struct FGameplayAbilityTargetData_PickupOperation;
struct FGameplayAbilityTargetData_DropOperation;
struct FGameplayAbilityTargetData_Interact;

AUPPlayerController::AUPPlayerController()
{
	SetShowMouseCursor(true);
	PathFollowingComponent = CreateDefaultSubobject<UUPPathFollowingComponent>("PathFollowingComponent");
}

void AUPPlayerController::UpdateCursor()
{
	AActor* HitActor = UInputHelpersFunctionLibrary::GetActorUnderCursor(this, ECC_InteractableChannel);
	const bool bHit = HitActor != nullptr;

	if (CurrentInteractionFocus != HitActor)
	{
		if (CurrentInteractionFocus.IsValid() && CurrentInteractionFocus->Implements<UHoverListenerInterface>())
		{
			IHoverListenerInterface::Execute_OnUnhovered(CurrentInteractionFocus.Get());
		}
		if (HitActor && HitActor->Implements<UHoverListenerInterface>())
		{
			IHoverListenerInterface::Execute_OnHovered(HitActor);
		}
	}

	const bool bFocusLost = !bHit && CurrentInteractionFocus.IsValid();
	const bool bFocusChanged = bHit && HitActor && CurrentInteractionFocus != HitActor;

	if (!bFocusLost && !bFocusChanged)
	{
		return;
	}

	if (CurrentInteractionFocus.IsValid())
	{
		CurrentInteractionFocus.Reset();

		if (CursorWidget)
		{
			CursorWidget->SetInteractHover(false);
		}
	}

	if (bFocusLost)
	{
		return;
	}

	NULLCHECK(HitActor);
	if (HitActor->IsA<AItem>())
	{
		CurrentInteractionFocus = HitActor;

		if (CursorWidget)
		{
			CursorWidget->SetInteractHover(true);
		}
	}
}

void AUPPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (CursorWidgetClass)
	{
		CursorWidget = CreateWidget<UCursorWidget>(GetGameInstance(), CursorWidgetClass);
		SetMouseCursorWidget(EMouseCursor::Type::Default, CursorWidget);
	}

	// Initialize Gameplay HUD
	if (ensureAlways(IsValid(GameplayHUDWidgetClass))
		&& IsLocalController())
	{
		GameplayHUDWidgetInstance = CreateWidget<UGameplayHUDWidget>(this, GameplayHUDWidgetClass);
		if (ensureAlways(GameplayHUDWidgetInstance))
		{
			GameplayHUDWidgetInstance->AddToViewport();
		}
	}

	// Setup containers sanitizer
	if (GetWorld() && IsLocalController())
	{
		FTimerDelegate Delegate;
		Delegate.BindUObject(this, &ThisClass::UpdateContainerAccessibility);

		GetWorld()->GetTimerManager().SetTimer(ContainerAccessibilityTimerHandle, Delegate
		                                       , 1.f, true);
	}
}

void AUPPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ContainerAccessibilityTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void AUPPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		UpdateCursor();
	}
}

bool AUPPlayerController::IsStorageOpened(IStorageInterface* StorageInterface) const
{
	return OpenedStorages.Contains(StorageInterface);
}

void AUPPlayerController::TryOpenStorage(IStorageInterface* StorageInterface, EStorageRelation Relation)
{
	NULLCHECK(StorageInterface);
	NULLCHECK(GameplayHUDWidgetInstance);
	check(!HasAuthority()); // Client only

	// Already opened or is not reachable
	if (IsStorageOpened(StorageInterface))
	{
		return;
	}

	bool bResult = true;
	switch (Relation)
	{
	case EStorageRelation::Inventory:
	case EStorageRelation::Disposable:
		// Personal containers are natively replicated
		bResult = GameplayHUDWidgetInstance->AddStorageWidget(StorageInterface);
		break;
	case EStorageRelation::InWorldContainer:
		bResult = false;
		ServerOpenWorldStorage(Cast<UObject>(StorageInterface));
		break;
	case EStorageRelation::Invalid:
		UE_LOG(LogController, Error, TEXT("Invalid container type"));
		return;
	}

	if (bResult)
	{
		OpenedStorages.Add(StorageInterface);
		StorageInterface->OnOpened(this);
	}
}

void AUPPlayerController::TryCloseStorage(IStorageInterface* StorageInterface)
{
	NULLCHECK(StorageInterface);
	check(!HasAuthority()); // Client only

	if (!IsStorageOpened(StorageInterface))
	{
		return;
	}

	OpenedStorages.Remove(StorageInterface);

	if (GameplayHUDWidgetInstance)
	{
		GameplayHUDWidgetInstance->CloseStorageWidget(StorageInterface);
	}

	StorageInterface->OnClosed(this);
}

void AUPPlayerController::UpdateContainerAccessibility()
{
	// Close the opened container if its no longer accessible
	for (int32 i = OpenedStorages.Num() - 1; i >= 0; i--)
	{
		if (OpenedStorages[i]->IsStorageAccessible(this))
		{
			continue;
		}

		// The storage is no longer accessible, close it
		TryCloseStorage(OpenedStorages[i].Get());
	}
}

void AUPPlayerController::OnOpenedContainerAccessibilityUpdated(IStorageInterface* StorageInterface)
{
	NULLCHECK(StorageInterface);
	check(HasAuthority()); // Server only

	if (StorageInterface->IsStorageAccessible(this))
	{
		// Still accessible
		return;
	}

	// Container is no longer accessible
	TryCloseStorage(StorageInterface);
}

void AUPPlayerController::ServerCloseWorldStorage_Implementation(UObject* StorageInterfaceObject)
{
	IStorageInterface* StorageInterface = Cast<IStorageInterface>(StorageInterfaceObject);
	NULLCHECK(StorageInterface);
	
	StorageInterface->OnClosed(this);
}

void AUPPlayerController::ServerOpenWorldStorage_Implementation(UObject* StorageInterfaceObject)
{
	IStorageInterface* StorageInterface = Cast<IStorageInterface>(StorageInterfaceObject);
	NULLCHECK(StorageInterface);
	
	if (!StorageInterface->IsStorageAccessible(this))
	{
		return;
	}

	StorageInterface->OnOpened(this);
	ClientOnExternalStorageOpened(StorageInterfaceObject);
}

void AUPPlayerController::ClientOnExternalStorageOpened_Implementation(UObject* StorageInterfaceObject)
{
	IStorageInterface* StorageInterface = Cast<IStorageInterface>(StorageInterfaceObject);
	NULLCHECK(StorageInterface);
	
	StorageInterface->OnOpened(this);
	OpenedStorages.Add(StorageInterface);
}

// TODO this one shouldn't be there
void AUPPlayerController::MoveToCursor()
{
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn)
	{
		return;
	}

	FHitResult HitResult;
	// copy of GetHitResultUnderCursor
	ULocalPlayer* LocalPlayer = Cast<ULocalPlayer>(Player);
	bool bHit = false;
	if (LocalPlayer && LocalPlayer->ViewportClient)
	{
		FVector2D MousePosition;
		if (LocalPlayer->ViewportClient->GetMousePosition(MousePosition))
		{
			bHit = GetHitResultAtScreenPosition(MousePosition, ECC_WorldStatic, false, HitResult);
		}
	}

	// 
	if (!bHit)
	{
		return;
	}

	// DBGSPHERE(HitResult.Location, FColor::Red);

	FVector Direction = (HitResult.Location - ControlledPawn->GetActorLocation()).GetSafeNormal();

	ensure(!HasAuthority());
	ControlledPawn->AddMovementInput(Direction); // won't work on a server :o

	/*
	// has issues with rotation replication 
	UAIBlueprintHelperLibrary::SimpleMoveToLocation(
		this,
		Location
	);
	*/
}

void AUPPlayerController::HandleDropAction(UContainerComponent* SourceContainer,
                                           int32 ContainerItemHandle,
                                           int32 ItemAmount) const
{
	UUPAbilitySystemComponent* ASC = GetAbilitySystemComponent();

	NULLCHECK(SourceContainer);
	NULLCHECK(ASC);
	ensureAlways(IsValid(ASC));

	FGameplayAbilityTargetData_Interaction* InteractDataPtr = new FGameplayAbilityTargetData_Interaction();
	InteractDataPtr->ItemDataVariation = FItemDataVariation(SourceContainer, ContainerItemHandle);

	FGameplayAbilityTargetData_DropOperation* DropDataPtr = new FGameplayAbilityTargetData_DropOperation();
	DropDataPtr->ItemAmount = ItemAmount;

	FGameplayAbilityTargetDataHandle Handle;
	Handle.Add(InteractDataPtr);
	Handle.Add(DropDataPtr);

	FGameplayEventData EventData;
	EventData.Instigator = this;
	EventData.TargetData = Handle;

	// All validation will be provided by ability itself
	ASC->HandleGameplayEvent(TAG_Ability_Container_Drop, &EventData);
}

void AUPPlayerController::HandlePickupAction(AItem* SourceItem,
                                             int32 ItemAmount,
                                             UContainerComponent* TargetContainer) const
{
	NULLCHECK(SourceItem);
	NULLCHECK(TargetContainer);

	UUPAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	NULLCHECK(ASC);

	FGameplayAbilityTargetData_Interaction* InteractDataPtr = new FGameplayAbilityTargetData_Interaction();
	InteractDataPtr->ItemDataVariation = FItemDataVariation(SourceItem);

	FGameplayAbilityTargetData_PickupOperation* PickupDataPtr = new FGameplayAbilityTargetData_PickupOperation();
	PickupDataPtr->ItemAmount = ItemAmount;
	PickupDataPtr->TargetContainer = TargetContainer;

	FGameplayAbilityTargetDataHandle Handle;
	Handle.Add(InteractDataPtr);
	Handle.Add(PickupDataPtr);

	FGameplayEventData EventData;
	EventData.Instigator = this;
	EventData.TargetData = Handle;

	ASC->HandleGameplayEvent(TAG_Ability_Container_Pickup.GetTag(), &EventData);
}

void AUPPlayerController::HandleUseItem()
{
	AItem* CursorItem = Cast<AItem>(UInputHelpersFunctionLibrary::GetActorUnderCursor(this, ECC_InteractableChannel));
	NULLCHECK(CursorItem);

	FItemDataVariation DataVariation(CursorItem);

	if (const UItemDataAsset* ItemStaticData = CursorItem->GetItemStaticData(); ensureAlways(ItemStaticData))
	{
		// Activate the first context action if present
		if (ItemStaticData->ContextActions.Num() > 0)
		{
			UContextActionHandler::HandleActionFromCDO(
				this,
				ItemStaticData->ContextActions[0].ContextActionHandlerClass,
				DataVariation
			);
		}
		else
		{
			NULLCHECK_LOG(GameplayHUDWidgetInstance, Error, "PC Invalid HUD value");
			GameplayHUDWidgetInstance->ToggleContextMenu(this);
		}
	}
}

void AUPPlayerController::HandleCallContextMenu()
{
	NULLCHECK_LOG(GameplayHUDWidgetInstance, Error, "PC Invalid HUD value");
	GameplayHUDWidgetInstance->ToggleContextMenu(this);
}

void AUPPlayerController::HandleLeftClick()
{
	if (GameplayHUDWidgetInstance)
	{
		GameplayHUDWidgetInstance->ResetContextMenu();
	}
}

void AUPPlayerController::HandleUseItemFromContainer(UContainerComponent* Container, int32 Handle)
{
	NULLCHECK(Container);

	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	UContainerComponent* ContainerComponent = Container;
	NULLCHECK(ContainerComponent);
	NULLCHECK(ASC);

	// TODO
	// ASC->HandleGameplayEvent(TAG_Ability_UseItem.GetTag(), &EventData);
}

void AUPPlayerController::HandleInventoryToggle()
{
	IStorageInterface* Interface = Cast<IStorageInterface>(GetPawn());
	NULLCHECK(Interface);

	if (IsStorageOpened(Interface))
	{
		TryCloseStorage(Interface);
	}
	else
	{
		TryOpenStorage(Interface, EStorageRelation::Inventory);
	}
}

void AUPPlayerController::HandleRelocateItem(UContainerComponent* SourceContainer,
                                             int32 ContainerItemHandle,
                                             UContainerComponent* TargetContainer,
                                             int32 ItemAmount)
{
	NULLCHECK(SourceContainer);
	NULLCHECK(TargetContainer);

	UUPAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	NULLCHECK(ASC);

	FGameplayAbilityTargetData_Interaction* InteractDataPtr = new FGameplayAbilityTargetData_Interaction();
	InteractDataPtr->ItemDataVariation = FItemDataVariation(SourceContainer, ContainerItemHandle);

	FGameplayAbilityTargetData_RelocateOperation* RelocateDataPtr = new FGameplayAbilityTargetData_RelocateOperation();
	RelocateDataPtr->ItemAmount = ItemAmount;
	RelocateDataPtr->TargetContainer = TargetContainer;

	FGameplayAbilityTargetDataHandle Handle;
	Handle.Add(InteractDataPtr);
	Handle.Add(RelocateDataPtr);

	FGameplayEventData EventData;
	EventData.Instigator = this;
	EventData.TargetData = Handle;

	ASC->HandleGameplayEvent(TAG_Ability_Container_Relocate.GetTag(), &EventData);
}

UUPAbilitySystemComponent* AUPPlayerController::GetAbilitySystemComponent() const
{
	// TODO could be cached
	// Get ASC from PlayerState
	APawn* ControlledPawn = GetPawn();
	const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(GetPlayerState<APlayerState>());

	NULLCHECK_RETURN(ControlledPawn, nullptr);
	NULLCHECK_RETURN(ASI, nullptr);

	UUPAbilitySystemComponent* ASC = Cast<UUPAbilitySystemComponent>(ASI->GetAbilitySystemComponent());
	NULLCHECK_RETURN(ASC, nullptr);

	return Cast<UUPAbilitySystemComponent>(ASC);
}

void AUPPlayerController::GameLogClient_Implementation(const FText& Text, const FString& LogFormat)
{
	UGameplayHUDWidget::GameLog(this, Text, false, LogFormat);
}
