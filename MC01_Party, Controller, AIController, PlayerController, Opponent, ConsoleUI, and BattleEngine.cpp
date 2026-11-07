#include <iostream>
#include <vector>
#include <string>
#include <array>
#include <random>
#include <memory>

// Forward declarations assumed to be included via headers
class Doromon;
class Skill;
enum class Action { GACHA, ATTACK, NOTHING };

// ==========================================
// Party
// ==========================================
class Party {
private:
    std::string name;
    std::vector<Doromon> team;
    int activeIndex;

public:
    Party(std::string pName, std::vector<Doromon> pTeam) 
        : name(pName), team(pTeam), activeIndex(0) {}

    Doromon& getActive() {
        return team[activeIndex];
    }

    void gacha() {
        int newIdx = getRandomReserveIdx();
        if (newIdx != -1) {
            activeIndex = newIdx;
        }
    }

    int getRandomReserveIdx() {
        // Implementation assumes Doromon has isFainted()
        std::vector<int> available;
        for (int i = 0; i < team.size(); ++i) {
            if (i != activeIndex) { // add !team[i].isFainted() check here
                available.push_back(i);
            }
        }
        if (available.empty()) return -1;

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> distrib(0, available.size() - 1);
        return available[distrib(gen)];
    }

    bool isDefeated() {
        // Returns true if all Doromons are fainted
        return false; // Placeholder logic
    }

    void displayStatus() {
        std::cout << "Displaying Party Status for " << name << "\n";
    }
};

// ==========================================
// Controller (Abstract)
// ==========================================
class Controller {
public:
    virtual ~Controller() = default;
    virtual Action chooseAction(Doromon& active) = 0;
    virtual Skill chooseSkill(Doromon& active) = 0;
};

// ==========================================
// AIController
// ==========================================
class AIController : public Controller {
public:
    Action chooseAction(Doromon& active) override {
        return Action::ATTACK;
    }

    Skill chooseSkill(Doromon& active) override {
        return Skill(); // Assumes default constructor exists
    }
};

// ==========================================
// PlayerController
// ==========================================
class PlayerController : public Controller {
public:
    Action chooseAction(Doromon& active) override {
        int choice;
        std::cout << "1. Attack\n2. Gacha\n3. Nothing\n> ";
        std::cin >> choice;
        if (choice == 2) return Action::GACHA;
        if (choice == 3) return Action::NOTHING;
        return Action::ATTACK;
    }

    Skill chooseSkill(Doromon& active) override {
        return Skill(); 
    }
};

// ==========================================
// Opponent
// ==========================================
class Opponent : public Controller {
private:
    std::mt19937 rng;
public:
    Opponent() {
        std::random_device rd;
        rng = std::mt19937(rd());
    }

    Action chooseAction(Doromon& active) override {
        std::uniform_int_distribution<> distrib(0, 2);
        return static_cast<Action>(distrib(rng));
    }

    Skill chooseSkill(Doromon& active) override {
        return Skill();
    }
};

// ==========================================
// ConsoleUI
// ==========================================
class ConsoleUI {
public:
    Party promptTeamSetup() {
        return Party("Player", std::vector<Doromon>());
    }

    Action promptAction(Doromon& active) {
        return Action::ATTACK;
    }

    void promptChooseAction() {
        std::cout << "Choose Action:\n";
    }

    void promptChooseSkill() {
        std::cout << "Choose Skill:\n";
    }

    void displayStatus(Party& p) {
        p.displayStatus();
    }

    void displayBattleLog(const std::vector<std::string>& log) {
        for (const auto& msg : log) {
            std::cout << msg << "\n";
        }
    }

    void displayTurn(int turn) {
        std::cout << "--- TURN " << turn << " ---\n";
    }
};

// ==========================================
// BattleEngine
// ==========================================
class BattleEngine {
private:
    int turn;
    std::vector<std::string> battleLog;
    std::array<std::shared_ptr<Controller>, 2> controllers;
    Party playerParty;
    Party enemyParty;

public:
    BattleEngine(Party player, Party enemy) 
        : turn(1), playerParty(player), enemyParty(enemy) {
        controllers[0] = std::make_shared<PlayerController>();
        controllers[1] = std::make_shared<Opponent>(); 
    }

    void start() {
        while (!checkVictory()) {
            runTurn();
            turn++;
        }
    }

    void runTurn() {
        // 1. Both Controllers choose an Action[cite: 1]
        Action pAct = controllers[0]->chooseAction(playerParty.getActive());
        Action eAct = controllers[1]->chooseAction(enemyParty.getActive());

        // 2-4. Apply counters and execute[cite: 1, 2]
        applyCounter(pAct, eAct);
    }

    void applyCounter(Action mine, Action theirs) {
        logEvent("Counter check applied.");
    }
    
    void applyCounter(Action act, Action act2, Doromon& target) {}
    void applyCounter(Doromon& actor, Doromon& actor2, Doromon& target) {}

    bool checkVictory() {
        return playerParty.isDefeated() || enemyParty.isDefeated();
    }

    void logEvent(std::string msg) {
        battleLog.push_back(msg);
    }

    std::string getWinner() {
        if (playerParty.isDefeated()) return "Enemy";
        if (enemyParty.isDefeated()) return "Player";
        return "None";
    }
};