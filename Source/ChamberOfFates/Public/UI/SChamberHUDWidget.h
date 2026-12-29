#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"

class AChamberGameMode;
class SBox;

class SChamberHUDWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SChamberHUDWidget) : _GameMode(nullptr) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AChamberGameMode>, GameMode)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void RebuildView();

private:
	void InitStyles();
	const FSlateBrush* GetIconBrush(FName TextureKey);

	TSharedRef<SWidget> BuildTitleScreen();
	TSharedRef<SWidget> BuildDuelHUD();
	TSharedRef<SWidget> BuildRackRevealModal();
	TSharedRef<SWidget> BuildActDraftScreen();
	TSharedRef<SWidget> BuildEndScreen(bool bVictory);

	TWeakObjectPtr<AChamberGameMode> GameModePtr;
	TSharedPtr<SBox> RootContainer;

	// Persistent brushes (kept alive as members so Slate raw pointers never dangle)
	FSlateColorBrush PanelDarkBrush = FSlateColorBrush(FLinearColor(0.05f, 0.045f, 0.06f, 0.88f));
	FSlateColorBrush PanelModalBrush = FSlateColorBrush(FLinearColor(0.06f, 0.05f, 0.075f, 0.95f));
	FSlateColorBrush GoldBorderBrush = FSlateColorBrush(FLinearColor(0.68f, 0.52f, 0.22f, 0.92f));
	FSlateColorBrush CrimsonBadgeBrush = FSlateColorBrush(FLinearColor(0.55f, 0.08f, 0.12f, 0.92f));
	FSlateColorBrush SlateBadgeBrush = FSlateColorBrush(FLinearColor(0.18f, 0.22f, 0.28f, 0.92f));

	FButtonStyle GoldButtonStyle;
	FButtonStyle CrimsonButtonStyle;
	FButtonStyle ItemButtonStyle;

	TMap<FName, TSharedPtr<FSlateBrush>> IconBrushes;
};