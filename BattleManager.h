#ifndef BATTLEMANAGER_H
#define BATTLEMANAGER_H

#include <array> // Replaced <vector>
#include <random>

// Forward declared dependencies
class TurnAction;
class Team;

class BattleManager {
private:
    Team* playerTeamPtr;
    Team* enemyTeamPtr;
    int currentTurn;
    
    // replaced std::vector<TurnAction*> with a fixed-size array.
    // Assuming 2 actions per turn (Player & Enemy).
    std::array<TurnAction*, 2> turnActions; 
    
    std::mt19937 rng; // Random number generator

public:
    BattleManager(Team& p, Team& e);
    void startBattle();
    bool checkVictory();
    void runTurn();
};

#endif // BATTLEMANAGER_H
