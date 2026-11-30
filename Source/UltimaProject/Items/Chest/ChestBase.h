// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// Game includes
#include "UltimaProject/Items/Containers/Components/ExternalContainerComponent.h"
#include "UltimaProject/Items/Containers/Interfaces/StorageActorInterface.h"

// Generated includes
#include "ChestBase.generated.h"

// Base for any in-world container
UCLASS(Blueprintable)
class ULTIMAPROJECT_API AChestBase : public AItem,
                                     public IStorageActorInterface
{
	GENERATED_BODY()

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UExternalContainerComponent> ContainerComponent;

public:
	AChestBase();

	// IContainerInterface
	virtual UContainerComponent* GetMainContainerComponent_Implementation() const override;
	virtual TArray<UContainerComponent*> GetContainerComponents_Implementation() const override;
	// ~IContainerInterface
};
