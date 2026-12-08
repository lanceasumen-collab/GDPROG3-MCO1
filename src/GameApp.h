#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "BattleManager.h"
#include "Doromon.h"
#include "Player.h"
#include "imgui.h"
#include <GL/gl.h>


// Owns all game state and draws every screen of the application.
class GameApp {
public:
    GameApp();

    void initUi();   // applies the theme and loads fonts (needs an ImGui context)
    void render();   // draws the current screen
    bool shouldQuit() const { return quit; }

private:
    enum class Screen { ModeSelect, TeamSetup, Battle, Victory };

    struct SavedTeam {
        std::string name;
        std::vector<std::string> ids;
    };

    // Static game data
    std::vector<Doromon> roster;
    std::vector<SavedTeam> savedTeams;

    // Shared UI resources
    ImFont* fontUI;
    ImFont* fontMono;
    bool quit;

    // Navigation
    Screen screen;
    bool twoPlayer;

    // Team setup state
    int setupIndex;              // 0 = player 1, 1 = player 2
    std::vector<int> picked;      // roster indices for the team being built
    int selectedSaved;
    char teamName[64];
    std::vector<int> setupTeams[2];

    // Battle state
    std::unique_ptr<Player> player1;
    std::unique_ptr<Player> player2;
    std::unique_ptr<BattleManager> battle;
    int chooser;                 // 0 = P1 chooses, 1 = P2 chooses
    int selectedSkill;
    std::unique_ptr<TurnAction> pendingP1;
    std::vector<int> replacementQueue;
    size_t lastLogSize;

    // Loading/saving
    void loadData();
    void loadTeams();
    void saveTeams();

    // Screens
    void renderModeSelect();
    void renderTeamSetup();
    void renderBattle();
    void renderVictory();

    // Battle helpers
    void drawDoromonPanel(Player& p, const char* sideLabel, bool playerSide);
    void drawSkillTable(Player& p);
    void drawBattleLog();
    void chooseAction(const char* kind, int skillIndex);
    void afterTurn();
    void startBattle();
    void startTeamSetup();
    void resetToModeSelect();

    // Small helpers
    int findRosterIndex(const std::string& id) const;
    bool contains(const std::vector<int>& values, int value) const;

    std::map<std::string, GLuint> doroTextures;
    void loadTextures();
};
