#include "BattleManager.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include <string>
using namespace std;

// -----------------------------------------------------------------------
// Constructor
// -----------------------------------------------------------------------
BattleManager::BattleManager(Player& player, Player& enemy, bool twoPlayer)
    : playerPtr(&player), enemyPtr(&enemy), currentTurn(1), isTwoPlayer(twoPlayer) {
    turnActions.fill(nullptr);
    random_device rd;
    rng = mt19937(rd());
}

// -----------------------------------------------------------------------
// Public API
// -----------------------------------------------------------------------
void BattleManager::startBattle() {
    cout << "=========================================\n";
    cout << "         DOROMON G  -  BATTLE START      \n";
    cout << "=========================================\n\n";
}

bool BattleManager::checkVictory() {
    if (enemyPtr->isDefeated()) {
        cout << "\n*** " << playerPtr->name << " WINS! ***\n";
        return true;
    }
    if (playerPtr->isDefeated()) {
        cout << "\n*** " << enemyPtr->name << " WINS! ***\n";
        return true;
    }
    return false;
}

void BattleManager::runTurn() {
    // ---- display header ----
    cout << "\n------------------------ TURN " << currentTurn
         << " ------------------------\n";
    playerPtr->displayStatus();
    cout << "\n";
    enemyPtr->displayStatus();
    cout << "========================================================\n";

    // ---- collect actions ----
    turnActions[0] = buildPlayerAction(playerPtr);
    turnActions[1] = isTwoPlayer ? buildPlayerAction(enemyPtr)
                                 : buildSmartEnemyAction();

    // ---- announce choices ----
    cout << "\n------------------------ BATTLE LOG ------------------------\n";
    cout << "[ACTION DECLARED] Player " << playerPtr->activeDoromon->name
         << " selected " << turnActions[0]->getActionType();
    if (turnActions[0]->getChosenSkill())
        cout << " (" << turnActions[0]->getChosenSkill()->name << ")";
    cout << "!\n";

    cout << "[ACTION DECLARED] Enemy " << enemyPtr->activeDoromon->name
         << " selected " << turnActions[1]->getActionType();
    if (turnActions[1]->getChosenSkill())
        cout << " (" << turnActions[1]->getChosenSkill()->name << ")";
    cout << "!\n\n";

    // ---- execute in priority order ----
    executeActions(turnActions[0], turnActions[1]);

    // ---- handle faints ----
    playerPtr->chooseReplacementIfFainted();
    if (isTwoPlayer) {
        enemyPtr->chooseReplacementIfFainted();
    } else {
        enemyPtr->swapIfFainted();
    }

    // ---- reset per-turn DEF doubles ----
    for (auto& d : playerPtr->doromons) d.resetDEF();
    for (auto& d : enemyPtr->doromons)  d.resetDEF();

    // ---- clean up ----
    for (auto& ta : turnActions) {
        delete ta;
        ta = nullptr;
    }

    cout << "========================================================\n";
    currentTurn++;
}

