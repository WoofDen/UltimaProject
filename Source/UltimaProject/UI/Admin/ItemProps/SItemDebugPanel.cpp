#include "UltimaProject/UI/Admin/ItemProps/SItemDebugPanel.h"
#include "Styling/CoreStyle.h"
#include "UltimaProject/Items/Common/Item.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	FString EnumName(const UEnum* Enum, int64 Value)
	{
		if (Enum)
		{
			const FString Name = Enum->GetNameStringByValue(Value);
			if (!Name.IsEmpty())
			{
				return Name;
			}
		}
		return FString::Printf(TEXT("%lld"), Value);
	}

	FString BuildInstanceText(const FItemDataVariation& Variation)
	{
		if (!Variation.IsValid())
		{
			return TEXT("Item is no longer valid");
		}

		const FItemData& Data = Variation.GetItemData();
		if (!Data.IsValid())
		{
			return TEXT("Item data is not available");
		}

		const UItemDataAsset* Asset = Data.GetStaticData();
		const FItemInstanceData& Instance = Data.GetInstanceData();

		TArray<FString> Lines;

		Lines.Add(FString::Printf(TEXT("Item: %s"), Asset ? *Asset->GetName() : TEXT("None")));

		if (Variation.IsWorldItem())
		{
			Lines.Add(FString::Printf(TEXT("Source: World actor %s"), *Variation.Item->GetName()));
		}
		else
		{
			Lines.Add(FString::Printf(TEXT("Source: Container item (handle %d)"), Variation.ContainerItemHandle));
		}

		Lines.Add(FString());
		Lines.Add(FString::Printf(TEXT("Amount: %d"), Instance.Amount));
		Lines.Add(FString());
		Lines.Add(TEXT("Properties"));

		const FItemProperties& Props = Instance.Properties;
		const UEnum* PropEnum = StaticEnum<EItemNumericProperty>();

		const int32 Count = FMath::Min(Props.PropertyKeys.Num(), Props.PropertyValues.Num());
		for (int32 Index = 0; Index < Count; ++Index)
		{
			// GetNameStringByValue returns the name without the "EItemNumericProperty::" part
			Lines.Add(FString::Printf(TEXT("%s: %s"),
				*EnumName(PropEnum, static_cast<int64>(Props.PropertyKeys[Index])),
				*FString::SanitizeFloat(Props.PropertyValues[Index])));
		}

		if (Count == 0)
		{
			Lines.Add(TEXT("(none)"));
		}

		const FLiquidDescriptor& Solid = Props.SolidSubstance;
		Lines.Add(FString::Printf(TEXT("SolidSubstance: %s"), *EnumName(StaticEnum<ESubstance>(), static_cast<int64>(Solid.Type))));

		if (Solid.MetaFlags != 0)
		{
			TArray<FString> FlagNames;
			for (int32 Bit = 0; Bit < 64; ++Bit)
			{
				if ((Solid.MetaFlags & (uint64(1) << Bit)) != 0)
				{
					const FString Name = Solid.MetaFlagsEnum ? Solid.MetaFlagsEnum->GetNameStringByValue(Bit) : FString();
					FlagNames.Add(Name.IsEmpty() ? FString::Printf(TEXT("bit %d"), Bit) : Name);
				}
			}
			Lines.Add(FString::Printf(TEXT("SolidSubstance.MetaFlags: %s"), *FString::Join(FlagNames, TEXT(", "))));
		}

		return FString::Join(Lines, TEXT("\n"));
	}

	FString BuildStaticText(const UItemDataAsset* Asset)
	{
		if (!Asset)
		{
			return TEXT("No static data");
		}

		static const TSet<FName> Ignored = {
			TEXT("ContextActions"),
			TEXT("Icon"),
			TEXT("WorldMesh"),
			TEXT("OverrideMaterials"),
			TEXT("bOverrideWorldTransform"),
			TEXT("WorldMeshTransform"),
			TEXT("DefaultProperties")
		};

		TArray<FString> Lines;
		Lines.Add(FString::Printf(TEXT("Asset: %s"), *Asset->GetName()));
		Lines.Add(FString());

		// ExcludeSuper: only fields declared in UItemDataAsset itself
		for (TFieldIterator<FProperty> It(UItemDataAsset::StaticClass(), EFieldIteratorFlags::ExcludeSuper); It; ++It)
		{
			const FProperty* Prop = *It;

			if (Ignored.Contains(Prop->GetFName()))
			{
				continue;
			}

			// Only values that fit a single row
			if (CastField<FArrayProperty>(Prop) || CastField<FMapProperty>(Prop)
				|| CastField<FSetProperty>(Prop) || CastField<FStructProperty>(Prop))
			{
				continue;
			}

			const void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(Asset);
			FString Value;

			if (const FClassProperty* ClassProp = CastField<FClassProperty>(Prop))
			{
				const UObject* Class = ClassProp->GetObjectPropertyValue(ValuePtr);
				Value = Class ? Class->GetName() : TEXT("None");
			}
			else if (const FSoftObjectProperty* SoftProp = CastField<FSoftObjectProperty>(Prop))
			{
				const FSoftObjectPtr SoftPtr = SoftProp->GetPropertyValue(ValuePtr);
				Value = SoftPtr.IsNull() ? FString(TEXT("None")) : SoftPtr.ToSoftObjectPath().GetAssetName();
			}
			else if (const FObjectPropertyBase* ObjProp = CastField<FObjectPropertyBase>(Prop))
			{
				const UObject* Object = ObjProp->GetObjectPropertyValue(ValuePtr);
				Value = Object ? Object->GetName() : TEXT("None");
			}
			else if (const FTextProperty* TextProp = CastField<FTextProperty>(Prop))
			{
				Value = TextProp->GetPropertyValue(ValuePtr).ToString();
			}
			else
			{
				Prop->ExportText_Direct(Value, ValuePtr, ValuePtr, nullptr, PPF_None);
			}

			Lines.Add(FString::Printf(TEXT("%s : %s"), *Prop->GetName(), *Value));
		}

		return FString::Join(Lines, TEXT("\n"));
	}
}

