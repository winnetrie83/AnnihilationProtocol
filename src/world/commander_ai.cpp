#include "commander_ai.hpp"
#include "vision.hpp"
#include <limits>
namespace Battlefield {
namespace {
float dist(Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);}
float angle(Vec a,Vec b){return std::atan2(b.x-a.x,a.y-b.y)*180.f/AnnihilationProtocol::pi;}
Vec center(const Cell& c,int i,int w,int h){return {float(i%w*tile+c.offsetX),float((i/w%h)*tile+c.offsetY)};}
float range(const CombatUnit& u){return isTank(u.type)?unitSpec(u.type).driver.range:unitSpec(u.type).range;}
enum Goal {Explore,Capture,Attack,Investigate,Defend,Return,Repair,CollectSalvage,Mount,OpenLoot,BreakLoot,Dismantle,Escort,Recover,Ambush};
}
bool CommanderAI::Intel::sees(Vec p,float limit)const {
    for (const auto& sensor : sensors) {
        const float radius = std::min(sensor.second,limit);
        if (std::abs(sensor.first.x-p.x)>radius || std::abs(sensor.first.y-p.y)>radius) continue;
        if (dist(sensor.first,p)<=radius) return true;
    }
    return false;
}
void CommanderAI::observe(const World& w,Intel& in,std::uint8_t team,unsigned tick){
    const auto& m=w.mapData();if(in.width==m.width()&&in.height==m.height()&&in.sites.size()==std::size_t(m.width()*m.objectRows())&&tick<in.tick+12&&in.tick)return;
    if(in.width!=m.width()||in.height!=m.height()||in.sites.size()!=std::size_t(m.width()*m.objectRows())){in={};in.width=m.width();in.height=m.height();in.sites.resize(m.width()*m.objectRows());in.explored.resize(m.width()*m.height());}
    in.tick=tick+1;in.sensors.clear();in.knownStructures.clear();in.knownLoot.clear();in.knownBlockers.clear();
    for(auto& u:w.units())if(u.team==team&&u.alive()&&u.present())in.sensors.emplace_back(u.pos,sightRange(u));
    for (int index : w.structureIndices()) {
        const auto* cell = w.structureCell(index);
        if (cell && cell->team==team)
            in.sensors.emplace_back(center(*cell,index,m.width(),m.height()),structureSight);
    }

    // Vereiste 45: 45. useful container class
    // Hergebruik één byte per fysieke tegel binnen deze observatie van dit team.
    // Alle lagen delen hetzelfde middelpunt. Objecten met een verschuiving krijgen
    // hun eigen afstandstest. Er wordt geen zicht uit een vorige observatie hergebruikt.
    const int plane = int(in.explored.size());
    in.centerVisible.resize(plane);
    for (int i=0; i<int(in.sites.size()); ++i) {
        auto& saved = in.sites[i];
        const int physical = i%plane;
        const int x = i%m.width();
        const int y = i/m.width();
        const auto& live = m.at(x,y);
        if (i<plane) {
            in.centerVisible[i] = in.sees({float(x*tile+32),float(y*tile+32)});
            if (in.centerVisible[i]) in.explored[i] = tick+1;
        }
        const bool seen = live.offsetX==32 && live.offsetY==32
            ? in.centerVisible[physical]!=0 : in.sees(m.position(x,y,live));
        saved.current = seen || (isStructure(live.object) && live.team==team);
        if(saved.current){saved={live,tick,true,true};in.explored[physical]=tick+1;}
        else if(saved.known&&isStructure(saved.cell.object)&&saved.cell.team==team){ // ownership lost: no new enemy intel
            saved.cell.object=platformFor(saved.cell.object);saved.cell.team=neutralTeam;saved.cell.structureHealth=0;saved.cell.buildRemaining=0;
        }
        if(saved.known&&isStructure(saved.cell.object))in.knownStructures.push_back(i);
        if(saved.known&&saved.cell.blocks())in.knownBlockers.push_back(i);
        if(saved.known&&saved.cell.configuredLoot())in.knownLoot.push_back(i);
    }
    for(auto& c:in.contacts)c.current=false;
    for(auto& u:w.units()){
        if(u.team==team||!u.alive()||!u.present()||(u.camouflaged||!in.sees(u.pos,10000.f))||w.concealed(u.pos)||(w.inSmoke(u.pos)&&!in.sees(u.pos,65.f)))continue;
        if(u.team==neutralTeam&&!isDefenseTurret(u.type)&&!(isTank(u.type)&&u.unmanned))continue;
        auto it=std::find_if(in.contacts.begin(),in.contacts.end(),[&](auto& c){return c.id==u.id;});
        Contact seen{u.id,u.pos,{},u.type,u.health,tick,true,u.team==neutralTeam,u.unmanned};
        if(it==in.contacts.end())in.contacts.push_back(seen);else{if(tick>it->seen&&tick-it->seen<60){float seconds=(tick-it->seen)/60.f;seen.velocity={(u.pos.x-it->pos.x)/seconds,(u.pos.y-it->pos.y)/seconds};if(dist({},seen.velocity)>360)seen.velocity={};}*it=seen;}
    }
    in.contacts.erase(std::remove_if(in.contacts.begin(),in.contacts.end(),[&](auto& c){return !c.current&&(tick-c.seen>600||in.sees(c.pos,stealthRevealRange));}),in.contacts.end());
}
AIDebug CommanderAI::debug(PlayerId id) const{
    if(id==0||id>maxPlayers||!profiles[id])return {};
    const auto& b=bots[id];
    static const char* names[]={"Explore","Capture","Attack","Investigate","Defend","Resupply / HQ","Repair","Salvage","Mount / Hack","Open loot","Break loot","Dismantle","Escort","Recover","Ambush"};
    return {b.controlled?names[std::clamp(b.kind,0,int(std::size(names))-1)]:"Deploy",b.objective,b.target,b.goal,unsigned(b.path.size()),b.stuck,b.complete};
}
AIOrder CommanderAI::decide(const World& w,PlayerId id,int type,unsigned tick,int difficulty){
    if(id==0||id>maxPlayers||!w.hasPlayer(id))return {};
    registerBot(id,type,difficulty);type=profiles[id];difficulty=difficulties[id];
    AIOrder order;const auto& p=w.playerState(id);auto& b=bots[id];auto& in=teams[p.team];
    if(w.teamEliminated(p.team))return order;
    observe(w,in,p.team,tick);
    const bool armored=type==2,defensive=type==3,engineer=type==6,economic=type==7,aggressive=type==5;
    // Keep at least one player-controlled engineer in an AI team when possible.
    // A map unit cannot capture; count actual deployed players, including crew.
    bool teamHasEngineer=false;
    for(PlayerId other=1;other<=Players::Roster::capacity;++other){
        if(!w.hasPlayer(other))continue;
        const auto& ally=w.playerState(other);
        if(ally.team!=p.team||ally.awaitingDeployment)continue;
        const auto& infantry=w.entity(ally.infantry);
        if(infantry.alive()&&isEngineer(infantry.type)){teamHasEngineer=true;break;}
    }
    const bool canBuyEngineer=w.canAfford(p.team,Players::classCost(Object::ShotgunSoldier));
    const bool missingEngineer=!teamHasEngineer&&w.hasHQ(p.team);
    const bool wantsEngineer=missingEngineer&&canBuyEngineer&&engineerCandidate(w,p.team)==id;
    if(w.needsDeployment(id)){
        if(p.deathRemaining>0||p.respawnRemaining>0||!w.hasHQ(p.team)||tick%30!=id%30)return order;
        b={};Object role=Object::RifleSoldier,vehicle=Object::None;
        if((wantsEngineer||((engineer||economic)&&!missingEngineer))&&canBuyEngineer)role=Object::ShotgunSoldier;
        else if(armored&&!missingEngineer){vehicle=chooseVehicle(w,in,p.team,id,missingEngineer);if(vehicle!=Object::None)role=Object::PistolSoldier;}
        else if(teamHasEngineer&&!economic&&std::any_of(in.contacts.begin(),in.contacts.end(),[](auto& c){return c.current&&!c.neutral&&isTank(c.type);})&&w.canAfford(p.team,Players::classCost(Object::BazookaSoldier)))role=Object::BazookaSoldier;
        if(role==Object::RifleSoldier&&type==1&&teamHasEngineer&&id%2==0&&w.canAfford(p.team,Players::classCost(Object::PhantomSoldier)))role=Object::PhantomSoldier;
        order.deploy=role;order.vehicle=vehicle;return order;
    }
    const auto& u=w.entity(p.controlled());if(!u.alive())return order;
    const bool captureRole=isEngineer(w.entity(p.infantry).type);
    const bool canRepair=!p.vehicle&&isEngineer(u.type)&&p.repairReady();
    if(b.controlled!=u.id){b={};b.controlled=u.id;b.lastPos=u.pos;}
    const bool secondary=u.type==Object::MammothTank&&(p.passenger||u.crew.driverSlot()==Vehicles::TurretSlot::Secondary);
    const float reach=secondary?Vehicles::magRange:range(u);
    const bool low=u.health<unitSpec(u.type).health*.28f;
    const auto& ammo=secondary?u.secondary.ammo:u.usableMainAmmo();
    const bool empty=ammo.empty()&&(u.type!=Object::MammothTank||p.passenger||(u.mainWeaponsEmpty()&&u.secondary.ammo.empty()));
    const bool enemyNear=std::any_of(in.contacts.begin(),in.contacts.end(),[&](const auto& c){return c.current&&!c.neutral&&!c.unmanned&&dist(c.pos,u.pos)<350.f;});
    if(low)b.recovering=true;else if(u.health>=unitSpec(u.type).health*.70f)b.recovering=false;
    const bool needsRecovery=b.recovering;
    bool hqThreat=false;for(const auto& report:w.combatSignals())if(report.distress&&report.headquarters&&report.team==p.team&&tick-report.tick<240)hqThreat=true;
    // Choose the closest friendly HQ, using only own team information.
    Vec hq{};float hqDist=1e9f;int hqSite=-1;
    for(int i:in.knownStructures){auto& s=in.sites[i];if(s.cell.team==p.team&&s.cell.object==Object::MainBuilding){auto pos=center(s.cell,i,in.width,in.height);if(dist(pos,u.pos)<hqDist){hq=pos;hqDist=dist(pos,u.pos);hqSite=i;}}}
    // If a team's electronics reserve has recovered, a free-class bot can
    // return to the HQ and pay the full normal engineer deployment cost.
    if(wantsEngineer&&!captureRole&&!p.vehicle&&w.canRedeploy(id)&&!enemyNear&&tick%30==id%30){
        b={};order.deploy=Object::ShotgunSoldier;return order;
    }
    for(const auto& call:w.teamOrders())if(call.team==p.team&&call.issuer!=id&&call.tick+1>b.lastOrderTick){b.lastOrderTick=call.tick+1;b.nextPlan=0;}
    if(tick>=b.nextPlan||(b.kind==Capture&&!captureRole)||(b.kind==Repair&&!canRepair)){
        b.nextPlan=tick+std::array<unsigned,4>{48,24,16,12}[difficulty];float best=-1e9f;Vec goal=u.pos;int kind=Explore,site=-1;EntityId enemy=0;
        auto offer=[&](float score,Vec pos,int k,int s=-1,EntityId e=0){score-=dist(u.pos,pos)*.055f;if(tick<b.avoidUntil&&dist(pos,b.avoided)<100&&k!=Return)score-=150;if(b.kind==k&&b.objective==s&&b.target==e&&dist(b.goal,pos)<80)score+=12;
            if(k==Defend)for(unsigned j=1;j<bots.size();++j)if(j!=id&&profiles[j]&&w.hasPlayer(j)&&w.playerState(j).team==p.team&&w.entity(w.playerState(j).controlled()).alive()&&bots[j].kind==Defend&&dist(bots[j].goal,pos)<160)score-=50;
            if(k==Capture||k==Mount||k==OpenLoot||k==Dismantle||k==Escort||k==Repair||k==CollectSalvage)
                for(unsigned j=1;j<bots.size();++j)if(j!=id&&profiles[j]&&w.hasPlayer(j)&&w.playerState(j).team==p.team&&w.entity(w.playerState(j).controlled()).alive()&&bots[j].kind==k&&bots[j].objective==s&&bots[j].target==e&&dist(bots[j].goal,pos)<100)score-=difficulty==0?35:100;
            if(k==Attack&&e)for(unsigned j=1;j<bots.size();++j)
                if(j!=id&&profiles[j]&&w.hasPlayer(j)&&w.playerState(j).team==p.team&&bots[j].kind==Attack&&bots[j].target==e&&w.entity(w.playerState(j).controlled()).alive()){
                    const auto& ally=w.entity(w.playerState(j).controlled());
                    score+=p.vehicle&&isTank(ally.type)&&dist(ally.pos,u.pos)<300.f?-2.f:-10.f;
                }
            if(k==Attack&&captureRole&&b.kind==Capture&&dist(b.goal,u.pos)<captureRange&&dist(pos,u.pos)>reach)score-=90;
            if(score>best){best=score;goal=pos;kind=k;site=s;enemy=e;}};
        // Human team orders use only the shared position. Capture and repair are
        // still constrained by actual player roles, visibility and normal rules.
        for(const auto& call:w.teamOrders())if(call.team==p.team&&call.issuer!=id){
            const float age=float(tick-call.tick)*.045f;
            const auto& caller=w.entity(w.playerState(call.issuer).controlled());
            switch(call.type){
            case TeamOrderType::Attack:case TeamOrderType::Spotted:
                if(dist(u.pos,call.pos)>90)offer(192-age,call.pos,Investigate);
                break;
            case TeamOrderType::Defend:case TeamOrderType::Reinforce:
                if(dist(u.pos,call.pos)>100)offer(195-age,call.pos,Defend);
                break;
            case TeamOrderType::Repair:
                if(canRepair&&caller.alive()&&caller.health<unitSpec(caller.type).health&&!isPlayableClass(caller.type))offer(265-age,caller.pos,Repair,-1,caller.id);
                break;
            case TeamOrderType::Capture:
                if(captureRole)for(int site:in.knownStructures){const auto& c=in.sites[site].cell;const auto pos=center(c,site,in.width,in.height);
                    if(isStructurePlatform(c.object)&&c.team!=p.team&&c.buildRemaining<=0&&dist(pos,call.pos)<160)offer(260-age,pos,Capture,site);}
                else if(dist(u.pos,call.pos)>130)offer(155-age,call.pos,Defend);
                break;
            case TeamOrderType::Retreat:
                if(dist(u.pos,call.pos)>125)offer(310-age,call.pos,Defend);
                break;
            default:break;
            }
        }
        // Allied distress is a team radio report, enemy noise is only an approximate nearby sector.
        for(auto& s:w.combatSignals())if(tick-s.tick<420){if(s.distress&&s.team==p.team){
                // On arrival, look for and fight the threat rather than walking into the HQ wall.
                if(dist(u.pos,s.pos)>220.f)offer((s.headquarters?230.f:defensive?170.f:112.f)-(tick-s.tick)*.06f,s.pos,Defend);
            }
            else if(!s.distress&&s.team!=p.team){bool audible=false;for(auto sensor:in.sensors)if(dist(sensor.first,s.pos)<s.radius){audible=true;break;}if(audible)offer(142.f-(tick-s.tick)*.09f,s.pos,Investigate);}}
        for(auto& c:in.contacts){
            if(c.current&&c.unmanned&&isTank(c.type)&&c.health>unitSpec(c.type).health*.3f&&!p.vehicle&&canDriveVehicles(u.type)&&(c.neutral||canHackVehicles(u.type))){offer(captureRole?(c.neutral?105:145):armored?150:115,c.pos,Mount,-1,c.id);continue;}
            if(c.neutral){if(captureRole&&c.current&&isDefenseTurret(c.type)&&(!p.vehicle||!enemyNear))offer(economic?155:105,c.pos,Capture,-1,c.id);continue;}
            if(c.current){float score=150+(aggressive?45:0)-(economic?48:0)+targetPreference(u.type,c.type);if(isTank(c.type)&&!isTank(u.type)&&!isAntiTank(u.type))score-=35;if(c.health<unitSpec(c.type).health*.25f)score+=18;if(c.unmanned)score-=60;
                for(const auto& report:w.combatSignals())if(report.distress&&report.team==p.team&&tick-report.tick<240&&dist(report.pos,c.pos)<480){score+=report.headquarters?95:35;break;}
                offer(score,c.pos,Attack,-1,c.id);}
            else offer(85-(tick-c.seen)*.10f,c.pos,Investigate,-1,c.id);
        }
        for(int i:in.knownStructures){const auto& s=in.sites[i];const auto& c=s.cell;const auto pos=center(c,i,in.width,in.height);
            if(canRepair&&c.team==p.team&&isFunctionalStructure(c.object)&&c.structureHealth>0&&c.structureHealth<structureSpec(c.object).health)
                offer((c.object==Object::MainBuilding?150.f:120.f)+(engineer?30:0)+60.f*(1.f-float(c.structureHealth)/structureSpec(c.object).health),pos,Repair,i);
            if(captureRole&&isStructurePlatform(c.object)&&c.buildRemaining<=0&&c.team!=p.team){if(!p.vehicle||!enemyNear){float score=(economic?140:105)+structurePriority(w,in,p.team,baseStructure(c.object),hqThreat)*.45f;
                if(dist(u.pos,pos)<190&&!enemyNear)score+=65;
                if(p.vehicle)score-=45;
                if(c.capturingTeam==p.team)score+=55+50*c.captureProgress;
                offer(score,pos,Capture,i);}}
            if(isFunctionalStructure(c.object)&&c.team!=p.team&&c.team!=neutralTeam)offer(s.current?(aggressive?145:108)+(c.object==Object::MainBuilding?30:0)+((armored||aggressive)&&(c.object==Object::ElectronicsPlant||c.object==Object::OilRefinery||c.object==Object::MetalProcessingPlant)?22:0)+targetPreference(u.type,c.object):65,pos,s.current?Attack:Investigate,i);
        }
        if(!p.vehicle&&canDriveVehicles(u.type)&&!enemyNear&&!captureRole)for(auto& ally:w.units())if(ally.team==p.team&&ally.alive()&&ally.present()&&isTank(ally.type)&&ally.unmanned&&ally.health>unitSpec(ally.type).health*.3f&&!ally.nextMainAmmo().empty())offer(armored?145:105,ally.pos,Mount,-1,ally.id);
        if(canRepair)for(auto& ally:w.units())if(ally.team==p.team&&ally.alive()&&ally.present()&&!isPlayableClass(ally.type)&&ally.health<unitSpec(ally.type).health*.8f)offer(120+(engineer?30:0)+(ally.criticalDamage()?45:0)+70*(1.f-float(ally.health)/unitSpec(ally.type).health),ally.pos,Repair,-1,ally.id);
        for(auto& drop:w.salvage())if(in.sees(drop.pos))offer((economic?125:80)+std::min(50,drop.amount)+(w.resources(p.team,drop.type)<25?45:0),drop.pos,CollectSalvage);
        if(!enemyNear)for(int i:in.knownLoot){const auto& saved=in.sites[i];const auto& c=saved.cell;if(!saved.current||!c.configuredLoot())continue;
            const auto resource=Economy::ResourceType(c.lootType);
            float score=(economic?120:75)+std::min(40,c.lootAmount)+(w.resources(p.team,resource)<25?55:0);
            const auto pos=center(c,i,in.width,in.height);
            if(!p.vehicle&&c.canOpenLoot())offer(score,pos,OpenLoot,i);
            else if(c.canBreakLoot()&&!c.canExplode&&!empty)offer(score-25,pos,BreakLoot,i);
        }
        if(captureRole&&!p.vehicle&&!enemyNear)for(const auto& ally:w.units())if(ally.team==p.team&&ally.type==Object::SentryGun&&ally.alive()&&ally.nextMainAmmo().empty())offer(economic?155:125,ally.pos,Dismantle,-1,ally.id);
        // Escort an active capture, without using hidden enemy coordinates.
        if(!captureRole&&difficulty>0)for(PlayerId j=1;j<=maxPlayers;++j)if(j!=id&&profiles[j]&&w.hasPlayer(j)&&w.playerState(j).team==p.team&&bots[j].kind==Capture){
            const auto& ally=w.entity(w.playerState(j).controlled());if(ally.alive()&&ally.present())offer((defensive?155:125)+difficulty*6,ally.pos,Escort,-1,ally.id);
        }
        if(needsRecovery&&!empty){const Object support=p.vehicle?Object::VehicleRepairCenter:Object::Hospital;
            for(int i:in.knownStructures){const auto& c=in.sites[i].cell;if(c.team==p.team&&c.object==support&&c.structureHealth>0)offer(285,center(c,i,in.width,in.height),Recover,i);}
            if(p.vehicle)for(PlayerId j=1;j<=maxPlayers;++j)if(j!=id&&w.hasPlayer(j)&&w.playerState(j).team==p.team&&!w.playerState(j).vehicle&&w.playerState(j).repairReady()){
                const auto& ally=w.entity(w.playerState(j).infantry);if(ally.alive()&&isEngineer(ally.type))offer(265,ally.pos,Recover,-1,ally.id);
            }
        }
        if(hqSite>=0){if(wantsEngineer&&!captureRole)offer(500.f,hq,Return,hqSite);if(empty||needsRecovery)offer(empty?420:185,hq,Return,hqSite);if(defensive&&hqDist>480)offer(105,hq,Defend,hqSite);}
        // Explore old/unknown sectors, spread bots using a stable sector preference.
        for(int y=1;y<in.height;y+=4)for(int x=1;x<in.width;x+=4){int i=y*in.width+x;Vec pos{float(x*tile+32),float(y*tile+32)};if(dist(u.pos,pos)<110)continue;float age=in.explored[i]?std::min(70.f,float(tick+1-in.explored[i])*.015f):95.f;offer(age+(isStealth(u.type)?45:0)+(float((i*37+id*71)%31))-(defensive&&hqSite>=0?dist(hq,pos)*.08f:0),pos,Explore,i);}
        if(isStealth(u.type)&&!enemyNear&&!needsRecovery&&!empty&&(tick+id*71)%720<180)offer(150,u.pos,Ambush);
        if(kind!=b.kind||site!=b.objective||enemy!=b.target||dist(goal,b.goal)>48){b.path.clear();b.nextPath=0;b.complete=false;}
        b.goal=goal;b.kind=kind;b.objective=site;b.target=enemy;
        // Build only owned, observed sites; prioritize economy and HQ recovery, no phantom ownership.
        float buildScore=-1;if(tick>=in.nextBuild)for(int i:in.knownStructures){const auto& s=in.sites[i];if(!s.current||!isStructurePlatform(s.cell.object)||s.cell.team!=p.team||s.cell.buildRemaining>0)continue;const auto o=baseStructure(s.cell.object);const auto& spec=structureSpec(o);if(!w.canAfford(p.team,spec.cost))continue;if(missingEngineer){auto reserve=spec.cost;auto ec=Players::classCost(Object::ShotgunSoldier);for(std::size_t k=0;k<reserve.size();++k)reserve[k]+=ec[k];if(!w.canAfford(p.team,reserve))continue;}if(isFunctionalStructure(o)){int pending=0;for(int j:in.knownStructures){const auto& c=in.sites[j].cell;if(c.team==p.team&&baseStructure(c.object)==o&&c.buildRemaining>0)++pending;}if(w.structureStacks(p.team,o)+pending>=spec.maxStacks)continue;}
            float score=structurePriority(w,in,p.team,o,hqThreat);if(score>buildScore){buildScore=score;order.build=i;}}
        if(order.build>=0)in.nextBuild=tick+30;
    }
    if(tick>=b.nextStuck){if(dist(b.lastPos,u.pos)<5&&b.tryingMove)++b.stuck;else b.stuck=0;b.lastPos=u.pos;b.nextStuck=tick+60;if(b.stuck)b.nextPath=0;if(b.stuck>=3&&b.kind!=Return&&b.kind!=Recover){b.avoided=b.goal;b.avoidUntil=tick+480;b.nextPlan=0;b.stuck=0;}}
    Vec target=b.goal,velocity{};bool attack=false,repair=false;
    if(b.kind==Attack&&b.target){for(auto& c:in.contacts)if(c.id==b.target&&c.current&&!c.neutral){target=c.pos;velocity=c.velocity;attack=true;break;}}
    if(b.kind==Attack&&b.objective>=0){auto& s=in.sites[b.objective];attack=s.current&&isFunctionalStructure(s.cell.object)&&s.cell.team!=p.team&&s.cell.team!=neutralTeam;}
    if((b.kind==Escort||b.kind==Recover)&&b.target){for(const auto& ally:w.units())if(ally.id==b.target&&ally.team==p.team&&ally.alive()&&ally.present()){target=ally.pos;break;}}
    if(b.kind==BreakLoot&&b.objective>=0){const auto& c=in.sites[b.objective];attack=c.current&&c.cell.canBreakLoot()&&!c.cell.canExplode;}
    if(canRepair&&b.kind==Repair&&b.target){for(auto& ally:w.units())if(ally.id==b.target&&ally.team==p.team&&ally.alive()&&ally.present()&&ally.health<unitSpec(ally.type).health){target=ally.pos;repair=true;break;}}
    if(canRepair&&b.kind==Repair&&b.objective>=0){
        const auto* c=w.structureCell(b.objective);
        repair=c&&c->team==p.team&&isFunctionalStructure(c->object)&&c->structureHealth>0&&c->structureHealth<structureSpec(c->object).health;
        if(repair){
            // The beam reaches the facade even when a large HQ's centre is out of range.
            const float edge=Physics::raycast(u.pos,target,w.objectCollider(*c,b.objective%in.width,b.objective/in.width));
            if(edge<1.f)target={u.pos.x+(target.x-u.pos.x)*edge,u.pos.y+(target.y-u.pos.y)*edge};
        }
    }
    const float d=dist(u.pos,target);bool clear=(attack||repair)&&d<=sightRange(u)&&w.clearShot(u.pos,target,b.objective);
    float stop=b.kind==Capture?(p.vehicle?145.f:100.f):b.kind==Mount?45.f:b.kind==Return?240.f:repair?105.f:attack?reach*(aggressive?.55f:.76f):25.f;
    if(attack&&u.type==Object::FlamethrowerTank)stop=reach*.57f;
    if(attack&&u.type==Object::MicrowaveTank)stop=reach*.59f;
    if(b.kind==CollectSalvage)stop=std::max(5.f,u.radius()+7.f);
    if(b.kind==OpenLoot&&b.objective>=0)stop=Physics::anchorExtent(w.objectCollider(in.sites[b.objective].cell,b.objective%in.width,b.objective/in.width))+u.radius()+15.f;
    if(b.kind==Dismantle||b.kind==Mount){
        for(const auto& other:w.units())if(other.id==b.target&&other.alive()&&(other.team==p.team||std::any_of(in.contacts.begin(),in.contacts.end(),[&](const auto& c){return c.id==other.id&&c.current;}))){
            stop=Physics::anchorExtent(w.collider(u))+Physics::anchorExtent(w.collider(other))+15.f;break;
        }
    }
    if(b.kind==Escort)stop=120.f;
    if(b.kind==Recover)stop=b.target?90.f:145.f;
    if(b.kind==Defend)stop=b.objective>=0?180.f:150.f;
    if(b.kind==Capture&&p.vehicle&&!enemyNear&&d<=stop+6&&tick%30==id%30)order.actions.push_back({Action::Interact,u.aim});
    if(!p.vehicle&&tick%15==id%15){
        const auto loot=w.interactionLoot(id);const auto sentry=w.interactionSentry(id);
        if(b.kind==OpenLoot&&loot==b.objective)order.actions.push_back({Action::Interact,u.aim});
        else if(b.kind==Dismantle&&loot<0&&sentry==b.target)order.actions.push_back({Action::Interact,u.aim});
        else if(b.kind==Mount&&loot<0&&!sentry&&w.interactionTank(id)==b.target)order.actions.push_back({Action::Interact,u.aim});
    }
    if(armored&&teamHasEngineer&&!captureRole&&!p.vehicle&&!enemyNear&&hqDist<spawnRadius-20&&b.kind!=Capture&&b.kind!=Mount&&tick%120==id%120&&w.canRedeploy(id)){
        const auto v=chooseVehicle(w,in,p.team,id,false);if(v!=Object::None){order.deploy=Object::PistolSoldier;order.vehicle=v;return order;}
    }
    if(b.kind==Return&&hqDist<spawnRadius-20&&hqSite>=0){
        if(wantsEngineer&&!captureRole&&p.vehicle&&!enemyNear&&tick%30==id%30)
            order.actions.push_back({Action::Interact,u.aim});
        if(empty&&tick%30==id%30)order.actions.push_back({Action::Reload,u.aim});
        if(!empty&&low&&hqDist<250&&w.structureStacks(p.team,Object::Hospital)==0&&!p.vehicle&&tick%60==id%60&&w.canRedeploy(id)){
            if(captureRole){if(canBuyEngineer)order.deploy=Object::ShotgunSoldier;}
            else if(!wantsEngineer)order.deploy=Object::RifleSoldier;
        }
    }
    const bool interacting=b.kind==OpenLoot||b.kind==Dismantle||b.kind==Mount;
    const bool approachBlocked=interacting&&!w.clearShot(u.pos,target,b.objective);
    if((d>stop+3||((attack||repair)&&!clear)||approachBlocked)&&(tick>=b.nextPath||std::abs(b.pathStop-stop)>32)&&(tick+id)%4==0){
        b.path=route(w,in,u,target,stop,tick,b.complete,attack||repair||interacting,b.objective);b.nextPath=tick+std::array<unsigned,4>{120,85,70,55}[difficulty]+(id%5)*7;b.pathStop=stop;
        if(!b.complete&&b.path.empty()&&b.kind!=Return&&b.kind!=Recover){b.avoided=target;b.avoidUntil=tick+300;b.nextPlan=tick+12;}
    }
    while(!b.path.empty()&&dist(u.pos,b.path.front())<(p.vehicle?20.f:9.f))b.path.erase(b.path.begin());
    Vec waypoint=b.path.empty()?target:b.path.front();float move=angle(u.pos,waypoint);bool moving=d>stop+3||((attack||repair)&&!clear)||approachBlocked;
    // Local collision sensing and alternate headings, not remote enemy knowledge.
    if(moving){for(float offset:{0.f,35.f,-35.f,70.f,-70.f,110.f,-110.f,180.f}){auto dir=AnnihilationProtocol::forward(move+offset);Vec next{u.pos.x+dir.x*20,u.pos.y+dir.y*20};if(!p.vehicle&&std::any_of(w.fireZones().begin(),w.fireZones().end(),[&](const FireZone& f){return f.team!=p.team&&in.sees(f.pos)&&dist(next,f.pos)<27.f;}))continue;if(!w.blockedUnit(u,next,p.vehicle?move+offset:u.aim)){move+=offset;break;}}}
    // Predict from observed motion, not from a hidden unit's current state.
    Vec aimTarget=target;if(attack&&clear&&difficulty>0){float travel=std::min(.8f,d/std::max(1.f,unitSpec(u.type).shotSpeed));Vec predicted{target.x+velocity.x*travel,target.y+velocity.y*travel};if(w.clearShot(u.pos,predicted,b.objective))aimTarget=predicted;}
    float aim=move;
    const Vec origin=p.vehicle?Vehicles::turretPosition(u.pos,u.heading,u.size,tankTypeFor(u.type),secondary?Vehicles::TurretSlot::Secondary:Vehicles::TurretSlot::Main):u.pos;
    if(attack||repair)aim=p.vehicle?angle(origin,aimTarget):infantryAim(u,aimTarget);
    if(attack&&b.kind!=BreakLoot&&clear&&d<reach*.48f&&!aggressive&&!moving&&u.type!=Object::FlamethrowerTank){move=angle(target,u.pos);moving=true;}
    else if(attack&&b.kind!=BreakLoot&&clear&&!p.vehicle&&!moving&&d<reach*.8f&&((tick/90+id)%3==0)){move=aim+((tick/180+id)%2?90.f:-90.f);moving=true;}
    b.tryingMove=moving;
    if(p.vehicle&&!p.passenger){float turn=std::remainder(move-u.heading,360.f);order.input.turn=moving?std::clamp(turn/22.f,-1.f,1.f):0;order.input.throttle=moving&&std::abs(turn)<40?1.f:0.f;if(b.stuck>=2&&tick%120<22)order.input.throttle=-.65f;}
    else if(!p.vehicle&&moving){float delta=std::remainder(move-aim,360.f)*AnnihilationProtocol::pi/180.f;order.input.throttle=std::cos(delta);order.input.turn=std::sin(delta);}
    order.input.aim=std::remainder(aim,360.f);order.input.aimChanged=true;
    if(!attack)b.engaging=false;
    else if(!b.engaging||b.lastEnemy!=b.target||b.lastSite!=b.objective){b.engaging=true;b.lastEnemy=b.target;b.lastSite=b.objective;b.nextFire=tick+std::array<unsigned,4>{28,10,5,0}[difficulty];}
    if(attack&&clear&&d<reach*.94f&&!ammo.empty()&&w.clearShot(origin,aimTarget,b.objective)){
        order.input.fire=tick>=b.nextFire&&(!p.vehicle||std::abs(std::remainder(aim-(secondary?u.secondary.aim:u.aim),360.f))<7.f);
        if(u.type==Object::MicrowaveTank){if(u.microwave.overheated||u.microwave.heat>=.73f)b.cooling=true;else if(u.microwave.heat<=.23f)b.cooling=false;if(b.cooling)order.input.fire=false;}
        if(!p.vehicle&&p.grenades&&isAssault(u.type)&&d>110.f&&d<200.f&&tick%120==id%120)order.actions.push_back({Action::Grenade,aim});
        if(!p.vehicle&&p.sentry&&isAssault(u.type)&&d<220&&tick%60==id%60)order.actions.push_back({Action::Sentry,aim});}
    if(u.type==Object::MammothTank&&attack&&!p.passenger&&!u.crew.passenger()&&tick%30==id%30){
        const bool closeInfantry=d<Vehicles::magRange*.9f&&b.target&&std::any_of(in.contacts.begin(),in.contacts.end(),[&](const auto& c){return c.id==b.target&&!isTank(c.type);});
        const bool preferSecondary=(closeInfantry||u.mainWeaponsEmpty())&&!u.secondary.ammo.empty();
        if(preferSecondary!=secondary){order.actions.push_back({preferSecondary?Action::SecondaryTurret:Action::MainTurret,aim});order.input.fire=false;}
    }
    // A capturing Engineer can defend the capture circle without leaving it.
    if(!p.vehicle&&captureRole&&b.kind==Capture&&d<=stop+3&&!ammo.empty()){
        for(const auto& c:in.contacts)if(c.current&&!c.neutral&&!c.unmanned&&dist(c.pos,u.pos)<reach*.9f&&w.clearShot(u.pos,c.pos)){
            order.input.aim=infantryAim(u,c.pos);order.input.fire=true;break;
        }
    }
    if(!p.vehicle&&isEngineer(u.type)){
        if(p.repairSelected!=repair)order.actions.push_back({repair?Action::SecondaryTurret:Action::MainTurret,aim});
        if(repair&&clear&&d<Players::repairRange){order.input.fire=true;b.stuck=0;}
        if(!repair&&p.mines&&tick%180==id%180&&(defensive||hqThreat)&&enemyNear&&hqDist<450&&!std::any_of(w.mines().begin(),w.mines().end(),[&](const Mine& m){return m.active&&m.team==p.team&&dist(m.pos,u.pos)<70;})&&std::any_of(in.contacts.begin(),in.contacts.end(),[&](const auto& c){return c.current&&!c.neutral&&isTank(c.type)&&dist(c.pos,u.pos)<350;}))order.actions.push_back({Action::Mine,aim});
    }
    if(!attack&&!repair&&ammo.loaded()<ammo.capacity()/2&&ammo.remaining()&&tick%60==id%60)order.actions.push_back({Action::Reload,0});
    if(!p.vehicle&&moving&&!order.input.fire&&d>100.f&&u.stamina>30.f&&!u.sprintExhausted&&difficulty>0)order.input.sprint=true;
    return order;
}
}


