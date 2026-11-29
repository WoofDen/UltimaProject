#pragma once

#include "Widgets/SCompoundWidget.h"
#include "UltimaProject/Items/Common/ItemData.h"

class SBorder;

/**
 * Debug panel that displays FItemData of a single item (pure Slate).
 * Tabs: "Instance" (FItemData::InstanceData) and "Static" (UItemDataAsset).
 * The panel itself does not position itself: FItemDebugWidgetManager wraps it
 * and reads GetPosition() (viewport-space, DPI scaled).
 */
class SItemDebugPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SItemDebugPanel) {}
		SLATE_ARGUMENT(FItemDataVariation, Variation)
	SLATE_END_ARGS()

	static constexpr float PanelWidth = 340.f;
	static constexpr float PanelHeight = 320.f;

	void Construct(const FArguments& InArgs);

	const FItemDataVariation& GetVariation() const { return Variation; }

	bool IsPinned() const { return bPinned; }

	// Set when the cursor left an unpinned panel or when a pinned panel was right-clicked
	bool WantsClose() const { return bWantsClose; }

	// True between OnMouseEnter and OnMouseLeave
	bool IsPointerInside() const { return bPointerInside; }

	const FVector2f& GetPosition() const { return Position; }
	void SetPosition(const FVector2f& InPosition) { Position = InPosition; }

	//~ Begin SWidget interface
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	//~ End SWidget interface

private:
	TSharedRef<SWidget> MakeTabButton(const FText& Label, int32 Index);

	// A drag is real only while the title bar holds the mouse capture and the left button is down
	bool IsDragActive(const FPointerEvent& MouseEvent) const;

	FReply OnPinClicked();
	FReply OnTitleMouseDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent);
	FReply OnTitleMouseUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent);
	FReply OnTitleMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent);

	FItemDataVariation Variation;

	// Static data does not change at runtime, so it is built once
	FText StaticText;

	TSharedPtr<SBorder> TitleBar;

	FVector2f Position = FVector2f::ZeroVector;
	int32 TabIndex = 0;

	bool bPinned = false;
	bool bWantsClose = false;
	bool bPointerInside = false;
	bool bDragging = false;
};
