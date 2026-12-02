#pragma once

#include "UltimaProject/Items/Containers/ContainerComponent.h"
#include "InventoryContainerComponent.generated.h"

UCLASS(Blueprintable)
class ULTIMAPROJECT_API UInventoryContainerComponent : public UContainerComponent
{
	GENERATED_BODY()

protected:
	TWeakObjectPtr<APawn> OwnerCharacter;

public:
	UInventoryContainerComponent();

	// UActorComponent
	virtual void BeginPlay() override;
	// ~UActorComponent
};
