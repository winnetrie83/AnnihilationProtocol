#include "building_menu.hpp"
#include "world_renderer.hpp"
namespace UI {
// Vereiste 56: 56. meaningful usage of a GUI
// De speler bestelt eenheden of plaatst gebouwen via dezelfde UI-skin; World valideert de actie.
bool drawProductionMenu(Battlefield::World& world,const Skin& skin,const GameLayout& layout,const Settings::GameSettings& settings,std::string& notice,float& noticeTime){
    using namespace Battlefield;
    const int idx=world.nearbyProducer(1);
    if(idx>=0){
        const int x=idx%world.mapData().width(), y=idx/world.mapData().width();
        const auto& c=world.at(x,y);const bool factory=c.object==Object::VehiclePlant;
        const Object types[]={factory?Object::LightTank:Object::CombatRobot,factory?Object::MediumTank:Object::HeavyRobot,Object::HeavyTank,Object::MammothTank};
        const float w=std::min(400.f,layout.field.width-20),h=factory?296.f:232.f;
        Rectangle panel{layout.field.x+10,layout.field.y+10,w,h};skin.panel(panel);
        UI::Skin::label(objectCatalog[int(c.object)].name,{panel.x+12,panel.y+8,w-90,26},20);
        if(skin.button("Close",{panel.x+w-72,panel.y+8,60,25})){return false;}
        float yy=panel.y+42;
        for(int i=0;i<(factory?4:2);++i){
            const auto cost=World::productionCost(types[i]);
            std::string label=std::string(objectCatalog[int(types[i])].name)+" | "+Economy::costLabel(cost);
            if(skin.button(label.c_str(),{panel.x+12,yy,w-24,29},c.building.stage(c.object)<2&&world.canAfford(world.team(),cost))){notice=world.orderUnit(1,types[i]);noticeTime=2.5f;}
            yy+=32;
        }
        int count=0;const ProductionOrder* first=nullptr;
        for(const auto& o:world.production())if(o.x==x&&o.y==y){if(!first)first=&o;++count;}
        UI::Skin::label(TextFormat("Queue: %d / 4",count),{panel.x+12,yy+4,w-24,21},17);
        if(c.building.stage(c.object)>=2)UI::Skin::label("Production paused - repair building",{panel.x+12,yy+26,w-24,21},14,GOLD);
        else if(first)UI::Skin::label(first->remaining>0?TextFormat("%s: %.1f s",objectCatalog[int(first->type)].name,first->remaining):"Waiting for clear exit",{panel.x+12,yy+26,w-24,21},14);
        if(skin.button("Cancel last (refund)",{panel.x+12,yy+54,w-24,29},count>0)){notice=world.cancelOrder(1);noticeTime=2.5f;}
        UI::Skin::label((settings.label(Settings::Action::Production)+" / Esc: close").c_str(),{panel.x+12,panel.y+h-25,w-24,18},13);
    }else return false;
    return true;
}
bool drawConstructionMenu(Battlefield::World& world,const Rendering::GameAssets& assets,const Skin& skin,const GameLayout& layout,Camera2D camera,Battlefield::Object& buildType,int& buildRotation,std::string& notice,float& noticeTime){
    const auto mouse=GetMousePosition();const bool inside=layout.contains(mouse);
    using namespace Battlefield;
    const float w=std::min(355.f,layout.field.width-20),h=205.f;
    Rectangle panel{layout.field.x+10,layout.field.y+10,w,h};
    // Preview and click-to-place share exactly the same snapped position and validator.
    if(inside&&!CheckCollisionPointRec(mouse,panel)){
        const auto point=GetScreenToWorld2D(mouse,camera);
        const int x=int(std::floor(point.x/tile)),y=int(std::floor(point.y/tile));
        const char* error=world.constructionError(1,buildType,x,y,buildRotation);
        Cell ghost;ghost.object=buildType;ghost.team=world.team();ghost.rotation=buildRotation;
        const float px=x*tile+tile/2.f,py=y*tile+tile/2.f;
        BeginScissorMode(int(layout.field.x),int(layout.field.y),int(layout.field.width),int(layout.field.height));
        BeginMode2D(camera);
        Rendering::drawObject(ghost,assets,px,py,Fade(error?RED:WHITE,.55f));
        const auto half=ghost.objectHalfExtents();
        DrawRectangleLinesEx({px-half.x,py-half.y,2*half.x,2*half.y},2,error?RED:LIME);
        EndMode2D();
        if(error)UI::Skin::label(error,{layout.field.x+10,layout.field.y+layout.field.height-25,layout.field.width-20,20},14,GOLD,true);
        EndScissorMode();
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){notice=world.construct(1,buildType,x,y,buildRotation);noticeTime=2.5f;}
    }
    skin.panel(panel);
    UI::Skin::label("ENGINEER - CONSTRUCTION",{panel.x+12,panel.y+8,w-90,26},17);
    if(skin.button("Close",{panel.x+w-72,panel.y+8,60,25})){return false;}
    float yy=panel.y+40;
    for(Object type:{Object::VehiclePlant,Object::AndroidBarracks,Object::RadarStation}){
        const auto cost=World::constructionCost(type);
        const std::string label=std::string(type==buildType?"> ":"")+objectCatalog[int(type)].name+" | "+Economy::costLabel(cost);
        if(skin.button(label.c_str(),{panel.x+12,yy,w-24,29}))buildType=type;
        yy+=32;
    }
    if(skin.button(TextFormat("Rotate: %d degrees",buildRotation*90),{panel.x+12,yy,w-24,27}))buildRotation=(buildRotation+1)%4;
    UI::Skin::label("Click free ground | Build time 12 s",{panel.x+12,yy+31,w-24,19},13);
    return true;
}
}
