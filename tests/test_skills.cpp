#include <iostream>
#include "../DoromonLibrary.h"

static int checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { std::cerr << "FAIL line " << __LINE__ << ": " #c "\n"; return 1; } } while (0)

int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : "data";
    SkillLibrary lib;
    lib.loadFromFile(dir + "/skills.json");
    CHECK(lib.size() == 10);
    auto d = loadDoromons(dir + "/doros.json", lib);
    CHECK(d.size() == 6);
    for (auto& m : d) CHECK(m.skills.size() == 3);

    Doromon& prime = d[0];
    Doromon& gre = d[3];

    SkillResult r = prime.useAttackSkill(0, gre, 1);        // Ember Claw
    CHECK(r.used && r.hit && r.amount == 45 && gre.currentHP == 95);
    CHECK(prime.skills[0]->getUseCount() == 9);
    r = gre.useAttackSkill(0, prime, 1);                    // Sonic Rush
    CHECK(r.amount == 39 && prime.currentHP == 71);
    r = prime.useSupportSkill(2);                           // Vital Surge
    CHECK(r.used && r.amount == 30 && prime.currentHP == 101);

    r = prime.useAttackSkill(0, gre, 96);                   // miss
    CHECK(r.used && !r.hit && prime.skills[0]->getUseCount() == 8);
    CHECK(!prime.useAttackSkill(2, gre, 1).used);           // support slot isn't an attack
    CHECK(!prime.useSupportSkill(0).used);                  // attack slot isn't support

    // healing is capped at max HP
    prime.currentHP = prime.maxHP - 5;
    CHECK(prime.useSupportSkill(2).amount == 5);

    // Do Nothing
    prime.currentHP = 50;
    double def0 = prime.DEF;
    prime.Nothing();
    CHECK(prime.currentHP == 66 && prime.DEF == def0 * 2);
    CHECK(prime.skills[0]->getUseCount() == 9);
    CHECK(prime.skills[1]->getUseCount() == 12);
    prime.Nothing();                                        // doesn't stack
    CHECK(prime.DEF == def0 * 2);
    prime.endTurn();
    CHECK(prime.DEF == def0);

    // copies are independent
    Doromon copy = prime;
    copy.skills[0]->consume();
    CHECK(copy.skills[0]->getUseCount() == prime.skills[0]->getUseCount() - 1);

    CHECK(priorityOf(ActionType::Gacha) > priorityOf(ActionType::Support));
    CHECK(priorityOf(ActionType::Support) > priorityOf(ActionType::Attack));
    CHECK(priorityOf(ActionType::Attack) > priorityOf(ActionType::Nothing));

    std::cout << "All " << checks << " checks passed\n";
}
