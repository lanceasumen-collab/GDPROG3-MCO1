#include "GameApp.h"
#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <windows.h>
#include "json.hpp"
#include <GL/gl.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using json = nlohmann::json;

// -----------------------------------------------------------------------
// Palette used across the UI
// -----------------------------------------------------------------------
static const ImVec4 kLabelPlayer = ImVec4(0.35f, 0.62f, 0.95f, 1.0f);
static const ImVec4 kLabelEnemy  = ImVec4(0.95f, 0.60f, 0.35f, 1.0f);
static const ImVec4 kAttackType  = ImVec4(0.90f, 0.45f, 0.45f, 1.0f);
static const ImVec4 kSupportType = ImVec4(0.30f, 0.72f, 0.65f, 1.0f);
static const ImVec4 kGold        = ImVec4(0.95f, 0.80f, 0.35f, 1.0f);
static const ImVec4 kLogInfo     = ImVec4(0.72f, 0.75f, 0.80f, 1.0f);
static const ImVec4 kLogDamage   = ImVec4(0.93f, 0.55f, 0.55f, 1.0f);
static const ImVec4 kLogHeal     = ImVec4(0.45f, 0.85f, 0.55f, 1.0f);
static const ImVec4 kLogCounter  = ImVec4(0.95f, 0.70f, 0.30f, 1.0f);
static const ImVec4 kLogFaint    = ImVec4(0.95f, 0.35f, 0.35f, 1.0f);
static const ImVec4 kLogTurn     = ImVec4(0.95f, 0.80f, 0.35f, 1.0f);

// -----------------------------------------------------------------------
// Filesystem / helpers
// -----------------------------------------------------------------------
// The JSON data files live next to the executable, so double-clicking the
// exe always finds them regardless of the working directory.
static std::string executableDir() {
    char path[MAX_PATH];
    DWORD len = GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string full(path, len);
    size_t pos = full.find_last_of("\\/");
    return pos == std::string::npos ? std::string(".") : full.substr(0, pos);
}

static std::string dataPath(const std::string& file) {
    return executableDir() + "\\" + file;
}

static bool fileExists(const char* path) {
    std::ifstream f(path);
    return f.good();
}

static std::string num(int value) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", value);
    return buf;
}

