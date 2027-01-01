#include "ui_text.hpp"
#include "map_paths.hpp"
#include "map_editor.hpp"
#include "menus.hpp"
#include <algorithm>
#include <exception>
namespace MapEditor {
using namespace Battlefield;
void Editor::openBrowser() {
    browserNames=(creator?MapFile(customMapDirectory().parent_path()/"objects"):files).list();
    browserPage=0; browserOpen=true; cancelTool(); editingName=false;editingSearch=false;
    confirmLoad=false; pendingMap.clear();
}
void Editor::loadChosen(const std::string& chosen) {
    auto loaded=(creator?MapFile(customMapDirectory().parent_path()/"objects"):files).load(chosen);
    if(creator)loaded.prepareCreator();else loaded.migratePlacedTerrain();
    finishBarrierStroke();
    map=std::move(loaded);hiddenLayers.clear();lockedLayers.clear();autoLayer=!creator;
    activeLayer=creator?std::min(1,int(map.creatorLayers().size())-1):0; name=chosen; cancelTool(); editorZoom=1; pan={}; playtestPlayer=1;
    undoStack.clear(); redoStack.clear(); dirty=false; confirmLoad=false;
    message="Loaded: "+name+".json";
}
void Editor::browser() {
    int w=GetScreenWidth(), h=GetScreenHeight();
    float left=w/2.f-180;
    UI::drawText(creator?"SAVED OBJECTS":"SAVED MAPS",int(left),24,26,RAYWHITE);
    int count=std::max(1,(h-180)/38);
    int last=std::max(0,(int(browserNames.size())-1)/count);
    browserPage=std::clamp(browserPage,0,last);
    if (browserNames.empty()) UI::drawText("No saved maps yet",int(left),70,20,LIGHTGRAY);
    for (int i=0;i<count && browserPage*count+i<int(browserNames.size());++i) {
        const auto& chosen=browserNames[browserPage*count+i];
        if (skin.button(chosen.c_str(),{left,65.f+i*38,360,34})) {
            if (dirty && (!confirmLoad || pendingMap!=chosen)) {
                pendingMap=chosen; confirmLoad=true; message="Click same map again to discard unsaved changes";
            } else {
                try { loadChosen(chosen); browserOpen=false; }
                catch (const std::exception& e) { message=e.what(); }
            }
        }
    }
    if (skin.button("<",{left,float(h-100),65,30},browserPage>0)) --browserPage;
    if (skin.button(">",{left+295,float(h-100),65,30},browserPage<last)) ++browserPage;
    if (skin.button("Back",{left+110,float(h-100),140,30}) || IsKeyPressed(KEY_ESCAPE)) { browserOpen=false; confirmLoad=false; }
    UI::drawText(message.c_str(),20,h-45,15,LIGHTGRAY);
}
}

