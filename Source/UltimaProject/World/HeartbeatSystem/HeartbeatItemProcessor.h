// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "UltimaProject/Items/Containers/ContainerComponent.h"
#include "UObject/Interface.h"
#include "HeartbeatItemProcessor.generated.h"

/**
 * Server-only objects that externally implement heartbeat logic for certain item categories
 */
UCLASS(Blueprintable)
class ULTIMAPROJECT_API UHeartbeatItemProcessor : public UObject
{
	GENERATED_BODY()

	static TMap<const UClass*, TStrongObjectPtr<UHeartbeatItemProcessor>> InstancePool;

protected:
	// How many of ml is soaked per second by a single item
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Humidity", meta=(ClampMin = 0.f))
	float HumidityConsumptionRate = 0.f;

	// % how much humidity is grown per s
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Humidity", meta=(ClampMin = 0.f, ClampMax = 100.f))
	float HumidityGrowRate = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Temperature")
	float AmbientTemperature = 30.f;

	// How fast the whole item loses temperature per second
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Temperature")
	float ThermalExchangeCoefficient = 0.01f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Temperature")
	float ContainerThermalExchangeCoefficient = 0.01f;

	float CalculateProp(float Current, float Target, float SpeedPerMinute, uint64 TimePassed);

	float CalculateTemperature(float EnvironmentTemperature, float ItemTemperature, float ThermalCoefficient, float DeltaTime) const;

	// Update Temperature prop. Returns true if the prop was changed
	bool ProcessTemperature(FItemData& ItemData, const FItemDataVariation& ItemLocation, int32 TimePassed);

	// Update Humidity prop. Returns true if the prop was changed
	bool ProcessHumidity(FItemData& ItemData, const FItemDataVariation& ItemLocation, int32 TimePassed);

	UFUNCTION(BlueprintNativeEvent)
	bool HeartbeatInternal(UPARAM(ref) FItemData& ItemData, UPARAM(ref) const FItemDataVariation& ItemLocation, int64 CurrentTime, int32 TimePassed);

	// ~UObject
	virtual void BeginDestroy() override;
	// ~UObject end

public:
	virtual bool ProcessHeartbeat(AItem* WorldItem, int64 CurrentTime, int32 TimePassed);
	// Processes a container item addressed by handle.
	// Never pass references into container arrays here: the BP implementation may Destroy/Spawn items,
	// which reallocates the array, and the BlueprintNativeEvent thunk writes the ref param back after the call.
	virtual bool ProcessHeartbeat(UContainerComponent* Container, int32 Handle, int64 CurrentTime, int32 TimePassed);

	static UHeartbeatItemProcessor* GetInstance(const UClass* InstanceClass, bool bCreateIfMissing = true);
};
