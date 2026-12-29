#include "Core/ChamberCore.h"
#include <iostream>

int main() {
    ChamberCore::FChamberEngine eng;
    eng.StartNewRun(0);
    std::cout << "=== CHAMBER OF FATES (CLI TEST) ===\n";
    while (true) {
        auto ph = eng.GetPhase();
        if (ph == ChamberCore::EGamePhase::RackReveal) {
            std::cout << "\n--- " << eng.GetCurrentActConfig().BossTitle << " (" << eng.GetCurrentActConfig().BossName << ") ---\n";
            std::cout << "Rack #" << eng.GetRackNumber() << ": " << eng.GetRemainingLiveCount()
                      << " LIVE, " << eng.GetRemainingBlankCount() << " BLANK\n";
            eng.BeginDuelFromReveal();
        } else if (ph == ChamberCore::EGamePhase::ActDraft) {
            std::cout << "\nACT CLEARED! Pick a Pact:\n";
            for (size_t i = 0; i < eng.GetDraftChoices().size(); ++i)
                std::cout << "  [" << i << "] " << ChamberCore::FChamberEngine::GetPactName(eng.GetDraftChoices()[i]) << "\n";
            size_t pick = 0; std::cin >> pick;
            eng.PlayerPickPact(static_cast<int>(pick));
            eng.AdvanceFromDraftToNextAct();
        } else if (ph == ChamberCore::EGamePhase::DealerTurn) {
            std::cout << "[Dealer] " << eng.ExecuteDealerStep().Message << "\n";
        } else if (ph == ChamberCore::EGamePhase::PlayerTurn) {
            std::cout << "\nHP You:" << eng.GetPlayerHP() << "/" << eng.GetPlayerMaxHP()
                      << " | Boss:" << eng.GetDealerHP() << "/" << eng.GetDealerMaxHP()
                      << " | Left: " << eng.GetRemainingLiveCount() << "L/" << eng.GetRemainingBlankCount() << "B\n";
            for (size_t i = 0; i < eng.GetPlayerItems().size(); ++i)
                std::cout << "  [" << (i + 1) << "] " << ChamberCore::FChamberEngine::GetItemName(eng.GetPlayerItems()[i]) << "\n";
            std::cout << "[q]=Shoot Boss  [e]=Shoot Self  [1-6]=Item  [x]=Quit > ";
            char c = 0;
            if (!(std::cin >> c) || c == 'x') break;
            if (c == 'q') std::cout << "[You] " << eng.PlayerFire(false).Message << "\n";
            else if (c == 'e') std::cout << "[You] " << eng.PlayerFire(true).Message << "\n";
            else if (c >= '1' && c <= '6') std::cout << "[You] " << eng.PlayerUseItem(c - '1').Message << "\n";
        } else {
            std::cout << "\n" << (ph == ChamberCore::EGamePhase::Victory ? "VICTORY!" : "DEFEAT!")
                      << "  Final Score: " << eng.GetScore() << "\n";
            break;
        }
    }
    return 0;
}
