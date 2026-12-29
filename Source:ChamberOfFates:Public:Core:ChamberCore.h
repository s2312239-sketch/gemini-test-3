#pragma once

#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace ChamberCore
{

enum class EShellType : uint8_t
{
	Blank = 0,
	Live = 1
};

enum class EItemType : uint8_t
{
	BrassLoupe = 0,        // Peek current chamber
	SilverSaw = 1,         // Overcharge: next Live shot deals +1 base damage (x2)
	MagnetHook = 2,        // Eject current shell without firing
	VelvetTonic = 3,       // Restore +1 HP
	IronShackles = 4,      // Skip opponent's next turn
	AlchemistInverter = 5  // Flip current shell Live <-> Blank
};

enum class EPactType : uint8_t
{
	GamblersNerve = 0,     // Surviving a Self-Blank grants +1 Overcharge for next Live hit
	BloodMint = 1,         // Every Live hit on Dealer grants +25 Gold
	LoadedBrass = 2,       // +1 Max HP and heal +1 HP at the start of every Act
	QuickdrawTrigger = 3,  // Gain 1 free Brass Loupe on every new rack
	CinderEcho = 4,        // Ejecting a Live shell deals 1 splash damage to the Dealer
	DoubleBarrel = 5       // Overcharged shots deal +1 extra bonus damage
};

enum class EGamePhase : uint8_t
{
	Title = 0,
	RackReveal = 1,
	PlayerTurn = 2,
	DealerTurn = 3,
	ActDraft = 4,
	Victory = 5,
	Defeat = 6
};

enum class EActionEventType : uint8_t
{
	None = 0,
	RackLoaded,
	ShotLive,
	ShotBlank,
	ItemUsed,
	ShellEjected,
	ActCleared,
	RunVictory,
	RunDefeat,
	PactPicked,
	ShopBought
};

struct FActionEvent
{
	EActionEventType Type = EActionEventType::None;
	bool bActorIsPlayer = true;
	bool bTargetIsPlayer = false;
	int32_t DamageDealt = 0;
	EShellType Shell = EShellType::Blank;
	EItemType Item = EItemType::BrassLoupe;
	std::string Message;
};

struct FShopOffer
{
	bool bIsHeal = false;
	EItemType Item = EItemType::BrassLoupe;
	int32_t Cost = 25;
	bool bPurchased = false;
};

struct FActConfig
{
	int32_t ActNumber = 1;
	std::string BossName;
	std::string BossTitle;
	std::string BossQuote;
	int32_t BossMaxHP = 3;
	int32_t MinShells = 4;
	int32_t MaxShells = 5;
	int32_t ItemsPerRack = 2;
	int32_t ClearGoldReward = 40;
};

class FChamberEngine
{
public:
	static constexpr int32_t MaxInventorySlots = 6;
	static constexpr int32_t CylinderCapacity = 6;
	static constexpr int32_t TotalCampaignActs = 3;

	FChamberEngine();

	// Lifecycle
	void StartNewRun(uint32_t Seed = 0);
	void BeginDuelFromReveal();
	void AdvanceFromDraftToNextAct();
	void ContinueEndlessMode();

	// Player Actions
	FActionEvent PlayerFire(bool bTargetSelf);
	FActionEvent PlayerUseItem(int32_t InventoryIndex);
	FActionEvent PlayerPickPact(int32_t DraftIndex);
	FActionEvent PlayerBuyShopOffer(int32_t OfferIndex);

	// Dealer AI (executes one step per call for suspenseful pacing)
	FActionEvent ExecuteDealerStep();

	// Queries / Inspection
	EGamePhase GetPhase() const { return Phase; }
	int32_t GetActNumber() const { return ActNumber; }
	int32_t GetRackNumber() const { return RackNumber; }
	int32_t GetTurnCount() const { return TurnCount; }
	bool IsEndlessMode() const { return bEndlessMode; }

	int32_t GetPlayerHP() const { return PlayerHP; }
	int32_t GetPlayerMaxHP() const { return PlayerMaxHP; }
	int32_t GetDealerHP() const { return DealerHP; }
	int32_t GetDealerMaxHP() const { return DealerMaxHP; }
	int32_t GetGold() const { return Gold; }
	int32_t GetScore() const { return Score; }

	int32_t GetPlayerOvercharge() const { return PlayerOvercharge; }
	int32_t GetDealerOvercharge() const { return DealerOvercharge; }
	bool IsDealerShackled() const { return bDealerShackled; }
	bool IsPlayerShackled() const { return bPlayerShackled; }

	int32_t GetRemainingShells() const;
	int32_t GetRemainingLiveCount() const;
	int32_t GetRemainingBlankCount() const;
	int32_t GetInitialRackLiveCount() const { return InitialRackLive; }
	int32_t GetInitialRackBlankCount() const { return InitialRackBlank; }
	int32_t GetCylinderCursor() const { return CylinderCursor; }
	const std::vector<EShellType>& GetCylinder() const { return Cylinder; }

	std::optional<EShellType> GetPlayerKnownNextShell() const { return PlayerKnownNextShell; }
	float GetLiveProbability() const;

	const std::vector<EItemType>& GetPlayerItems() const { return PlayerItems; }
	const std::vector<EItemType>& GetDealerItems() const { return DealerItems; }
	const std::vector<EPactType>& GetActivePacts() const { return ActivePacts; }
	const std::vector<EPactType>& GetDraftChoices() const { return DraftChoices; }
	const std::vector<FShopOffer>& GetShopOffers() const { return ShopOffers; }
	bool HasPickedDraftPact() const { return bDraftPactPicked; }

	const std::vector<std::string>& GetCombatLog() const { return CombatLog; }
	const FActConfig& GetCurrentActConfig() const { return CurrentActConfig; }

	bool HasPact(EPactType Pact) const;

	// Static metadata helpers
	static std::string GetItemName(EItemType Item);
	static std::string GetItemDescription(EItemType Item);
	static std::string GetItemTextureKey(EItemType Item);
	static std::string GetPactName(EPactType Pact);
	static std::string GetPactDescription(EPactType Pact);
	static FActConfig MakeActConfig(int32_t InActNumber);

private:
	void SetupAct(int32_t InActNumber);
	void LoadNewRack();
	void GrantRandomItems(std::vector<EItemType>& TargetInv, int32_t Count);
	void GenerateActDraft();
	void PushLog(const std::string& Line);
	FActionEvent ResolveShot(bool bShooterIsPlayer, bool bTargetSelf);
	FActionEvent ResolveItemUse(bool bActorIsPlayer, int32_t InventoryIndex);
	void CheckPostActionState(bool bShooterIsPlayer, bool bExtraTurnEarned, FActionEvent& OutEvent);
	void AdvanceTurnTo(bool bNextIsPlayer);

	std::mt19937 Rng;

	EGamePhase Phase = EGamePhase::Title;
	FActConfig CurrentActConfig;
	int32_t ActNumber = 1;
	int32_t RackNumber = 0;
	int32_t TurnCount = 0;
	bool bEndlessMode = false;

	int32_t PlayerHP = 4;
	int32_t PlayerMaxHP = 4;
	int32_t DealerHP = 3;
	int32_t DealerMaxHP = 3;
	int32_t Gold = 0;
	int32_t Score = 0;

	int32_t PlayerOvercharge = 0;
	int32_t DealerOvercharge = 0;
	bool bDealerShackled = false;
	bool bPlayerShackled = false;

	std::vector<EShellType> Cylinder;
	int32_t CylinderCursor = 0;
	int32_t InitialRackLive = 0;
	int32_t InitialRackBlank = 0;

	std::optional<EShellType> PlayerKnownNextShell;
	std::optional<EShellType> DealerKnownNextShell;

	std::vector<EItemType> PlayerItems;
	std::vector<EItemType> DealerItems;
	std::vector<EPactType> ActivePacts;
	std::vector<EPactType> DraftChoices;
	std::vector<FShopOffer> ShopOffers;
	bool bDraftPactPicked = false;

	std::vector<std::string> CombatLog;
};

} // namespace ChamberCore
