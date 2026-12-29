#include "UI/SChamberHUDWidget.h"
#include "Engine/Texture2D.h"
#include "Gameplay/ChamberGameMode.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SChamberHUDWidget::Construct(const FArguments& InArgs)
{
	GameModePtr = InArgs._GameMode;
	InitStyles();

	ChildSlot
	[
		SAssignNew(RootContainer, SBox)
	];

	RebuildView();
}

void SChamberHUDWidget::InitStyles()
{
	auto MakeBtnStyle = [](const FLinearColor& Normal, const FLinearColor& Hovered, const FLinearColor& Pressed) -> FButtonStyle
	{
		FButtonStyle Style = FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("Button");
		Style.SetNormal(FSlateColorBrush(Normal));
		Style.SetHovered(FSlateColorBrush(Hovered));
		Style.SetPressed(FSlateColorBrush(Pressed));
		Style.SetDisabled(FSlateColorBrush(FLinearColor(0.12f, 0.12f, 0.14f, 0.55f)));
		Style.SetNormalPadding(FMargin(14.f, 8.f));
		Style.SetPressedPadding(FMargin(14.f, 9.f, 14.f, 7.f));
		return Style;
	};

	GoldButtonStyle    = MakeBtnStyle(FLinearColor(0.54f, 0.39f, 0.14f, 0.95f), FLinearColor(0.72f, 0.54f, 0.21f, 1.0f), FLinearColor(0.38f, 0.27f, 0.09f, 1.0f));
	CrimsonButtonStyle = MakeBtnStyle(FLinearColor(0.58f, 0.10f, 0.14f, 0.95f), FLinearColor(0.78f, 0.16f, 0.20f, 1.0f), FLinearColor(0.42f, 0.06f, 0.09f, 1.0f));
	ItemButtonStyle    = MakeBtnStyle(FLinearColor(0.10f, 0.095f, 0.13f, 0.92f), FLinearColor(0.20f, 0.17f, 0.22f, 0.98f), FLinearColor(0.07f, 0.065f, 0.09f, 1.0f));
}

const FSlateBrush* SChamberHUDWidget::GetIconBrush(FName TextureKey)
{
	if (TSharedPtr<FSlateBrush>* Existing = IconBrushes.Find(TextureKey))
	{
		return Existing->Get();
	}

	if (AChamberGameMode* GM = GameModePtr.Get())
	{
		if (UTexture2D* Tex = GM->GetLoadedTexture(TextureKey))
		{
			TSharedPtr<FSlateBrush> NewBrush = MakeShared<FSlateBrush>();
			NewBrush->SetResourceObject(Tex);
			NewBrush->ImageSize = FVector2D(48.0f, 48.0f);
			NewBrush->DrawAs = ESlateBrushDrawType::Image;
			IconBrushes.Add(TextureKey, NewBrush);
			return NewBrush.Get();
		}
	}
	return &SlateBadgeBrush;
}

void SChamberHUDWidget::RebuildView()
{
	if (!RootContainer.IsValid())
	{
		return;
	}

	AChamberGameMode* GM = GameModePtr.Get();
	if (!GM)
	{
		return;
	}

	using ChamberCore::EGamePhase;
	switch (GM->GetEngine().GetPhase())
	{
	case EGamePhase::Title:
		RootContainer->SetContent(BuildTitleScreen());
		break;
	case EGamePhase::RackReveal:
		RootContainer->SetContent(
			SNew(SOverlay)
			+ SOverlay::Slot() [ BuildDuelHUD() ]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center) [ BuildRackRevealModal() ]
		);
		break;
	case EGamePhase::PlayerTurn:
	case EGamePhase::DealerTurn:
		RootContainer->SetContent(BuildDuelHUD());
		break;
	case EGamePhase::ActDraft:
		RootContainer->SetContent(BuildActDraftScreen());
		break;
	case EGamePhase::Victory:
		RootContainer->SetContent(BuildEndScreen(true));
		break;
	case EGamePhase::Defeat:
		RootContainer->SetContent(BuildEndScreen(false));
		break;
	}
}

