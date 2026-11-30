// Fill out your copyright notice in the Description page of Project Settings.

#include "HeartbeatItemProcessor.h"
#include "UltimaProject/Common/Macro.h"
#include "UltimaProject/Items/Common/ItemsFunctionLibrary.h"

TMap<const UClass*, TStrongObjectPtr<UHeartbeatItemProcessor>> UHeartbeatItemProcessor::InstancePool;

bool UHeartbeatItemProcessor::HeartbeatInternal_Implementation(FItemData& ItemData, const FItemDataVariation& ItemDataLocation, int64 CurrentTime, int32 TimePassed)
{
	// ItemData is a local copy owned by ProcessHeartbeat. It is written back to the container item
	// (and the change is propagated) by ProcessHeartbeat after this call returns.
	ProcessTemperature(ItemData, ItemDataLocation, TimePassed);
	ProcessHumidity(ItemData, ItemDataLocation, TimePassed);

	return true;
}

void UHeartbeatItemProcessor::BeginDestroy()
{
	UClass* Class = GetClass();
	InstancePool.Remove(Class);

	Super::BeginDestroy();
}

float UHeartbeatItemProcessor::CalculateProp(float Current, float Target, float SpeedPerMinute, uint64 TimePassed)
{
	if (Target == Current)
	{
		return Target;
	}

	const float Delta = static_cast<float>(TimePassed) / 60.f * SpeedPerMinute;

	if (Target > Current)
	{
		return FMath::Min(Current + Delta, Target);
	}

	return FMath::Max(Current - Delta, Target);
}

float UHeartbeatItemProcessor::CalculateTemperature(float EnvironmentTemperature, float ItemTemperature, float ThermalCoefficient, float DeltaTime) const
{
	const float Alpha = 1.0f - FMath::Exp(-ThermalCoefficient * DeltaTime);
	return FMath::Lerp(ItemTemperature, EnvironmentTemperature, Alpha);
}

bool UHeartbeatItemProcessor::ProcessTemperature(FItemData& ItemData, const FItemDataVariation& ItemDataLocation, int32 TimePassed)
{
	// Temperature
	const float CurrentTemperature = ItemData.GetNumericProp(EItemNumericProperty::Temperature);

	const float ExchangeCoefficient = ItemDataLocation.IsWorldItem()
		                                  ? ThermalExchangeCoefficient
		                                  : ContainerThermalExchangeCoefficient;

	const float NewTemperature = CalculateTemperature(AmbientTemperature, CurrentTemperature, ExchangeCoefficient, TimePassed);
	ItemData.SetNumericProp(EItemNumericProperty::Temperature, NewTemperature);

	return true;
}

bool UHeartbeatItemProcessor::ProcessHumidity(FItemData& ItemData, const FItemDataVariation& ItemLocation, int32 TimePassed)
{
	const float CurrentHumidityLevel = ItemData.GetNumericProp(EItemNumericProperty::Humidity);

	float MinHumidity, MaxHumidity;
	UItemsFunctionLibrary::GetPropRange(ItemData, EItemNumericProperty::Humidity, MinHumidity, MaxHumidity);

	// Humidity grows if there is a liquid
	// Even with Humidity 1.0f the liquid will be consumed to sustain this level
	if (ItemLocation.ContainerComponent.IsValid()
		&& ItemLocation.ContainerComponent->CanStoreLiquids()
		&& ItemLocation.ContainerComponent->GetLiquidCapacityUsed(false) > 0)
	{
		const float SoakCapacity = ItemData.GetAmount() * HumidityConsumptionRate;
		const float SoakAmountReal = FMath::Min(ItemLocation.ContainerComponent->GetLiquidCapacityUsed(false), SoakCapacity);

		TMap<FLiquidDescriptor, float> ExtractedLiquids = ItemLocation.ContainerComponent->ExtractLiquid(SoakAmountReal);

		if (!ExtractedLiquids.IsEmpty())
		{
			const float SoakResult = SoakAmountReal / SoakCapacity;
			const float HumidityDelta = HumidityGrowRate * SoakResult * TimePassed;
			const float HumidityNewValue = FMath::Clamp(CurrentHumidityLevel + HumidityDelta, MinHumidity, MaxHumidity);

			ItemData.SetNumericProp(EItemNumericProperty::Humidity, HumidityNewValue);

			return true;
		}
	}

	// A world item or a dry container
	// Humidity loss
	if (CurrentHumidityLevel > 0)
	{
		const float HumidityDelta = HumidityGrowRate * TimePassed;
		const float HumidityNewValue = FMath::Clamp(CurrentHumidityLevel - HumidityDelta, 0, 1.f);

		ItemData.SetNumericProp(EItemNumericProperty::Humidity, HumidityNewValue);

		return true;
	}

	return false;
}

