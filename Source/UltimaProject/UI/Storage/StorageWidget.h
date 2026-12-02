// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/CanvasPanel.h"
#include "UltimaProject/Items/Containers/StorageSettingsDataAsset.h"
#include "StorageWidget.generated.h"

class IStorageInterface;

/**
 * A widget that represents IStorageActorInterface actor
 * Consists of a single or multiple container widgets
 */
UCLASS()
class ULTIMAPROJECT_API UStorageWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetStorageActor(const IStorageInterface* InStorageActor);

protected:
	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UStorageSettingsDataAsset> StorageSettings;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TWeakObjectPtr<const IStorageInterface> StorageActor;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCanvasPanel> StorageCanvas;

	// UUserWidget
	virtual void NativePreConstruct() override;
	// ~UUserWidget

	void BuildStorageWidget();
	UContainerWidget* BuildContainerWidget(const FContainerSettings& Container);
};
