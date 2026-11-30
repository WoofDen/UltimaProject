#pragma once

#include "UltimaProject/Items/Common/Item.h"
#include "StorageActorInterface.generated.h"

struct FContainerItemData;
// Interface for actors that represents a container or has some container logic ( chests, shelfs )
UINTERFACE(Blueprintable, BlueprintType)
class UStorageActorInterface : public UInterface
{
	GENERATED_BODY()
};

class IStorageActorInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	UContainerComponent* GetMainContainerComponent() const;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	TArray<UContainerComponent*> GetContainerComponents() const;
};
