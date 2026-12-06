#pragma once
#include <random>
#include <string>
#include <vector>
#include "Player.h"
#include "TurnAction.h"

// Entry in the battle log rendered by the UI.
enum class LogType { TurnHeader, Info, Damage, Heal, Counter, Faint };

struct LogEntry {
    LogType type;
    std::string text;
};

class BattleManager {
public:
    BattleManager(Player& player, Player& enemy, bool twoPlayer);

    void startBattle();                  // announces the battle and Turn 1
    TurnAction* buildSmartEnemyAction();  // AI action for solo mode
    void executeActions(TurnAction* pa, TurnAction* ea);
    bool checkVictory();                 // true once a team is wiped out
    void nextTurn();                     // reset DEF, advance turn, log header

    int  getTurn() const;
    bool isTwoPlayer() const;
    Player& getPlayer();
    Player& getEnemy();
    const std::vector<LogEntry>& getLog() const;

private:
    Player* playerPtr;
    Player* enemyPtr;
    int currentTurn;
    bool twoPlayerMode;
    bool victoryAnnounced;
    std::mt19937 rng;
    std::vector<LogEntry> log;

    void applyAction(TurnAction* ta, Player* self, Player* opponent, bool isCounter);
    void logLine(LogType type, const std::string& text);
};
