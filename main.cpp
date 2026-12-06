/*  main.cpp  —  Doromon G  Phase 2
 *  GDPROG3 | Asumen, Pelobello, Amador
 *
 *  Entry point: loads skills and Doromons from JSON, sets up teams,
 *  and runs the battle loop until one side loses.
 */

 //g++ -Wall *.cpp -o main.exe

#include <iostream>
#include <fstream>
#include <map>
#include <vector>
#include "json.hpp"
#include "Player.h"
#include "BattleManager.h"

using namespace std;
using json = nlohmann::json;

/*
 * Purpose: Reads skill definitions from a JSON file and returns a map
 *          keyed by skill ID (e.g., "SK01") so Doromons can look up
 *          their assigned skills by ID.
 */
map<string, Skill> loadSkills(const string& filename) {
    map<string, Skill> skillMap;
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Could not open " << filename << "\n";
        return skillMap;
    }

    json data = json::parse(file);
    for (const auto& item : data["skills"]) {
        string id   = item["id"].get<string>();
        string name = item["name"].get<string>();
        string type = item["type"].get<string>();
        int uses    = item["use_count"].get<int>();

        // Attack skills provide power/accuracy; Support skills provide modifier
        int power   = item.value("power", 0);
        int acc     = item.value("accuracy", 100);
        double mod  = item.value("modifier", 1.0);

        skillMap.emplace(id, Skill(id, name, type, power, acc, mod, uses));
    }
    return skillMap;
}

/*
 * Purpose: Reads the full Doromon roster from a JSON file, constructs each
 *          Doromon with its base stats, and attaches its Skill objects by
 *          resolving each skill ID through the loaded skillMap.
 */
vector<Doromon> loadDoromons(const string& filename, const map<string, Skill>& skillMap) {
    vector<Doromon> roster;
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Could not open " << filename << "\n";
        return roster;
    }

    json data = json::parse(file);
    for (const auto& item : data["doromons"]) {
        string id    = item["id"].get<string>();
        string name  = item["name"].get<string>();
        double hp    = item["hp"].get<double>();
        double atk   = item["atk"].get<double>();
        double def   = item["def"].get<double>();
        double spd   = item["spd"].get<double>();
        double intel = item["int"].get<double>();

        Doromon d(id, name, hp, atk, def, spd, intel);

        // Resolve each skill ID from the JSON array into an actual Skill object
        for (const auto& skId : item["skills"]) {
            string key = skId.get<string>();
            if (skillMap.count(key)) {
                d.skills.push_back(skillMap.at(key));
            } else {
                cerr << "Warning: Skill ID " << key << " not found for " << name << "\n";
            }
        }

        roster.push_back(move(d));
    }
    return roster;
}

const Doromon* findDoromonById(const vector<Doromon>& roster, const string& id) {
    for (const auto& d : roster) {
        if (d.id == id) return &d;
    }
    return nullptr;
}

// Purpose: Appends the player's current 3-Doromon team as a named preset in teams.json.
void saveTeam(const string& filename, const string& teamName, const vector<Doromon>& team) {
    json data;

    // 1. Load existing teams.json if it already exists so we don't overwrite old presets
    ifstream inFile(filename);
    if (inFile.is_open()) {
        data = json::parse(inFile);
        inFile.close();
    } else {
        data["teams"] = json::array();
    }

    // 2. Build the new team JSON object
    json newEntry;
    newEntry["team_name"] = teamName;
    newEntry["doromon_ids"] = json::array();
    for (const auto& d : team) {
        newEntry["doromon_ids"].push_back(d.id);
    }

    // 3. Append to the "teams" array and write back to file
    data["teams"].push_back(newEntry);

    ofstream outFile(filename);
    outFile << data.dump(4);
    cout << "Saved team \"" << teamName << "\" to " << filename << "!\n";
}

// Purpose: Displays saved presets from teams.json, lets the user pick one,
//          and populates the Player's party from the loaded roster.
bool loadTeam(const string& filename, const vector<Doromon>& roster, Player& player) {
    ifstream inFile(filename);
    if (!inFile.is_open()) {
        cout << "No saved teams file found (" << filename << ").\n";
        return false;
    }

    json data = json::parse(inFile);
    if (!data.contains("teams") || data["teams"].empty()) {
        cout << "No saved teams inside " << filename << ".\n";
        return false;
    }

    // List available saved teams
    cout << "\n--- Saved Teams ---\n";
    for (size_t i = 0; i < data["teams"].size(); ++i) {
        cout << (i + 1) << ". " << data["teams"][i]["team_name"].get<string>() << " [";
        auto ids = data["teams"][i]["doromon_ids"];
        for (size_t j = 0; j < ids.size(); ++j) {
            cout << ids[j].get<string>() << (j + 1 < ids.size() ? ", " : "");
        }
        cout << "]\n";
    }

    int choice = 0;
    cout << "Select a team (1-" << data["teams"].size() << "): ";
    cin >> choice;
    if (choice < 1 || choice > (int)data["teams"].size()) {
        cout << "Invalid choice.\n";
        return false;
    }

    // Clear player's current team and add the chosen Doromons
    player.clearTeam();
    for (const auto& idVal : data["teams"][choice - 1]["doromon_ids"]) {
        const Doromon* found = findDoromonById(roster, idVal.get<string>());
        if (found != nullptr) {
            player.addDoromon(*found);
        }
    }

    return !player.doromons.empty();
}

