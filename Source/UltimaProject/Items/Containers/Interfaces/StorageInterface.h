#pragma once

#include "UltimaProject/Items/Common/Item.h"
#include "UltimaProject/Items/Containers/StorageSettingsDataAsset.h"
#include "StorageInterface.generated.h"

struct FContainerItemData;

// Storage is an object ( actor or component ) that represents a single or multiple containers
UINTERFACE(Blueprintable, BlueprintType)
class UStorageInterface : public UInterface
{
	GENERATED_BODY()
};

class IStorageInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	UContainerComponent* GetContainerComponent(EContainerNamedSlot Slot) const;

	virtual UStorageSettingsDataAsset* GetStorageSettingsDataAsset() const;
	virtual bool IsStorageAccessible(const AController* Instigator) const;
};
