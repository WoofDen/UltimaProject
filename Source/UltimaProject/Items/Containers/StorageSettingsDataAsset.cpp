// Fill out your copyright notice in the Description page of Project Settings.

#include "StorageSettingsDataAsset.h"

FPrimaryAssetId UStorageSettingsDataAsset::GetPrimaryAssetId() const
{
	return FPrimaryAssetId("StorageSettings", GetFName());
}

const FContainerSettings* UStorageSettingsDataAsset::GetContainerSettings(EContainerNamedSlot Slot) const
{
	if (Containers.IsEmpty())
	{
		checkNoEntry();
		return nullptr;
	}

	switch (Slot)
	{
	case EContainerNamedSlot::AnyItemContainer:
		{
			for (const auto& SettingsTuple : Containers)
			{
				if (SettingsTuple.Value.DefaultSlotCapacity > 0)
				{
					return &SettingsTuple.Value;
				}
			}

			break;
		}

	case EContainerNamedSlot::AnyLiquidContainer:
		{
			for (const auto& SettingsTuple : Containers)
			{
				if (SettingsTuple.Value.DefaultLiquidCapacity > 0)
				{
					return &SettingsTuple.Value;
				}
			}
		}

	case EContainerNamedSlot::AnyContainer:
		{
			for (const auto& SettingsTuple : Containers)
			{
				return &SettingsTuple.Value;
			}

			return nullptr;
		}

	default:
		return Containers.Find(Slot);
	}
	
	return nullptr;
}
