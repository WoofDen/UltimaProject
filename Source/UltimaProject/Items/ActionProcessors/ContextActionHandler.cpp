// Fill out your copyright notice in the Description page of Project Settings.

#include "ContextActionHandler.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Framework/UPPlayerController.h"

bool UContextActionHandler::HandleActionFromCDO(AUPPlayerController* PC, TSubclassOf<UContextActionHandler> HandlerClass, const FItemDataVariation& ItemVariation)
{
	UContextActionHandler* HandlerCDO = HandlerClass->GetDefaultObject<UContextActionHandler>();
	ensure(HandlerCDO);
	NULLCHECK_RETURN(HandlerCDO, false);

	return HandlerCDO->HandleAction(PC, ItemVariation);
}

bool UContextActionHandler::HandleAction(AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	return true;
}

bool UContextActionHandler::IsAvailable(const AUPPlayerController* PC, const FItemDataVariation& ItemVariation)
{
	return true;
}
