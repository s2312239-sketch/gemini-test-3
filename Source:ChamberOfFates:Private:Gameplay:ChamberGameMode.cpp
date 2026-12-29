#include "Gameplay/ChamberGameMode.h"
#include "Audio/ChamberAudioManager.h"
#include "ChamberOfFates.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Gameplay/ChamberPlayerController.h"
#include "Gameplay/ChamberTabletopActor.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UI/SChamberHUDWidget.h"

AChamberGameMode::AChamberGameMode()
{
	PlayerControllerClass = AChamberPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
}

void AChamberGameMode::BeginPlay()
{
	Super::BeginPlay();

	// 1. Load runtime PNG textures and WAV audio
	LoadRuntimeTextures();

	AudioManager = NewObject<UChamberAudioManager>(this);
	if (AudioManager)
	{
		AudioManager->InitializeAudioAssets();
	}

	// 2. Spawn procedural 3D Tabletop Arena
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	TabletopActor = GetWorld()->SpawnActor<AChamberTabletopActor>(
		AChamberTabletopActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (TabletopActor)
		{
			PC->SetViewTarget(TabletopActor);
		}
	}

	// 3. Attach Slate HUD overlay
	if (GEngine && GEngine->GameViewport)
	{
		HUDWidget = SNew(SChamberHUDWidget).GameMode(this);
		GEngine->GameViewport->AddViewportWidgetContent(HUDWidget.ToSharedRef(), 10);
	}

	SyncVisualsAndHUD();
}

void AChamberGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(DealerTimerHandle);

	if (HUDWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(HUDWidget.ToSharedRef());
	}
	HUDWidget.Reset();

	Super::EndPlay(EndPlayReason);
}

void AChamberGameMode::LoadRuntimeTextures()
{
	const FString TexDir = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("RawAssets"), TEXT("Textures"));
	const TArray<FString> Keys = {
		TEXT("emblem_chamber"),
		TEXT("icon_loupe"),
		TEXT("icon_saw"),
		TEXT("icon_eject"),
		TEXT("icon_tonic"),
		TEXT("icon_shackles"),
		TEXT("icon_inverter"),
		TEXT("icon_live_shell"),
		TEXT("icon_blank_shell")
	};

	LoadedTextures.Empty();
	for (const FString& Key : Keys)
	{
		const FString FullPath = FPaths::Combine(TexDir, Key + TEXT(".png"));
		if (UTexture2D* Tex = FImageUtils::ImportFileAsTexture2D(FullPath))
		{
			LoadedTextures.Add(FName(*Key), Tex);
		}
		else
		{
			UE_LOG(LogChamberOfFates, Warning, TEXT("Missing optional texture: %s"), *FullPath);
		}
	}
}

UTexture2D* AChamberGameMode::GetLoadedTexture(FName Key) const
{
	if (const TObjectPtr<UTexture2D>* Found = LoadedTextures.Find(Key))
	{
		return Found->Get();
	}
	return nullptr;
}

void AChamberGameMode::StartNewRun()
{
	GetWorldTimerManager().ClearTimer(DealerTimerHandle);
	Engine.StartNewRun(0);
	LastBannerText = TEXT("Fresh rack loaded. Count the shells carefully.");
	if (TabletopActor)
	{
		TabletopActor->SetAimPose(ERevolverAimPose::Neutral);
		TabletopActor->TriggerCylinderSpin(720.0f);
	}
	if (AudioManager)
	{
		AudioManager->PlaySFX(this, EChamberSFX::CylinderSpin);
	}
	SyncVisualsAndHUD();
}

void AChamberGameMode::HandlePrimaryContinue()
{
	switch (Engine.GetPhase())
	{
	case ChamberCore::EGamePhase::Title:
		StartNewRun();
		break;
	case ChamberCore::EGamePhase::RackReveal:
		Engine.BeginDuelFromReveal();
		LastBannerText = TEXT("Your move. Use an item [1-6] or pull the trigger.");
		if (TabletopActor) { TabletopActor->TriggerCylinderSpin(360.0f); }
		if (AudioManager)  { AudioManager->PlaySFX(this, EChamberSFX::CylinderSpin, 0.7f); }
		SyncVisualsAndHUD();
		break;
	case ChamberCore::EGamePhase::ActDraft:
		if (Engine.HasPickedDraftPact())
		{
			HandleAdvanceFromDraft();
		}
		break;
	default:
		break;
	}
}

void AChamberGameMode::HandlePlayerFire(bool bTargetSelf)
{
	if (Engine.GetPhase() != ChamberCore::EGamePhase::PlayerTurn)
	{
		return;
	}

	if (TabletopActor)
	{
		TabletopActor->SetAimPose(bTargetSelf ? ERevolverAimPose::AimAtPlayer : ERevolverAimPose::AimAtDealer);
	}

	const ChamberCore::FActionEvent Event = Engine.PlayerFire(bTargetSelf);
	ProcessActionFeedback(Event);
	SyncVisualsAndHUD();
	ScheduleDealerTurnIfNeeded();
}

void AChamberGameMode::HandlePlayerUseItem(int32 SlotIndex)
{
	if (Engine.GetPhase() != ChamberCore::EGamePhase::PlayerTurn)
	{
		return;
	}

	const ChamberCore::FActionEvent Event = Engine.PlayerUseItem(SlotIndex);
	ProcessActionFeedback(Event);
	SyncVisualsAndHUD();
	ScheduleDealerTurnIfNeeded();
}

