#include "Doromon.h"
#include <algorithm>
using namespace std;

Doromon::Doromon(string id, string name, double HP, double ATK, double DEF, double SPD, double INT)
    : id(id), name(name), currentHP(HP), maxHP(HP),
      ATK(ATK), DEF(DEF), SPD(SPD), INT(INT), baseDEF(DEF) {}

void Doromon::Nothing() {
    // Phase 2 rules: recover HP equal to INT (capped at maxHP), restore 1 use
    // to every skill, and double DEF for the rest of this turn.
    currentHP = min(maxHP, currentHP + INT);

    for (auto& s : skills) {
        if (s.uses < s.maxUses) {
            ++s.uses;
        }
    }

    if (!defDoubled) {
        DEF *= 2.0;
        defDoubled = true;
    }
}

// Called by BattleManager at end of each turn to restore DEF.
void Doromon::resetDEF() {
    if (defDoubled) {
        DEF = baseDEF;
        defDoubled = false;
    }
}

bool Doromon::hasUsableSkill() const {
    for (const auto& s : skills)
        if (s.canUse()) return true;
    return false;
}
