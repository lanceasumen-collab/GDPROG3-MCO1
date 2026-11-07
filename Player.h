#pragma once
#include <vector>
#include <string>
#include "Doromon.h"

class Player {
public:
    std::vector<Doromon> doromons;
    Doromon* activeDoromon;

    Player();
    void Gacha();
    int getAliveCount();
    bool isDefeated();
};