// -----------------------------------------------------------------------
// Theme + fonts
// -----------------------------------------------------------------------
static void applyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding     = ImVec2(12, 12);
    style.FramePadding      = ImVec2(8, 4);
    style.ItemSpacing       = ImVec2(8, 6);
    style.WindowRounding    = 4.0f;
    style.ChildRounding     = 3.0f;
    style.FrameRounding     = 3.0f;
    style.PopupRounding     = 3.0f;
    style.GrabRounding      = 3.0f;
    style.ScrollbarRounding = 3.0f;
    style.WindowBorderSize  = 1.0f;
    style.ChildBorderSize   = 1.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text]                  = ImVec4(0.85f, 0.87f, 0.90f, 1.00f);
    c[ImGuiCol_TextDisabled]          = ImVec4(0.48f, 0.52f, 0.58f, 1.00f);
    c[ImGuiCol_WindowBg]              = ImVec4(0.05f, 0.06f, 0.08f, 1.00f);
    c[ImGuiCol_ChildBg]               = ImVec4(0.08f, 0.10f, 0.13f, 1.00f);
    c[ImGuiCol_PopupBg]               = ImVec4(0.08f, 0.10f, 0.13f, 0.98f);
    c[ImGuiCol_Border]                = ImVec4(0.18f, 0.24f, 0.33f, 0.60f);
    c[ImGuiCol_FrameBg]               = ImVec4(0.10f, 0.13f, 0.17f, 1.00f);
    c[ImGuiCol_FrameBgHovered]        = ImVec4(0.14f, 0.19f, 0.25f, 1.00f);
    c[ImGuiCol_FrameBgActive]         = ImVec4(0.16f, 0.22f, 0.30f, 1.00f);
    c[ImGuiCol_TitleBg]               = ImVec4(0.14f, 0.25f, 0.40f, 1.00f);
    c[ImGuiCol_TitleBgActive]         = ImVec4(0.17f, 0.30f, 0.48f, 1.00f);
    c[ImGuiCol_MenuBarBg]             = ImVec4(0.10f, 0.13f, 0.17f, 1.00f);
    c[ImGuiCol_ScrollbarBg]           = ImVec4(0.05f, 0.06f, 0.08f, 1.00f);
    c[ImGuiCol_ScrollbarGrab]         = ImVec4(0.22f, 0.30f, 0.40f, 1.00f);
    c[ImGuiCol_CheckMark]             = ImVec4(0.45f, 0.65f, 0.90f, 1.00f);
    c[ImGuiCol_SliderGrab]            = ImVec4(0.35f, 0.55f, 0.80f, 1.00f);
    c[ImGuiCol_Button]                = ImVec4(0.23f, 0.42f, 0.66f, 1.00f);
    c[ImGuiCol_ButtonHovered]         = ImVec4(0.28f, 0.49f, 0.76f, 1.00f);
    c[ImGuiCol_ButtonActive]          = ImVec4(0.33f, 0.55f, 0.84f, 1.00f);
    c[ImGuiCol_Header]               = ImVec4(0.16f, 0.29f, 0.45f, 1.00f);
    c[ImGuiCol_HeaderHovered]         = ImVec4(0.20f, 0.36f, 0.56f, 1.00f);
    c[ImGuiCol_HeaderActive]          = ImVec4(0.24f, 0.42f, 0.64f, 1.00f);
    c[ImGuiCol_Separator]             = ImVec4(0.18f, 0.24f, 0.33f, 0.60f);
    c[ImGuiCol_ResizeGrip]            = ImVec4(0.26f, 0.40f, 0.58f, 0.40f);
    c[ImGuiCol_Tab]                  = ImVec4(0.14f, 0.25f, 0.40f, 1.00f);
    c[ImGuiCol_TabHovered]            = ImVec4(0.28f, 0.49f, 0.76f, 1.00f);
    c[ImGuiCol_TabSelected]           = ImVec4(0.23f, 0.42f, 0.66f, 1.00f);
    c[ImGuiCol_TableHeaderBg]         = ImVec4(0.10f, 0.13f, 0.17f, 1.00f);
    c[ImGuiCol_TableBorderStrong]     = ImVec4(0.18f, 0.24f, 0.33f, 0.80f);
    c[ImGuiCol_TableBorderLight]      = ImVec4(0.14f, 0.18f, 0.24f, 0.60f);
    c[ImGuiCol_TableRowBg]            = ImVec4(0.07f, 0.09f, 0.12f, 1.00f);
    c[ImGuiCol_TableRowBgAlt]         = ImVec4(0.09f, 0.11f, 0.14f, 1.00f);
}

// -----------------------------------------------------------------------
// Construction
// -----------------------------------------------------------------------

GameApp::GameApp()
    : fontUI(nullptr), fontMono(nullptr), quit(false),
      screen(Screen::ModeSelect), twoPlayer(false), setupIndex(0),
      selectedSaved(-1), chooser(0), selectedSkill(0), lastLogSize(0) {
    teamName[0] = '\0';
    loadData();
}
static GLuint loadTextureGL(const char* filename) {
    int width = 0, height = 0, channels = 0;
    // Force 4 channels (RGBA) so PNG transparency works automatically
    unsigned char* pixels = stbi_load(filename, &width, &height, &channels, 4);
    if (!pixels) return 0;

    GLuint texID = 0;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    stbi_image_free(pixels);
    return texID;
}


void GameApp::loadTextures() {
    for (const auto& d : roster) {
        // Looks for assets/D01.png, assets/D02.png, etc. next to the .exe
        std::string imgPath = dataPath("assets\\" + d.id + ".png");
        GLuint tex = loadTextureGL(imgPath.c_str());
        if (tex != 0) {
            doroTextures[d.id] = tex;
        }
    }
}

