#include "Core/ChamberCore.h"

#include <algorithm>
#include <chrono>

namespace ChamberCore
{

namespace
{
	constexpr int32_t MaxLogLines = 32;

	int32_t ClampInt(int32_t Val, int32_t Lo, int32_t Hi)
	{
		if (Val < Lo) return Lo;
		if (Val > Hi) return Hi;
		return Val;
	}
}

FChamberEngine::FChamberEngine()
	: Rng(1337u)
{
	CurrentActConfig = MakeActConfig(1);
}

FActConfig FChamberEngine::MakeActConfig(int32_t InActNumber)
{
	FActConfig Cfg;
	Cfg.ActNumber = InActNumber;

	if (InActNumber == 1)
	{
		Cfg.BossName = "The Apprentice";
		Cfg.BossTitle = "ACT I - PARLOUR OF ASH";
		Cfg.BossQuote = "\"Six chambers, one debt. Let us see whose nerves crack first.\"";
		Cfg.BossMaxHP = 3;
		Cfg.MinShells = 4;
		Cfg.MaxShells = 5;
		Cfg.ItemsPerRack = 2;
		Cfg.ClearGoldReward = 45;
	}
	else if (InActNumber == 2)
	{
		Cfg.BossName = "The Velvet Broker";
		Cfg.BossTitle = "ACT II - THE GILDED VAULT";
		Cfg.BossQuote = "\"Odds are merely a currency I know how to short.\"";
		Cfg.BossMaxHP = 4;
		Cfg.MinShells = 5;
		Cfg.MaxShells = 6;
		Cfg.ItemsPerRack = 3;
		Cfg.ClearGoldReward = 65;
	}
	else if (InActNumber == 3)
	{
		Cfg.BossName = "The Clockwork Sovereign";
		Cfg.BossTitle = "ACT III - SANCTUM OF CINDERS";
		Cfg.BossQuote = "\"Every click is predestined. Pull the brass and prove me wrong.\"";
		Cfg.BossMaxHP = 5;
		Cfg.MinShells = 5;
		Cfg.MaxShells = 6;
		Cfg.ItemsPerRack = 4;
		Cfg.ClearGoldReward = 100;
	}
	else
	{
		Cfg.BossName = "Sovereign Echo #" + std::to_string(InActNumber - 3);
		Cfg.BossTitle = "ENDLESS ACT " + std::to_string(InActNumber) + " - HIGH STAKES";
		Cfg.BossQuote = "\"You beat the House once. Now pay the interest.\"";
		Cfg.BossMaxHP = ClampInt(5 + (InActNumber - 3), 5, 8);
		Cfg.MinShells = 5;
		Cfg.MaxShells = 6;
		Cfg.ItemsPerRack = 4;
		Cfg.ClearGoldReward = 75 + (InActNumber - 3) * 15;
	}
	return Cfg;
}

void FChamberEngine::StartNewRun(uint32_t Seed)
{
	if (Seed == 0)
	{
		const auto NowCount = static_cast<uint32_t>(
			std::chrono::high_resolution_clock::now().time_since_epoch().count());
		Rng.seed(NowCount ^ 0x9E3779B9u);
	}
	else
	{
		Rng.seed(Seed);
	}

	ActNumber = 1;
	RackNumber = 0;
	TurnCount = 0;
	bEndlessMode = false;

	PlayerMaxHP = 4;
	PlayerHP = PlayerMaxHP;
	Gold = 20;
	Score = 0;

	ActivePacts.clear();
	DraftChoices.clear();
	ShopOffers.clear();
	CombatLog.clear();
	bDraftPactPicked = false;

	PushLog("Seated at the Obsidian Table. A fresh wager begins.");
	SetupAct(1);
}

void FChamberEngine::SetupAct(int32_t InActNumber)
{
	ActNumber = InActNumber;
	CurrentActConfig = MakeActConfig(InActNumber);
	DealerMaxHP = CurrentActConfig.BossMaxHP;
	DealerHP = DealerMaxHP;

	if (HasPact(EPactType::LoadedBrass))
	{
		PlayerHP = ClampInt(PlayerHP + 1, 1, PlayerMaxHP);
	}

	PlayerItems.clear();
	DealerItems.clear();
	PlayerOvercharge = 0;
	DealerOvercharge = 0;
	bDealerShackled = false;
	bPlayerShackled = false;

	PushLog("--- " + CurrentActConfig.BossTitle + " ---");
	PushLog(CurrentActConfig.BossName + ": " + CurrentActConfig.BossQuote);
	LoadNewRack();
}

void FChamberEngine::LoadNewRack()
{
	++RackNumber;
	Cylinder.clear();
	CylinderCursor = 0;
	PlayerKnownNextShell.reset();
	DealerKnownNextShell.reset();
	PlayerOvercharge = 0;
	DealerOvercharge = 0;
	bDealerShackled = false;
	bPlayerShackled = false;

	std::uniform_int_distribution<int32_t> TotalDist(CurrentActConfig.MinShells, CurrentActConfig.MaxShells);
	const int32_t TotalShells = ClampInt(TotalDist(Rng), 2, CylinderCapacity);

	// Guarantee at least 1 Live and 1 Blank, balanced around ~45-55% Live
	const int32_t MinLive = std::max<int32_t>(1, TotalShells / 2 - (TotalShells >= 5 ? 0 : 1));
	const int32_t MaxLive = std::min<int32_t>(TotalShells - 1, (TotalShells + 1) / 2);
	std::uniform_int_distribution<int32_t> LiveDist(MinLive, std::max(MinLive, MaxLive));
	const int32_t LiveCount = LiveDist(Rng);
	const int32_t BlankCount = TotalShells - LiveCount;

	InitialRackLive = LiveCount;
	InitialRackBlank = BlankCount;

	for (int32_t i = 0; i < LiveCount; ++i)
	{
		Cylinder.push_back(EShellType::Live);
	}
	for (int32_t i = 0; i < BlankCount; ++i)
	{
		Cylinder.push_back(EShellType::Blank);
	}
	std::shuffle(Cylinder.begin(), Cylinder.end(), Rng);

	// Deal tactical items for this rack
	GrantRandomItems(PlayerItems, CurrentActConfig.ItemsPerRack);
	GrantRandomItems(DealerItems, CurrentActConfig.ItemsPerRack);

	if (HasPact(EPactType::QuickdrawTrigger) && static_cast<int32_t>(PlayerItems.size()) < MaxInventorySlots)
	{
		PlayerItems.push_back(EItemType::BrassLoupe);
		PushLog("[Pact: Quickdraw Trigger] Received a free Brass Loupe.");
	}

	Phase = EGamePhase::RackReveal;
	PushLog("Rack #" + std::to_string(RackNumber) + " loaded: " +
		std::to_string(LiveCount) + " LIVE, " + std::to_string(BlankCount) + " BLANK.");
}

void FChamberEngine::GrantRandomItems(std::vector<EItemType>& TargetInv, int32_t Count)
{
	std::uniform_int_distribution<int32_t> ItemDist(0, 5);
	for (int32_t i = 0; i < Count; ++i)
	{
		if (static_cast<int32_t>(TargetInv.size()) >= MaxInventorySlots)
		{
			break;
		}
		TargetInv.push_back(static_cast<EItemType>(ItemDist(Rng)));
	}
}

void FChamberEngine::BeginDuelFromReveal()
{
	if (Phase == EGamePhase::RackReveal)
	{
		Phase = EGamePhase::PlayerTurn;
		PushLog("Cylinder spun and locked. Your move.");
	}
}

FActionEvent FChamberEngine::PlayerFire(bool bTargetSelf)
{
	FActionEvent Event;
	if (Phase != EGamePhase::PlayerTurn)
	{
		Event.Message = "Not your turn.";
		return Event;
	}
	++TurnCount;
	return ResolveShot(true, bTargetSelf);
}

FActionEvent FChamberEngine::PlayerUseItem(int32_t InventoryIndex)
{
	FActionEvent Event;
	if (Phase != EGamePhase::PlayerTurn)
	{
		Event.Message = "Cannot use items right now.";
		return Event;
	}
	return ResolveItemUse(true, InventoryIndex);
}

FActionEvent FChamberEngine::ResolveShot(bool bShooterIsPlayer, bool bTargetSelf)
{
	FActionEvent Event;
	Event.bActorIsPlayer = bShooterIsPlayer;
	Event.bTargetIsPlayer = bShooterIsPlayer ? bTargetSelf : !bTargetSelf;

	if (CylinderCursor >= static_cast<int32_t>(Cylinder.size()))
	{
		LoadNewRack();
		Event.Type = EActionEventType::RackLoaded;
		Event.Message = "Cylinder empty. Reloading fresh rack.";
		return Event;
	}

	const EShellType Shell = Cylinder[CylinderCursor];
	++CylinderCursor;
	PlayerKnownNextShell.reset();
	DealerKnownNextShell.reset();

	Event.Shell = Shell;

	int32_t& ShooterOvercharge = bShooterIsPlayer ? PlayerOvercharge : DealerOvercharge;

	if (Shell == EShellType::Live)
	{
		Event.Type = EActionEventType::ShotLive;
		int32_t Damage = 1 + ShooterOvercharge;
		if (bShooterIsPlayer && ShooterOvercharge > 0 && HasPact(EPactType::DoubleBarrel))
		{
			Damage += 1;
		}
		ShooterOvercharge = 0;
		Event.DamageDealt = Damage;

		if (Event.bTargetIsPlayer)
		{
			PlayerHP = std::max<int32_t>(0, PlayerHP - Damage);
			Event.Message = bShooterIsPlayer
				? ("BANG! You shot yourself with a LIVE round (-" + std::to_string(Damage) + " HP).")
				: ("BANG! " + CurrentActConfig.BossName + " blasts you with a LIVE round (-" + std::to_string(Damage) + " HP).");
		}
		else
		{
			DealerHP = std::max<int32_t>(0, DealerHP - Damage);
			Score += Damage * 100;
			if (bShooterIsPlayer && HasPact(EPactType::BloodMint))
			{
				Gold += 25;
			}
			Event.Message = bShooterIsPlayer
				? ("BANG! Direct LIVE hit on " + CurrentActConfig.BossName + " (-" + std::to_string(Damage) + " HP)!")
				: ("BANG! " + CurrentActConfig.BossName + " misfired a LIVE round into itself (-" + std::to_string(Damage) + " HP)!");
		}

		PushLog(Event.Message);
		CheckPostActionState(bShooterIsPlayer, false, Event);
	}
	else
	{
		Event.Type = EActionEventType::ShotBlank;
		ShooterOvercharge = 0;

		const bool bExtraTurn = bTargetSelf;
		if (bShooterIsPlayer && bTargetSelf)
		{
			Gold += 10;
			Score += 50;
			if (HasPact(EPactType::GamblersNerve))
			{
				PlayerOvercharge += 1;
				Event.Message = "CLICK! Blank! You keep your turn (+10 Gold, Gambler's Nerve +1 Overcharge).";
			}
			else
			{
				Event.Message = "CLICK! Blank! Nerve rewarded: you keep your turn (+10 Gold).";
			}
		}
		else if (bShooterIsPlayer && !bTargetSelf)
		{
			Event.Message = "CLICK! Blank fired at " + CurrentActConfig.BossName + ". Turn passes.";
		}
		else if (!bShooterIsPlayer && bTargetSelf)
		{
			Event.Message = "CLICK! " + CurrentActConfig.BossName + " survives a Blank and keeps the revolver.";
		}
		else
		{
			Event.Message = "CLICK! " + CurrentActConfig.BossName + " fires a Blank at you. You breathe easy.";
		}

		PushLog(Event.Message);
		CheckPostActionState(bShooterIsPlayer, bExtraTurn, Event);
	}

	return Event;
}

FActionEvent FChamberEngine::ResolveItemUse(bool bActorIsPlayer, int32_t InventoryIndex)
{
	FActionEvent Event;
	Event.bActorIsPlayer = bActorIsPlayer;

	std::vector<EItemType>& Inv = bActorIsPlayer ? PlayerItems : DealerItems;
	if (InventoryIndex < 0 || InventoryIndex >= static_cast<int32_t>(Inv.size()))
	{
		Event.Message = "Invalid item slot.";
		return Event;
	}

	const EItemType Item = Inv[InventoryIndex];
	const std::string ActorName = bActorIsPlayer ? "You" : CurrentActConfig.BossName;

	// Pre-validate situational items so players don't waste them accidentally
	if (Item == EItemType::VelvetTonic)
	{
		const int32_t CurHP = bActorIsPlayer ? PlayerHP : DealerHP;
		const int32_t MaxHP = bActorIsPlayer ? PlayerMaxHP : DealerMaxHP;
		if (CurHP >= MaxHP)
		{
			Event.Message = "Already at full HP; tonic saved.";
			return Event;
		}
	}
	if (Item == EItemType::IronShackles)
	{
		bool& TargetShackled = bActorIsPlayer ? bDealerShackled : bPlayerShackled;
		if (TargetShackled)
		{
			Event.Message = "Opponent is already shackled.";
			return Event;
		}
	}
	if ((Item == EItemType::BrassLoupe || Item == EItemType::MagnetHook || Item == EItemType::AlchemistInverter) &&
		CylinderCursor >= static_cast<int32_t>(Cylinder.size()))
	{
		Event.Message = "No shell currently chambered.";
		return Event;
	}

	// Consume item
	Inv.erase(Inv.begin() + InventoryIndex);
	Event.Type = EActionEventType::ItemUsed;
	Event.Item = Item;

	switch (Item)
	{
	case EItemType::BrassLoupe:
	{
		const EShellType CurrentShell = Cylinder[CylinderCursor];
		Event.Shell = CurrentShell;
		if (bActorIsPlayer)
		{
			PlayerKnownNextShell = CurrentShell;
			Event.Message = std::string("Brass Loupe reveals: the chambered shell is ") +
				(CurrentShell == EShellType::Live ? "LIVE!" : "BLANK.");
		}
		else
		{
			DealerKnownNextShell = CurrentShell;
			Event.Message = ActorName + " peers through a Brass Loupe and smiles faintly...";
		}
		PushLog(Event.Message);
		break;
	}
	case EItemType::SilverSaw:
	{
		if (bActorIsPlayer)
		{
			PlayerOvercharge += 1;
			Event.Message = "Silver Saw applied! Next Live hit deals +" +
				std::to_string(PlayerOvercharge + (HasPact(EPactType::DoubleBarrel) ? 1 : 0)) + " bonus damage.";
		}
		else
		{
			DealerOvercharge += 1;
			Event.Message = ActorName + " saws the barrel down! Next Live shot is OVERCHARGED.";
		}
		PushLog(Event.Message);
		break;
	}
	case EItemType::MagnetHook:
	{
		const EShellType Ejected = Cylinder[CylinderCursor];
		++CylinderCursor;
		PlayerKnownNextShell.reset();
		DealerKnownNextShell.reset();

		Event.Type = EActionEventType::ShellEjected;
		Event.Shell = Ejected;
		Event.Message = ActorName + " used Magnet Hook and ejected a " +
			(Ejected == EShellType::Live ? "LIVE" : "BLANK") + " shell.";

		if (bActorIsPlayer && Ejected == EShellType::Live && HasPact(EPactType::CinderEcho))
		{
			DealerHP = std::max<int32_t>(0, DealerHP - 1);
			Event.DamageDealt = 1;
			Score += 100;
			Event.Message += " [Cinder Echo: -1 HP to " + CurrentActConfig.BossName + "!]";
		}

		PushLog(Event.Message);

		// Ejecting could have killed the dealer via CinderEcho or emptied the cylinder
		if (DealerHP <= 0 || CylinderCursor >= static_cast<int32_t>(Cylinder.size()))
		{
			CheckPostActionState(bActorIsPlayer, true, Event);
		}
		break;
	}
	case EItemType::VelvetTonic:
	{
		if (bActorIsPlayer)
		{
			PlayerHP = ClampInt(PlayerHP + 1, 1, PlayerMaxHP);
			Event.Message = "Drank Velvet Tonic (+1 HP).";
		}
		else
		{
			DealerHP = ClampInt(DealerHP + 1, 1, DealerMaxHP);
			Event.Message = ActorName + " drinks Velvet Tonic (+1 HP).";
		}
		PushLog(Event.Message);
		break;
	}
	case EItemType::IronShackles:
	{
		if (bActorIsPlayer)
		{
			bDealerShackled = true;
			Event.Message = "Iron Shackles locked! " + CurrentActConfig.BossName + " will skip their next turn.";
		}
		else
		{
			bPlayerShackled = true;
			Event.Message = ActorName + " clamps Iron Shackles on you! Your next turn is skipped.";
		}
		PushLog(Event.Message);
		break;
	}
	case EItemType::AlchemistInverter:
	{
		EShellType& Cur = Cylinder[CylinderCursor];
		Cur = (Cur == EShellType::Live) ? EShellType::Blank : EShellType::Live;
		Event.Shell = Cur;

		// If the user knew the shell before inverting, they now know its inverted state!
		if (PlayerKnownNextShell.has_value())
		{
			PlayerKnownNextShell = (*PlayerKnownNextShell == EShellType::Live) ? EShellType::Blank : EShellType::Live;
		}
		if (DealerKnownNextShell.has_value())
		{
			DealerKnownNextShell = (*DealerKnownNextShell == EShellType::Live) ? EShellType::Blank : EShellType::Live;
		}

		Event.Message = ActorName + " triggered the Alchemist Inverter! Chamber polarity flipped.";
		PushLog(Event.Message);
		break;
	}
	}

	return Event;
}

void FChamberEngine::CheckPostActionState(bool bShooterIsPlayer, bool bExtraTurnEarned, FActionEvent& OutEvent)
{
	if (PlayerHP <= 0)
	{
		Phase = EGamePhase::Defeat;
		OutEvent.Type = EActionEventType::RunDefeat;
		PushLog("Your lantern goes dark. The House collects.");
		return;
	}

	if (DealerHP <= 0)
	{
		Gold += CurrentActConfig.ClearGoldReward;
		Score += 500 * ActNumber;
		PushLog(CurrentActConfig.BossName + " falls! +" +
			std::to_string(CurrentActConfig.ClearGoldReward) + " Gold.");

		if (!bEndlessMode && ActNumber >= TotalCampaignActs)
		{
			Phase = EGamePhase::Victory;
			OutEvent.Type = EActionEventType::RunVictory;
			PushLog("VICTORY! You broke the Chamber of Fates!");
		}
		else
		{
			OutEvent.Type = EActionEventType::ActCleared;
			GenerateActDraft();
		}
		return;
	}

	if (CylinderCursor >= static_cast<int32_t>(Cylinder.size()))
	{
		LoadNewRack();
		return;
	}

	if (bExtraTurnEarned)
	{
		Phase = bShooterIsPlayer ? EGamePhase::PlayerTurn : EGamePhase::DealerTurn;
		return;
	}

	AdvanceTurnTo(!bShooterIsPlayer);
}

void FChamberEngine::AdvanceTurnTo(bool bNextIsPlayer)
{
	if (bNextIsPlayer)
	{
		if (bPlayerShackled)
		{
			bPlayerShackled = false;
			Phase = EGamePhase::DealerTurn;
			PushLog("Iron Shackles break, but you lost your turn! " + CurrentActConfig.BossName + " acts again.");
			return;
		}
		Phase = EGamePhase::PlayerTurn;
	}
	else
	{
		if (bDealerShackled)
		{
			bDealerShackled = false;
			Phase = EGamePhase::PlayerTurn;
			PushLog(CurrentActConfig.BossName + " strains against the Iron Shackles and loses their turn! Your move.");
			return;
		}
		Phase = EGamePhase::DealerTurn;
	}
}

FActionEvent FChamberEngine::ExecuteDealerStep()
{
	FActionEvent Event;
	if (Phase != EGamePhase::DealerTurn)
	{
		Event.Message = "Not Dealer turn.";
		return Event;
	}

	++TurnCount;

	auto FindItemIndex = [this](EItemType Wanted) -> int32_t
	{
		for (int32_t i = 0; i < static_cast<int32_t>(DealerItems.size()); ++i)
		{
			if (DealerItems[i] == Wanted)
			{
				return i;
			}
		}
		return -1;
	};

	const int32_t RemTotal = GetRemainingShells();
	const int32_t RemLive = GetRemainingLiveCount();
	const int32_t RemBlank = GetRemainingBlankCount();
	const float LiveProb = GetLiveProbability();

	// 1. Heal if wounded
	if (DealerHP < DealerMaxHP)
	{
		const int32_t TonicIdx = FindItemIndex(EItemType::VelvetTonic);
		if (TonicIdx >= 0)
		{
			return ResolveItemUse(false, TonicIdx);
		}
	}

	// 2. Peek if uncertain
	if (!DealerKnownNextShell.has_value() && RemLive > 0 && RemBlank > 0)
	{
		const int32_t LoupeIdx = FindItemIndex(EItemType::BrassLoupe);
		if (LoupeIdx >= 0)
		{
			return ResolveItemUse(false, LoupeIdx);
		}
	}

	// 3. If known Blank and has Inverter -> flip to guaranteed Live shot!
	if (DealerKnownNextShell.has_value() && *DealerKnownNextShell == EShellType::Blank)
	{
		const int32_t InvIdx = FindItemIndex(EItemType::AlchemistInverter);
		if (InvIdx >= 0)
		{
			return ResolveItemUse(false, InvIdx);
		}
	}

	// 4. Shackle player if multiple shells remain and we are about to press advantage
	if (!bPlayerShackled && RemTotal >= 2)
	{
		const int32_t ShackleIdx = FindItemIndex(EItemType::IronShackles);
		if (ShackleIdx >= 0)
		{
			return ResolveItemUse(false, ShackleIdx);
		}
	}

	// 5. Overcharge when confident next shell is Live
	const bool bConfidentLive = (DealerKnownNextShell.has_value() && *DealerKnownNextShell == EShellType::Live) ||
		(RemBlank == 0 && RemLive > 0) ||
		(ActNumber >= 2 && LiveProb >= 0.65f);
	if (bConfidentLive && DealerOvercharge == 0)
	{
		const int32_t SawIdx = FindItemIndex(EItemType::SilverSaw);
		if (SawIdx >= 0)
		{
			return ResolveItemUse(false, SawIdx);
		}
	}

	// 6. Eject if uncertain on 50/50 split and low HP, or if only 1 live & 1 blank and trying to gain info
	if (!DealerKnownNextShell.has_value() && RemTotal >= 2 && LiveProb > 0.35f && LiveProb < 0.65f)
	{
		const int32_t HookIdx = FindItemIndex(EItemType::MagnetHook);
		if (HookIdx >= 0)
		{
			return ResolveItemUse(false, HookIdx);
		}
	}

	// 7. Pull trigger based on exact knowledge or probability
	bool bShootSelf = false;
	if (DealerKnownNextShell.has_value())
	{
		bShootSelf = (*DealerKnownNextShell == EShellType::Blank);
	}
	else if (RemLive == 0)
	{
		bShootSelf = true;
	}
	else if (RemBlank == 0)
	{
		bShootSelf = false;
	}
	else
	{
		// Shoot self if Blank is strictly more likely than Live
		bShootSelf = (LiveProb < 0.50f);
	}

	return ResolveShot(false, bShootSelf);
}

void FChamberEngine::GenerateActDraft()
{
	Phase = EGamePhase::ActDraft;
	bDraftPactPicked = false;
	DraftChoices.clear();
	ShopOffers.clear();

	std::vector<EPactType> Pool;
	for (int32_t i = 0; i < 6; ++i)
	{
		const EPactType Candidate = static_cast<EPactType>(i);
		if (!HasPact(Candidate))
		{
			Pool.push_back(Candidate);
		}
	}
	std::shuffle(Pool.begin(), Pool.end(), Rng);
	const int32_t NumChoices = std::min<int32_t>(3, static_cast<int32_t>(Pool.size()));
	for (int32_t i = 0; i < NumChoices; ++i)
	{
		DraftChoices.push_back(Pool[i]);
	}
	if (DraftChoices.empty())
	{
		bDraftPactPicked = true;
	}

	// Intermission Shop: 1 Heal offer + 2 Item offers
	FShopOffer HealOffer;
	HealOffer.bIsHeal = true;
	HealOffer.Cost = 30;
	ShopOffers.push_back(HealOffer);

	std::vector<EItemType> ItemPool = {
		EItemType::BrassLoupe,
		EItemType::SilverSaw,
		EItemType::MagnetHook,
		EItemType::IronShackles,
		EItemType::AlchemistInverter
	};
	std::shuffle(ItemPool.begin(), ItemPool.end(), Rng);
	for (int32_t i = 0; i < 2; ++i)
	{
		FShopOffer Offer;
		Offer.bIsHeal = false;
		Offer.Item = ItemPool[i];
		Offer.Cost = (ItemPool[i] == EItemType::AlchemistInverter || ItemPool[i] == EItemType::IronShackles) ? 35 : 25;
		ShopOffers.push_back(Offer);
	}
}

FActionEvent FChamberEngine::PlayerPickPact(int32_t DraftIndex)
{
	FActionEvent Event;
	if (Phase != EGamePhase::ActDraft || bDraftPactPicked)
	{
		Event.Message = "Pact already chosen.";
		return Event;
	}
	if (DraftIndex < 0 || DraftIndex >= static_cast<int32_t>(DraftChoices.size()))
	{
		Event.Message = "Invalid Pact choice.";
		return Event;
	}

	const EPactType Picked = DraftChoices[DraftIndex];
	ActivePacts.push_back(Picked);
	bDraftPactPicked = true;

	if (Picked == EPactType::LoadedBrass)
	{
		PlayerMaxHP += 1;
		PlayerHP = ClampInt(PlayerHP + 1, 1, PlayerMaxHP);
	}

	Event.Type = EActionEventType::PactPicked;
	Event.Message = "Sealed Pact: " + GetPactName(Picked) + "!";
	PushLog(Event.Message);
	return Event;
}

FActionEvent FChamberEngine::PlayerBuyShopOffer(int32_t OfferIndex)
{
	FActionEvent Event;
	if (Phase != EGamePhase::ActDraft)
	{
		Event.Message = "Shop is closed.";
		return Event;
	}
	if (OfferIndex < 0 || OfferIndex >= static_cast<int32_t>(ShopOffers.size()))
	{
		Event.Message = "Invalid shop slot.";
		return Event;
	}

	FShopOffer& Offer = ShopOffers[OfferIndex];
	if (Offer.bPurchased)
	{
		Event.Message = "Already purchased.";
		return Event;
	}
	if (Gold < Offer.Cost)
	{
		Event.Message = "Not enough Sovereign Gold.";
		return Event;
	}

	if (Offer.bIsHeal)
	{
		if (PlayerHP >= PlayerMaxHP)
		{
			Event.Message = "Already at full HP.";
			return Event;
		}
		Gold -= Offer.Cost;
		PlayerHP = ClampInt(PlayerHP + 2, 1, PlayerMaxHP);
		Offer.bPurchased = true;
		Event.Type = EActionEventType::ShopBought;
		Event.Message = "Restored +2 HP at the Alchemist's Bar.";
		PushLog(Event.Message);
		return Event;
	}
	else
	{
		if (static_cast<int32_t>(PlayerItems.size()) >= MaxInventorySlots)
		{
			Event.Message = "Inventory full (6/6).";
			return Event;
		}
		Gold -= Offer.Cost;
		Offer.bPurchased = true;
		// Store purchased bonus items cleanly; SetupAct preserves carry-over shop items?
		// Wait: Let's keep a PurchasedCarryover list or add to PlayerItems AFTER SetupAct clears!
		// NOTE: Checking this carefully during implementation!
		PlayerItems.push_back(Offer.Item);
		Event.Type = EActionEventType::ShopBought;
		Event.Item = Offer.Item;
		Event.Message = "Purchased " + GetItemName(Offer.Item) + ".";
		PushLog(Event.Message);
		return Event;
	}
}

void FChamberEngine::AdvanceFromDraftToNextAct()
{
	if (Phase != EGamePhase::ActDraft)
	{
		return;
	}
	// Preserve items bought during this intermission shop!
	std::vector<EItemType> ShopBoughtItems;
	for (const FShopOffer& Offer : ShopOffers)
	{
		if (Offer.bPurchased && !Offer.bIsHeal)
		{
			ShopBoughtItems.push_back(Offer.Item);
		}
	}

	SetupAct(ActNumber + 1);

	for (EItemType Bought : ShopBoughtItems)
	{
		if (static_cast<int32_t>(PlayerItems.size()) < MaxInventorySlots)
		{
			PlayerItems.push_back(Bought);
		}
	}
}

void FChamberEngine::ContinueEndlessMode()
{
	if (Phase != EGamePhase::Victory)
	{
		return;
	}
	bEndlessMode = true;
	GenerateActDraft();
}

int32_t FChamberEngine::GetRemainingShells() const
{
	return std::max<int32_t>(0, static_cast<int32_t>(Cylinder.size()) - CylinderCursor);
}

int32_t FChamberEngine::GetRemainingLiveCount() const
{
	int32_t Count = 0;
	for (int32_t i = CylinderCursor; i < static_cast<int32_t>(Cylinder.size()); ++i)
	{
		if (Cylinder[i] == EShellType::Live)
		{
			++Count;
		}
	}
	return Count;
}

int32_t FChamberEngine::GetRemainingBlankCount() const
{
	return GetRemainingShells() - GetRemainingLiveCount();
}

float FChamberEngine::GetLiveProbability() const
{
	const int32_t Rem = GetRemainingShells();
	if (Rem <= 0)
	{
		return 0.0f;
	}
	return static_cast<float>(GetRemainingLiveCount()) / static_cast<float>(Rem);
}

bool FChamberEngine::HasPact(EPactType Pact) const
{
	return std::find(ActivePacts.begin(), ActivePacts.end(), Pact) != ActivePacts.end();
}

void FChamberEngine::PushLog(const std::string& Line)
{
	CombatLog.push_back(Line);
	if (static_cast<int32_t>(CombatLog.size()) > MaxLogLines)
	{
		CombatLog.erase(CombatLog.begin());
	}
}

std::string FChamberEngine::GetItemName(EItemType Item)
{
	switch (Item)
	{
	case EItemType::BrassLoupe:        return "Brass Loupe";
	case EItemType::SilverSaw:         return "Silver Saw";
	case EItemType::MagnetHook:        return "Magnet Hook";
	case EItemType::VelvetTonic:       return "Velvet Tonic";
	case EItemType::IronShackles:      return "Iron Shackles";
	case EItemType::AlchemistInverter: return "Alchemist Inverter";
	}
	return "Unknown";
}

std::string FChamberEngine::GetItemDescription(EItemType Item)
{
	switch (Item)
	{
	case EItemType::BrassLoupe:        return "Peek at the currently chambered shell (Live or Blank).";
	case EItemType::SilverSaw:         return "Overcharge the barrel: +1 damage on your next Live shot.";
	case EItemType::MagnetHook:        return "Safely eject the chambered shell and reveal it.";
	case EItemType::VelvetTonic:       return "Restore +1 HP (up to Max HP).";
	case EItemType::IronShackles:      return "Bind the Croupier, skipping their next turn.";
	case EItemType::AlchemistInverter: return "Flip the current chamber polarity (Live <-> Blank).";
	}
	return "";
}

std::string FChamberEngine::GetItemTextureKey(EItemType Item)
{
	switch (Item)
	{
	case EItemType::BrassLoupe:        return "icon_loupe";
	case EItemType::SilverSaw:         return "icon_saw";
	case EItemType::MagnetHook:        return "icon_eject";
	case EItemType::VelvetTonic:       return "icon_tonic";
	case EItemType::IronShackles:      return "icon_shackles";
	case EItemType::AlchemistInverter: return "icon_inverter";
	}
	return "emblem_chamber";
}

std::string FChamberEngine::GetPactName(EPactType Pact)
{
	switch (Pact)
	{
	case EPactType::GamblersNerve:    return "Gambler's Nerve";
	case EPactType::BloodMint:        return "Blood Mint";
	case EPactType::LoadedBrass:      return "Loaded Brass";
	case EPactType::QuickdrawTrigger: return "Quickdraw Trigger";
	case EPactType::CinderEcho:       return "Cinder Echo";
	case EPactType::DoubleBarrel:     return "Double Barrel";
	}
	return "Unknown Pact";
}

std::string FChamberEngine::GetPactDescription(EPactType Pact)
{
	switch (Pact)
	{
	case EPactType::GamblersNerve:    return "Surviving a Self-Blank grants +1 Overcharge for your next Live hit.";
	case EPactType::BloodMint:        return "Every Live hit on the Croupier yields +25 Sovereign Gold.";
	case EPactType::LoadedBrass:      return "+1 Max HP immediately, and restore +1 HP at the start of every Act.";
	case EPactType::QuickdrawTrigger: return "Receive a free Brass Loupe whenever a new rack is loaded.";
	case EPactType::CinderEcho:       return "Ejecting a Live shell deals 1 splash damage to the Croupier.";
	case EPactType::DoubleBarrel:     return "Overcharged Live shots deal +1 additional bonus damage.";
	}
	return "";
}

} // namespace ChamberCore
