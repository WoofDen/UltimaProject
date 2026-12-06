#pragma once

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

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	TArray<UContainerComponent*> GetContainerComponents();

	virtual const UStorageSettingsDataAsset* GetStorageSettingsDataAsset() const;
	virtual bool IsStorageAccessible(const AController* Instigator) const;

	// On storage opened
	// Client & server for external containers
	// Client only for personal containers
	virtual void OnOpened(AController* Instigator);
	
	// On storage closed
	// Client & server for external containers
	// Client only for personal containers
	virtual void OnClosed(AController* Instigator);
};
