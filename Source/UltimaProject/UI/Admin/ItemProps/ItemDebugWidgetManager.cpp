#include "UltimaProject/UI/Admin/ItemProps/ItemDebugWidgetManager.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Widgets/Layout/SBox.h"

#include "UltimaProject/UI/Admin/ItemProps/SItemDebugPanel.h"
#include "UltimaProject/UI/HUD/GameplayHUDWidget.h"
// Adjust these two to the real locations

// Not saved to config (ECVF_Default, nothing writes it to an ini)
static TAutoConsoleVariable<bool> CVarDebugItemStats(
	TEXT("UP.Debug.DebugItemStats"),
	false,
	TEXT("Show a debug panel with FItemData info when the cursor is over an item.\n")
	TEXT("Set to false to destroy all panels."),
	ECVF_Default);

namespace
{
	constexpr int32 DebugPanelZOrder = 10000;

	// How far the cursor is inside the panel after spawning (guarantees the cursor is within the panel)
	constexpr float SpawnCursorOffset = 12.f;

	bool IsDataValid(const FItemDataVariation& Variation)
	{
		return Variation.IsValid() && Variation.GetItemData().IsValid();
	}

	// Same item even if the two variations were built differently (e.g. by different widgets)
	bool IsSameItem(const FItemDataVariation& A, const FItemDataVariation& B)
	{
		if (A == B)
		{
			return true;
		}

		return IsDataValid(A) && IsDataValid(B) && &A.GetItemData() == &B.GetItemData();
	}
}

FItemDebugWidgetManager::~FItemDebugWidgetManager()
{
	DestroyAll();
}

bool FItemDebugWidgetManager::IsEnabled()
{
	return CVarDebugItemStats.GetValueOnGameThread();
}

void FItemDebugWidgetManager::Tick(AUPPlayerController* PC)
{
	if (!IsEnabled() || !PC)
	{
		DestroyAll();
		Suppressed = FItemDataVariation();
		return;
	}

	// 1. Remove panels of destroyed items and panels the user closed
	for (int32 Index = Entries.Num() - 1; Index >= 0; --Index)
	{
		const TSharedPtr<SItemDebugPanel>& Panel = Entries[Index].Panel;

		if (!IsDataValid(Panel->GetVariation()))
		{
			RemoveEntry(Index);
		}
		else if (Panel->WantsClose())
		{
			Suppressed = Panel->GetVariation();
			RemoveEntry(Index);
		}
	}

	// 2. The cursor is over one of our panels: it cannot hover a new item, keep everything as is
	for (const FEntry& Entry : Entries)
	{
		if (Entry.Panel->IsPointerInside())
		{
			return;
		}
	}

	// 3. Poll the item under the cursor
	const FItemDataVariation Under = UGameplayHUDWidget::GetItemUnderCursor(PC);

	if (!IsDataValid(Under))
	{
		Suppressed = FItemDataVariation();
		return;
	}

	if (IsSameItem(Under, Suppressed))
	{
		return;
	}
	Suppressed = FItemDataVariation();

	// One panel per item: an existing panel (pinned or not) for this item blocks a new one
	for (const FEntry& Entry : Entries)
	{
		if (IsSameItem(Entry.Panel->GetVariation(), Under))
		{
			return;
		}
	}

	// Another item: unpinned panels disappear, pinned ones stay
	for (int32 Index = Entries.Num() - 1; Index >= 0; --Index)
	{
		if (!Entries[Index].Panel->IsPinned())
		{
			RemoveEntry(Index);
		}
	}

	Spawn(PC, Under);
}

void FItemDebugWidgetManager::Spawn(AUPPlayerController* PC, const FItemDataVariation& Variation)
{
	UWorld* World = PC->GetWorld();
	UGameViewportClient* ViewportClient = World ? World->GetGameViewport() : nullptr;
	if (!ViewportClient)
	{
		return;
	}

	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!UWidgetLayoutLibrary::GetMousePositionScaledByDPI(PC, MouseX, MouseY))
	{
		return;
	}

	const float Scale = FMath::Max(UWidgetLayoutLibrary::GetViewportScale(PC), KINDA_SMALL_NUMBER);
	const FVector2f ViewSize = FVector2f(UWidgetLayoutLibrary::GetViewportSize(PC)) / Scale;

	// The cursor ends up slightly inside the top-left corner of the panel, even after clamping
	FVector2f Position(MouseX - SpawnCursorOffset, MouseY - SpawnCursorOffset);
	Position.X = FMath::Clamp(Position.X, 0.f, FMath::Max(0.f, ViewSize.X - SItemDebugPanel::PanelWidth));
	Position.Y = FMath::Clamp(Position.Y, 0.f, FMath::Max(0.f, ViewSize.Y - SItemDebugPanel::PanelHeight));

	TSharedRef<SItemDebugPanel> Panel = SNew(SItemDebugPanel).Variation(Variation);
	Panel->SetPosition(Position);

	const TWeakPtr<SItemDebugPanel> WeakPanel = Panel;

	TSharedRef<SWidget> Root = SNew(SBox)
		.Visibility(EVisibility::SelfHitTestInvisible)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding_Lambda([WeakPanel]()
		{
			const TSharedPtr<SItemDebugPanel> Pinned = WeakPanel.Pin();
			const FVector2f Pos = Pinned.IsValid() ? Pinned->GetPosition() : FVector2f::ZeroVector;
			return FMargin(Pos.X, Pos.Y, 0.f, 0.f);
		})
		[
			Panel
		];

	ViewportClient->AddViewportWidgetContent(Root, DebugPanelZOrder);
	Viewport = ViewportClient;

	FEntry& Entry = Entries.AddDefaulted_GetRef();
	Entry.Panel = Panel;
	Entry.Root = Root;
}

void FItemDebugWidgetManager::RemoveEntry(int32 Index)
{
	if (!Entries.IsValidIndex(Index))
	{
		return;
	}

	if (UGameViewportClient* ViewportClient = Viewport.Get())
	{
		ViewportClient->RemoveViewportWidgetContent(Entries[Index].Root.ToSharedRef());
	}

	Entries.RemoveAt(Index);
}

void FItemDebugWidgetManager::DestroyAll()
{
	for (int32 Index = Entries.Num() - 1; Index >= 0; --Index)
	{
		RemoveEntry(Index);
	}
}
