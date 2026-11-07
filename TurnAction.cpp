#include "TurnAction.h"

// Doromon.h must be included here by other person for implementation logic.

TurnAction::TurnAction() : actionType("Undefined"), priority("None"), counters("None"), actingDoromon(nullptr) {}

std::string TurnAction::getActionType() { return actionType; }
std::string TurnAction::getPriority() { return priority; }
std::string TurnAction::getCounters() { return counters; }
Doromon* TurnAction::getActingDoromon() { return actingDoromon; }