void deleteTeam(const string& filename) {
    ifstream inFile(filename);
    if (!inFile.is_open()) {
        cout << "No saved teams file found (" << filename << ").\n";
        return;
    }

    json data = json::parse(inFile);
    inFile.close();

    if (!data.contains("teams") || data["teams"].empty()) {
        cout << "No saved teams to delete.\n";
        return;
    }

    cout << "\n--- Delete a Saved Team ---\n";
    for (size_t i = 0; i < data["teams"].size(); ++i) {
        cout << (i + 1) << ". " << data["teams"][i]["team_name"].get<string>() << " [";
        auto ids = data["teams"][i]["doromon_ids"];
        for (size_t j = 0; j < ids.size(); ++j) {
            cout << ids[j].get<string>() << (j + 1 < ids.size() ? ", " : "");
        }
        cout << "]\n";
    }
    cout << "0. Cancel\n";

    int choice = 0;
    cout << "Select a team to delete (0-" << data["teams"].size() << "): ";
    cin >> choice;

    if (choice == 0) {
        cout << "Deletion cancelled.\n";
        return;
    }
    if (choice < 1 || choice > (int)data["teams"].size()) {
        cout << "Invalid choice.\n";
        return;
    }

    string deletedName = data["teams"][choice - 1]["team_name"].get<string>();
    data["teams"].erase(data["teams"].begin() + (choice - 1));

    ofstream outFile(filename);
    outFile << data.dump(4);
    cout << "Deleted team \"" << deletedName << "\" from " << filename << ".\n";
}

// Purpose: Displays the full Doromon roster so the user can pick 3 unique Doromons for a new team.
void buildCustomTeam(const vector<Doromon>& roster, Player& player) {
    player.clearTeam();
    cout << "\n--- Available Doromons ---\n";
    for (size_t i = 0; i < roster.size(); ++i) {
        cout << (i + 1) << ". ";
        roster[i].displayStatus();
        cout << "\n";
    }

    while (player.doromons.size() < 3) {
        int pick = 0;
        cout << "Pick Doromon #" << (player.doromons.size() + 1)
             << " (1-" << roster.size() << "): ";
        cin >> pick;

        if (pick < 1 || pick > (int)roster.size()) {
            cout << "Invalid selection. Try again.\n";
            continue;
        }

        // Prevent duplicate Doromons in the same team
        bool alreadyPicked = false;
        for (const auto& existing : player.doromons) {
            if (existing.id == roster[pick - 1].id) {
                alreadyPicked = true;
                break;
            }
        }
        if (alreadyPicked) {
            cout << roster[pick - 1].name << " is already in your team! Pick a different Doromon.\n";
            continue;
        }

        player.addDoromon(roster[pick - 1]);
        cout << "Added " << roster[pick - 1].name << "!\n";
    }

    char saveChoice;
    cout << "Save this team to teams.json? (y/n): ";
    cin >> saveChoice;
    if (saveChoice == 'y' || saveChoice == 'Y') {
        cin.ignore(); // Clear leftover newline before getline
        string teamName;
        cout << "Enter a name for this team: ";
        getline(cin, teamName);
        if (teamName.empty()) teamName = "Custom Team";
        saveTeam("teams.json", teamName, player.doromons);
    }
}

// Purpose: Runs the pre-battle team setup menu (Load, Build, or Delete) for a given Player.
void setupPlayerTeam(const vector<Doromon>& roster, Player& p) {
    bool teamReady = false;
    while (!teamReady) {
        int menuChoice = 0;
        cout << "\n=== " << p.name << " TEAM SETUP ===\n"
             << "1. Load Saved Team\n"
             << "2. Build New Team\n"
             << "3. Delete Saved Team\n"
             << "Choice: ";
        cin >> menuChoice;

        if (menuChoice == 1) {
            teamReady = loadTeam("teams.json", roster, p);
        } else if (menuChoice == 2) {
            buildCustomTeam(roster, p);
            teamReady = true;
        } else if (menuChoice == 3) {
            deleteTeam("teams.json");
        } else {
            cout << "Invalid choice.\n";
        }
    }
}


// Purpose: Entry point that loads JSON game data, prompts for Solo or 2-Player
//          mode, initializes both teams, and runs the turn-based battle loop.
int main() {
    auto skillMap = loadSkills("skills.json");
    auto roster   = loadDoromons("doros.json", skillMap);

    if (roster.size() < 3) {
        cerr << "Error: Need at least 3 Doromons in doros.json to play.\n";
        return 1;
    }

    // ---------------------------------------------------------------
    // 1. Game Mode Selection
    // ---------------------------------------------------------------
    int mode = 0;
    while (mode != 1 && mode != 2) {
        cout << "\n=== DOROMON G: SELECT MODE ===\n"
             << "1. Solo (vs. Smart AI)\n"
             << "2. 2-Player (Local PvP)\n"
             << "Choice: ";
        cin >> mode;
    }
    bool twoPlayer = (mode == 2);

    // ---------------------------------------------------------------
    // 2. Team Setup (Player 1 & Player 2 / Enemy)
    // ---------------------------------------------------------------
    Player player1(twoPlayer ? "Player 1" : "Player");
    setupPlayerTeam(roster, player1);

    Player player2(twoPlayer ? "Player 2" : "Enemy");
    if (twoPlayer) {
        setupPlayerTeam(roster, player2);
    } else {
        player2.addDoromon(roster[roster.size() - 3]);
        player2.addDoromon(roster[roster.size() - 2]);
        player2.addDoromon(roster[roster.size() - 1]);
    }

    // ---------------------------------------------------------------
    // 3. Battle Loop
    // ---------------------------------------------------------------
    BattleManager battle(player1, player2, twoPlayer);
    battle.startBattle();

    while (!battle.checkVictory()) {
        battle.runTurn();
    }

    return 0;
}