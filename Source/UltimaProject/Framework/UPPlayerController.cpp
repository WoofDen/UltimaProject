// Fill out your copyright notice in the Description page of Project Settings.

// Game includes
#include "UPPlayerController.h"
#include "UPPlayerState.h"
#include "UltimaProject/Characters/UPCharacter.h"
#include "UltimaProject/Common/GameplayTags.h"
#include "UltimaProject/Common/Globals.h"
#include "UltimaProject/Common/InputHelpersFunctionLibrary.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/GAS/Abilities/Items/GameplayAbility_Drop.h"
#include "UltimaProject/GAS/Abilities/Items/GameplayAbility_Pickup.h"
#include "UltimaProject/GAS/Abilities/Items/GameplayAbility_Relocate.h"
#include "UltimaProject/Items/ActionProcessors/ContextActionHandler.h"
#include "UltimaProject/Items/Containers/ContainerComponent.h"
#include "UltimaProject/Items/Containers/Components/ExternalContainerComponent.h"
#include "UltimaProject/Items/Containers/Components/InventoryComponent.h"
#include "UltimaProject/Items/Containers/Components/ProxyContainerComponent.h"
#include "UltimaProject/Items/Containers/Interfaces/StorageActorInterface.h"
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

bool AUPPlayerController::IsContainerOpened(const UContainerComponent* ContainerComponent) const
{
	return OpenedContainers.Contains(const_cast<UContainerComponent*>(ContainerComponent));
}

void AUPPlayerController::TryOpenStorage(const IStorageActorInterface* StorageInterface) const
{
	check(!HasAuthority());
	NULLCHECK(StorageInterface);
	
	auto Containers = StorageInterface->Execute_GetContainerComponents(StorageInterface->_getUObject());
	if (!Containers.Num())
	{
		return;
	}
}

void AUPPlayerController::TryOpenContainer(UContainerComponent* ContainerComponent,
                                           EContainerRelationType Relation)
{
	NULLCHECK(ContainerComponent);
	NULLCHECK(GameplayHUDWidgetInstance);
	check(!HasAuthority()); // Client only

	IStorageActorInterface* ContainerInterface = ContainerComponent->GetOwnerInterface();
	NULLCHECK(ContainerInterface);

	// Already opened or is not reachable
	if (IsContainerOpened(ContainerComponent) || !ContainerComponent->IsAccessible(this))
	{
		return;
	}

	ensureAlways(!ContainerComponent->IsA<UProxyContainerComponent>()); // Shouldn't ever occur :E

	bool bResult = true;
	switch (Relation)
	{
	case EContainerRelationType::Inventory:
	case EContainerRelationType::Disposable:
		// Personal containers are natively replicated
		bResult = GameplayHUDWidgetInstance->AddContainerWidget(ContainerComponent);
		break;
	case EContainerRelationType::InWorldContainer:
		// TODO bResult if server failed?
		ServerOpenProxyContainer(ContainerComponent);
		break;
	case EContainerRelationType::Invalid:
		UE_LOG(LogController, Error, TEXT("Invalid container type"));
		return;
	}

	if (bResult)
	{
		OpenedContainers.Add(ContainerComponent);
		ContainerComponent->OnClientOpened(this);
	}
}

void AUPPlayerController::TryCloseContainer(UContainerComponent* ContainerComponent)
{
	NULLCHECK(ContainerComponent);
	check(!HasAuthority()); // Client only

	IStorageActorInterface* ContainerInterface = ContainerComponent->GetOwnerInterface();

	if (!IsContainerOpened(ContainerComponent))
	{
		return;
	}

	OpenedContainers.Remove(ContainerComponent);

	if (GameplayHUDWidgetInstance)
	{
		GameplayHUDWidgetInstance->CloseContainerWidget(ContainerComponent);
	}

	if (ContainerComponent->IsA<UExternalContainerComponent>())
	{
		ServerCloseProxyContainer(ContainerComponent);
	}

	ContainerComponent->OnClientContainerClosed(this);
}

UProxyContainerComponent* AUPPlayerController::GetProxyContainerComponent(class UExternalContainerComponent* ContainerComponent)
{
	// OpenedProxyContainers is server only var.
	check(GetOwner() && GetOwner()->HasAuthority());

	UProxyContainerComponent** Result = OpenedProxyContainers.Find(ContainerComponent);
	if (Result != nullptr)
	{
		return *Result;
	}

	return nullptr;
}

void AUPPlayerController::UpdateContainerAccessibility()
{
	// Close the opened container if its no longer accessible
	for (int32 i = OpenedContainers.Num() - 1; i >= 0; i--)
	{
		if (OpenedContainers[i]->IsAccessible(this))
		{
			continue;
		}

		if (HasAuthority())
		{
			ClientForceCloseContainer(OpenedContainers[i].Get());
		}
		else
		{
			TryCloseContainer(OpenedContainers[i].Get());
		}
	}
}

