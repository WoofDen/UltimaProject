// Fill out your copyright notice in the Description page of Project Settings.


#include "ItemsFunctionLibrary.h"
#include "UltimaProject/Items/Common/Item.h"
#include "UltimaProject/Items/Containers/ContainerComponent.h"

float UItemsFunctionLibrary::GetItemProp(const FItemData& ItemData, EItemNumericProperty Property)
{
	return ItemData.GetNumericProp(Property);
}

void UItemsFunctionLibrary::SetItemProp(FItemData& ItemData, EItemNumericProperty Property, float Value)
{
	ensureAlways(ItemData.IsValid());
	check(ItemData.IsSupportProp(Property));

	ItemData.SetNumericProp(Property, Value);
}

void UItemsFunctionLibrary::AddItemProp(FItemData& ItemData, EItemNumericProperty Property, float Value)
{
	ensureAlways(ItemData.IsValid());
	check(ItemData.IsSupportProp(Property));

	SetItemProp(ItemData, Property, GetItemProp(ItemData, Property) + Value);
}

bool UItemsFunctionLibrary::TestItemPropBetween(FItemData& ItemData, EItemNumericProperty Property, float From, float To, bool bInclusive)
{
	float Value = ItemData.GetNumericProp(Property);
	return bInclusive
		       ? Value >= From && Value <= To
		       : Value > From && Value < To;
}

void UItemsFunctionLibrary::GetPropRange(const FItemData& ItemData, EItemNumericProperty Property, float& Min, float& Max)
{
	switch (Property)
	{
	case EItemNumericProperty::Humidity:
	case EItemNumericProperty::Durability:
	case EItemNumericProperty::Decay:
	case EItemNumericProperty::Grow:
		Min = 0.f;
		Max = 100.f;
		break;
	case EItemNumericProperty::Temperature:
		Min = -1000.f;
		Max = 1000.f;
		break;
	case EItemNumericProperty::MAX:
		break;
	}
}

bool UItemsFunctionLibrary::TestItemProp(FItemData& ItemData, EItemNumericProperty Property, EItemPropCompareFunction CompareFunction, float CompareValue)
{
	float Value = ItemData.GetNumericProp(Property);

	switch (CompareFunction)
	{
	case EItemPropCompareFunction::Equals:
		return Value == CompareValue;
	case EItemPropCompareFunction::NotEquals:
		return Value != CompareValue;
	case EItemPropCompareFunction::LessThan:
		return Value < CompareValue;
	case EItemPropCompareFunction::LessThanOrEqual:
		return Value <= CompareValue;
	case EItemPropCompareFunction::GreaterThan:
		return Value > CompareValue;
	case EItemPropCompareFunction::GreaterThanOrEqual:
		return Value >= CompareValue;
	}

	return false;
}
