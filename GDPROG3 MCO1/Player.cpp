#include "Player.h"
#include <iostream>
#include <algorithm>
#include <random>
using namespace std;

Player::Player(string name) : name(name), activeDoromon(nullptr) {}

void Player::Gacha() {
    vector<Doromon*> available;
    for (auto& d : doromons) {
        // FIX: exclude the currently active Doromon so we always get a real swap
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
    // If no reserve is available, activeDoromon stays the same (Gacha fails silently)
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

void Player::displayStatus() const {
    cout << "PLAYER: " << name << "\n";
    cout << "ACTIVE:   ";
    if (activeDoromon) activeDoromon->displayStatus();
    else cout << "(none)";
    cout << "\n";

    bool hasReserve = false;
    for (const auto& d : doromons) {
        if (&d != activeDoromon && d.currentHP > 0) {
            if (!hasReserve) { cout << "RESERVES: "; hasReserve = true; }
            else cout << "          ";
            d.displayStatus();
            cout << "\n";
        }
    }
    if (!hasReserve) cout << "RESERVES: (none)\n";
}

void Player::swapIfFainted() {
    if (activeDoromon && activeDoromon->currentHP <= 0) {
        // Find first alive Doromon
        for (auto& d : doromons) {
            if (d.currentHP > 0) {
                activeDoromon = &d;
                return;
            }
        }
        activeDoromon = nullptr;
    }
}

// Purpose: Prompts a human player to choose an alive reserve Doromon when
//          their active Doromon has fainted. Auto-selects if only 1 remains.
void Player::chooseReplacementIfFainted() {
    if (!activeDoromon || activeDoromon->currentHP > 0) return;

    cout << "\n[FAINTED] " << name << "'s " << activeDoromon->name << " fainted!\n";

    // Collect all alive reserve Doromons
    vector<Doromon*> aliveReserves;
    for (auto& d : doromons) {
        if (d.currentHP > 0) {
            aliveReserves.push_back(&d);
        }
    }

    // No alive Doromons left -> team is defeated
    if (aliveReserves.empty()) {
        activeDoromon = nullptr;
        return;
    }

    // Only 1 alive reserve -> send it out automatically without unnecessary prompt
    if (aliveReserves.size() == 1) {
        activeDoromon = aliveReserves[0];
        cout << name << " sent out " << activeDoromon->name << " (last remaining Doromon)!\n";
        return;
    }

    // 2+ alive reserves -> let the player pick
    cout << "[" << name << "] CHOOSE NEXT DOROMON:\n";
    for (size_t i = 0; i < aliveReserves.size(); ++i) {
        cout << (i + 1) << ". ";
        aliveReserves[i]->displayStatus();
        cout << "\n";
    }
    cout << "> ";

    int choice = 0;
    while (!(cin >> choice) || choice < 1 || choice > (int)aliveReserves.size()) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Invalid choice. Enter 1-" << aliveReserves.size() << ": > ";
    }

    activeDoromon = aliveReserves[choice - 1];
    cout << name << " sent out " << activeDoromon->name << "!\n";
}

void Player::addDoromon(const Doromon &d){
    if(doromons.size() >= 3){
        return;
    }
    doromons.push_back(d);
    activeDoromon = &doromons[0];
}

void Player::clearTeam(){
    doromons.clear();
    activeDoromon = nullptr;
}