void AUPPlayerController::OnOpenedContainerAccessibilityUpdated(IStorageActorInterface* ContainerInterface)
{
	NULLCHECK(ContainerInterface);
	check(HasAuthority()); // Server only

	UObject* ContainerInterfaceObject = Cast<UObject>(ContainerInterface);

	UContainerComponent* ContainerComponent = IStorageActorInterface::Execute_GetMainContainerComponent(
		ContainerInterfaceObject);

	if (ContainerComponent->IsAccessible(this))
	{
		// Stilla accessible
		return;
	}

	// Container is no longer accessible
	OpenedContainers.Remove(ContainerComponent);

	// External containers are accessible only through proxy containers created per-client runtime
	if (ContainerComponent->IsA<UExternalContainerComponent>())
	{
		UProxyContainerComponent* ProxyContainerComponent = nullptr;
		OpenedProxyContainers.RemoveAndCopyValue(ContainerComponent, ProxyContainerComponent);

		if (ProxyContainerComponent)
		{
			ProxyContainerComponent->DestroyComponent();
		}
	}

	ClientForceCloseContainer(ContainerComponent);
}

void AUPPlayerController::ClientForceCloseContainer_Implementation(UContainerComponent* ContainerComponent)
{
	NULLCHECK(ContainerComponent);

	if (GameplayHUDWidgetInstance)
	{
		GameplayHUDWidgetInstance->CloseContainerWidget(ContainerComponent);
	}

	OpenedContainers.Remove(ContainerComponent);
	ContainerComponent->OnClientContainerClosed(this);
}

void AUPPlayerController::ServerCloseProxyContainer_Implementation(UContainerComponent* ContainerComponent)
{
	NULLCHECK(ContainerComponent);
	ensureAlways(ContainerComponent->IsA<UExternalContainerComponent>());

	OpenedContainers.Remove(ContainerComponent);

	UProxyContainerComponent* ProxyContainerComponent = nullptr;
	OpenedProxyContainers.RemoveAndCopyValue(ContainerComponent, ProxyContainerComponent);
	if (ProxyContainerComponent)
	{
		ProxyContainerComponent->DestroyComponent();
	}
}

void AUPPlayerController::ServerOpenProxyContainer_Implementation(UContainerComponent* ContainerComponent)
{
	NULLCHECK(ContainerComponent);

	// Never trust the client: only in-world containers are proxied, and only when reachable
	if (!ContainerComponent->IsA<UExternalContainerComponent>())
	{
		UE_LOG(LogController, Warning, TEXT("ServerOpenProxyContainer: %s is not an external container"), *GetNameSafe(ContainerComponent));
		return;
	}

	if (!ContainerComponent->IsAccessible(this))
	{
		ClientForceCloseContainer(ContainerComponent);
		return;
	}

	// Already opened - don't create (and leak) a second proxy
	if (OpenedProxyContainers.Contains(ContainerComponent))
	{
		return;
	}

	UProxyContainerComponent* ProxyContainer = NewObject<UProxyContainerComponent>(this);

	ProxyContainer->InitializeServer(this, ContainerComponent);
	ProxyContainer->RegisterComponent();

	OpenedContainers.Add(ContainerComponent);
	OpenedProxyContainers.Add(ContainerComponent, ProxyContainer);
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
	InteractDataPtr->ItemDataVariation = FItemDataVariation(SourceContainer->GetOriginContainer(), ContainerItemHandle);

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
	PickupDataPtr->TargetContainer = TargetContainer->GetOriginContainer();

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
	UContainerComponent* ContainerComponent = Container->GetOriginContainer();
	NULLCHECK(ContainerComponent);
	NULLCHECK(ASC);

	// TODO
	// ASC->HandleGameplayEvent(TAG_Ability_UseItem.GetTag(), &EventData);
}

void AUPPlayerController::HandleInventoryToggle()
{
	APawn* MyPawn = GetPawn();
	NULLCHECK(MyPawn);

	UContainerComponent* ContainerComponent = MyPawn->FindComponentByClass<UInventoryComponent>();
	NULLCHECK(ContainerComponent);

	if (IsContainerOpened(ContainerComponent))
	{
		TryCloseContainer(ContainerComponent);
	}
	else
	{
		TryOpenContainer(ContainerComponent, EContainerRelationType::Inventory);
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
	InteractDataPtr->ItemDataVariation = FItemDataVariation(SourceContainer->GetOriginContainer(), ContainerItemHandle);

	FGameplayAbilityTargetData_RelocateOperation* RelocateDataPtr = new FGameplayAbilityTargetData_RelocateOperation();
	RelocateDataPtr->ItemAmount = ItemAmount;
	RelocateDataPtr->TargetContainer = TargetContainer->GetOriginContainer();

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