void SItemDebugPanel::Construct(const FArguments& InArgs)
{
	Variation = InArgs._Variation;
	StaticText = FText::FromString(BuildStaticText(Variation.IsValid() ? Variation.GetStaticData() : nullptr));

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("GenericWhiteBox");
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", 10);
	const FSlateFontInfo BoldFont = FCoreStyle::GetDefaultFontStyle("Bold", 10);

	TitleBar = SNew(SBorder)
		.BorderImage(WhiteBrush)
		.BorderBackgroundColor(FLinearColor(0.07f, 0.07f, 0.07f, 1.f))
		.Padding(FMargin(6.f, 3.f))
		.Cursor(EMouseCursor::CardinalCross)
		.OnMouseButtonDown(this, &SItemDebugPanel::OnTitleMouseDown)
		.OnMouseButtonUp(this, &SItemDebugPanel::OnTitleMouseUp)
		.OnMouseMove(this, &SItemDebugPanel::OnTitleMouseMove)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Font(BoldFont)
				.ColorAndOpacity(FLinearColor::White)
				.Text(FText::FromString(TEXT("Item Debug")))
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SButton)
				.ButtonColorAndOpacity_Lambda([this]()
				{
					return bPinned ? FLinearColor(0.2f, 0.7f, 0.3f) : FLinearColor(0.3f, 0.3f, 0.3f);
				})
				.OnClicked(this, &SItemDebugPanel::OnPinClicked)
				[
					SNew(STextBlock)
					.Font(Font)
					.ColorAndOpacity(FLinearColor::White)
					.Text_Lambda([this]()
					{
						return FText::FromString(bPinned ? TEXT("Pinned") : TEXT("Pin"));
					})
				]
			]
		];

	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(PanelWidth)
		.HeightOverride(PanelHeight)
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(FLinearColor(0.18f, 0.18f, 0.18f, 0.95f))
			.Padding(0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					TitleBar.ToSharedRef()
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(4.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					[
						MakeTabButton(FText::FromString(TEXT("Instance")), 0)
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					.Padding(4.f, 0.f, 0.f, 0.f)
					[
						MakeTabButton(FText::FromString(TEXT("Static")), 1)
					]
				]
				+ SVerticalBox::Slot()
				.FillHeight(1.f)
				.Padding(6.f)
				[
					SNew(SWidgetSwitcher)
					.WidgetIndex_Lambda([this]() { return TabIndex; })
					+ SWidgetSwitcher::Slot()
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[
							SNew(STextBlock)
							.Font(Font)
							.ColorAndOpacity(FLinearColor::White)
							.AutoWrapText(true)
							// Re-evaluated every frame, so values stay live
							.Text_Lambda([this]()
							{
								return FText::FromString(BuildInstanceText(Variation));
							})
						]
					]
					+ SWidgetSwitcher::Slot()
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[
							SNew(STextBlock)
							.Font(Font)
							.ColorAndOpacity(FLinearColor::White)
							.AutoWrapText(true)
							.Text_Lambda([this]() { return StaticText; })
						]
					]
				]
			]
		]
	];
}

