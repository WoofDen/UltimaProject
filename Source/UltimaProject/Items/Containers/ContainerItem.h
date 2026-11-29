#pragma once

#include "CoreMinimal.h"
#include "ContainerComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "ContainerItem.generated.h"

class UTextLayoutWidget;
class UImage;

USTRUCT(BlueprintType)
struct FItemPropIconSettings
{
	GENERATED_BODY()

	FItemPropIconSettings() = default;

	UPROPERTY(EditAnywhere, Category="UP")
	TArray<FVector2f> PropertyRanges;

	UPROPERTY(EditDefaultsOnly, Category="UP")
	TArray<TObjectPtr<UObject>> Icons;
};

UCLASS()
class ULTIMAPROJECT_API UContainerItem : public UUserWidget
{
	GENERATED_BODY()

	void AddStatusIcon(UObject* ResourceObject);
	void BuildPropertyIcons(const FItemData& ItemData);

protected:
	// Item data

	UPROPERTY(BlueprintReadOnly)
	FItemDataDefinition CurrentItem;
	
	TWeakObjectPtr<UContainerWidget> ParentContainerWidget;

	UPROPERTY(BlueprintReadOnly)
	int32 ContainerItemHandle = FContainerItemData::InvalidHandle;

	UPROPERTY(EditDefaultsOnly)
	TMap<EItemNumericProperty, FItemPropIconSettings> PropertyIcons;

	// Widgets
	UPROPERTY(EditDefaultsOnly, meta=(BindWidget))
	TObjectPtr<UImage> ItemIcon;

	UPROPERTY(EditDefaultsOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> ItemAmount;

	UPROPERTY(EditDefaultsOnly, meta=(BindWidget))
	TObjectPtr<UHorizontalBox> StatusList;

	UPROPERTY(EditDefaultsOnly)
	FSlateBrush StatusBrushSettings;

	// UUserWidget
	virtual void NativePreConstruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	// ~UUserWidget
public:

	UFUNCTION(BlueprintCallable)
	void SetItem(UContainerWidget* ContainerWidget, const FContainerItemData& Item);

	UFUNCTION(BlueprintCallable)
	void ResetItem();

	UFUNCTION(BlueprintCallable, BlueprintPure)
	bool IsEmpty() const
	{
		return !CurrentItem.IsValid();
	}
	
	int32 GetContainerItemHandle() const;
	UContainerComponent* GetContainerComponent() const;
};
