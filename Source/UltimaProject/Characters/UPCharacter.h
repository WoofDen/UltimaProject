// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// Game includes
#include "UltimaProject/Framework/UPPlayerController.h"
#include "UltimaProject/GAS/Attributes/UPBaseAttributeSet.h"
#include "UltimaProject/SkillSystem/SkillSystemComponent.h"
#include "UltimaProject/GAS/UPAbilitySystemComponent.h"

// Engine includes
#include "Camera/CameraComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/SpringArmComponent.h"
#include "AbilitySystemInterface.h"

// Generated include
#include "UPCharacter.generated.h"

class UInventoryContainerComponent;

UCLASS(Blueprintable, BlueprintType)
class ULTIMAPROJECT_API AUPCharacter : public ACharacter, public IStorageInterface
{
	GENERATED_BODY()

public:
	AUPCharacter();

	// AActor
	virtual void BeginPlay() override;
	virtual void PostInitializeComponents() override;
	// ~AActor

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// TODO maybe interface ( or modular plugin? )
	UFUNCTION(BlueprintImplementableEvent)
	void OnGameplayReady();

private:
	bool bGameplayReadyStateBroadcasted = false;

	void UpdateGameplayReadyState();

#pragma region Camera

private:
	UPROPERTY(EditAnywhere)
	TObjectPtr<USpringArmComponent> SpringArmComponent;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UCameraComponent> CameraComponent;

public:
	USpringArmComponent* GetSpringArmComponent() const { return SpringArmComponent; }

	UFUNCTION(BlueprintCallable, BlueprintPure)
	UCameraComponent* GetCameraComponent() const { return CameraComponent; }
#pragma  endregion
#pragma region Controller

private:
	UPROPERTY()
	AUPPlayerController* PlayerController = nullptr;

public:
	UFUNCTION(BlueprintCallable, BlueprintPure)
	AUPPlayerController* GetPlayerController();
#pragma endregion
#pragma region Input
#pragma endregion
#pragma region Inventory

protected:
	UPROPERTY(EditAnywhere, ReplicatedUsing=OnRep_InventoryComponent, Transient)
	TObjectPtr<UInventoryContainerComponent> InventoryComponent;

	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UStorageSettingsDataAsset> PlayerStorageSettings;

	UFUNCTION()
	void OnRep_InventoryComponent();

public:
	UFUNCTION(BlueprintCallable)
	FORCEINLINE UInventoryContainerComponent* GetInventoryComponent() const { return InventoryComponent; };

	// IStorageActorInterface
	virtual UContainerComponent* GetContainerComponent_Implementation(EContainerNamedSlot Slot) const override;
	virtual TArray<UContainerComponent*> GetContainerComponents_Implementation() override;
	virtual const UStorageSettingsDataAsset* GetStorageSettingsDataAsset() const override;
	virtual bool IsStorageAccessible(const AController* AccessInstigator) const override;
	// ~IStorageActorInterface
	
private:
	void InitializeInventory();

#pragma endregion
};
