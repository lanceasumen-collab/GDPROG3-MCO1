// Console demo: auto-plays one battle. Build with the same sources as the tests.
#include "../DoromonLibrary.h"
#include "../Team.h"
#include "../BattleManager.h"

int main() {
    SkillLibrary lib; lib.loadFromFile("data/skills.json");
    auto pool = loadDoromons("data/doros.json", lib);
    Team p = Team::fromIndices("Player", pool, {0, 1, 2});
    Team e = Team::fromIndices("Enemy", pool, {3, 4, 5});
    BattleManager bm(p, e);
    bm.seed(7);
    bm.startBattle();
    int guard = 0;
    while (!bm.checkVictory() && guard++ < 500) {
        bm.queueRandomAction(BattleManager::PLAYER);
        bm.queueRandomAction(BattleManager::ENEMY);
        bm.runTurn();
    }
}