void GameApp::initUi() {
    applyTheme();

    ImGuiIO& io = ImGui::GetIO();
    if (fileExists("C:\\Windows\\Fonts\\segoeui.ttf")) {
        fontUI = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f);
    }
    if (!fontUI) fontUI = io.Fonts->AddFontDefault();

    if (fileExists("C:\\Windows\\Fonts\\consola.ttf")) {
        fontMono = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\consola.ttf", 16.0f);
    }
    if (!fontMono) fontMono = fontUI;

    io.FontDefault = fontUI;
    loadTextures();
}

// -----------------------------------------------------------------------
// Data loading
// -----------------------------------------------------------------------
void GameApp::loadData() {
    roster.clear();

    // Skills first, since Doromons reference them by ID.
    std::map<std::string, Skill> skillMap;
    {
        std::ifstream file(dataPath("skills.json"));
        if (file.is_open()) {
            json data = json::parse(file);
            for (const auto& item : data["skills"]) {
                std::string id   = item["id"].get<std::string>();
                std::string name = item["name"].get<std::string>();
                std::string type = item["type"].get<std::string>();
                int uses         = item["use_count"].get<int>();
                int power        = item.value("power", 0);
                int acc          = item.value("accuracy", 100);
                double mod       = item.value("modifier", 1.0);
                skillMap.emplace(id, Skill(id, name, type, power, acc, mod, uses));
            }
        }
    }

    {
        std::ifstream file(dataPath("doros.json"));
        if (file.is_open()) {
            json data = json::parse(file);
            for (const auto& item : data["doromons"]) {
                Doromon d(item["id"].get<std::string>(),
                          item["name"].get<std::string>(),
                          item["hp"].get<double>(),
                          item["atk"].get<double>(),
                          item["def"].get<double>(),
                          item["spd"].get<double>(),
                          item["int"].get<double>());
                for (const auto& skId : item["skills"]) {
                    std::string key = skId.get<std::string>();
                    if (skillMap.count(key)) {
                        d.skills.push_back(skillMap.at(key));
                    }
                }
                roster.push_back(std::move(d));
            }
        }
    }

    loadTeams();
}

void GameApp::loadTeams() {
    savedTeams.clear();
    std::ifstream file(dataPath("teams.json"));
    if (!file.is_open()) return;

    json data = json::parse(file);
    if (!data.contains("teams")) return;
    for (const auto& entry : data["teams"]) {
        SavedTeam team;
        team.name = entry.value("team_name", "Unnamed Team");
        for (const auto& id : entry["doromon_ids"]) {
            team.ids.push_back(id.get<std::string>());
        }
        savedTeams.push_back(team);
    }
}

void GameApp::saveTeams() {
    json data;
    data["teams"] = json::array();
    for (const auto& team : savedTeams) {
        json entry;
        entry["team_name"] = team.name;
        entry["doromon_ids"] = team.ids;
        data["teams"].push_back(entry);
    }
    std::ofstream out(dataPath("teams.json"));
    out << data.dump(4);
}

// -----------------------------------------------------------------------
// Small helpers
// -----------------------------------------------------------------------
int GameApp::findRosterIndex(const std::string& id) const {
    for (size_t i = 0; i < roster.size(); ++i) {
        if (roster[i].id == id) return (int)i;
    }
    return -1;
}

bool GameApp::contains(const std::vector<int>& values, int value) const {
    return std::find(values.begin(), values.end(), value) != values.end();
}

// -----------------------------------------------------------------------
// Main render dispatch
// -----------------------------------------------------------------------
void GameApp::render() {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);

    char title[128];
    switch (screen) {
    case Screen::Battle:
        snprintf(title, sizeof(title), "Doromon G - Battle Arena [Turn %d]", battle ? battle->getTurn() : 1);
        break;
    case Screen::TeamSetup:
        snprintf(title, sizeof(title), "Doromon G - Team Setup");
        break;
    case Screen::Victory:
        snprintf(title, sizeof(title), "Doromon G - Victory");
        break;
    default:
        snprintf(title, sizeof(title), "Doromon G");
        break;
    }

    bool open = true;
    bool visible = ImGui::Begin(title, &open, ImGuiWindowFlags_NoCollapse);
    if (!open) quit = true;

    if (visible) {
        switch (screen) {
        case Screen::ModeSelect: renderModeSelect(); break;
        case Screen::TeamSetup:  renderTeamSetup();  break;
        case Screen::Battle:     renderBattle();     break;
        case Screen::Victory:    renderVictory();    break;
        }
    }
    ImGui::End();
}