TSharedRef<SWidget> SChamberHUDWidget::BuildTitleScreen()
{
	const FLinearColor GoldTxt(0.92f, 0.78f, 0.44f, 1.0f);
	const FLinearColor CreamTxt(0.92f, 0.90f, 0.85f, 1.0f);

	return SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(&GoldBorderBrush)
			.Padding(2.0f)
			[
				SNew(SBorder)
				.BorderImage(&PanelModalBrush)
				.Padding(FMargin(44.f, 36.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)
					[
						SNew(SBox).WidthOverride(96.f).HeightOverride(96.f)
						[
							SNew(SImage).Image(GetIconBrush(TEXT("emblem_chamber")))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("CHAMBER OF FATES")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 36))
						.ColorAndOpacity(GoldTxt)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 22)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("TACTICAL REVOLVER ROGUELIKE  •  UNREAL ENGINE 5 C++")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
						.ColorAndOpacity(FLinearColor(0.75f, 0.68f, 0.56f, 1.0f))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 26)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT(
							"• Count Live & Blank shells each rack. Shoot the Croupier [Q] to deal damage.\n"
							"• Shoot Yourself [E] on a Blank to KEEP your turn and earn +10 Gold.\n"
							"• Deploy relics [1-6] to peek, invert, overcharge, eject, heal, or shackle.\n"
							"• Defeat 3 Acts and draft Balatro-style Pact synergies between rounds.")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
						.ColorAndOpacity(CreamTxt)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(SButton)
						.ButtonStyle(&GoldButtonStyle)
						.OnClicked_Lambda([this]() -> FReply
						{
							if (AChamberGameMode* GM = GameModePtr.Get()) { GM->StartNewRun(); }
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("  SIT AT THE TABLE  [SPACE]  ")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
							.ColorAndOpacity(FLinearColor::White)
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SChamberHUDWidget::BuildRackRevealModal()
{
	AChamberGameMode* GM = GameModePtr.Get();
	const auto& Eng = GM->GetEngine();

	TSharedRef<SHorizontalBox> ShellIconsRow = SNew(SHorizontalBox);
	for (int32 i = 0; i < Eng.GetInitialRackLiveCount(); ++i)
	{
		ShellIconsRow->AddSlot().AutoWidth().Padding(4.f)
		[
			SNew(SBox).WidthOverride(42.f).HeightOverride(42.f)
			[ SNew(SImage).Image(GetIconBrush(TEXT("icon_live_shell"))) ]
		];
	}
	for (int32 i = 0; i < Eng.GetInitialRackBlankCount(); ++i)
	{
		ShellIconsRow->AddSlot().AutoWidth().Padding(4.f)
		[
			SNew(SBox).WidthOverride(42.f).HeightOverride(42.f)
			[ SNew(SImage).Image(GetIconBrush(TEXT("icon_blank_shell"))) ]
		];
	}

	const FString HeaderStr = FString::Printf(TEXT("RACK #%d LOADED"), Eng.GetRackNumber());
	const FString CountStr = FString::Printf(TEXT("%d LIVE  •  %d BLANK  (SHUFFLED)"),
		Eng.GetInitialRackLiveCount(), Eng.GetInitialRackBlankCount());

	return SNew(SBorder)
		.BorderImage(&GoldBorderBrush)
		.Padding(2.0f)
		[
			SNew(SBorder)
			.BorderImage(&PanelModalBrush)
			.Padding(FMargin(32.f, 24.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(HeaderStr))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 24))
					.ColorAndOpacity(FLinearColor(0.92f, 0.78f, 0.44f, 1.0f))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 12, 0, 10)
				[ ShellIconsRow ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 18)
				[
					SNew(STextBlock)
					.Text(FText::FromString(CountStr))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
					.ColorAndOpacity(FLinearColor(0.95f, 0.92f, 0.86f, 1.0f))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SButton)
					.ButtonStyle(&GoldButtonStyle)
					.OnClicked_Lambda([this]() -> FReply
					{
						if (AChamberGameMode* Mode = GameModePtr.Get()) { Mode->HandlePrimaryContinue(); }
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("  SPIN CYLINDER & BEGIN  [SPACE]  ")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
						.ColorAndOpacity(FLinearColor::White)
					]
				]
			]
		];
}

