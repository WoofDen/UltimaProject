#pragma once

#include "CoreMinimal.h"
#include "UltimaProject/Items/Common/ItemData.h"

class AUPPlayerController;
class SItemDebugPanel;
class SWidget;
class UGameViewportClient;

/**
 * Owns the SItemDebugPanel instances of one player.
 * Created and ticked by UGameplayHUDWidget.
 *
 * Console variable: UP.Debug.DebugItemStats true/false
 */
class FItemDebugWidgetManager
{
public:
	FItemDebugWidgetManager() = default;
	~FItemDebugWidgetManager();

	FItemDebugWidgetManager(const FItemDebugWidgetManager&) = delete;
	FItemDebugWidgetManager& operator=(const FItemDebugWidgetManager&) = delete;

	// Call every frame
	void Tick(AUPPlayerController* PC);

	void DestroyAll();

	static bool IsEnabled();

private:
	struct FEntry
	{
		TSharedPtr<SItemDebugPanel> Panel;

		// Wrapper that positions the panel; this is what is added to the viewport
		TSharedPtr<SWidget> Root;
	};

	void Spawn(AUPPlayerController* PC, const FItemDataVariation& Variation);
	void RemoveEntry(int32 Index);

	TArray<FEntry> Entries;

	// Item whose panel was just closed by the user. No new panel for it until the cursor leaves the item
	FItemDataVariation Suppressed;

	TWeakObjectPtr<UGameViewportClient> Viewport;
};