// -----------------------------------------------------------------------
// Mode selection
// -----------------------------------------------------------------------
void GameApp::renderModeSelect() {
    const float buttonWidth = 420.0f;
    float centerX = (ImGui::GetWindowSize().x - buttonWidth) * 0.5f;

    ImGui::Dummy(ImVec2(0, 50));
    ImGui::SetCursorPosX(centerX);
    ImGui::TextColored(kGold, "DOROMON G");
    ImGui::SetCursorPosX(centerX);
    ImGui::TextDisabled("Phase 2 - Skills, saved teams and battle arena");
    ImGui::Dummy(ImVec2(0, 24));

    bool dataOk = roster.size() >= 3;
    if (!dataOk) {
        ImGui::SetCursorPosX(centerX);
        ImGui::TextColored(kLogFaint, "Could not load doros.json / skills.json next to the executable.");
        ImGui::Dummy(ImVec2(0, 12));
    }

    ImGui::SetCursorPosX(centerX);
    if (ImGui::Button("Solo (vs. Smart AI)", ImVec2(buttonWidth, 48)) && dataOk) {
        twoPlayer = false;
        startTeamSetup();
    }

    ImGui::SetCursorPosX(centerX);
    if (ImGui::Button("2-Player (Local PvP)", ImVec2(buttonWidth, 48)) && dataOk) {
        twoPlayer = true;
        startTeamSetup();
    }

    ImGui::Dummy(ImVec2(0, 24));
    ImGui::SetCursorPosX(centerX);
    if (ImGui::Button("Exit", ImVec2(buttonWidth, 36))) {
        quit = true;
    }
}

void GameApp::startTeamSetup() {
    setupIndex = 0;
    picked.clear();
    selectedSaved = -1;
    teamName[0] = '\0';
    setupTeams[0].clear();
    setupTeams[1].clear();
    screen = Screen::TeamSetup;
}

