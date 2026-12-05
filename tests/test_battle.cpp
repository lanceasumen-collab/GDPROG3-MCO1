#include <iostream>
#include "../DoromonLibrary.h"
#include "../Team.h"
#include "../BattleManager.h"

static int checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { std::cerr << "FAIL line " << __LINE__ << ": " #c "\n"; return 1; } } while (0)

static int find(const std::vector<std::string>& log, const std::string& s) {
    for (size_t i = 0; i < log.size(); ++i) if (log[i].find(s) != std::string::npos) return (int)i;
    return -1;
}

struct Rig {
    SkillLibrary lib; std::vector<Doromon> pool; Team p, e;
    Rig(std::vector<size_t> pi, std::vector<size_t> ei) {
        lib.loadFromFile("data/skills.json");
        pool = loadDoromons("data/doros.json", lib);
        p = Team::fromIndices("P", pool, pi);
        e = Team::fromIndices("E", pool, ei);
    }
};

int main() {
    std::cout.setstate(std::ios::failbit); // quiet; we inspect getLog()

    { // Support acts before Attack
        Rig r({0,1,2}, {3,4,5});
        BattleManager bm(r.p, r.e); bm.seed(1); bm.startBattle();
        r.e.getActive().currentHP = 100;
        CHECK(bm.queueAction(0, ActionType::Attack, 0));   // Ember Claw
        CHECK(bm.queueAction(1, ActionType::Support, 1));  // Healing Dew
        bm.runTurn();
        auto& L = bm.getLog();
        CHECK(find(L, "Healing Dew") < find(L, "Ember Claw"));
        CHECK(find(L, "Healing Dew") >= 0);
    }
    { // Gacha beats Attack and the attack lands on the swapped-in Doromon
        Rig r({0,1,2}, {3,4,5});
        BattleManager bm(r.p, r.e); bm.seed(2); bm.startBattle();
        CHECK(bm.queueAction(0, ActionType::Attack, 1));   // Sonic Rush (100% acc)
        CHECK(bm.queueAction(1, ActionType::Gacha));
        bm.runTurn();
        auto& L = bm.getLog();
        int sw = find(L, "swapped"), at = find(L, "Sonic Rush");
        CHECK(sw >= 0 && sw < at);
        CHECK(L[at].find("to Gredoro") == std::string::npos);
        CHECK(r.e.getActive().name != "Gredoro");
    }
    { // Same priority -> higher SPD first (Handoro 28 vs Doro Prime 22)
        Rig r({2,1,0}, {0,1,3});
        BattleManager bm(r.p, r.e); bm.seed(3); bm.startBattle();
        CHECK(bm.queueAction(0, ActionType::Attack, 2));   // Handoro Sonic Rush
        CHECK(bm.queueAction(1, ActionType::Attack, 1));   // Doro Prime Sonic Rush
        bm.runTurn();
        CHECK(bm.getLog()[1].find("Player Handoro") == 0);
    }
    { // Do Nothing: acts last, doubles DEF until that Doromon acts again
        Rig r({0,1,2}, {3,4,5});
        BattleManager bm(r.p, r.e); bm.seed(4); bm.startBattle();
        double def0 = r.p.getActive().DEF;
        r.p.getActive().currentHP = 50;
        CHECK(bm.queueAction(0, ActionType::Nothing));
        CHECK(bm.queueAction(1, ActionType::Attack, 0));
        bm.runTurn();
        CHECK(bm.getLog().back().find("did nothing") != std::string::npos);
        CHECK(r.p.getActive().DEF == def0 * 2);
        CHECK(bm.queueAction(0, ActionType::Attack, 1));
        CHECK(bm.queueAction(1, ActionType::Nothing));
        bm.runTurn();
        CHECK(r.p.getActive().DEF == def0);
    }
    { // Faint -> auto-switch -> victory
        Rig r({0,1,2}, {3,4,5});
        BattleManager bm(r.p, r.e); bm.seed(5); bm.startBattle();
        r.e.getActive().currentHP = 1;
        CHECK(bm.queueAction(0, ActionType::Attack, 1));   // 100% accuracy
        CHECK(bm.queueAction(1, ActionType::Nothing));
        bm.runTurn();
        CHECK(find(bm.getLog(), "fainted!") >= 0);
        CHECK(r.e.getActive().name == "Madoro" && !bm.checkVictory());
        for (size_t i = 0; i < r.e.size(); ++i) r.e.at(i).currentHP = 0;
        CHECK(bm.checkVictory() && bm.getWinner() == BattleManager::PLAYER);
    }
    { // Validation
        Rig r({0,1,2}, {3,4,5});
        BattleManager bm(r.p, r.e); bm.startBattle();
        CHECK(!bm.queueAction(0, ActionType::Support, 0)); // slot 0 is an attack
        CHECK(!bm.queueAction(0, ActionType::Attack, 9));  // bad slot
        for (int i = 0; i < 10; ++i) r.p.getActive().skills[0]->consume();
        CHECK(!bm.queueAction(0, ActionType::Attack, 0));  // out of uses
        r.p.at(1).currentHP = 0; r.p.at(2).currentHP = 0;
        CHECK(!bm.queueAction(0, ActionType::Gacha));      // no one to swap to
        CHECK(!bm.isReady());
    }
    { // Random auto-play: never crashes, nearly all battles finish.
      // (A few seeds can stall: e.g. Cidoro's healing outpaces Gredoro's attacks.)
        int finished = 0, total = 200;
        for (unsigned seed = 0; seed < (unsigned)total; ++seed) {
            Rig r({0,1,2}, {3,4,5});
            BattleManager bm(r.p, r.e); bm.seed(seed); bm.startBattle();
            int turns = 0;
            while (!bm.checkVictory() && turns++ < 2000) {
                bm.queueRandomAction(0); bm.queueRandomAction(1);
                CHECK(bm.isReady());
                bm.runTurn();
            }
            if (bm.checkVictory()) ++finished;
        }
        CHECK(finished >= total * 9 / 10);
    }
    std::cout.clear();
    std::cout << "All " << checks << " checks passed\n";
}
