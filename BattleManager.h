#ifndef BATTLEMANAGER_H
#define BATTLEMANAGER_H

#include <vector>
#include <array>
#include <random>

// Forward declared dependencies required by composition multiplicities (manages teams 1...2, turnActions list).
class TurnAction;
class Team;

class BattleManager {
private:
    Team* playerTeamPtr;
    Team* enemyTeamPtr;
    int currentTurn;
    std::vector<TurnAction*> currentTurnActions; // List of TurnAction objects managed by BattleManager.
    std::mt19937 rng; // Random number generator for game events (e.g., Gacha action).

public:
    BattleManager(Team& p, Team& e);
    void startBattle();
    bool checkVictory();
    void runTurn();
};

#endif // BATTLEMANAGER_H