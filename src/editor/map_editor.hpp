// Vereiste 13: 13. correct protections (for header files)
// #pragma once voorkomt dubbele definities wanneer meerdere include-paden deze header in hetzelfde bronbestand bereiken.
#pragma once
#include "map_file.hpp"
#include "tile_stroke.hpp"
#include "game_assets.hpp"
#include "world.hpp"
#include <optional>
#include <utility>
#include <set>
#include "ui_skin.hpp"

namespace MapEditor {
enum class Action { None, Back, Play, Match };
class Editor {
public:
    explicit Editor(const UI::Skin& skin);
    Action draw(const Rendering::GameAssets& assets, Battlefield::World& world);
private:
    const UI::Skin& skin;
    enum class Mode { Select, Terrain, Object, Move, Prefab, Barrier };
    Mode mode = Mode::Select;
    bool snap = true;
    bool showBarriers=true, barrierStroke=false;
    int barrierSize=16;
    Vector2 previousBarrier{};
    int barrierGroup=0;
    bool barrierErase=false;
    void finishBarrierStroke();
    int gridStep=Battlefield::tile;
    float sidebar=244;
    float inspectorScroll=0, inspectorContent=0;
    using Coord=std::pair<int,int>;
    std::vector<Coord> selection;
    int selectedPrefab=0, editingPrefab=0;
    int activeLayer=0;
    bool autoLayer=true;
    void chooseCreatorLayer(int layer);
    bool creatorLayerEditable() const { return !hiddenLayers.count(activeLayer)&&!lockedLayers.count(activeLayer); }
    std::set<int> hiddenLayers,lockedLayers;
    const Rendering::GameAssets* editorAssets=nullptr;
    bool selectionEditable() const;
    bool transformSelection(int turns,float factor);
    void copySelected();
    void selectPrefab(int id);
    int prefabAt(float wx,float wy) const;
    int selectionStep() const;
    bool terrainSelection=false, dragging=false, marquee=false;
    Vector2 dragStart{}, dragEnd{};
    bool creator=false;
    Battlefield::MapData savedMap, creatorMap{8,8};
    std::vector<Battlefield::MapData> savedUndo,savedRedo,creatorUndo,creatorRedo;
    std::string savedName="custom_map",creatorName="new_object";
    bool savedDirty=false,creatorDirty=false;
    std::vector<std::string> prefabs;
    std::optional<Battlefield::MapData> prefabBrush;
    void switchCreator();
    void refreshPrefabs();
    bool stamp(int x,int y,bool apply,int offsetX=0,int offsetY=0);
    bool prefabBounds(int& x0,int& y0,int& x1,int& y1) const;
    void eraseSelection();
    bool moveSelection(int dx,int dy);
    void properties(Rectangle panel);
    void syncSelection();
    void selectAt(int x,int y,bool toggle);
    void linkSelection(bool unlink);
    int freeGroup() const;

    TileStroke tileStroke;
    bool painting = false;
    void paintTile(int x,int y);
    int overlayRow(int x,int y) const;
    int brushSize=1;
    std::uint8_t activeTeam=0;
    bool showObjects=true,showUnits=true,showSpawns=false;
    bool layerVisible(const Battlefield::Cell& cell) const {
        return !hiddenLayers.count(cell.drawOrder)&&(Battlefield::isMobileUnit(cell.object)?showUnits:showObjects);
    }
    bool layerEditable(const Battlefield::Cell& cell) const {return layerVisible(cell)&&!lockedLayers.count(cell.drawOrder)&&(!creator||cell.drawOrder==activeLayer);}
    bool browserOpen = false;
    int browserPage = 0;
    std::string pendingMap;
    std::vector<std::string> browserNames;
    std::vector<Battlefield::MapData> undoStack, redoStack;
    void remember();
    static void pushHistory(std::vector<Battlefield::MapData>& stack,const Battlefield::MapData& value);
    void historyInput();
    void browser();
    void openBrowser();
    void loadChosen(const std::string& chosen);
    void beginMove();
    Battlefield::Cell placement(int x, int y, Vector2 mouse, Rectangle area, float scale) const;
    bool canPlace(int x, int y) const;
    void pick(float wx, float wy,bool cycle=false);
    int paletteTab = 1; // 0 terrain, 1 props, 2 units, 3 bases
    int page = 0, terrainId = 0, category=0;
    bool editingSearch=false,categoryOpen=false;
    std::string assetSearch;
    std::set<Coord> favorites;
    std::vector<Coord> recent;
    void loadFavorites();
    void saveFavorites() const;
    Battlefield::Cell brush;
    std::optional<Battlefield::Cell> clipboard;
    std::optional<Battlefield::MapData> clipboardPrefab;
    int selectedX = -1, selectedY = -1;
    void palette(const Rendering::GameAssets& assets, int height);
    void objectInput(Rectangle area, float scale, Rectangle viewport);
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

