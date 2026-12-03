// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dubbele verwerking van dit headerbestand.
#pragma once
#include "map_file.hpp"
#include "game_assets.hpp"
#include "world.hpp"
#include <optional>
#include "ui_skin.hpp"

namespace MapEditor {
enum class Action { None, Back, Play, Match };
class Editor {
public:
    explicit Editor(const UI::Skin& skin);
    Action draw(const Rendering::GameAssets& assets, Battlefield::World& world);
private:
    const UI::Skin& skin;
    enum class Mode { Select, Terrain, Object, Spawn, Move };
    Mode mode = Mode::Select;
    bool snap = true;
    bool painting = false;
    int brushSize=1;
    std::uint8_t activeTeam=0;
    bool showObjects=true,showUnits=true,showSpawns=true;
    bool layerVisible(const Battlefield::Cell& cell) const {
        return cell.spawn?showSpawns:Battlefield::isCombatUnit(cell.object)?showUnits:showObjects;
    }
    bool browserOpen = false;
    int browserPage = 0;
    std::string pendingMap;
    std::vector<std::string> browserNames;
    std::vector<Battlefield::MapData> undoStack, redoStack;
    void remember();
    void historyInput();
    void browser();
    void openBrowser();
    void loadChosen(const std::string& chosen);
    void beginMove();
    Battlefield::Cell placement(int x, int y, Vector2 mouse, Rectangle area, float scale) const;
    bool footprintClear(int x,int y,const Battlefield::Cell& candidate) const;
    bool canPlace(int x, int y) const;
    void pick(float wx, float wy);
    int paletteTab = 1; // 0 terrain, 1 objects, 2 combat units
    int page = 0, terrainId = 0;
    Battlefield::Cell brush;
    std::optional<Battlefield::Cell> clipboard;
    int selectedX = -1, selectedY = -1;
    bool contextOpen = false;
    Vector2 contextPosition{};
    void palette(const Rendering::GameAssets& assets, int height);
    void objectInput(Rectangle area, float scale, Rectangle viewport);
    void contextMenu();
    void cancelTool();
    void drawSelection(Rectangle area, float scale, const Rendering::GameAssets& assets, Rectangle viewport);
    Battlefield::MapData map;
    Battlefield::MapFile files;
    std::string name = "custom_map";
    std::string message = "Edit the training map or start a new map.";
    bool editingName = false;
    bool dirty = false;
    bool confirmNew = false;
    bool confirmLoad = false;
    bool confirmSave = false;

    void readName(Rectangle field);
    void reset();
    void sizeControls();
    Rectangle mapArea(Rectangle viewport, float& scale);
    float editorZoom = 1;
    Vector2 pan{};
    int playtestPlayer = 1;
};
}
