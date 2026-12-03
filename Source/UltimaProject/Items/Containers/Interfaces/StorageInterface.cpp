#include "StorageInterface.h"

const UStorageSettingsDataAsset* IStorageInterface::GetStorageSettingsDataAsset() const
{
	return nullptr;
}

bool IStorageInterface::IsStorageAccessible(const AController* Instigator) const
{
	return false;
}

void IStorageInterface::OnOpened(AController* Instigator)
{
}

void IStorageInterface::OnClosed(AController* Instigator)
{
}
