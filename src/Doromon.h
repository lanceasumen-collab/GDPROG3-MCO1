#pragma once
#include <string>
#include <vector>

// A single battle skill loaded from skills.json.
struct Skill {
    std::string id;
    std::string name;
    std::string type;   // "Attack" or "Support"
    int power;          // Attack skills only
    int accuracy;       // Attack skills only (1-100)
    double mod;         // Support skills only (healing multiplier)
    int uses;           // remaining uses for this battle session
    int maxUses;

    Skill(std::string id, std::string n, std::string t, int pow, int acc, double mod, int uses)
        : id(id), name(n), type(t), power(pow), accuracy(acc), mod(mod), uses(uses), maxUses(uses) {}

    bool canUse() const { return uses > 0; }
};

class Doromon {
public:
    std::string id;
    std::string name;
    double currentHP, maxHP;
    double ATK, DEF, SPD, INT; // INT = Intelligence

    Doromon(std::string id, std::string name, double HP, double ATK, double DEF, double SPD, double INT);

    std::vector<Skill> skills;
    bool hasUsableSkill() const;

    // Combat actions
    void Nothing();   // Recover HP = INT, restore 1 use to all skills, double DEF for 1 turn
    void resetDEF();  // Called at end of turn to remove the DEF double

private:
    bool defDoubled = false; // tracks whether Nothing() was used this turn
    double baseDEF;          // original DEF, restored by resetDEF()
};
