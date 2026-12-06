#pragma once
#include <vector>
#include <string>
#include "Doromon.h"

class Player {
public:
    std::string name;
    std::vector<Doromon> doromons;
    Doromon* activeDoromon;

    explicit Player(std::string name);

    // Swaps the active Doromon with a random alive reserve.
    void Gacha();

    int  getAliveCount() const;
    bool isDefeated() const;
    void swapIfFainted();                 // auto-swap when active faints (AI)
    std::vector<int> aliveIndices() const; // roster indices of alive Doromons
    void setActive(int index);            // pick the next active by roster index
    void addDoromon(const Doromon& d);
    void clearTeam();
};
