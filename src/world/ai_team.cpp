#include "commander_ai.hpp"
namespace Battlefield {
void CommanderAI::registerBot(PlayerId id,int profile,int difficulty){
    if(id==0||id>maxPlayers)return;
    profiles[id]=std::clamp(profile,1,aiTypes);
    difficulties[id]=std::clamp(difficulty,0,aiDifficulties-1);
}
PlayerId CommanderAI::engineerCandidate(const World& w,unsigned team)const{
    PlayerId best=0;int bestScore=-10000;
    for(PlayerId id=1;id<=maxPlayers;++id){
        if(!profiles[id]||!w.hasPlayer(id))continue;
        const auto& p=w.playerState(id);if(p.team!=team)continue;
        // Prefer a bot that can deploy now; reserve only one engineer job per team.
        if(p.awaitingDeployment&&(p.deathRemaining>0||p.respawnRemaining>0))continue;
        const auto& u=w.entity(p.controlled());
        if(!p.awaitingDeployment&&!u.alive())continue;
        int score=(profiles[id]==6?40:profiles[id]==7?30:0)+(p.awaitingDeployment?100:w.canRedeploy(id)?80:0)-(p.vehicle?30:0);
        if(score>bestScore){bestScore=score;best=id;}
    }
    return best;
}
float CommanderAI::structurePriority(const World& w,const Intel& in,unsigned team,Object object,bool underAttack)const{
    const int metal=w.resources(team,Economy::ResourceType::Metal);
    const int electronics=w.resources(team,Economy::ResourceType::Electronics);
    const int oil=w.resources(team,Economy::ResourceType::Fuel);
    int infantry=0,tanks=0,hurtFoot=0,hurtTanks=0,underConstruction=0;
    for(const auto& u:w.units())if(u.team==team&&u.alive()&&u.present()){
        const bool hurt=u.health<unitSpec(u.type).health*.65f;
        if(isTank(u.type)){++tanks;if(hurt)++hurtTanks;}
        else if(isPlayableClass(u.type)){++infantry;if(hurt)++hurtFoot;}
    }
    for(int i:in.knownStructures){const auto& c=in.sites[i].cell;if(c.team==team&&c.buildRemaining>0&&baseStructure(c.object)==object)++underConstruction;}
    const int count=(isFunctionalStructure(object)?w.structureStacks(team,object):0)+underConstruction;
    float score=75;
    switch(object){
    case Object::MainBuilding:score=w.hasHQ(team)?45:300;break;
    case Object::MetalProcessingPlant:score=90+std::clamp(60-metal,0,60)*1.6f;break;
    case Object::ElectronicsPlant:score=95+std::clamp(50-electronics,0,50)*2.5f;break;
    case Object::OilRefinery:score=80+std::clamp(50-oil,0,50)*1.9f+tanks*8;break;
    case Object::VehicleRepairCenter:score=60+tanks*12+hurtTanks*35;break;
    case Object::Hospital:score=60+infantry*7+hurtFoot*30;break;
    case Object::RadarStation:score=count?60:110;break;
    case Object::EnergyPlant:score=90;break;
    default:if(isTurret(object))score=underAttack?220:95;break;
    }
    return score-count*30;
}
Object CommanderAI::chooseVehicle(const World& w,const Intel& in,unsigned team,PlayerId id,bool reserveEngineer)const{
    int armor=0,infantry=0,owned=0,structures=0;
    for(const auto& c:in.contacts)if(c.current&&!c.neutral&&!c.unmanned){if(armoredTarget(c.type)||c.type==Object::CombatRobot)++armor;else ++infantry;}
    for(const auto& u:w.units())if(u.team==team&&u.alive()&&isTank(u.type))++owned;
    for(int i:in.knownStructures){const auto& c=in.sites[i].cell;if(in.sites[i].current&&isFunctionalStructure(c.object)&&c.team!=team&&c.team!=neutralTeam)++structures;}
    Object best=Object::None;float bestScore=-10000;
    for(auto option:Players::vehicles){
        const auto v=option.type;if(v==Object::None)continue;
        auto cost=Players::deploymentCost(Object::PistolSoldier,v);
        if(reserveEngineer){auto ec=Players::classCost(Object::ShotgunSoldier);for(std::size_t i=0;i<cost.size();++i)cost[i]+=ec[i];}
        if(!w.canAfford(team,cost))continue;
        float score=100;
        switch(v){
        case Object::LightTank:score+=owned==0?25:5;break;
        case Object::MediumTank:score+=20;break;
        case Object::HeavyTank:score+=armor*14+structures*12;break;
        case Object::MammothTank:score+=armor*12+infantry*5+structures*10+15;break;
        case Object::FlamethrowerTank:score+=infantry*30-armor*12-structures*5;break;
        case Object::MicrowaveTank:score+=armor*26+infantry*11-structures*8;break;
        default:break;
        }
        // Avoid exhausting a scarce resource for a marginal upgrade.
        for(std::size_t r=0;r<cost.size();++r){
            const auto resource=Economy::ResourceType(r);
            const int left=w.resources(team,resource)-cost[r];
            if(cost[r]>0&&w.incomeRate(team,resource)<.5f)score-=std::max(0,20-left)*.9f;
        }
        for(const auto& u:w.units())if(u.team==team&&u.alive()&&u.type==v)score-=27;
        // Stable variety when several affordable options have comparable utility.
        score+=float((int(v)*17+id*int(v)*3)%19);
        if(score>bestScore){bestScore=score;best=v;}
    }
    return best;
}
}
