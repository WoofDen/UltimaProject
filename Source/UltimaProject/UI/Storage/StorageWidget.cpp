// Fill out your copyright notice in the Description page of Project Settings.

#include "StorageWidget.h"

#include "ContainerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "UltimaProject/Common/Macro.h"

class UWidgetBlueprint;

void UStorageWidget::InitializeFromStorage(IStorageInterface* InStorageActor)
{
	NULLCHECK(InStorageActor);

	// could be initialized only once for now
	if (StorageInterface.IsValid())
	{
		checkNoEntry()
		return;
	}

	StorageInterface = InStorageActor;

	// Iterate over all configured containers and connect them to their widgets
	for (UContainerWidget* ContainerWidget : GetContainerWidgets())
	{
		UContainerComponent* ContainerComponent = IStorageInterface::Execute_GetContainerComponent(Cast<UObject>(InStorageActor), ContainerWidget->ContainerNamedSlot);

		if (!ensureAlways(ContainerComponent))
		{
			// UI has a widget for a container but the owner doesn't have it
			ContainerWidget->SetVisibility(ESlateVisibility::Hidden);
			continue;
		}

		// Connect UI with container component
		ContainerWidget->SetContainerComponent(ContainerComponent);
	}
}
