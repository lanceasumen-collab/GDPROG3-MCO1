#include "Player.h"
#include <random>
using namespace std;

Player::Player(string name) : name(name), activeDoromon(nullptr) {}

void Player::Gacha() {
    vector<Doromon*> available;
    for (auto& d : doromons) {
        // Exclude the currently active Doromon so we always get a real swap.
        if (d.currentHP > 0 && &d != activeDoromon) {
            available.push_back(&d);
        }
    }
    if (!available.empty()) {
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> dis(0, (int)available.size() - 1);
        activeDoromon = available[dis(gen)];
    }
    // If no reserve is available, activeDoromon stays the same (Gacha fails silently).
}

int Player::getAliveCount() const {
    int count = 0;
    for (const auto& d : doromons)
        if (d.currentHP > 0) count++;
    return count;
}

bool Player::isDefeated() const {
    return getAliveCount() == 0;
}

void Player::swapIfFainted() {
    if (activeDoromon && activeDoromon->currentHP <= 0) {
        for (auto& d : doromons) {
            if (d.currentHP > 0) {
                activeDoromon = &d;
                return;
            }
        }
        activeDoromon = nullptr;
    }
}

vector<int> Player::aliveIndices() const {
    vector<int> indices;
    for (size_t i = 0; i < doromons.size(); ++i) {
        if (doromons[i].currentHP > 0) indices.push_back((int)i);
    }
    return indices;
}

void Player::setActive(int index) {
    if (index >= 0 && index < (int)doromons.size() && doromons[index].currentHP > 0) {
        activeDoromon = &doromons[index];
    }
}

void Player::addDoromon(const Doromon& d) {
    if (doromons.size() >= 3) return;
    doromons.push_back(d);
    activeDoromon = &doromons[0];
}

void Player::clearTeam() {
    doromons.clear();
    activeDoromon = nullptr;
}
