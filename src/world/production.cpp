#include "world.hpp"
#include <cmath>
#include <limits>
#include <algorithm>
namespace Battlefield {
namespace {
Vec center(const Cell& c,int x,int y){return {float(x*tile+c.offsetX),float(y*tile+c.offsetY)};}
bool producer(Object o){return o==Object::VehiclePlant||o==Object::AndroidBarracks;}
bool makes(Object b,Object u){return b==Object::VehiclePlant?isTank(u):b==Object::AndroidBarracks&&(u==Object::CombatRobot||u==Object::HeavyRobot);}
float duration(Object u){return isTank(u)?5.f+3.f*(int(u)-int(Object::LightTank)):u==Object::HeavyRobot?7.f:4.f;}
}
Economy::ResourceCost World::productionCost(Object u){
    switch(u){
    case Object::LightTank:return {60,15,0,10};
    case Object::MediumTank:return {100,25,5,15};
    case Object::HeavyTank:return {150,40,10,20};
    case Object::MammothTank:return {220,60,20,30};
    case Object::CombatRobot:return {45,5,10,0};
    case Object::HeavyRobot:return {80,15,20,0};
    default:return {-1,0,0,0};
    }
}
int World::nearbyProducer(PlayerId id)const{
    if(!players.contains(id))return -1;
    const auto& p=players.at(id);const auto& u=active(p);
    if(p.vehicle||p.awaitingDeployment||!u.alive())return -1;
    float best=65;int result=-1;
    for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){
        const auto& c=map.at(x,y);if(!producer(c.object)||c.team!=p.team||c.building.health<=0||c.building.constructionRemaining>0)continue;
        auto pos=center(c,x,y),h=c.objectHalfExtents();
        float gap=std::hypot(std::max(0.f,std::abs(u.pos.x-pos.x)-h.x),std::max(0.f,std::abs(u.pos.y-pos.y)-h.y));
        if(gap<best){best=gap;result=y*map.width()+x;}
    }return result;
}
// Vereiste 29: 29. useful member function
// Valideert gebouw, team, wachtrij en grondstoffen voordat een bestelling wordt toegevoegd.
const char* World::orderUnit(PlayerId id,Object type){
    const int idx=nearbyProducer(id);if(idx<0)return "Approach a friendly operational factory on foot";
    const int x=idx%map.width(),y=idx/map.width();const auto& c=map.at(x,y);
    if(c.building.stage(c.object)>=2)return "Production paused - repair building";
    if(!makes(c.object,type))return "Unit not available here";
    int count=0;for(const auto& o:orders)if(o.x==x&&o.y==y)++count;
    if(count>=4||orders.size()>=256)return "Production queue full";
    if(!teamResources[c.team].spend(productionCost(type)))return "Not enough resources";
    orders.push_back({x,y,type,c.team,duration(type)});return "Production queued";
}
const char* World::cancelOrder(PlayerId id){
    int idx=nearbyProducer(id);if(idx<0)return "No operational factory nearby";
    for(auto it=orders.end();it!=orders.begin();){--it;if(it->x!=idx%map.width()||it->y!=idx/map.width())continue;
        auto cost=productionCost(it->type);for(std::size_t i=0;i<cost.size();++i)teamResources[it->team].add(Economy::ResourceType(i),cost[i]);
        orders.erase(it);return "Order cancelled - refunded";
    }return "Queue empty";
}
void World::stepProduction(float dt){
    // One active job per building; different factories can work in parallel.
    std::vector<bool> busy(std::size_t(map.width()*map.height()),false);
    for(auto it=orders.begin();it!=orders.end();){
        auto c=map.at(it->x,it->y);if(c.team!=it->team||!makes(c.object,it->type)||c.building.health<=0){it=orders.erase(it);continue;}
        auto idx=std::size_t(it->y*map.width()+it->x);
        if(busy[idx]||c.building.constructionRemaining>0||c.building.stage(c.object)>=2){++it;continue;}busy[idx]=true;
        it->remaining=std::max(0.f,it->remaining-dt*efficiency(c.team));
        if(it->remaining>0||c.building.gate<.99f){++it;continue;}
        const auto p=center(c,it->x,it->y);const float angle=90.f*c.rotation+180.f;auto d=AnnihilationProtocol::forward(angle);
        CombatUnit u{it->type,p,c.team,angle,angle,0,1,unitSpec(it->type).health,true,isTank(it->type)};
        const float reach=c.objectSize().y*.5f+Physics::anchorExtent(collider(u))+8;
        u.pos={p.x+d.x*reach,p.y+d.y*reach};
        if(blockedUnit(u,u.pos,angle)||registry.all().size()>=2048){++it;continue;}
        addUnit(u);it=orders.erase(it);
    }
    incomeTime+=dt;if(incomeTime<5.f)return;incomeTime-=5.f;
    for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){const auto& c=map.at(x,y);
        if(c.object==Object::ResourceNode&&c.building.nodeOwner>=0){auto& stock=teamResources[c.building.nodeOwner];stock.add(Economy::ResourceType::Credits,10);stock.add(Economy::ResourceType::Metal,4);stock.add(Economy::ResourceType::Electronics,2);stock.add(Economy::ResourceType::Fuel,3);}
        if(c.object==Object::CommandCenter&&c.building.health>0&&c.building.constructionRemaining<=0){auto& stock=teamResources[c.team];
            const Economy::ResourceCost income{5,2,1,1};
            for(std::size_t i=0;i<income.size();++i){auto& carry=incomeRemainder[c.team][i];carry+=income[i]*efficiency(c.team);int amount=int(carry);carry-=amount;stock.add(Economy::ResourceType(i),amount);}}
    }
}
float World::efficiency(unsigned team)const{return map.teamEfficiency(team);}
bool World::siteInRange(PlayerId id,int index)const{
    if(!players.contains(id)||index<0||index>=map.width()*map.height())return false;
    const auto& p=players.at(id);const auto& u=active(p);const int x=index%map.width(),y=index/map.width();const auto& c=map.at(x,y);
    if(p.vehicle||p.awaitingDeployment||!u.alive()||!c.buildSite||!isBuilding(c.object)||c.team!=p.team||c.building.health>0)return false;
    auto pos=center(c,x,y),h=c.objectHalfExtents();return std::hypot(std::max(0.f,std::abs(u.pos.x-pos.x)-h.x),std::max(0.f,std::abs(u.pos.y-pos.y)-h.y))<=80.f;
}
int World::constructionSiteAt(PlayerId id,Vec point)const{
    for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){const auto& c=map.at(x,y);if(!c.buildSite)continue;
        auto pos=center(c,x,y),h=c.objectHalfExtents();if(std::abs(point.x-pos.x)<=h.x&&std::abs(point.y-pos.y)<=h.y&&siteInRange(id,y*map.width()+x))return y*map.width()+x;
    }return -1;
}
Economy::ResourceCost World::constructionCost(Object type){
    switch(type){
    case Object::VehiclePlant:return {160,50,15,0};
    case Object::AndroidBarracks:return {100,30,10,0};
    case Object::RadarStation:return {120,25,30,0};
    case Object::CommandCenter:return {150,35,15,0};
    case Object::PowerPlant:return {75,15,5,0};
    case Object::Helipad:return {120,30,10,0};
    case Object::RepairFacility:return {100,20,10,0};
    case Object::Hospital:return {80,15,10,0};
    default:return {-1,0,0,0};
    }
}
const char* World::constructionError(PlayerId id,Object type,int x,int y,int rotation)const{
    if(!players.contains(id)||!isBuilding(type)||rotation<0||rotation>3)return "Invalid construction";
    if(x<0||y<0||x>=map.width()||y>=map.height())return "Outside map";
    const auto& c=map.at(x,y);
    if(!siteInRange(id,y*map.width()+x)||c.object!=type||c.rotation!=rotation)return "Select a nearby friendly dedicated site";
    if(unitBlocked(Physics::rectangle(center(c,x,y),c.objectHalfExtents())))return "Move units out of the footprint";
    if(!canAfford(c.team,constructionCost(type)))return "Not enough construction resources";
    return nullptr;
}
const char* World::construct(PlayerId id,Object type,int x,int y,int rotation){
    if(const char* error=constructionError(id,type,x,y,rotation))return error;
    auto c=map.at(x,y);c.building=Building{};c.building.health=1;c.building.constructionRemaining=Building::constructionSeconds;c.solid=true;
    if(!teamResources[c.team].spend(constructionCost(type)))return "Not enough construction resources";
    map.setCell(x,y,c);return "Construction started";
}
void World::stepCapture(float dt){
    // Only resource nodes change ownership. All living infantry can contest them.
    for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){
        auto c=map.at(x,y);if(c.object!=Object::ResourceNode)continue;
        auto p=center(c,x,y);int team=-1;bool contested=false;
        grid.visit(p,85.f,[&](EntityId id){const auto& u=registry.at(id);
            if(!u.present()||!u.alive()||!isPlayableClass(u.type)||std::hypot(u.pos.x-p.x,u.pos.y-p.y)>85.f)return;
            if(team>=0&&team!=u.team)contested=true;
            team=u.team;
        });
        if(team<0||contested||team==c.building.nodeOwner){c.building.capture=0;c.building.capturingTeam=-1;}
        else{if(c.building.capturingTeam!=team){c.building.capture=0;c.building.capturingTeam=team;}
            c.building.capture+=dt/8.f;if(c.building.capture>=1.f){c.building.nodeOwner=team;c.building.capture=0;c.building.capturingTeam=-1;}}
        map.setCell(x,y,c);
    }
}
void World::repair(Players::PlayerState& player,float dt){
    auto& s=soldier(player);auto d=AnnihilationProtocol::forward(s.aim);
    Vec from=s.pos; // Raycast starts at the player, so the muzzle cannot bypass thin walls.
    Vec to{from.x+d.x*160.f,from.y+d.y*160.f};float best=1.f;EntityId target=0;int cell=-1;
    grid.visit(from,320.f,[&](EntityId id){
        const auto& u=registry.at(id);if(u.id==s.id||!u.present()||!u.alive())return;
        float t=Physics::raycast(from,to,collider(u));if(t<best){best=t;target=u.id;cell=-1;}
    });
    for(int y=std::max(0,int(from.y/tile)-objectSearchPadding);y<std::min(map.height(),int(from.y/tile)+objectSearchPadding+1);++y)
        for(int x=std::max(0,int(from.x/tile)-objectSearchPadding);x<std::min(map.width(),int(from.x/tile)+objectSearchPadding+1);++x){
            const auto& c=map.at(x,y);if(!c.blocks())continue;float t=Physics::raycast(from,to,objectCollider(c,x,y));
            if(t<best){best=t;target=0;cell=y*map.width()+x;}}
    bool valid=false;
    if(target){const auto& u=registry.at(target);valid=u.team==player.team&&(isTank(u.type)||u.type>=Object::HeavyRobot)&&u.health<unitSpec(u.type).health;}
    if(cell>=0){const auto& c=map.at(cell%map.width(),cell/map.width());valid=isBuilding(c.object)&&c.team==player.team&&c.building.health>0&&c.building.constructionRemaining<=0&&c.building.health<Building::maxHealth(c.object);}
    valid=valid&&teamResources[player.team].amount(Economy::ResourceType::Metal)>0;
    const float muzzle=std::min(unitSpec(s.type).muzzle*s.size,160.f*best);
    Vec beamStart{from.x+d.x*muzzle,from.y+d.y*muzzle};
    beams.push_back({beamStart,{from.x+(to.x-from.x)*best,from.y+(to.y-from.y)*best},valid,s.id});
    if(player.repairTarget!=target||player.repairCell!=cell){player.repairCredit=0;player.repairTarget=target;player.repairCell=cell;}
    if(!valid){player.repairCredit=0;return;}
    player.repairCredit+=dt*30.f;
    if(player.repairCredit<5.f)return;
    player.repairCredit-=5.f;
    if(!teamResources[player.team].spend({0,1,0,0}))return;
    if(target){auto& u=registry.at(target);u.health=std::min(unitSpec(u.type).health,u.health+5);}
    else{int x=cell%map.width(),y=cell/map.width();auto c=map.at(x,y);c.building.health=std::min(Building::maxHealth(c.object),c.building.health+5);map.setCell(x,y,c);}
}
}
