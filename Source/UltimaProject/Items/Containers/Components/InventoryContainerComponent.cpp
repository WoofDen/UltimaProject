#include "InventoryContainerComponent.h"
#include "UltimaProject/Characters/UPCharacter.h"
#include "UltimaProject/Common/Macro.h"

UInventoryContainerComponent::UInventoryContainerComponent()
{
}

void UInventoryContainerComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<AUPCharacter>(GetOwner());

	// Own inventory should be always replicated to the player
	SetIsReplicated(true);
}