// -----------------------------------------------------------------------
// Team setup
// -----------------------------------------------------------------------
void GameApp::renderTeamSetup() {
    ImGui::Text("%s - CHOOSE YOUR TEAM", setupIndex == 0 ? "PLAYER 1" : "PLAYER 2");
    ImGui::Separator();

    // ---- Saved teams (left) ----
    ImGui::BeginChild("##saved", ImVec2(340, 0), ImGuiChildFlags_Borders);
    ImGui::TextColored(kGold, "Saved Teams");
    for (int i = 0; i < (int)savedTeams.size(); ++i) {
        char label[160];
        snprintf(label, sizeof(label), "%s  (%d)", savedTeams[i].name.c_str(), (int)savedTeams[i].ids.size());
        if (ImGui::Selectable(label, selectedSaved == i)) selectedSaved = i;
    }
    if (savedTeams.empty()) ImGui::TextDisabled("No saved teams yet.");

    ImGui::Separator();
    bool canLoad = selectedSaved >= 0 && selectedSaved < (int)savedTeams.size();
    if (!canLoad) ImGui::BeginDisabled();
    if (ImGui::Button("Load Team", ImVec2(150, 0))) {
        picked.clear();
        for (const auto& id : savedTeams[selectedSaved].ids) {
            int idx = findRosterIndex(id);
            if (idx >= 0 && !contains(picked, idx) && (int)picked.size() < 3) picked.push_back(idx);
        }
        snprintf(teamName, sizeof(teamName), "%s", savedTeams[selectedSaved].name.c_str());
    }
    if (!canLoad) ImGui::EndDisabled();
    ImGui::SameLine();
    if (!canLoad) ImGui::BeginDisabled();
    if (ImGui::Button("Delete Team", ImVec2(150, 0))) {
        savedTeams.erase(savedTeams.begin() + selectedSaved);
        selectedSaved = -1;
        saveTeams();
    }
    if (!canLoad) ImGui::EndDisabled();
    ImGui::EndChild();

    ImGui::SameLine();

    // ---- Roster + lineup (right) ----
    ImGui::BeginChild("##roster", ImVec2(0, 0), ImGuiChildFlags_Borders);
    ImGui::TextColored(kGold, "Roster - pick 3");
    for (int i = 0; i < (int)roster.size(); ++i) {
        const Doromon& d = roster[i];
        char label[160];
        snprintf(label, sizeof(label), "%-12s HP %3d | ATK %2d | DEF %2d | SPD %2d | INT %2d##%d",
                 d.name.c_str(), (int)d.maxHP, (int)d.ATK, (int)d.DEF, (int)d.SPD, (int)d.INT, i);
        bool isPicked = contains(picked, i);
        if (ImGui::Selectable(label, isPicked)) {
            if (isPicked) {
                picked.erase(std::remove(picked.begin(), picked.end(), i), picked.end());
            } else if (picked.size() < 3) {
                picked.push_back(i);
            }
        }
    }

    ImGui::Separator();
    ImGui::TextColored(kGold, "Lineup");
    for (int slot = 0; slot < 3; ++slot) {
        if (slot < (int)picked.size()) {
            ImGui::Text("%d. %s", slot + 1, roster[picked[slot]].name.c_str());
        } else {
            ImGui::TextDisabled("%d. (empty)", slot + 1);
        }
    }

    ImGui::Separator();
    ImGui::SetNextItemWidth(260);
    ImGui::InputText("Team name", teamName, sizeof(teamName));

    bool ready = picked.size() == 3;
    if (!ready) ImGui::BeginDisabled();
    if (ImGui::Button("Save Team", ImVec2(150, 0))) {
        SavedTeam team;
        team.name = teamName[0] ? teamName : "Custom Team";
        for (int idx : picked) team.ids.push_back(roster[idx].id);
        savedTeams.push_back(team);
        saveTeams();
    }
    if (!ready) ImGui::EndDisabled();

    ImGui::SameLine();
    if (!ready) ImGui::BeginDisabled();
    const char* confirmLabel = (twoPlayer && setupIndex == 0) ? "Continue" : "Start Battle";
    if (ImGui::Button(confirmLabel, ImVec2(200, 0))) {
        setupTeams[setupIndex] = picked;
        if (twoPlayer && setupIndex == 0) {
            setupIndex = 1;
            picked.clear();
            selectedSaved = -1;
            teamName[0] = '\0';
        } else {
            startBattle();
        }
    }
    if (!ready) ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("Back", ImVec2(120, 0))) {
        screen = Screen::ModeSelect;
    }
    ImGui::EndChild();
}

// -----------------------------------------------------------------------
// Battle
// -----------------------------------------------------------------------
void GameApp::startBattle() {
    player1.reset(new Player(twoPlayer ? "Player 1" : "Player"));
    player2.reset(new Player(twoPlayer ? "Player 2" : "Enemy"));

    for (int idx : setupTeams[0]) player1->addDoromon(roster[idx]);
    if (twoPlayer) {
        for (int idx : setupTeams[1]) player2->addDoromon(roster[idx]);
    } else {
        for (size_t i = roster.size() - 3; i < roster.size(); ++i) {
            player2->addDoromon(roster[i]);
        }
    }

    battle.reset(new BattleManager(*player1, *player2, twoPlayer));
    battle->startBattle();

    chooser = 0;
    selectedSkill = 0;
    pendingP1.reset();
    replacementQueue.clear();
    lastLogSize = 0;
    screen = Screen::Battle;
}

