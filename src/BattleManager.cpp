#include "BattleManager.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
using namespace std;

// -----------------------------------------------------------------------
// Small formatting helper (avoids relying on std::to_string with old MinGW)
// -----------------------------------------------------------------------
static string num(int value) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", value);
    return buf;
}

// -----------------------------------------------------------------------
// Constructor
// -----------------------------------------------------------------------
BattleManager::BattleManager(Player& player, Player& enemy, bool twoPlayer)
    : playerPtr(&player), enemyPtr(&enemy), currentTurn(1), twoPlayerMode(twoPlayer),
      victoryAnnounced(false) {
    random_device rd;
    rng = mt19937(rd());
}

// -----------------------------------------------------------------------
// Accessors
// -----------------------------------------------------------------------
int  BattleManager::getTurn() const     { return currentTurn; }
bool BattleManager::isTwoPlayer() const { return twoPlayerMode; }
Player& BattleManager::getPlayer()      { return *playerPtr; }
Player& BattleManager::getEnemy()       { return *enemyPtr; }
const vector<LogEntry>& BattleManager::getLog() const { return log; }

void BattleManager::logLine(LogType type, const string& text) {
    log.push_back(LogEntry{type, text});
}

// -----------------------------------------------------------------------
// Public API
// -----------------------------------------------------------------------
void BattleManager::startBattle() {
    logLine(LogType::TurnHeader, "--- Turn 1 ---");
}

bool BattleManager::checkVictory() {
    if (enemyPtr->isDefeated()) {
        if (!victoryAnnounced) {
            logLine(LogType::Info, playerPtr->name + " WINS!");
            victoryAnnounced = true;
        }
        return true;
    }
    if (playerPtr->isDefeated()) {
        if (!victoryAnnounced) {
            logLine(LogType::Info, enemyPtr->name + " WINS!");
            victoryAnnounced = true;
        }
        return true;
    }
    return false;
}

void BattleManager::nextTurn() {
    for (auto& d : playerPtr->doromons) d.resetDEF();
    for (auto& d : enemyPtr->doromons)  d.resetDEF();
    currentTurn++;
    logLine(LogType::TurnHeader, "--- Turn " + num(currentTurn) + " ---");
}

// -----------------------------------------------------------------------
// Smarter AI decision-making for Solo mode
// -----------------------------------------------------------------------
TurnAction* BattleManager::buildSmartEnemyAction() {
    Doromon* active = enemyPtr->activeDoromon;
    Doromon* target = playerPtr->activeDoromon;

    double hpRatio       = active->currentHP / active->maxHP;
    double targetHpRatio = target ? (target->currentHP / target->maxHP) : 1.0;

    // Separate usable skills into best Attack and best Support
    Skill* bestAttack  = nullptr;
    double bestAtkScore = -1.0;
    Skill* bestSupport = nullptr;

    for (auto& s : active->skills) {
        if (!s.canUse()) continue;
        if (s.type == "Attack") {
            // Expected value: power weighted by accuracy
            double score = s.power * (s.accuracy / 100.0);
            if (score > bestAtkScore) {
                bestAtkScore = score;
                bestAttack = &s;
            }
        } else if (s.type == "Support") {
            if (!bestSupport || s.mod > bestSupport->mod) {
                bestSupport = &s;
            }
        }
    }

    int roll = uniform_int_distribution<>(1, 100)(rng);

    // 1. Finishing blow: if player is low HP (<= 35%) and we have an attack, go for the KO
    if (targetHpRatio <= 0.35 && bestAttack != nullptr && roll <= 85) {
        return new TurnAction("Attack", "Mid", "Gacha", active, bestAttack);
    }

    // 2. Low HP survival (< 40% HP): heal, swap out via Gacha, or turtle with Nothing
    if (hpRatio < 0.40) {
        if (bestSupport != nullptr && roll <= 70) {
            return new TurnAction("Support", "High", "None", active, bestSupport);
        }
        if (enemyPtr->getAliveCount() > 1 && roll <= 55) {
            return new TurnAction("Gacha", "High", "Nothing", active);
        }
        if (roll <= 75) {
            return new TurnAction("Nothing", "Low", "Attack", active);
        }
    }

    // 3. Moderate HP (40% - 70%): opportunistically heal if Support is available
    if (hpRatio < 0.70 && bestSupport != nullptr && roll <= 35) {
        return new TurnAction("Support", "High", "None", active, bestSupport);
    }

    // 4. Default offensive pressure: use best Attack skill if available
    if (bestAttack != nullptr) {
        // 15% chance to play mind-games with Nothing (counters player attacks & recovers INT)
        if (roll <= 15) {
            return new TurnAction("Nothing", "Low", "Attack", active);
        }
        return new TurnAction("Attack", "Mid", "Gacha", active, bestAttack);
    }

    // 5. Out of attack skills: swap if reserve is alive, otherwise recover with Nothing
    if (enemyPtr->getAliveCount() > 1 && roll <= 60) {
        return new TurnAction("Gacha", "High", "Nothing", active);
    }
    return new TurnAction("Nothing", "Low", "Attack", active);
}

// -----------------------------------------------------------------------
// Priority resolution + execution
// Spec priority (highest first): Gacha (4) > Support (3) > Attack (2) > Nothing (1)
// Counter rule overrides order when applicable.
// -----------------------------------------------------------------------
static int priorityOf(const TurnAction* ta) {
    if (!ta) return -1;
    string t = ta->getActionType();
    if (t == "Gacha")   return 4;
    if (t == "Support") return 3;
    if (t == "Attack")  return 2;
    return 1; // Nothing
}

