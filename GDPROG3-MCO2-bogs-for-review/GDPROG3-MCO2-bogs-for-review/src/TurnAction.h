#pragma once
#include <string>

class Doromon;
struct Skill;

// FIX: Original had only getters and a default constructor that set everything to
// "Undefined"/"None". There was no way to actually assign an action at runtime.
// Added setters and a full constructor so BattleManager can populate actions.
class TurnAction {
private:
    std::string actionType;    // "Attack", "Gacha", "Nothing"
    std::string priority;      // "High", "Mid", "Low"
    std::string counters;      // what this action counters
    Doromon* actingDoromon;    // non-owning pointer
    Skill*   chosenSkill;      // non-owning; only valid when actionType == "Attack"

public:
    // Default constructor (keeps original behaviour)
    TurnAction();

    // Full constructor used by BattleManager
    TurnAction(std::string actionType, std::string priority,
               std::string counters, Doromon* actor, Skill* skill = nullptr);

    // Getters (unchanged from original)
    std::string getActionType()    const;
    std::string getPriority()      const;
    std::string getCounters()      const;
    Doromon*    getActingDoromon() const;
    Skill*      getChosenSkill()   const;

    // Setters (new — required for BattleManager to build actions)
    void setActionType(const std::string& t);
    void setPriority(const std::string& p);
    void setCounters(const std::string& c);
    void setActingDoromon(Doromon* d);
    void setChosenSkill(Skill* s);
};
