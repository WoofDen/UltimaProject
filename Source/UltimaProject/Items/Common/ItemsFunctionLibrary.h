// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "ItemData.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ItemsFunctionLibrary.generated.h"

struct FItemData;

UENUM(BlueprintType)
enum class EItemPropCompareFunction : uint8
{
	Equals,
	NotEquals,
	
	LessThan,
	LessThanOrEqual,
	
	GreaterThan,
	GreaterThanOrEqual
};

/**
 * 
 */
UCLASS()
class ULTIMAPROJECT_API UItemsFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, BlueprintPure)
	static float GetItemProp(UPARAM(ref) const FItemData& ItemData, EItemNumericProperty Property);
	
	UFUNCTION(BlueprintCallable)
	static void SetItemProp(UPARAM(ref) FItemData& ItemData, EItemNumericProperty Property, float Value);
	
	UFUNCTION(BlueprintCallable)
	static void AddItemProp(UPARAM(ref) FItemData& ItemData, EItemNumericProperty Property, float Value);
	
	UFUNCTION(BlueprintPure)
	static bool TestItemProp(UPARAM(ref) FItemData& ItemData, EItemNumericProperty Property, EItemPropCompareFunction CompareFunction, float Value);
	
	UFUNCTION(BlueprintPure)
	static bool TestItemPropBetween(UPARAM(ref) FItemData& ItemData, EItemNumericProperty Property, float From, float To, bool bInclusive = true);
	
	UFUNCTION(BlueprintPure)
	static void GetPropRange(UPARAM(ref) const FItemData& ItemData, EItemNumericProperty Property, float& Min, float& Max);
	
};