void GameApp::drawDoromonPanel(Player& p, const char* sideLabel, bool playerSide) {
    ImGui::BeginChild(sideLabel, ImVec2(0, 168), ImGuiChildFlags_Borders);

    Doromon* active = p.activeDoromon;

    // 1. Draw the Doromon sprite on the left (if assets/<id>.png exists)
    if (active && doroTextures.count(active->id)) {
        ImGui::Image((ImTextureID)(intptr_t)doroTextures[active->id], ImVec2(128, 128));
        ImGui::SameLine();
    }

    // 2. Group all existing text, HP bar, and reserves to the right of the sprite
    ImGui::BeginGroup();

    ImGui::TextColored(playerSide ? kLabelPlayer : kLabelEnemy, "%s:", sideLabel);
    ImGui::SameLine();
    ImGui::Text("%s", active ? active->name.c_str() : "(none)");

    if (active) {
        float ratio = (float)(active->currentHP / active->maxHP);
        char overlay[64];
        snprintf(overlay, sizeof(overlay), "%d / %d HP", (int)active->currentHP, (int)active->maxHP);
        ImVec4 barColor = playerSide ? ImVec4(0.30f, 0.68f, 0.31f, 1.0f)
                                     : ImVec4(0.91f, 0.64f, 0.24f, 1.0f);
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, barColor);
        ImGui::ProgressBar(ratio, ImVec2(-FLT_MIN, 22), overlay);
        ImGui::PopStyleColor();

        ImGui::Text("ATK: %d | DEF: %d | SPD: %d | INT: %d",
                    (int)active->ATK, (int)active->DEF, (int)active->SPD, (int)active->INT);

        ImGui::TextDisabled("Reserves:");
        ImGui::SameLine();
        bool first = true;
        for (const auto& d : p.doromons) {
            if (&d == active || d.currentHP <= 0) continue;
            if (!first) { ImGui::SameLine(); ImGui::TextDisabled(","); ImGui::SameLine(); }
            ImGui::Text("%s (%d/%d)", d.name.c_str(), (int)d.currentHP, (int)d.maxHP);
            first = false;
        }
        if (first) ImGui::TextDisabled("(none)");
    }

    ImGui::EndGroup();
    ImGui::EndChild();
}

void GameApp::drawSkillTable(Player& p) {
    Doromon* active = p.activeDoromon;
    if (!active) return;
    if (selectedSkill >= (int)active->skills.size()) selectedSkill = 0;

    int skillToUse = -1; // resolved after the table is closed

    ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                            ImGuiTableFlags_BordersOuter | ImGuiTableFlags_SizingStretchProp;
    if (!ImGui::BeginTable("##skills", 5, flags)) return;

    ImGui::TableSetupColumn("Skill Name", ImGuiTableColumnFlags_WidthStretch, 2.0f);
    ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn("Stats", ImGuiTableColumnFlags_WidthStretch, 2.2f);
    ImGui::TableSetupColumn("Uses", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableHeadersRow();

    for (int i = 0; i < (int)active->skills.size(); ++i) {
        Skill& sk = active->skills[i];
        ImGui::TableNextRow();
        if (i == selectedSkill) {
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImVec4(0.16f, 0.29f, 0.45f, 0.55f)));
        }

        ImGui::TableNextColumn();
        if (ImGui::Selectable((sk.name + "##skill" + num(i)).c_str(), i == selectedSkill)) {
            selectedSkill = i;
        }

        ImGui::TableNextColumn();
        ImGui::TextColored(sk.type == "Attack" ? kAttackType : kSupportType, "%s", sk.type.c_str());

        ImGui::TableNextColumn();
        if (sk.type == "Attack") ImGui::Text("Power: %d | Acc: %d%%", sk.power, sk.accuracy);
        else                    ImGui::Text("Modifier: %.1fx", sk.mod);

        ImGui::TableNextColumn();
        ImGui::Text("%d / %d", sk.uses, sk.maxUses);

        ImGui::TableNextColumn();
        // Capture the state before drawing: using the last charge changes
        // canUse() mid-frame, which would unbalance Begin/EndDisabled().
        bool skillDisabled = !sk.canUse();
        if (skillDisabled) ImGui::BeginDisabled();
        bool useClicked = ImGui::Button(("Use##use" + num(i)).c_str(), ImVec2(-FLT_MIN, 0));
        if (skillDisabled) ImGui::EndDisabled();
        if (useClicked) skillToUse = i;
    }
    ImGui::EndTable();

    if (skillToUse >= 0) chooseAction("Skill", skillToUse);
}

