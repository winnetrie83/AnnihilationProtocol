#include "world.hpp"
#include "medium_tank.hpp"
#include "heavy_tank.hpp"
#include "light_tank.hpp"
#include "mammoth_tank.hpp"
#include <algorithm>
#include <stdexcept>
#include <cmath>

namespace Battlefield {
namespace {
float distance(Vec a, Vec b) { return std::hypot(a.x-b.x,a.y-b.y); }
}

using Vehicles::MediumTank;
using Vehicles::HeavyTank;
World::World() : map(MapData::training()), originalMap(map), tank(std::make_unique<MediumTank>()) { spawn=map.spawnPosition(); resetBattlefield(); }
void World::loadMap(const MapData& newMap, int playerNumber) {
    Vec newSpawn = newMap.spawnPosition(playerNumber);
    originalMap = newMap;
    spawn = newSpawn;
    resetBattlefield();
}
void World::loadTraining() {
    originalMap = MapData::training();
    spawn = originalMap.spawnPosition();
    resetBattlefield();
}
void World::resetBattlefield() {
    driving=false; sentryAvailable=true; engineerMines=3; crew.reset(); secondary={};
    soldier={Object::RifleSoldier,spawn,playerTeam};
    soldier.health=unitSpec(soldier.type).health;
    soldier.cooldown=0; soldier.stillness=0; soldier.camouflaged=false;
    for (int i=0;i<5;++i) {
        auto type=static_cast<Object>(static_cast<int>(Object::PistolSoldier)+i);
        infantryAmmo[i]=Weapons::Ammunition(unitSpec(type).projectile);
    }
    map=originalMap;
    shots.clear(); activeImpacts.clear(); minesPlaced.clear();
    objectHits.assign(static_cast<std::size_t>(map.width()*map.height()),0);
    fired=destroyed=0;
    spawnUnits();
}

void World::selectTank(TankType type) {
    if (type == TankType::Heavy) tank = std::make_unique<HeavyTank>();
    else if (type == TankType::Light) tank = std::make_unique<Vehicles::LightTank>();
    else if (type == TankType::Mammoth) tank = std::make_unique<Vehicles::MammothTank>();
    else tank = std::make_unique<MediumTank>();
}

bool World::blocked(Vec p, float r) const {
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(r) || r < 0)
        return true;
    if (p.x-r < 0 || p.y-r < 0 || p.x+r >= map.width()*tile || p.y+r >= map.height()*tile)
        return true;
    return blockingObject(p,r) >= 0 || unitBlocked(p,r);
}

int World::blockingObject(Vec p, float r) const {
    for (int y = std::max(0,int((p.y-r)/tile)-2); y <= std::min(map.height()-1,int((p.y+r)/tile)+2); ++y) {
        for (int x = std::max(0,int((p.x-r)/tile)-2); x <= std::min(map.width()-1,int((p.x+r)/tile)+2); ++x) {
            if (!at(x,y).blocks()) continue;
            const Cell& cell=at(x,y);
            const float ox=x*tile+cell.offsetX, oy=y*tile+cell.offsetY;
            const auto half=cell.objectHalfExtents();
            const float cx=std::clamp(p.x,ox-half.x,ox+half.x);
            const float cy=std::clamp(p.y,oy-half.y,oy+half.y);
            if ((p.x-cx)*(p.x-cx)+(p.y-cy)*(p.y-cy) <= r*r) return y*map.width()+x;
        }
    }
    return -1;
}
void World::detonateMine(std::size_t index, Vec position) {
    if (index>=minesPlaced.size() || !minesPlaced[index].active) return;
    minesPlaced[index].active=false;
    activeImpacts.push_back({position,0.f});
}
void World::stepMines(float dt) {
    for (auto& mine : minesPlaced) if (mine.armTime>0) mine.armTime=std::max(0.f,mine.armTime-dt);
    for (std::size_t i=0;i<minesPlaced.size();++i) {
        auto& mine=minesPlaced[i];
        if (!mine.active || mine.armTime>0) continue;
        if (driving && playerHealth()>0 && playerTeam!=mine.team && distance(mine.pos,playerPosition())<=mine.triggerRadius+playerRadius()) {
            tankHealth=std::max(0,tankHealth-85);
            if (!tankHealth) { activeImpacts.push_back({playerPosition(),0.f}); soldier.health=0; crew.reset(); }
            detonateMine(i,mine.pos);
            continue;
        }
        for (auto& unit:combatants) {
            if (!unit.alive() || unit.team==mine.team || !isTank(unit.type)) continue;
            if (distance(mine.pos,unit.pos)>mine.triggerRadius+unit.radius()) continue;
            unit.health=std::max(0,unit.health-85);
            if (!unit.health) { activeImpacts.push_back({unit.pos,0.f}); ++destroyed; }
            detonateMine(i,mine.pos);
            break;
        }
    }
    minesPlaced.erase(std::remove_if(minesPlaced.begin(),minesPlaced.end(),[](const Mine& mine){ return !mine.active; }),minesPlaced.end());
}

void World::step(Input input, float dt, PassengerInput passenger) {
    if (!std::isfinite(dt) || dt <= 0 || !std::isfinite(input.aim) ||
        !std::isfinite(input.turn) || !std::isfinite(input.throttle)) return;
    dt = std::min(dt, 0.05f);
    if (!driving) stepInfantry(input,dt);
    else if (tankHealth>0) stepMounted(input,passenger,dt);
    stepUnits(dt);
    stepMines(dt);
    for (auto& impact : activeImpacts) impact.age += dt;
    activeImpacts.erase(std::remove_if(activeImpacts.begin(),activeImpacts.end(),
        [](const Impact& impact) { return impact.age >= .35f; }),activeImpacts.end());
    for (auto& shot : shots) {
        const auto d = AnnihilationProtocol::forward(shot.heading);
        shot.life -= dt;
        for (int j = 0; j < 5 && shot.life > 0; ++j) {
            shot.pos.x += d.x*shot.speed*dt/5;
            shot.pos.y += d.y*shot.speed*dt/5;
            if (shot.pos.x<0 || shot.pos.y<0 || shot.pos.x>=map.width()*tile || shot.pos.y>=map.height()*tile || blockingObject(shot.pos,3)>=0) {
                const int index = blockingObject(shot.pos,3);
                if (index >= 0) damageObject(index);
                shot.life = 0;
            } else if (hitUnit(shot)) { shot.life=0; break; }
        }
    }
    shots.erase(std::remove_if(shots.begin(),shots.end(),
        [](const Shot& shot) { return shot.life <= 0; }),shots.end());
}
} // namespace Battlefield