static bool isOffensiveAttack(const TurnAction* ta) {
    if (!ta || ta->getActionType() != "Attack") return false;
    Skill* sk = ta->getChosenSkill();
    return sk && sk->type == "Attack";
}

void BattleManager::executeActions(TurnAction* pa, TurnAction* ea) {
    int pp = priorityOf(pa), ep = priorityOf(ea);

    // Nothing counters an offensive Attack: it acts first so its DEF bonus is
    // already active when the incoming damage is calculated.
    bool playerNothingCounters = (pa->getActionType() == "Nothing" && isOffensiveAttack(ea));
    bool enemyNothingCounters  = (ea->getActionType() == "Nothing" && isOffensiveAttack(pa));

    bool playerFirst = false;
    if (playerNothingCounters || enemyNothingCounters) {
        playerFirst = playerNothingCounters;
    } else if (pp != ep) {
        playerFirst = pp > ep;
    } else {
        // Tie: higher SPD goes first
        playerFirst = playerPtr->activeDoromon->SPD >= enemyPtr->activeDoromon->SPD;
    }

    TurnAction* first  = playerFirst ? pa : ea;
    TurnAction* second = playerFirst ? ea : pa;
    Player*     firstOwner  = playerFirst ? playerPtr : enemyPtr;
    Player*     secondOwner = playerFirst ? enemyPtr  : playerPtr;

    // Counter resolution (Support never triggers or receives counters):
    // - Gacha vs Nothing: Gacha counters with ATK-only damage.
    // - Gacha vs Attack: the Attack counters with a free hit.
    string fa = first->getActionType(), sa = second->getActionType();
    bool firstCounters  = (fa == "Gacha" && sa == "Nothing");
    bool secondCounters = (fa == "Gacha" && isOffensiveAttack(second));

    applyAction(first, firstOwner, secondOwner, firstCounters);
    if (checkVictory()) return;
    applyAction(second, secondOwner, firstOwner, secondCounters);
}

// -----------------------------------------------------------------------
// Apply a single action (also handles counter variants)
// -----------------------------------------------------------------------
void BattleManager::applyAction(TurnAction* ta, Player* self, Player* opponent, bool isCounter) {
    Doromon* actor  = ta->getActingDoromon();
    Doromon* target = opponent->activeDoromon;
    string   action = ta->getActionType();
    string   side   = (self == playerPtr) ? "Player" : "Enemy";

    if (!actor || actor->currentHP <= 0) return;

    if (action == "Gacha") {
        if (isCounter && target) {
            // "Gacha counters Nothing: deals damage based on ATK only"
            double dmg = max(1.0, (double)actor->ATK);
            target->currentHP = max(0.0, target->currentHP - dmg);
            logLine(LogType::Counter,
                    side + " " + actor->name + " countered Gacha and dealt " + num((int)dmg) +
                    " damage to " + target->name + " (" + num((int)target->currentHP) + "/" +
                    num((int)target->maxHP) + " HP).");
            if (target->currentHP <= 0) {
                logLine(LogType::Faint, string(opponent == playerPtr ? "Player" : "Enemy") +
                        "'s " + target->name + " fainted!");
            }
        } else {
            self->Gacha();
            logLine(LogType::Info,
                    side + " " + actor->name + " used Gacha! Active Doromon is now " +
                    (self->activeDoromon ? self->activeDoromon->name : "?") + ".");
        }
        return;
    }

    if (action == "Nothing") {
        double beforeHP = actor->currentHP;
        actor->Nothing();
        double healed = actor->currentHP - beforeHP;
        logLine(LogType::Heal,
                side + " " + actor->name + " did Nothing and recovered " + num((int)healed) +
                " HP (" + num((int)actor->currentHP) + "/" + num((int)actor->maxHP) +
                " HP). DEF doubled.");
        return;
    }

    // Skill use ("Support" or "Attack")
    Skill* sk = ta->getChosenSkill();
    if (!sk || !sk->canUse()) return;

    if (action == "Support" || sk->type == "Support") {
        sk->uses--;
        double heal = floor((actor->INT + actor->DEF) * sk->mod);
        actor->currentHP = min(actor->maxHP, actor->currentHP + heal);
        logLine(LogType::Heal,
                side + " " + actor->name + " used " + sk->name + " and recovered " +
                num((int)heal) + " HP (" + num((int)actor->currentHP) + "/" +
                num((int)actor->maxHP) + " HP).");
        return;
    }

    // Offensive Attack skill
    if (!target) return;
    sk->uses--;
    bool hit = false;

    if (isCounter) {
        // "Attack counters Gacha: free hit, no roll"
        hit = true;
    } else {
        int roll = uniform_int_distribution<>(1, 100)(rng);
        hit = roll <= sk->accuracy;
    }

    if (hit) {
        double dmg = max(1.0, floor((double)sk->power * actor->ATK / target->DEF));
        target->currentHP = max(0.0, target->currentHP - dmg);
        logLine(LogType::Damage,
                side + " " + actor->name + " used " + sk->name +
                (isCounter ? " (Counter Hit)" : " (Hit)") + " and dealt " + num((int)dmg) +
                " damage to " + target->name + " (" + num((int)target->currentHP) + "/" +
                num((int)target->maxHP) + " HP).");
        if (target->currentHP <= 0) {
            logLine(LogType::Faint, string(opponent == playerPtr ? "Player" : "Enemy") +
                    "'s " + target->name + " fainted!");
        }
    } else {
        logLine(LogType::Info,
                side + " " + actor->name + " used " + sk->name +
                " (Miss) and dealt no damage to " + target->name + ".");
    }
}