void GameApp::drawBattleLog() {
    if (!ImGui::CollapsingHeader("Battle Log", ImGuiTreeNodeFlags_DefaultOpen)) return;

    const std::vector<LogEntry>& entries = battle->getLog();
    bool hasNew = entries.size() != lastLogSize;
    lastLogSize = entries.size();

    ImGui::PushFont(fontMono, 0.0f);
    ImGui::BeginChild("##log", ImVec2(0, 0), ImGuiChildFlags_Borders);
    for (const auto& entry : entries) {
        ImVec4 color = kLogInfo;
        switch (entry.type) {
        case LogType::TurnHeader: color = kLogTurn;    break;
        case LogType::Damage:     color = kLogDamage;  break;
        case LogType::Heal:       color = kLogHeal;    break;
        case LogType::Counter:    color = kLogCounter; break;
        case LogType::Faint:      color = kLogFaint;   break;
        case LogType::Info:       color = kLogInfo;    break;
        }
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        ImGui::TextWrapped("%s", entry.text.c_str());
        ImGui::PopStyleColor();
    }
    if (hasNew) ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();
    ImGui::PopFont();
}

void GameApp::renderBattle() {
    Player& p1 = battle->getPlayer();
    Player& p2 = battle->getEnemy();

    // ---- Top panels ----
    if (ImGui::BeginTable("##panels", 2, ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableNextColumn();
        drawDoromonPanel(p1, "PLAYER", true);
        ImGui::TableNextColumn();
        drawDoromonPanel(p2, "ENEMY", false);
        ImGui::EndTable();
    }

    // ---- Faint replacement takes over the actions area ----
    if (!replacementQueue.empty()) {
        int idx = replacementQueue.front();
        Player& p = (idx == 0) ? *player1 : *player2;
        ImGui::TextColored(kLogCounter, "%s: choose your next Doromon!", p.name.c_str());

        std::vector<int> alive = p.aliveIndices();
        for (int i : alive) {
            const Doromon& d = p.doromons[i];
            char label[160];
            snprintf(label, sizeof(label), "%s (%d/%d HP)##rep%d",
                     d.name.c_str(), (int)d.currentHP, (int)d.maxHP, i);
            if (ImGui::Button(label, ImVec2(220, 0))) {
                p.setActive(i);
                replacementQueue.erase(replacementQueue.begin());
                if (replacementQueue.empty()) battle->nextTurn();
            }
            ImGui::SameLine();
        }
        ImGui::NewLine();
        drawBattleLog();
        return;
    }

    // ---- Actions ----
    if (ImGui::CollapsingHeader("Actions", ImGuiTreeNodeFlags_DefaultOpen)) {
        float w = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2.0f) / 3.0f;
        Player& current = (chooser == 0) ? *player1 : *player2;

        bool hasSkills = current.activeDoromon && current.activeDoromon->hasUsableSkill();
        if (!hasSkills) ImGui::BeginDisabled();
        bool useSkillClicked = ImGui::Button("Use skill", ImVec2(w, 0));
        if (!hasSkills) ImGui::EndDisabled();
        if (useSkillClicked) {
            chooseAction("Skill", selectedSkill);
        }

        ImGui::SameLine();
        if (ImGui::Button("Gacha", ImVec2(w, 0))) {
            chooseAction("Gacha", -1);
        }

        ImGui::SameLine();
        if (ImGui::Button("Do Nothing", ImVec2(w, 0))) {
            chooseAction("Nothing", -1);
        }
    }

    // ---- Skills of whoever is choosing ----
    Player& current = (chooser == 0) ? *player1 : *player2;
    if (twoPlayer && chooser == 1) {
        ImGui::TextColored(kGold, "Player 1 has chosen. Player 2: pick your action for %s.",
                           current.activeDoromon ? current.activeDoromon->name.c_str() : "-");
    }
    drawSkillTable(current);

    // ---- Battle log ----
    drawBattleLog();
}

