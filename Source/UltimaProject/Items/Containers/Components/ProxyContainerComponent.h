// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// Game includes
#include "UltimaProject/Items/Containers/ContainerComponent.h"
#include "ProxyContainerComponent.generated.h"

/**
 * Proxies are local player representation of external containers
 * When a player opens an external container (a chest) a temporary proxy container is created and provides its replicated content as long as it is open
 * The items array will be always empty there to avoid dupe risks
 */
UCLASS()
class ULTIMAPROJECT_API UProxyContainerComponent : public UContainerComponent
{
	GENERATED_BODY()

	UFUNCTION()
	void OnRep_OriginContainer();

	UFUNCTION()
	void OnRep_OwnerController();

	UFUNCTION()
	void OnOriginContainerItemsChanged();

	UFUNCTION()
	void OnOriginContainerItemChanged(int32 Handle);

	UFUNCTION()
	void OnOriginLiquidsChanged();

	// Copies of the origin container content. Client notifications are driven by the FastArray callbacks
	// ( PostReplicatedAdd/Change, PreReplicatedRemove ), so no OnRep is used to avoid double notifications
	UPROPERTY(Transient, Replicated)
	FContainerItemArray ProxyContainerItems;

	UPROPERTY(Transient, Replicated)
	FContainerLiquidArray ProxyLiquidsData;

	bool bInitialized = false;

	void BindOriginContainer();
	void UnbindOriginContainer();

protected:
	UPROPERTY(Replicated, ReplicatedUsing=OnRep_OriginContainer)
	TWeakObjectPtr<UContainerComponent> OriginContainer;

	UPROPERTY(Replicated, ReplicatedUsing=OnRep_OwnerController)
	TWeakObjectPtr<AUPPlayerController> OwnerController;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

public:
	UProxyContainerComponent();

	void InitializeServer(AUPPlayerController* InOwner, UContainerComponent* InContainerComponent);
	void InitializeClient();

	// UActorComponent
	virtual void BeginPlay() override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
	// ~UActorComponent

	// UContainerComponent
protected:
	// World->Container
	virtual FItemTransactionResult MoveItem(AItem* WorldItem, uint32 AmountToMove = UINT32_MAX) override;

	// Container->Container
	virtual FItemTransactionResult MoveItem(UContainerComponent* SourceContainer,
	                                        int32 Handle,
	                                        uint32 AmountToMove = UINT32_MAX) override;

	// Container->World
	virtual FItemTransactionResult MoveItem(int32 Handle, AItem*& OutItem, uint32 AmountToMove = UINT32_MAX) override;

	// Container->Container liquid move
	virtual FItemTransactionResult MoveLiquid(UContainerComponent* SourceContainer, float SourceAmountReal) override;

	virtual bool HasItem(int32 Handle) const override;
	virtual const FContainerItemData& GetItem(int32 Handle) const override;
	virtual UContainerComponent* GetOriginContainer() override;
	virtual TSubclassOf<UContainerWidget> GetContainerWidgetClass() const override;
	virtual FVector GetContainerOrigin() const override;
	virtual int32 GetSlotsTotal() const override;

public:
	virtual TArray<FContainerItemData> GetItemsForDisplay(AController* InstigatorController) override;
	virtual const TArray<FContainerLiquidData>& GetLiquids() const override;
	virtual float GetLiquidCapacity() override;
	virtual bool CanStoreLiquids() const override;

	// ~UContainerComponent
};