// Add default functionality here for any IHeartbeatProcessorInterface functions that are not pure virtual.
bool UHeartbeatItemProcessor::ProcessHeartbeat(AItem* WorldItem, int64 CurrentTime, int32 TimePassed)
{
	NULLCHECK_RETURN(WorldItem, false);

	FItemDataVariation ItemLocation;
	ItemLocation.Item = WorldItem;

	// Work on a copy: the BP may destroy/replace the item while processing
	FItemData ItemDataCopy = WorldItem->GetItemData();
	const UItemDataAsset* OriginalStaticData = ItemDataCopy.GetStaticData();

	const bool bResult = HeartbeatInternal(ItemDataCopy, ItemLocation, CurrentTime, TimePassed);

	// Write back only if the very same item still exists
	if (IsValid(WorldItem) && !WorldItem->IsActorBeingDestroyed()
		&& WorldItem->GetItemData().GetStaticData() == OriginalStaticData)
	{
		WorldItem->GetItemDataMutable() = MoveTemp(ItemDataCopy);
	}

	return bResult;
}

bool UHeartbeatItemProcessor::ProcessHeartbeat(UContainerComponent* Container, int32 Handle, int64 CurrentTime, int32 TimePassed)
{
	NULLCHECK_RETURN(Container, false);

	FItemData ItemDataCopy;
	const UItemDataAsset* OriginalStaticData = nullptr;
	{
		// Scoped: this reference is invalid as soon as the container is modified
		const FContainerItemData& ContainerItem = Container->GetItem(Handle);
		if (!ContainerItem.IsValid())
		{
			return false;
		}

		ItemDataCopy = ContainerItem.GetItemData();
		OriginalStaticData = ItemDataCopy.GetStaticData();
	}

	FItemDataVariation ItemLocation;
	ItemLocation.ContainerComponent = Container;
	ItemLocation.ContainerItemHandle = Handle;

	// The BP may freely Destroy/Spawn items in the container here
	const bool bResult = HeartbeatInternal(ItemDataCopy, ItemLocation, CurrentTime, TimePassed);

	// Re-resolve by handle. If the item was destroyed (or replaced), discard the copy.
	if (Container->HasItem(Handle))
	{
		FContainerItemData& ContainerItem = Container->GetItemMutable(Handle);
		if (ContainerItem.IsValid() && ContainerItem.GetItemData().GetStaticData() == OriginalStaticData)
		{
			ContainerItem.GetItemDataMutable() = MoveTemp(ItemDataCopy);

			// Mark dirty & propagate to proxies AFTER the write-back
			Container->OnExternalItemChange(Handle);
		}
	}

	return bResult;
}

UHeartbeatItemProcessor* UHeartbeatItemProcessor::GetInstance(const UClass* InstanceClass, bool bCreateIfMissing)
{
	NULLCHECK_RETURN(InstanceClass, nullptr);

	if (InstancePool.Contains(InstanceClass))
	{
		ensureAlways(InstancePool[InstanceClass].IsValid());
		return InstancePool[InstanceClass].Get();
	}

	if (!bCreateIfMissing)
	{
		return nullptr;
	}

	UHeartbeatItemProcessor* NewInstance = NewObject<UHeartbeatItemProcessor>(
		GetTransientPackage(),
		InstanceClass,
		InstanceClass->GetFName(),
		RF_Transient
	);

	NULLCHECK_RETURN(InstanceClass, nullptr);

	InstancePool.Add(InstanceClass, TStrongObjectPtr(NewInstance));
	return NewInstance;
}