// -----------------------------------------------------------------------
// Action handling
// -----------------------------------------------------------------------
void GameApp::chooseAction(const char* kind, int skillIndex) {
    Player* who = (chooser == 0) ? player1.get() : player2.get();
    Doromon* active = who->activeDoromon;
    if (!active) return;

    TurnAction* action = nullptr;
    if (strcmp(kind, "Gacha") == 0) {
        action = new TurnAction("Gacha", "High", "Nothing", active);
    } else if (strcmp(kind, "Nothing") == 0) {
        action = new TurnAction("Nothing", "Low", "Attack", active);
    } else {
        if (skillIndex < 0 || skillIndex >= (int)active->skills.size()) return;
        Skill* sk = &active->skills[skillIndex];
        if (!sk->canUse()) return;
        if (sk->type == "Support") action = new TurnAction("Support", "High", "None", active, sk);
        else                       action = new TurnAction("Attack", "Mid", "Gacha", active, sk);
    }
    if (!action) return;

    std::unique_ptr<TurnAction> owned(action);

    // In 2-player mode the first chooser's action is held until the second one picks.
    if (twoPlayer && chooser == 0) {
        pendingP1.reset(owned.release());
        chooser = 1;
        selectedSkill = 0;
        return;
    }

    std::unique_ptr<TurnAction> a1, a2;
    if (twoPlayer) {
        a1.reset(pendingP1.release());
        a2.reset(owned.release());
    } else {
        a1.reset(owned.release());
        a2.reset(battle->buildSmartEnemyAction());
    }

    battle->executeActions(a1.get(), a2.get());
    afterTurn();
    selectedSkill = 0;
    chooser = 0;
}

void GameApp::afterTurn() {
    replacementQueue.clear();

    if (battle->checkVictory()) {
        screen = Screen::Victory;
        return;
    }

    if (player1->activeDoromon && player1->activeDoromon->currentHP <= 0 && !player1->isDefeated()) {
        replacementQueue.push_back(0);
    }
    if (twoPlayer) {
        if (player2->activeDoromon && player2->activeDoromon->currentHP <= 0 && !player2->isDefeated()) {
            replacementQueue.push_back(1);
        }
    } else {
        player2->swapIfFainted();
    }

    if (replacementQueue.empty()) battle->nextTurn();
}

// -----------------------------------------------------------------------
// Victory
// -----------------------------------------------------------------------
void GameApp::renderVictory() {
    const char* winner = battle->getEnemy().isDefeated() ? battle->getPlayer().name.c_str()
                                                         : battle->getEnemy().name.c_str();

    ImGui::Dummy(ImVec2(0, 80));
    float width = ImGui::CalcTextSize(winner).x + ImGui::CalcTextSize(" WINS!").x;
    ImGui::SetCursorPosX((ImGui::GetWindowSize().x - width) * 0.5f);
    ImGui::TextColored(kGold, "%s WINS!", winner);

    ImGui::Dummy(ImVec2(0, 30));
    ImGui::SetCursorPosX((ImGui::GetWindowSize().x - 460) * 0.5f);
    if (ImGui::Button("Play Again", ImVec2(220, 44))) {
        resetToModeSelect();
    }
    ImGui::SameLine();
    if (ImGui::Button("Exit", ImVec2(220, 44))) {
        quit = true;
    }
}

void GameApp::resetToModeSelect() {
    screen = Screen::ModeSelect;
    battle.reset();
    player1.reset();
    player2.reset();
    pendingP1.reset();
    replacementQueue.clear();
    chooser = 0;
    selectedSkill = 0;
    setupTeams[0].clear();
    setupTeams[1].clear();
    picked.clear();
    selectedSaved = -1;
    teamName[0] = '\0';
}


