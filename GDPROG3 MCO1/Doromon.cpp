#include "Doromon.h"
#include <algorithm>
#include <iomanip>
using namespace std;

// FIX: maxHP was declared in .h but never assigned in the original constructor.
// FIX: Constructor parameter order reordered so SPD comes before INT,
//      matching the member declaration order to eliminate -Wreorder warning.
Doromon::Doromon(string id, string name, double HP, double ATK, double DEF, double SPD, double INT)
    : id(id), name(name), currentHP(HP), maxHP(HP),
      ATK(ATK), DEF(DEF), SPD(SPD), INT(INT), baseDEF(DEF) {};

void Doromon::Attack(Doromon& target) {
    if (target.currentHP <= 0) return;
    // Spec formula: Damage = max(1, floor(35 * ATK / target.DEF))
    double dmg = max(1.0, 35.0 * ATK / target.DEF);
    target.currentHP = max(0.0, target.currentHP - dmg);
}

void Doromon::Nothing() {
    // Spec: recover HP equal to INT, cap at maxHP
    // FIX: original had no maxHP cap
    currentHP = min(maxHP, currentHP + INT);

    // FIX: original doubled DEF every call with no way to undo it.
    // Now we only double if not already doubled this turn.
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

void Doromon::displayStatus() const {
    cout << left << setw(12) << name
         << " [HP: " << (int)currentHP << "/" << (int)maxHP
         << " | ATK: " << (int)ATK
         << " | DEF: " << (int)DEF
         << " | SPD: " << (int)SPD
         << " | INT: " << (int)INT << "]";
}

bool Doromon::hasUsableSkill() const {
    for (const auto& s : skills)
        if (s.canUse()) return true;
    return false;
}
