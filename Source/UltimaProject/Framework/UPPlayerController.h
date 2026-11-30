// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// Game includes
#include "UltimaProject/Navigation/UPPathFollowingComponent.h"
#include "UltimaProject/UI/HUD/GameplayHUDWidget.h"
#include "UltimaProject/Items/Containers/ContainerComponent.h"
#include "UltimaProject/Items/Containers/ContainerTypes.h"

// Engine includes
#include "GameFramework/PlayerController.h"

// Generated include
#include "UPPlayerController.generated.h"

class UGameplayHUDWidget;

/**
 * 
 */
UCLASS()
class ULTIMAPROJECT_API AUPPlayerController : public APlayerController
{
	GENERATED_BODY()

	AUPPlayerController();

	TWeakInterfacePtr<AActor> CurrentInteractionFocus;

	// AActor
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	// ~AActor

	UPROPERTY()
	TObjectPtr<UUPPathFollowingComponent> PathFollowingComponent;

#pragma region Cursor

private:
	void UpdateCursor();

protected:
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<class UCursorWidget> CursorWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UCursorWidget> CursorWidget;

public:
	UCursorWidget* GetCursorWidget() const
	{
		return CursorWidget;
	}
#pragma endregion

#pragma region Containers
	/**
	 * List of opened containers
	 * Client version of the array contains all opened containers while server version - only external containers. 
	 * ( Currently, no need to track own containers on the server like inventories or own pursue )
	 */
	TArray<TWeakInterfacePtr<UContainerComponent>> OpenedContainers;

	// List of opened proxy containers. Server only
	// Key is the origin container ( UExternalContainerComponent ) and value is the corresponding proxy for this client
	UPROPERTY()
	TMap<const UContainerComponent*, class UProxyContainerComponent*> OpenedProxyContainers;

public:
	bool IsContainerOpened(const UContainerComponent* ContainerComponent) const;

	void TryOpenStorage(const IStorageActorInterface* StorageInterface) const;

	void TryOpenContainer(UContainerComponent* ContainerComponent, EContainerRelationType Relation);
	void TryCloseContainer(UContainerComponent* ContainerComponent);

	UProxyContainerComponent* GetProxyContainerComponent(class UExternalContainerComponent* ContainerComponent);

private:
	FTimerHandle ContainerAccessibilityTimerHandle;

	void UpdateContainerAccessibility();

	void OnOpenedContainerAccessibilityUpdated(IStorageActorInterface* ContainerInterface);

	// Reliable: a dropped open/close would leave the client UI and the server proxy out of sync (or leak a proxy)
	UFUNCTION(Server, Reliable)
	void ServerOpenProxyContainer(UContainerComponent* ContainerComponent);

	UFUNCTION(Server, Reliable)
	void ServerCloseProxyContainer(UContainerComponent* ContainerComponent);

	// Called when the container was closed by server
	UFUNCTION(Client, Reliable)
	void ClientForceCloseContainer(UContainerComponent* ContainerComponent);

#pragma endregion

#pragma region Input

public:
	UFUNCTION(BlueprintCallable)
	void MoveToCursor();

	UFUNCTION(BlueprintCallable)
	void HandleDropAction(UContainerComponent* SourceContainer, int32 ContainerItemHandle, int32 ItemAmount) const;

	UFUNCTION(BlueprintCallable)
	void HandlePickupAction(AItem* SourceItem, int32 ItemAmount, UContainerComponent* TargetContainer) const;

	UFUNCTION(BlueprintCallable)
	void HandleUseItem();
	
	UFUNCTION(BlueprintCallable)
	void HandleCallContextMenu();

	UFUNCTION(BlueprintCallable)
	void HandleLeftClick();

	UFUNCTION(BlueprintCallable)
	void HandleUseItemFromContainer(UContainerComponent* Container, int32 Handle);

	UFUNCTION(BlueprintCallable)
	void HandleInventoryToggle();

	UFUNCTION(BlueprintCallable)
	void HandleRelocateItem(UContainerComponent* SourceContainer, int32 ContainerItemHandle, UContainerComponent* TargetContainer, int32 ItemAmount);
#pragma endregion

protected:
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UGameplayHUDWidget> GameplayHUDWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UGameplayHUDWidget> GameplayHUDWidgetInstance;

public:
	UGameplayHUDWidget* GetGameplayHUD() const { return GameplayHUDWidgetInstance; }
	class UUPAbilitySystemComponent* GetAbilitySystemComponent() const;

	UFUNCTION(Client, Unreliable)
	void GameLogClient(const FText& Text, const FString& LogFormat);
};