void AChamberGameMode::HandlePickPact(int32 DraftIndex)
{
	const ChamberCore::FActionEvent Event = Engine.PlayerPickPact(DraftIndex);
	ProcessActionFeedback(Event);
	SyncVisualsAndHUD();
}

void AChamberGameMode::HandleBuyShopOffer(int32 OfferIndex)
{
	const ChamberCore::FActionEvent Event = Engine.PlayerBuyShopOffer(OfferIndex);
	ProcessActionFeedback(Event);
	SyncVisualsAndHUD();
}

void AChamberGameMode::HandleAdvanceFromDraft()
{
	if (Engine.GetPhase() != ChamberCore::EGamePhase::ActDraft)
	{
		return;
	}
	Engine.AdvanceFromDraftToNextAct();
	LastBannerText = TEXT("A new opponent takes the seat across from you.");
	if (TabletopActor)
	{
		TabletopActor->SetAimPose(ERevolverAimPose::Neutral);
		TabletopActor->TriggerCylinderSpin(720.0f);
	}
	if (AudioManager)
	{
		AudioManager->PlaySFX(this, EChamberSFX::CylinderSpin);
	}
	SyncVisualsAndHUD();
}

void AChamberGameMode::HandleContinueEndless()
{
	Engine.ContinueEndlessMode();
	SyncVisualsAndHUD();
}

void AChamberGameMode::ProcessActionFeedback(const ChamberCore::FActionEvent& Event)
{
	if (!Event.Message.empty())
	{
		LastBannerText = UTF8_TO_TCHAR(Event.Message.c_str());
	}

	if (!AudioManager || !TabletopActor)
	{
		return;
	}

	switch (Event.Type)
	{
	case ChamberCore::EActionEventType::ShotLive:
		AudioManager->PlaySFX(this, EChamberSFX::Gunshot, 0.95f);
		TabletopActor->TriggerGunshotRecoil(true);
		TabletopActor->TriggerShellEject(true);
		break;
	case ChamberCore::EActionEventType::ShotBlank:
		AudioManager->PlaySFX(this, EChamberSFX::DryFire, 0.9f);
		TabletopActor->TriggerGunshotRecoil(false);
		TabletopActor->TriggerShellEject(false);
		break;
	case ChamberCore::EActionEventType::ShellEjected:
		AudioManager->PlaySFX(this, EChamberSFX::ShellEject, 0.85f);
		TabletopActor->TriggerShellEject(Event.Shell == ChamberCore::EShellType::Live);
		break;
	case ChamberCore::EActionEventType::ItemUsed:
	case ChamberCore::EActionEventType::PactPicked:
	case ChamberCore::EActionEventType::ShopBought:
		AudioManager->PlaySFX(this, EChamberSFX::ItemUse, 0.8f);
		break;
	case ChamberCore::EActionEventType::ActCleared:
	case ChamberCore::EActionEventType::RunVictory:
		AudioManager->PlaySFX(this, EChamberSFX::Victory, 0.9f);
		TabletopActor->SetAimPose(ERevolverAimPose::Neutral);
		break;
	case ChamberCore::EActionEventType::RunDefeat:
		AudioManager->PlaySFX(this, EChamberSFX::Hurt, 0.95f);
		TabletopActor->TriggerGunshotRecoil(true);
		break;
	default:
		break;
	}
}

void AChamberGameMode::ScheduleDealerTurnIfNeeded()
{
	GetWorldTimerManager().ClearTimer(DealerTimerHandle);
	if (Engine.GetPhase() == ChamberCore::EGamePhase::DealerTurn)
	{
		GetWorldTimerManager().SetTimer(
			DealerTimerHandle, this, &AChamberGameMode::ExecuteTimedDealerStep, 0.95f, false);
	}
}

void AChamberGameMode::ExecuteTimedDealerStep()
{
	if (Engine.GetPhase() != ChamberCore::EGamePhase::DealerTurn)
	{
		return;
	}

	const ChamberCore::FActionEvent Event = Engine.ExecuteDealerStep();
	if (TabletopActor &&
		(Event.Type == ChamberCore::EActionEventType::ShotLive || Event.Type == ChamberCore::EActionEventType::ShotBlank))
	{
		TabletopActor->SetAimPose(Event.bTargetIsPlayer ? ERevolverAimPose::AimAtPlayer : ERevolverAimPose::AimAtDealer);
	}

	ProcessActionFeedback(Event);
	SyncVisualsAndHUD();
	ScheduleDealerTurnIfNeeded();
}

void AChamberGameMode::SyncVisualsAndHUD()
{
	if (TabletopActor)
	{
		const bool bOvercharged = (Engine.GetPlayerOvercharge() > 0 || Engine.GetDealerOvercharge() > 0);
		TabletopActor->UpdateTableState(
			Engine.GetPlayerHP(), Engine.GetPlayerMaxHP(),
			Engine.GetDealerHP(), Engine.GetDealerMaxHP(),
			Engine.GetLiveProbability(), bOvercharged,
			Engine.GetRemainingShells());
	}

	if (HUDWidget.IsValid())
	{
		HUDWidget->RebuildView();
	}
}