// Fill out your copyright notice in the Description page of Project Settings.

#include "StorageWidget.h"

#include "ContainerWidget.h"
#include "UltimaProject/Common/Macro.h"

void UStorageWidget::SetStorageActor(const IStorageInterface* InStorageActor)
{
	NULLCHECK(InStorageActor);

	// could be initialized only once for now
	if (ensureAlways(!StorageActor.IsValid()))
	{
		return;
	}

	StorageActor = InStorageActor;
}

void UStorageWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (!StorageSettings.IsNull())
	{
		BuildStorageWidget();
	}
}

void UStorageWidget::BuildStorageWidget()
{
	UStorageSettingsDataAsset* StorageSettingsDataAsset = StorageSettings.LoadSynchronous();
	NULLCHECK(StorageSettingsDataAsset);

	for (const auto& ContainerPair : StorageSettingsDataAsset->Containers)
	{
		UContainerWidget* Widget = BuildContainerWidget(ContainerPair.Value);
	}
}

UContainerWidget* UStorageWidget::BuildContainerWidget(const FContainerSettings& Container)
{
	NULLCHECK_RETURN(StorageCanvas, nullptr);
	NULLCHECK_RETURN(Container.ContainerWidgetClass, nullptr);

	UContainerWidget* Widget = CreateWidget<UContainerWidget>(this, Container.ContainerWidgetClass);
	NULLCHECK_RETURN(Widget, nullptr);
	
	StorageCanvas->AddChild(Widget);

	return Widget;
}
