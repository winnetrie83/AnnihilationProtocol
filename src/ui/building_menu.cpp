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
bool drawConstructionMenu(Battlefield::World& world,const Skin& skin,const GameLayout& layout,int site,std::string& notice,float& noticeTime){
    using namespace Battlefield;
    if(!world.siteInRange(1,site))return false;
    const int x=site%world.mapData().width(),y=site/world.mapData().width();
    const auto& c=world.at(x,y);const auto cost=World::constructionCost(c.object);
    const auto panel=layout.side;skin.panel(panel);
    const float w=panel.width-24, left=panel.x+12, top=panel.y+10;
    Skin::label("CONSTRUCTION SITE",{left,top,w,24},17);
    Skin::label(objectCatalog[int(c.object)].name,{left,top+32,w,24},16);
    const char* names[]={"Credits","Metal","Electronics","Fuel"};
    for(int i=0;i<4;++i)Skin::label(TextFormat("%s: %d",names[i],cost[i]),{left,top+66+i*25,w,22},15);
    Skin::label("Build time: 12 s",{left,top+174,w,25},15);
    const char* error=world.constructionError(1,c.object,x,y,c.rotation);
    if(skin.button("Construct",{left,top+207,w,32},!error)){notice=world.construct(1,c.object,x,y,c.rotation);noticeTime=2.5f;return false;}
    if(error)Skin::label(error,{left,top+243,w,24},12,GOLD);
    if(skin.button("Close",{left,top+275,w,30}))return false;
    return true;
}
}
