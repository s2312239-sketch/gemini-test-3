#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/ChamberCore.h"
#include "ChamberGameMode.generated.h"

class AChamberTabletopActor;
class SChamberHUDWidget;
class UChamberAudioManager;
class UTexture2D;

UCLASS()
class CHAMBEROFFATES_API AChamberGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AChamberGameMode();

	// User / UI Actions
	void StartNewRun();
	void HandlePrimaryContinue();
	void HandlePlayerFire(bool bTargetSelf);
	void HandlePlayerUseItem(int32 SlotIndex);
	void HandlePickPact(int32 DraftIndex);
	void HandleBuyShopOffer(int32 OfferIndex);
	void HandleAdvanceFromDraft();
	void HandleContinueEndless();

	// Accessors for Slate HUD
	const ChamberCore::FChamberEngine& GetEngine() const { return Engine; }
	UTexture2D* GetLoadedTexture(FName Key) const;
	FString GetLastBannerText() const { return LastBannerText; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void LoadRuntimeTextures();
	void ProcessActionFeedback(const ChamberCore::FActionEvent& Event);
	void ScheduleDealerTurnIfNeeded();
	void ExecuteTimedDealerStep();
	void SyncVisualsAndHUD();

	ChamberCore::FChamberEngine Engine;

	UPROPERTY()
	TObjectPtr<AChamberTabletopActor> TabletopActor;

	UPROPERTY()
	TObjectPtr<UChamberAudioManager> AudioManager;

	UPROPERTY()
	TMap<FName, TObjectPtr<UTexture2D>> LoadedTextures;

	TSharedPtr<SChamberHUDWidget> HUDWidget;
	FTimerHandle DealerTimerHandle;
	FString LastBannerText;
};