TSharedRef<SWidget> SChamberHUDWidget::BuildDuelHUD()
{
	AChamberGameMode* GM = GameModePtr.Get();
	const auto& Eng = GM->GetEngine();
	const auto& Cfg = Eng.GetCurrentActConfig();
	const bool bIsPlayerTurn = (Eng.GetPhase() == ChamberCore::EGamePhase::PlayerTurn);

	const FLinearColor GoldTxt(0.92f, 0.78f, 0.44f, 1.0f);
	const FLinearColor CreamTxt(0.92f, 0.90f, 0.86f, 1.0f);
	const FLinearColor CrimsonTxt(0.98f, 0.35f, 0.38f, 1.0f);
	const FLinearColor EmeraldTxt(0.32f, 0.90f, 0.62f, 1.0f);

	// Item Dock
	TSharedRef<SHorizontalBox> ItemDock = SNew(SHorizontalBox);
	const auto& PlayerItems = Eng.GetPlayerItems();
	for (int32 i = 0; i < static_cast<int32>(PlayerItems.size()); ++i)
	{
		const ChamberCore::EItemType Item = PlayerItems[i];
		const FString ItemLabel = FString::Printf(TEXT("[%d] %s"), i + 1, UTF8_TO_TCHAR(ChamberCore::FChamberEngine::GetItemName(Item).c_str()));
		const FString ItemTip = UTF8_TO_TCHAR(ChamberCore::FChamberEngine::GetItemDescription(Item).c_str());
		const FName TexKey(UTF8_TO_TCHAR(ChamberCore::FChamberEngine::GetItemTextureKey(Item).c_str()));

		ItemDock->AddSlot().AutoWidth().Padding(4.f, 0.f)
		[
			SNew(SButton)
			.ButtonStyle(&ItemButtonStyle)
			.IsEnabled(bIsPlayerTurn)
			.ToolTipText(FText::FromString(ItemTip))
			.OnClicked_Lambda([this, i]() -> FReply
			{
				if (AChamberGameMode* Mode = GameModePtr.Get()) { Mode->HandlePlayerUseItem(i); }
				return FReply::Handled();
			})
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SBox).WidthOverride(38.f).HeightOverride(38.f)
					[ SNew(SImage).Image(GetIconBrush(TexKey)) ]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 0)
				[
					SNew(STextBlock)
					.Text(FText::FromString(ItemLabel))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
					.ColorAndOpacity(CreamTxt)
				]
			]
		];
	}
	if (PlayerItems.empty())
	{
		ItemDock->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("No relics held — fresh items arrive next rack.")))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
			.ColorAndOpacity(FLinearColor(0.6f, 0.58f, 0.54f, 1.0f))
		];
	}

	// Combat Log
	TSharedRef<SScrollBox> LogScroll = SNew(SScrollBox);
	const auto& Logs = Eng.GetCombatLog();
	const int32 StartIdx = FMath::Max(0, static_cast<int32>(Logs.size()) - 10);
	for (int32 i = StartIdx; i < static_cast<int32>(Logs.size()); ++i)
	{
		LogScroll->AddSlot().Padding(0, 2)
		[
			SNew(STextBlock)
			.Text(FText::FromString(UTF8_TO_TCHAR(Logs[i].c_str())))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
			.ColorAndOpacity(i == static_cast<int32>(Logs.size()) - 1 ? GoldTxt : CreamTxt)
			.AutoWrapText(true)
		];
	}

	// Known Shell Banner (if peeked via Brass Loupe)
	FString PeekStr = TEXT("Chambered: UNKNOWN");
	FLinearColor PeekColor = FLinearColor(0.70f, 0.72f, 0.76f, 1.0f);
	if (Eng.GetPlayerKnownNextShell().has_value())
	{
		const bool bLive = (*Eng.GetPlayerKnownNextShell() == ChamberCore::EShellType::Live);
		PeekStr = bLive ? TEXT("LOUPE PEEK: LIVE ROUND!") : TEXT("LOUPE PEEK: BLANK SHELL");
		PeekColor = bLive ? CrimsonTxt : EmeraldTxt;
	}

	// Active Pacts Text
	FString PactListStr;
	for (ChamberCore::EPactType P : Eng.GetActivePacts())
	{
		PactListStr += FString::Printf(TEXT("• %s\n"), UTF8_TO_TCHAR(ChamberCore::FChamberEngine::GetPactName(P).c_str()));
	}
	if (PactListStr.IsEmpty())
	{
		PactListStr = TEXT("None yet (draft after Act I)");
	}

	const FString BossHeader = FString::Printf(TEXT("%s  —  %s"),
		UTF8_TO_TCHAR(Cfg.BossTitle.c_str()), UTF8_TO_TCHAR(Cfg.BossName.c_str()));
	const FString DealerStats = FString::Printf(TEXT("CROUPIER HP: %d / %d   |   ITEMS: %d%s"),
		Eng.GetDealerHP(), Eng.GetDealerMaxHP(), static_cast<int32>(Eng.GetDealerItems().size()),
		Eng.IsDealerShackled() ? TEXT("   [SHACKLED]") : TEXT(""));
	const FString PlayerStats = FString::Printf(TEXT("YOUR HP: %d / %d   |   GOLD: %d   |   SCORE: %d%s"),
		Eng.GetPlayerHP(), Eng.GetPlayerMaxHP(), Eng.GetGold(), Eng.GetScore(),
		Eng.GetPlayerOvercharge() > 0 ? *FString::Printf(TEXT("   [OVERCHARGE +%d]"), Eng.GetPlayerOvercharge()) : TEXT(""));
	const FString CylinderStats = FString::Printf(TEXT("Shells Left: %d\nLive: %d  |  Blank: %d\nLive Odds: %d%%"),
		Eng.GetRemainingShells(), Eng.GetRemainingLiveCount(), Eng.GetRemainingBlankCount(),
		FMath::RoundToInt(Eng.GetLiveProbability() * 100.0f));

	return SNew(SOverlay)
		// Top Boss Bar
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Top).Padding(16.f)
		[
			SNew(SBorder).BorderImage(&PanelDarkBrush).Padding(FMargin(18.f, 10.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(BossHeader))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16)).ColorAndOpacity(GoldTxt)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
					[
						SNew(STextBlock).Text(FText::FromString(DealerStats))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(CrimsonTxt)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(bIsPlayerTurn ? TEXT("YOUR TURN") : TEXT("CROUPIER ACTING...")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
					.ColorAndOpacity(bIsPlayerTurn ? EmeraldTxt : CrimsonTxt)
				]
			]
		]
		// Left Telemetry & Pacts
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(16.f, 0.f)
		[
			SNew(SBox).WidthOverride(255.f)
			[
				SNew(SBorder).BorderImage(&PanelDarkBrush).Padding(14.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("CYLINDER TELEMETRY")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(GoldTxt)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 8)
					[
						SNew(STextBlock).Text(FText::FromString(CylinderStats))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13)).ColorAndOpacity(CreamTxt)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
					[
						SNew(STextBlock).Text(FText::FromString(PeekStr))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(PeekColor)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("ACTIVE PACTS")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(GoldTxt)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
					[
						SNew(STextBlock).Text(FText::FromString(PactListStr))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11)).ColorAndOpacity(CreamTxt)
						.AutoWrapText(true)
					]
				]
			]
		]
		// Right Combat Log
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(16.f, 0.f)
		[
			SNew(SBox).WidthOverride(300.f).HeightOverride(260.f)
			[
				SNew(SBorder).BorderImage(&PanelDarkBrush).Padding(14.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("TABLE LEDGER")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(GoldTxt)
					]
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[ LogScroll ]
				]
			]
		]
		// Bottom Player Console
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom).Padding(16.f)
		[
			SNew(SBorder).BorderImage(&PanelDarkBrush).Padding(FMargin(18.f, 12.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(STextBlock).Text(FText::FromString(PlayerStats))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(EmeraldTxt)
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(STextBlock).Text(FText::FromString(GM->GetLastBannerText()))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13)).ColorAndOpacity(GoldTxt)
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[ ItemDock ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 6, 0)
					[
						SNew(SButton)
						.ButtonStyle(&CrimsonButtonStyle)
						.IsEnabled(bIsPlayerTurn)
						.OnClicked_Lambda([this]() -> FReply
						{
							if (AChamberGameMode* Mode = GameModePtr.Get()) { Mode->HandlePlayerFire(false); }
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("  FIRE AT CROUPIER [Q]  ")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
							.ColorAndOpacity(FLinearColor::White)
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 0, 0)
					[
						SNew(SButton)
						.ButtonStyle(&GoldButtonStyle)
						.IsEnabled(bIsPlayerTurn)
						.OnClicked_Lambda([this]() -> FReply
						{
							if (AChamberGameMode* Mode = GameModePtr.Get()) { Mode->HandlePlayerFire(true); }
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("  FIRE AT SELF [E]  ")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
							.ColorAndOpacity(FLinearColor::White)
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SChamberHUDWidget::BuildActDraftScreen()
{
	AChamberGameMode* GM = GameModePtr.Get();
	const auto& Eng = GM->GetEngine();
	const FLinearColor GoldTxt(0.92f, 0.78f, 0.44f, 1.0f);
	const FLinearColor CreamTxt(0.92f, 0.90f, 0.85f, 1.0f);

	// Pact Draft Row
	TSharedRef<SHorizontalBox> PactRow = SNew(SHorizontalBox);
	const auto& Choices = Eng.GetDraftChoices();
	for (int32 i = 0; i < static_cast<int32>(Choices.size()); ++i)
	{
		const ChamberCore::EPactType Pact = Choices[i];
		const FString NameStr = UTF8_TO_TCHAR(ChamberCore::FChamberEngine::GetPactName(Pact).c_str());
		const FString DescStr = UTF8_TO_TCHAR(ChamberCore::FChamberEngine::GetPactDescription(Pact).c_str());

		PactRow->AddSlot().FillWidth(1.0f).Padding(6.f)
		[
			SNew(SButton)
			.ButtonStyle(&ItemButtonStyle)
			.IsEnabled(!Eng.HasPickedDraftPact())
			.OnClicked_Lambda([this, i]() -> FReply
			{
				if (AChamberGameMode* Mode = GameModePtr.Get()) { Mode->HandlePickPact(i); }
				return FReply::Handled();
			})
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
				[
					SNew(STextBlock).Text(FText::FromString(NameStr))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(GoldTxt)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(FText::FromString(DescStr))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(CreamTxt)
					.AutoWrapText(true)
				]
			]
		];
	}

	// Alchemist Shop Row
	TSharedRef<SHorizontalBox> ShopRow = SNew(SHorizontalBox);
	const auto& Offers = Eng.GetShopOffers();
	for (int32 i = 0; i < static_cast<int32>(Offers.size()); ++i)
	{
		const ChamberCore::FShopOffer& Offer = Offers[i];
		const FString Title = Offer.bIsHeal
			? TEXT("Alchemist's Elixir (+2 HP)")
			: UTF8_TO_TCHAR(ChamberCore::FChamberEngine::GetItemName(Offer.Item).c_str());
		const FString BtnText = Offer.bPurchased
			? FString::Printf(TEXT("%s  [SOLD]"), *Title)
			: FString::Printf(TEXT("%s  —  %d Gold"), *Title, Offer.Cost);

		ShopRow->AddSlot().FillWidth(1.0f).Padding(6.f)
		[
			SNew(SButton)
			.ButtonStyle(&ItemButtonStyle)
			.IsEnabled(!Offer.bPurchased && Eng.GetGold() >= Offer.Cost)
			.OnClicked_Lambda([this, i]() -> FReply
			{
				if (AChamberGameMode* Mode = GameModePtr.Get()) { Mode->HandleBuyShopOffer(i); }
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(FText::FromString(BtnText))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(CreamTxt)
			]
		];
	}

	const FString IntermissionHeader = FString::Printf(TEXT("ACT %d CLEARED  •  GOLD: %d  •  HP: %d/%d"),
		Eng.GetActNumber(), Eng.GetGold(), Eng.GetPlayerHP(), Eng.GetPlayerMaxHP());

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(820.f)
			[
				SNew(SBorder).BorderImage(&GoldBorderBrush).Padding(2.f)
				[
					SNew(SBorder).BorderImage(&PanelModalBrush).Padding(28.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)
						[
							SNew(STextBlock).Text(FText::FromString(IntermissionHeader))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 22)).ColorAndOpacity(GoldTxt)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
						[
							SNew(STextBlock).Text(FText::FromString(Eng.HasPickedDraftPact() ? TEXT("PACT SEALED") : TEXT("1. SEAL ONE PACT RELIC:")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(CreamTxt)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 16) [ PactRow ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("2. ALCHEMIST'S BAR (OPTIONAL):")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(CreamTxt)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 20) [ ShopRow ]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(SButton)
							.ButtonStyle(&GoldButtonStyle)
							.IsEnabled(Eng.HasPickedDraftPact())
							.OnClicked_Lambda([this]() -> FReply
							{
								if (AChamberGameMode* Mode = GameModePtr.Get()) { Mode->HandleAdvanceFromDraft(); }
								return FReply::Handled();
							})
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("  ENTER NEXT ACT  [SPACE]  ")))
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
								.ColorAndOpacity(FLinearColor::White)
							]
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SChamberHUDWidget::BuildEndScreen(bool bVictory)
{
	AChamberGameMode* GM = GameModePtr.Get();
	const auto& Eng = GM->GetEngine();

	const FString Title = bVictory ? TEXT("THE HOUSE FALLS — VICTORY") : TEXT("THE LANTERN DIES — DEFEAT");
	const FString Summary = FString::Printf(TEXT("Reached Act %d  •  Final Score: %d  •  Sovereign Gold: %d  •  Turns: %d"),
		Eng.GetActNumber(), Eng.GetScore(), Eng.GetGold(), Eng.GetTurnCount());

	TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
	if (bVictory)
	{
		Buttons->AddSlot().AutoWidth().Padding(8.f)
		[
			SNew(SButton).ButtonStyle(&CrimsonButtonStyle)
			.OnClicked_Lambda([this]() -> FReply
			{
				if (AChamberGameMode* Mode = GameModePtr.Get()) { Mode->HandleContinueEndless(); }
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("  DESCEND INTO ENDLESS  ")))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(FLinearColor::White)
			]
		];
	}
	Buttons->AddSlot().AutoWidth().Padding(8.f)
	[
		SNew(SButton).ButtonStyle(&GoldButtonStyle)
		.OnClicked_Lambda([this]() -> FReply
		{
			if (AChamberGameMode* Mode = GameModePtr.Get()) { Mode->StartNewRun(); }
			return FReply::Handled();
		})
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("  NEW WAGER [R]  ")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(FLinearColor::White)
		]
	];

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder).BorderImage(&GoldBorderBrush).Padding(2.f)
			[
				SNew(SBorder).BorderImage(&PanelModalBrush).Padding(40.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 12)
					[
						SNew(STextBlock).Text(FText::FromString(Title))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 30))
						.ColorAndOpacity(bVictory ? FLinearColor(0.95f, 0.80f, 0.42f, 1.0f) : FLinearColor(0.95f, 0.25f, 0.28f, 1.0f))
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 22)
					[
						SNew(STextBlock).Text(FText::FromString(Summary))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 15))
						.ColorAndOpacity(FLinearColor(0.92f, 0.90f, 0.86f, 1.0f))
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ Buttons ]
				]
			]
		];
}