#pragma once
#include <iostream>
#include <string>
#include <vector>

// Forward declare to avoid circular include
struct Skill;

class Doromon {
public:
    std::string id;
    std::string name;
    double currentHP, maxHP;
    double ATK, DEF, SPD, INT; // INT = Intelligence

    // FIX: Original constructor had INT before SPD in the member list,
    // but the initializer list passed them in a different order causing -Wreorder.
    // Member declaration order now matches the initializer list order.
    Doromon(std::string id, std::string name, double HP, double ATK, double DEF, double SPD, double INT);

    // Combat actions
    void Attack(Doromon& target);   // Deals damage: max(1, 35 * ATK / target.DEF)
    void Nothing();                  // Recovers HP equal to INT; doubles DEF for 1 turn
    void resetDEF();                 // Called at end of turn to remove the DEF double

    // Display
    void displayStatus() const;

    // Skills
    std::vector<Skill> skills;
    bool hasUsableSkill() const;

private:
    bool defDoubled = false;         // tracks whether Nothing() was used this turn
    double baseDEF;                  // stores original DEF so resetDEF() can restore it
};

// Simple skill structure — Attack or Support
struct Skill {
    std::string id;
    std::string name;
    std::string type;   // "Attack" or "Support"
    int power;
    int accuracy;       // 1-100
    double mod;         // multiplier for support skills
    int uses;
    int maxUses;

    Skill(std:: string id, std::string n, std::string t, int pow, int acc, double mod, int uses)
        :id(id), name(n), type(t), power(pow), accuracy(acc), mod(mod), uses(uses), maxUses(uses) {}

    bool canUse() const { return uses > 0; }
};
