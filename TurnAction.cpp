#include "TurnAction.h"
#include "Doromon.h"

TurnAction::TurnAction()
    : actionType("Undefined"), priority("None"),
      counters("None"), actingDoromon(nullptr), chosenSkill(nullptr) {}

TurnAction::TurnAction(std::string actionType, std::string priority,
                       std::string counters, Doromon* actor, Skill* skill)
    : actionType(actionType), priority(priority),
      counters(counters), actingDoromon(actor), chosenSkill(skill) {}

std::string TurnAction::getActionType()    const { return actionType; }
std::string TurnAction::getPriority()      const { return priority; }
std::string TurnAction::getCounters()      const { return counters; }
Doromon*    TurnAction::getActingDoromon() const { return actingDoromon; }
Skill*      TurnAction::getChosenSkill()   const { return chosenSkill; }

void TurnAction::setActionType(const std::string& t)  { actionType = t; }
void TurnAction::setPriority(const std::string& p)     { priority = p; }
void TurnAction::setCounters(const std::string& c)     { counters = c; }
void TurnAction::setActingDoromon(Doromon* d)           { actingDoromon = d; }
void TurnAction::setChosenSkill(Skill* s)               { chosenSkill = s; }
