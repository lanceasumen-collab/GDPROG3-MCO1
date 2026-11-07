#include "Player.h"
#include <iostream>
#include <algorithm>
#include <random>

using namespace std;

Player::Player() : activeDoromon(nullptr) {}

void Player::Gacha() {
    vector<Doromon*> alive;
    for (auto& d : doromons) {
        if (d.currentHP > 0) {
            alive.push_back(&d);
        }
    }

    if (!alive.empty()) {
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> dis(0, static_cast<int>(alive.size()) - 1);
        activeDoromon = alive[dis(gen)];
    }
}

int Player::getAliveCount() {
    int count = 0;
    for (const auto& d : doromons) {
        if (d.currentHP > 0) {
            count++;
        }
    }
    return count;
}

bool Player::isDefeated() {
    return getAliveCount() == 0;
}
