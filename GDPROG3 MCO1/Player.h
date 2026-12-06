#pragma once
#include <vector>
#include <string>
#include "Doromon.h"

class Player {
public:
    std::string name;
    std::vector<Doromon> doromons;
    Doromon* activeDoromon;

    Player(std::string name);

    // FIX: Original Gacha() didn't exclude the current active Doromon,
    // meaning it could "swap" to the same one already fighting.
    void Gacha();

    int  getAliveCount() const;
    bool isDefeated()    const;
    void displayStatus() const;         // shows active + reserves
    void swapIfFainted();               // auto-swap when active faints
    void chooseReplacementIfFainted();
    void addDoromon(const Doromon& d);
    void clearTeam();
};
