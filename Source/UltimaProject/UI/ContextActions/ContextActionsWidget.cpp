// Fill out your copyright notice in the Description page of Project Settings.

#include "ContextActionsWidget.h"
#include "ContextActionRow.h"
#include "Blueprint/WidgetTree.h"
#include "Components/PanelWidget.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Framework/UPPlayerController.h"
#include "UltimaProject/Items/ActionProcessors/ContextActionHandler.h"
#include "UltimaProject/Items/Common/ItemData.h"

bool UContextActionsWidget::ConstructFromItem(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	NULLCHECK_RETURN(ActionsPanel, false);
	NULLCHECK_RETURN(ActionWidgetClass, false);
	NULLCHECK_RETURN(WidgetTree, false);

	const UItemDataAsset* ItemData = ItemVariation.GetStaticData();
	if (!ItemData || ItemData->ContextActions.IsEmpty())
	{
		return false;
	}

	SourceItem = ItemVariation;
	ActionsPanel->ClearChildren();

	// Construct menu
	bool bHasAvailableOptions = false;
	for (const FItemContextAction& ContextAction : ItemData->ContextActions)
	{
		if (!IsValid(ContextAction.ContextActionHandlerClass))
		{
			continue;
		}

		UContextActionHandler* HandlerCDO = ContextAction.ContextActionHandlerClass->GetDefaultObject<UContextActionHandler>();

		if (!HandlerCDO || !HandlerCDO->IsAvailable(PC, ItemVariation))
		{
			continue;
		}

		UContextActionRow* Entry = WidgetTree->ConstructWidget<UContextActionRow>(ActionWidgetClass);
		if (ensureAlways(Entry))
		{
			Entry->HandlerClass = ContextAction.ContextActionHandlerClass;
			Entry->ActionsMenuOwner = this;
			Entry->ConstructFromContextAction(ContextAction);
			ActionsPanel->AddChild(Entry);

			bHasAvailableOptions = true;
		}
	}

	return bHasAvailableOptions;
}

void UContextActionsWidget::NativePreConstruct()
{
	Super::NativePreConstruct();

#if WITH_EDITOR
	if (IsDesignTime() && DesignItemDA)
	{
		ActionsPanel->ClearChildren();

		// Using DesignItemDA build buttons as example
		for (const FItemContextAction& ContextAction : DesignItemDA->ContextActions)
		{
			UContextActionRow* Entry = WidgetTree->ConstructWidget<UContextActionRow>(ActionWidgetClass);
			if (ensureAlways(Entry))
			{
				Entry->ConstructFromContextAction(ContextAction);
				ActionsPanel->AddChild(Entry);
			}
		}
	}
#endif
}
