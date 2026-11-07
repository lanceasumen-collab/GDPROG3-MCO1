#include "BattleManager.h"
// requires including real Team.h, TurnAction.h, Doromon.h for implementation
#include <iostream>
#include <algorithm>

BattleManager::BattleManager(Team& p, Team& e) 
    : playerTeamPtr(&p), enemyTeamPtr(&e), currentTurn(1) {
    
    // Initialize array pointers to nullptr
    turnActions.fill(nullptr);

    std::random_device rd;
    rng = std::mt19937(rd()); // Seed RNG
}

void BattleManager::startBattle() {
    std::cout << "Battle initialized. Preparing combatants." << std::endl;
}

bool BattleManager::checkVictory() {
    // Implement logic checking if a team is defeated
    return false;
}

void BattleManager::runTurn() {
    std::cout << "--- TURN " << currentTurn << " ---" << std::endl;


    std::cout << "Turn calculations completed." << std::endl;
    std::cout << "===========================" << std::endl;

    // 4. Clean up memory for TurnActions created this turn
    for (size_t i = 0; i < turnActions.size(); ++i) {
        if (turnActions[i] != nullptr) {
            delete turnActions[i]; // Free memory
            turnActions[i] = nullptr; // Reset pointer
        }
    }

    currentTurn++;
}