// -----------------------------------------------------------------------
// Build human action (works for both Player 1 and Player 2)
// -----------------------------------------------------------------------
TurnAction* BattleManager::buildPlayerAction(Player* who) {
    Doromon* active = who->activeDoromon;
    cout << "\n[" << who->name << "] SELECT ACTION FOR " << active->name << ":\n";
    cout << "1. Use Skill\n";
    cout << "2. Gacha      (Highest Priority - Swaps with a random reserve Doromon)\n";
    cout << "3. Do Nothing (Lowest Priority  - Recovers HP equal to INT & Doubles DEF)\n";
    cout << "> ";

    int choice = 0;
    while (!(cin >> choice) || choice < 1 || choice > 3) {
        cin.clear(); cin.ignore(1000, '\n');
        cout << "Invalid. Enter 1, 2, or 3: > ";
    }

    if (choice == 2) {
        return new TurnAction("Gacha", "High", "Nothing", active);
    }
    if (choice == 3) {
        return new TurnAction("Nothing", "Low", "Attack", active);
    }

    // choice == 1: pick a skill
    cout << "\nSELECT SKILL TO USE:\n";
    for (int i = 0; i < (int)active->skills.size(); ++i) {
        const Skill& s = active->skills[i];
        cout << i + 1 << ". " << s.name
             << "  [Type: " << s.type;
        if (s.type == "Attack")
            cout << " | Power: " << s.power << " | Acc: " << s.accuracy << "%";
        else
            cout << " | Mod: " << s.mod;
        cout << " | Uses: " << s.uses << "/" << s.maxUses << "]\n";
    }
    cout << "> ";

    int sk = 0;
    while (!(cin >> sk) || sk < 1 || sk > (int)active->skills.size()
           || !active->skills[sk - 1].canUse()) {
        cin.clear(); cin.ignore(1000, '\n');
        cout << "Invalid or no uses left. Try again: > ";
    }

    Skill* chosen = &active->skills[sk - 1];
    if (chosen->type == "Support") {
        return new TurnAction("Support", "High", "None", active, chosen);
    }
    return new TurnAction("Attack", "Mid", "Gacha", active, chosen);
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

    // Counter check: Nothing counters offensive Attack skills only (not Support)
    bool playerCountersEnemy = (pa->getActionType() == "Nothing" && isOffensiveAttack(ea));
    bool enemyCountersPlayer = (ea->getActionType() == "Nothing" && isOffensiveAttack(pa));

    bool playerFirst = false;
    if (playerCountersEnemy || enemyCountersPlayer) {
        // The "Nothing" side acts first to get the DEF bonus before taking damage
        playerFirst = playerCountersEnemy;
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

    // Check if second action counters first (Support never triggers or receives counters)
    bool secondCounters = false;
    string fa = first->getActionType(), sa = second->getActionType();
    if ((fa == "Gacha"   && isOffensiveAttack(second)) ||   // Attack counters Gacha -> free hit
        (fa == "Nothing" && sa == "Gacha")             ||   // Gacha counters Nothing -> ATK-only damage
        (isOffensiveAttack(first) && sa == "Nothing"))      // Nothing counters Attack -> recover+DEF first
        secondCounters = true;

    // Execute first action
    applyAction(first, firstOwner, secondOwner, false);
    if (checkVictory()) return;

    // Execute second action (possibly as a counter)
    applyAction(second, secondOwner, firstOwner, secondCounters);
}

// -----------------------------------------------------------------------
// Apply a single action (also handles counter variants)
// -----------------------------------------------------------------------
void BattleManager::applyAction(TurnAction* ta, Player* self, Player* opponent, bool isCounter) {
    Doromon* actor  = ta->getActingDoromon();
    Doromon* target = opponent->activeDoromon;
    string   action = ta->getActionType();

    if (!actor || actor->currentHP <= 0) return;

    if (action == "Gacha") {
        if (isCounter && opponent->activeDoromon) {
            // "Gacha counters Nothing: deals damage based on ATK only"
            double dmg = max(1.0, (double)actor->ATK);
            target->currentHP = max(0.0, target->currentHP - dmg);
            cout << "- " << actor->name << " uses COUNTER GACHA on " << target->name << "!\n";
            cout << "  Deals " << (int)dmg << " damage (ATK only)! "
                 << "(Current HP: " << (int)target->currentHP << "/"
                 << (int)target->maxHP << ")\n";
        } else {
            self->Gacha();
            cout << "- " << self->name << " used Gacha! "
                 << "Active Doromon is now "
                 << (self->activeDoromon ? self->activeDoromon->name : "?") << "!\n";
        }
        return;
    }

    if (action == "Nothing") {
        double beforeHP = actor->currentHP;
        actor->Nothing();
        double healed = actor->currentHP - beforeHP;
        cout << "- " << actor->name << " does Nothing!\n";
        cout << "  Recovers " << (int)healed << " HP! (Current HP: "
             << (int)actor->currentHP << "/" << (int)actor->maxHP << ")\n";
        cout << "  DEF is doubled to " << (int)actor->DEF << "!\n";
        return;
    }

    // Skill use ("Support" or "Attack")
    Skill* sk = ta->getChosenSkill();
    if (!sk || !sk->canUse()) return;

    cout << "- " << actor->name << " uses " << sk->name << "!\n";

    if (action == "Support" || sk->type == "Support") {
        sk->uses--;
        double heal = max(1.0, floor((actor->INT + actor->DEF) * sk->mod));
        actor->currentHP = min(actor->maxHP, actor->currentHP + heal);
        cout << "  Heals for " << (int)heal << " HP!"
             << " (Current HP: " << (int)actor->currentHP << "/" << (int)actor->maxHP << ")\n";
        return;
    }

    // Offensive Attack skill
    sk->uses--;
    bool freeHit = isCounter; // "Attack counters Gacha: free hit, no roll"
    bool hit = false;
    int  roll = 0;

    if (freeHit) {
        hit = true;
        cout << "  Free Hit (counter)! No accuracy roll needed.\n";
    } else {
        roll = uniform_int_distribution<>(1, 100)(rng);
        hit  = roll <= sk->accuracy;
        cout << "  Hit check " << (hit ? "passed" : "failed")
             << " (Roll: " << roll << " <= " << sk->accuracy << "% Accuracy)!\n";
    }

    if (hit) {
        double dmg = max(1.0, floor((double)sk->power * actor->ATK / target->DEF));
        target->currentHP = max(0.0, target->currentHP - dmg);
        cout << "  Deals " << (int)dmg << " damage to " << target->name << "!"
             << " (Current HP: " << (int)target->currentHP << "/" << (int)target->maxHP << ")\n";
    }
}
