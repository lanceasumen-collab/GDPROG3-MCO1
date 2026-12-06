#pragma once
#include <array>
#include <random>
#include "Player.h"
#include "TurnAction.h"

class BattleManager {
private:
    Player* playerPtr;
    Player* enemyPtr;
    int currentTurn;
    bool isTwoPlayer;

    // 2 actions per turn: index 0 = player 1, index 1 = player 2 / AI
    std::array<TurnAction*, 2> turnActions;

    std::mt19937 rng;

    // Internal helpers
    TurnAction* buildPlayerAction(Player* who);
    TurnAction* buildSmartEnemyAction();
    void        executeActions(TurnAction* a, TurnAction* b);
    void        applyAction(TurnAction* ta, Player* self, Player* opponent, bool isCounter);

public:
    BattleManager(Player& player, Player& enemy, bool twoPlayer = false);

    void startBattle();
    void runTurn();
    bool checkVictory();
};