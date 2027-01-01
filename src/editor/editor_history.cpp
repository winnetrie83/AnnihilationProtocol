#include "map_editor.hpp"
namespace MapEditor {
// Vereiste 45: 45. useful container class
// Twee vectoren bewaren kaartkopieën voor undo en redo; maximaal 30 per richting.
void Editor::pushHistory(std::vector<Battlefield::MapData>& stack,const Battlefield::MapData& value) {
    constexpr std::size_t budget=64u*1024u*1024u;
    std::size_t bytes=value.memoryBytes();
    for(const auto& item:stack)bytes+=item.memoryBytes();
    while(!stack.empty()&&(stack.size()>=30||bytes>budget)){
        bytes-=stack.front().memoryBytes();stack.erase(stack.begin());
    }
    stack.push_back(value);
}
void Editor::remember() {
    pushHistory(undoStack,map);
    redoStack.clear();
}
void Editor::historyInput() {
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){painting=false;tileStroke.reset();}
    if (editingName||editingSearch) return;
    const bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL);
    if (!ctrl) return;
    bool undo=IsKeyPressed(KEY_Z), redo=IsKeyPressed(KEY_Y);
    if (!undo && !redo) return;
    auto& from=undo?undoStack:redoStack;
    auto& to=undo?redoStack:undoStack;
    if (from.empty()) return;
    finishBarrierStroke();
    pushHistory(to,map);
    map=std::move(from.back());
    if(creator){map.prepareCreator();activeLayer=std::clamp(activeLayer,0,int(map.creatorLayers().size())-1);hiddenLayers.clear();lockedLayers.clear();}
    from.pop_back();
    cancelTool(); painting=false; dirty=true;
    message=undo?"Undo":"Redo";
}
}