TSharedRef<SWidget> SItemDebugPanel::MakeTabButton(const FText& Label, int32 Index)
{
	return SNew(SButton)
		.HAlign(HAlign_Center)
		.ButtonColorAndOpacity_Lambda([this, Index]()
		{
			return TabIndex == Index ? FLinearColor(0.3f, 0.5f, 0.9f) : FLinearColor(0.3f, 0.3f, 0.3f);
		})
		.OnClicked_Lambda([this, Index]()
		{
			TabIndex = Index;
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 10))
			.ColorAndOpacity(FLinearColor::White)
			.Text(Label)
		];
}

FReply SItemDebugPanel::OnPinClicked()
{
	bPinned = !bPinned;
	return FReply::Handled();
}

void SItemDebugPanel::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
	bPointerInside = true;

	// Merely entering the panel never starts a drag: discard a stale drag flag
	if (bDragging && !IsDragActive(MouseEvent))
	{
		bDragging = false;
	}
}

bool SItemDebugPanel::IsDragActive(const FPointerEvent& MouseEvent) const
{
	return bDragging
		&& TitleBar.IsValid()
		&& TitleBar->HasMouseCapture()
		&& MouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton);
}

void SItemDebugPanel::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseLeave(MouseEvent);
	bPointerInside = false;

	if (bDragging && !IsDragActive(MouseEvent))
	{
		bDragging = false;
	}

	// Unpinned panels live only while the cursor is inside them.
	// While dragging the mouse is captured, so don't close in the middle of a drag.
	if (!bPinned && !bDragging)
	{
		bWantsClose = true;
	}
}

FReply SItemDebugPanel::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// Title bar and buttons handle the left button themselves, so only the right button gets here
	if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (bPinned)
		{
			bWantsClose = true;
		}
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

FReply SItemDebugPanel::OnTitleMouseDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDragging = true;
		return FReply::Handled().CaptureMouse(TitleBar.ToSharedRef());
	}

	return FReply::Unhandled();
}

FReply SItemDebugPanel::OnTitleMouseUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bDragging && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDragging = false;

		// The cursor may have been released outside of the panel
		if (!MyGeometry.IsUnderLocation(MouseEvent.GetScreenSpacePosition()) && !bPinned)
		{
			bWantsClose = true;
		}

		return FReply::Handled().ReleaseMouseCapture();
	}

	return FReply::Unhandled();
}

FReply SItemDebugPanel::OnTitleMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!bDragging)
	{
		return FReply::Unhandled();
	}

	// Capture lost or left button already released (the mouse-up may have been missed): stop dragging
	if (!IsDragActive(MouseEvent))
	{
		bDragging = false;
		return TitleBar->HasMouseCapture() ? FReply::Handled().ReleaseMouseCapture() : FReply::Unhandled();
	}

	{
		// Delta in local (DPI scaled) space, so it matches the units of Position
		const FVector2f Delta = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition())
			- MyGeometry.AbsoluteToLocal(MouseEvent.GetLastScreenSpacePosition());

		Position += Delta;
		return FReply::Handled();
	}

	// return FReply::Unhandled();
}
