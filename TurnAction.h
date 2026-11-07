#ifndef TURNACTION_H
#define TURNACTION_H

#include <string>

// Aggregation dependency required by multiplicities; forward declared to avoid circular include.
class Doromon;

class TurnAction {
private:
    std::string actionType;
    std::string priority;
    std::string counters;
    Doromon* actingDoromon; // Aggregate relationship managed via pointer to satisfy multiplicity (1).

public:
    TurnAction();

    std::string getActionType();
    std::string getPriority();
    std::string getCounters();
    Doromon* getActingDoromon();
};

#endif // TURNACTION_H