#include "commander_ai.hpp"
#include "vision.hpp"
#include <queue>
#include <limits>
namespace Battlefield {
namespace {
float dist(Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);}
float angle(Vec a,Vec b){return std::atan2(b.x-a.x,a.y-b.y)*180.f/AnnihilationProtocol::pi;}
Vec center(const Cell& c,int i,int w,int h){return {float(i%w*tile+c.offsetX),float((i/w%h)*tile+c.offsetY)};}
float range(const CombatUnit& u){return isTank(u.type)?unitSpec(u.type).driver.range:unitSpec(u.type).range;}
constexpr int spacing=32;
enum Goal {Explore,Capture,Attack,Investigate,Defend,Return,Repair,CollectSalvage,Mount};
}
void CommanderAI::observe(const World& w,Intel& in,std::uint8_t team,unsigned tick){
    const auto& m=w.mapData();
    const int slots=m.width()*m.objectRows();
    if(in.width!=m.width()||in.height!=m.height()||int(in.sites.size())!=slots){
        in={};
        in.width=m.width();
        in.height=m.height();
        in.sites.resize(slots);
        in.explored.resize(m.width()*m.height());
    }
    // Bots on the same team share one observation per simulation tick.
    // A unit leaving a doorway must stop being a live target immediately.
    if(in.observed==tick+1)return;
    in.observed=tick+1;
    in.sensors=w.sightObservers(team);
    const auto& sight=w.sight();
    if(tick>=in.nextSurvey){
        // Stationary scenery can be surveyed less often than moving contacts.
        // Each physical tile needs one exploration record, independent of layers.
        in.nextSurvey=tick+13;
        in.knownStructures.clear();
        for(const auto& sensor:in.sensors){
            const int x0=std::max(0,int((sensor.pos.x-sensor.range)/tile));
            const int y0=std::max(0,int((sensor.pos.y-sensor.range)/tile));
            const int x1=std::min(in.width-1,int((sensor.pos.x+sensor.range)/tile));
            const int y1=std::min(in.height-1,int((sensor.pos.y+sensor.range)/tile));
            for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
                auto& explored=in.explored[y*in.width+x];
                const Vec pos{x*tile+tile*.5f,y*tile+tile*.5f};
                if(explored!=tick+1&&dist(sensor.pos,pos)<=sensor.range&&sight.clear(sensor.pos,pos,sensor.site))
                    explored=tick+1;
            }
        }
        for(int i=0;i<slots;++i){
            auto& saved=in.sites[i];
            const auto& live=m.at(i%in.width,i/in.width);
            if(live.object==Object::None&&!saved.known)continue;
            // A site may block the view beyond its own front, but not of itself.
            const bool owned=isStructure(live.object)&&live.team==team;
            const auto seen=[&](const Cell& cell){
                return sight.sees(in.sensors,center(cell,i,in.width,in.height),10000.f,i);
            };
            if(owned||(live.object!=Object::None&&seen(live))){
                saved={live,tick,true,true};
                in.explored[i%in.explored.size()]=tick+1;
            }else if(saved.known){
                saved.current=false;
                // Erasure resets the live offset. Check the last observed position
                // instead of revealing destruction through an adjacent wall.
                if(seen(saved.cell))saved={};
                else if(isStructure(saved.cell.object)&&saved.cell.team==team){
                    saved.cell.object=platformFor(saved.cell.object);
                    saved.cell.team=neutralTeam;
                    saved.cell.structureHealth=0;
                    saved.cell.buildRemaining=0;
                }
            }
            if(saved.known&&isStructure(saved.cell.object))in.knownStructures.push_back(i);
        }
    }
    for(auto& c:in.contacts)c.current=false;
    for(auto& u:w.units()){
        if(u.team==team||!u.alive()||!u.present())continue;
        if(!sight.sees(in.sensors,u.pos,u.camouflaged?stealthRevealRange:10000.f))continue;
        if(u.team==neutralTeam&&!isDefenseTurret(u.type)&&!(isTank(u.type)&&u.unmanned))continue;
        auto it=std::find_if(in.contacts.begin(),in.contacts.end(),[&](auto& c){return c.id==u.id;});
        Contact seen{u.id,u.pos,{},u.type,u.health,tick,true,u.team==neutralTeam,u.unmanned};
        if(it==in.contacts.end())in.contacts.push_back(seen);else{if(tick>it->seen&&tick-it->seen<60){float seconds=(tick-it->seen)/60.f;seen.velocity={(u.pos.x-it->pos.x)/seconds,(u.pos.y-it->pos.y)/seconds};if(dist({},seen.velocity)>360)seen.velocity={};}*it=seen;}
    }
    in.contacts.erase(std::remove_if(in.contacts.begin(),in.contacts.end(),[&](auto& c){return !c.current&&(tick-c.seen>600||sight.sees(in.sensors,c.pos,stealthRevealRange));}),in.contacts.end());
}
std::vector<Vec> CommanderAI::route(const World& w,const Intel& in,const CombatUnit& u,Vec target,float stop)const{
    const int cols=in.width*tile/spacing,rows=in.height*tile/spacing,n=cols*rows;
    auto index=[&](Vec p){return std::clamp(int(p.y/spacing),0,rows-1)*cols+std::clamp(int(p.x/spacing),0,cols-1);};
    auto point=[&](int i){return Vec{(i%cols+.5f)*spacing,(i/cols+.5f)*spacing};};
    const float r=Physics::anchorExtent(w.collider(u))+3.f;
    std::vector<unsigned char> blocked(n,0);
    auto mark=[&](const Physics::Collider& shape){const auto p=shape.center;float reach=Physics::extent(shape)+r;
        for(int y=std::max(0,int((p.y-reach)/spacing));y<=std::min(rows-1,int((p.y+reach)/spacing));++y)
        for(int x=std::max(0,int((p.x-reach)/spacing));x<=std::min(cols-1,int((p.x+reach)/spacing));++x){int i=y*cols+x;if(!blocked[i]&&Physics::overlaps(Physics::circle(point(i),r),shape))blocked[i]=1;}
    };
    const auto& sight=w.sight();
    for(const auto& sensor:in.sensors)for(int id:sight.nearby(sensor.pos,sensor.range)){
        const auto& b=sight.block(id);
        if(b.site>=0)continue; // Object layers are recorded in the team's site memory below.
        // A barrier may span the whole map. Restrict checks to nearby grid
        // points and only mark the part of its front face that can be seen.
        const Vec s=sensor.pos;
        const float reach=sensor.range+2*r+spacing;
        const int x0=std::max(0,int(std::max(b.left-r,s.x-reach)/spacing));
        const int y0=std::max(0,int(std::max(b.top-r,s.y-reach)/spacing));
        const int x1=std::min(cols-1,int(std::min(b.right+r,s.x+reach)/spacing));
        const int y1=std::min(rows-1,int(std::min(b.bottom+r,s.y+reach)/spacing));
        const Vec front{std::clamp(s.x,b.left,b.right),std::clamp(s.y,b.top,b.bottom)};
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
            const int i=y*cols+x;
            if(blocked[i])continue;
            const Vec p=point(i);
            const Vec nearest{std::clamp(p.x,b.left,b.right),std::clamp(p.y,b.top,b.bottom)};
            if(dist(p,nearest)>=r)continue;
            auto visible=[&](Vec face){
                return dist(nearest,face)<=r+spacing&&dist(s,face)<=sensor.range&&sight.clear(s,face,sensor.site);
            };
            if((s.x!=front.x&&visible({front.x,nearest.y}))||
               (s.y!=front.y&&visible({nearest.x,front.y})))blocked[i]=1;
        }
    }
    for(int i=0;i<int(in.sites.size());++i)if(in.sites[i].known&&in.sites[i].cell.blocks())mark(w.objectCollider(in.sites[i].cell,i%in.width,i/in.width));
    // Static defenses and friendly parked tanks are known physical obstacles.
    for(auto& other:w.units())if(other.id!=u.id&&other.alive()&&other.present()&&other.team==u.team&&(other.unmanned||isDefenseTurret(other.type)))mark(w.collider(other));
    for(auto& c:in.contacts)if(c.current&&isDefenseTurret(c.type))mark(Physics::circle(c.pos,unitSpec(c.type).radius));
    const int start=index(u.pos);blocked[start]=0;
    auto free=[&](int i){auto p=point(i);return !blocked[i]&&p.x>=r&&p.y>=r&&p.x<=cols*spacing-r&&p.y<=rows*spacing-r;};
    std::vector<float> costs(n,std::numeric_limits<float>::infinity());std::vector<int> parent(n,-1);
    using Node=std::pair<float,int>;std::priority_queue<Node,std::vector<Node>,std::greater<Node>> open;
    auto heuristic=[&](int i){return std::max(0.f,dist(point(i),target)-stop);};
    costs[start]=0;open.push({heuristic(start),start});int best=start;float bestH=heuristic(start);int budget=12000;
    while(!open.empty()&&budget--){auto [priority,i]=open.top();open.pop();if(priority>costs[i]+heuristic(i)+.01f)continue;float h=heuristic(i);if(h<bestH){best=i;bestH=h;}if(h<=0){best=i;break;}
        int x=i%cols,y=i/cols;
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){if(!dx&&!dy)continue;int xx=x+dx,yy=y+dy;if(xx<0||yy<0||xx>=cols||yy>=rows)continue;int j=yy*cols+xx;if(!free(j))continue;if(dx&&dy&&(!free(y*cols+xx)||!free(yy*cols+x)))continue;float cost=costs[i]+spacing*(dx&&dy?1.414214f:1.f);if(cost>=costs[j])continue;costs[j]=cost;parent[j]=i;open.push({cost+heuristic(j),j});}
    }
    std::vector<Vec> path;for(int i=best;i!=start&&i>=0;i=parent[i])path.push_back(point(i));std::reverse(path.begin(),path.end());return path;
}
AIOrder CommanderAI::decide(const World& w,PlayerId id,int type,unsigned tick){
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
    const bool wantsEngineer=!teamHasEngineer&&canBuyEngineer&&w.hasHQ(p.team);
    if(w.needsDeployment(id)){
        if(p.deathRemaining>0||p.respawnRemaining>0||!w.hasHQ(p.team)||tick%30!=id%30)return order;
        b={};Object role=Object::RifleSoldier,vehicle=Object::None;
        if((engineer||economic||!teamHasEngineer)&&canBuyEngineer)role=Object::ShotgunSoldier;
        else if(teamHasEngineer&&armored){role=Object::PistolSoldier;for(auto v:{Object::MicrowaveTank,Object::HeavyTank,Object::FlamethrowerTank,Object::MediumTank,Object::LightTank})if(w.canAfford(p.team,Players::deploymentCost(role,v))){vehicle=v;break;}}
        else if(teamHasEngineer&&!economic&&std::any_of(in.contacts.begin(),in.contacts.end(),[](auto& c){return !c.neutral&&isTank(c.type);})&&w.canAfford(p.team,Players::classCost(Object::BazookaSoldier)))role=Object::BazookaSoldier;
        order.deploy=role;order.vehicle=vehicle;return order;
    }
    const auto& u=w.entity(p.controlled());if(!u.alive())return order;
    const bool captureRole=isEngineer(w.entity(p.infantry).type);
    const bool canRepair=engineer&&!p.vehicle&&isEngineer(u.type)&&p.repairReady();
    if(b.controlled!=u.id){b={};b.controlled=u.id;b.lastPos=u.pos;}
    const float reach=range(u);const bool low=u.health<unitSpec(u.type).health*.28f;
    const bool empty=u.nextMainAmmo().empty();
    const bool enemyNear=std::any_of(in.contacts.begin(),in.contacts.end(),[&](const auto& c){return c.current&&!c.neutral&&!c.unmanned&&dist(c.pos,u.pos)<350.f;});
    const bool needsRecovery=low&&(!p.vehicle||w.structureStacks(p.team,Object::VehicleRepairCenter)>0);
    // Choose the closest friendly HQ, using only own team information.
    Vec hq{};float hqDist=1e9f;int hqSite=-1;
    for(int i:in.knownStructures){auto& s=in.sites[i];if(s.cell.team==p.team&&s.cell.object==Object::MainBuilding){auto pos=center(s.cell,i,in.width,in.height);if(dist(pos,u.pos)<hqDist){hq=pos;hqDist=dist(pos,u.pos);hqSite=i;}}}
    // If a team's electronics reserve has recovered, a free-class bot can
    // return to the HQ and pay the full normal engineer deployment cost.
    if(wantsEngineer&&!captureRole&&!p.vehicle&&w.canRedeploy(id)&&!enemyNear&&tick%30==id%30){
        b={};order.deploy=Object::ShotgunSoldier;return order;
    }
    if(tick>=b.nextPlan||(b.kind==Capture&&!captureRole)||(b.kind==Repair&&!canRepair)){
        b.nextPlan=tick+24;float best=-1e9f;Vec goal=u.pos;int kind=Explore,site=-1;EntityId enemy=0;
        auto offer=[&](float score,Vec pos,int k,int s=-1,EntityId e=0){score-=dist(u.pos,pos)*.055f;if(tick<b.avoidUntil&&dist(pos,b.avoided)<100&&k!=Return)score-=150;if(b.kind==k&&b.objective==s&&b.target==e&&dist(b.goal,pos)<80)score+=12;
            if(k==Capture)for(unsigned j=1;j<bots.size();++j)if(j!=id&&w.hasPlayer(j)&&w.playerState(j).team==p.team&&bots[j].kind==Capture&&bots[j].objective==s&&bots[j].target==e)score-=24;
            if(score>best){best=score;goal=pos;kind=k;site=s;enemy=e;}};
        // Allied distress is a team radio report, enemy noise is only an approximate nearby sector.
        for(auto& s:w.combatSignals())if(tick-s.tick<420){if(s.distress&&s.team==p.team){
                // On arrival, look for and fight the threat rather than walking into the HQ wall.
                if(dist(u.pos,s.pos)>220.f)offer((s.headquarters?230.f:defensive?170.f:112.f)-(tick-s.tick)*.06f,s.pos,Defend);
            }
            else if(!s.distress&&s.team!=p.team){bool audible=false;for(const auto& sensor:in.sensors)if(dist(sensor.pos,s.pos)<s.radius){audible=true;break;}if(audible)offer(142.f-(tick-s.tick)*.09f,s.pos,Investigate);}}
        for(auto& c:in.contacts){
            if(c.current&&c.unmanned&&isTank(c.type)&&!p.vehicle&&canDriveVehicles(u.type)&&(c.neutral||canHackVehicles(u.type))){offer(armored?150:115,c.pos,Mount,-1,c.id);continue;}
            if(c.neutral){if(captureRole&&c.current&&isDefenseTurret(c.type)&&(!p.vehicle||!enemyNear))offer(economic?155:105,c.pos,Capture,-1,c.id);continue;}
            if(c.current){float score=150+(aggressive?45:0)-(economic?48:0);if(isTank(c.type)&&!isTank(u.type)&&!isAntiTank(u.type))score-=35;if(c.health<unitSpec(c.type).health*.25f)score+=18;if(c.unmanned)score-=60;
                for(const auto& report:w.combatSignals())if(report.distress&&report.team==p.team&&tick-report.tick<240&&dist(report.pos,c.pos)<480){score+=report.headquarters?95:35;break;}
                offer(score,c.pos,Attack,-1,c.id);}
            else offer(85-(tick-c.seen)*.10f,c.pos,Investigate,-1,c.id);
        }
        for(int i:in.knownStructures){const auto& s=in.sites[i];const auto& c=s.cell;const auto pos=center(c,i,in.width,in.height);
            if(canRepair&&c.team==p.team&&isFunctionalStructure(c.object)&&c.structureHealth>0&&c.structureHealth<structureSpec(c.object).health)
                offer(c.object==Object::MainBuilding?155.f:142.f,pos,Repair,i);
            if(captureRole&&isStructurePlatform(c.object)&&c.buildRemaining<=0&&c.team!=p.team){if(!p.vehicle||!enemyNear){float score=(economic?170:105)+(baseStructure(c.object)==Object::MetalProcessingPlant?30:0);
                if(dist(u.pos,pos)<190&&!enemyNear)score+=65;
                if(p.vehicle)score-=45;
                if(c.capturingTeam==p.team)score+=35;
                offer(score,pos,Capture,i);}}
            if(isFunctionalStructure(c.object)&&c.team!=p.team&&c.team!=neutralTeam)offer(s.current?(aggressive?145:108):65,pos,s.current?Attack:Investigate,i);
        }
        if(!p.vehicle&&canDriveVehicles(u.type)&&!enemyNear)for(auto& ally:w.units())if(ally.team==p.team&&ally.alive()&&ally.present()&&isTank(ally.type)&&ally.unmanned&&ally.health>unitSpec(ally.type).health*.3f&&!ally.nextMainAmmo().empty())offer(armored?145:105,ally.pos,Mount,-1,ally.id);
        if(canRepair)for(auto& ally:w.units())if(ally.team==p.team&&ally.alive()&&ally.present()&&!isPlayableClass(ally.type)&&ally.health<unitSpec(ally.type).health*.8f)offer(145,ally.pos,Repair,-1,ally.id);
        for(auto& drop:w.salvage())if(w.sight().sees(in.sensors,drop.pos))offer(economic?115:70,drop.pos,CollectSalvage);
        if(hqSite>=0){if(wantsEngineer&&!captureRole)offer(500.f,hq,Return,hqSite);if(empty||needsRecovery)offer(empty?420:190,hq,Return,hqSite);if(defensive&&hqDist>480)offer(105,hq,Defend,hqSite);}
        // Explore old/unknown sectors, spread bots using a stable sector preference.
        for(int y=1;y<in.height;y+=4)for(int x=1;x<in.width;x+=4){int i=y*in.width+x;Vec pos{float(x*tile+32),float(y*tile+32)};if(dist(u.pos,pos)<110)continue;float age=in.explored[i]?std::min(70.f,float(tick+1-in.explored[i])*.015f):95.f;offer(age+(float((i*37+id*71)%31))-(defensive&&hqSite>=0?dist(hq,pos)*.08f:0),pos,Explore,i);}
        if(kind!=b.kind||site!=b.objective||enemy!=b.target||dist(goal,b.goal)>48){b.path.clear();b.nextPath=0;}
        b.goal=goal;b.kind=kind;b.objective=site;b.target=enemy;
        // Build only owned, observed sites; prioritize economy and HQ recovery, no phantom ownership.
        float buildScore=-1;for(int i:in.knownStructures){const auto& s=in.sites[i];if(!s.current||!isStructurePlatform(s.cell.object)||s.cell.team!=p.team||s.cell.buildRemaining>0)continue;const auto o=baseStructure(s.cell.object);const auto& spec=structureSpec(o);if(!w.canAfford(p.team,spec.cost))continue;if(!teamHasEngineer&&spec.cost[Economy::index(Economy::ResourceType::Electronics)]>0)continue;if(isFunctionalStructure(o)&&w.structureStacks(p.team,o)>=spec.maxStacks)continue;
            float score=o==Object::MainBuilding&&!w.hasHQ(p.team)?220:o==Object::MetalProcessingPlant?115:o==Object::ElectronicsPlant||o==Object::OilRefinery?100:o==Object::EnergyPlant?90:70;score-=isFunctionalStructure(o)?w.structureStacks(p.team,o)*12:0; if(score>buildScore){buildScore=score;order.build=i;}}
    }
    if(tick>=b.nextStuck){if(dist(b.lastPos,u.pos)<5&&dist(b.goal,u.pos)>100)++b.stuck;else b.stuck=0;b.lastPos=u.pos;b.nextStuck=tick+60;if(b.stuck)b.nextPath=0;if(b.stuck>=3&&b.kind!=Return){b.avoided=b.goal;b.avoidUntil=tick+480;b.nextPlan=0;b.stuck=0;}}
    Vec target=b.goal,velocity{};bool attack=false,repair=false;
    if(b.kind==Attack&&b.target){for(auto& c:in.contacts)if(c.id==b.target&&c.current&&!c.neutral){target=c.pos;velocity=c.velocity;attack=true;break;}}
    if(b.kind==Attack&&b.objective>=0&&w.sight().sees(in.sensors,target,10000.f,b.objective)){
        const auto* site=w.structureCell(b.objective);
        attack=site&&isFunctionalStructure(site->object)&&site->team!=p.team&&site->team!=neutralTeam;
    }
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
    // A teammate can spot an enemy behind a wall. Even then, the firing
    // unit needs its own view and an unobstructed physical shot.
    const float d=dist(u.pos,target);
    const auto clearFromHere=[&](Vec pos){
        return w.sight().clear(u.pos,pos,-1,b.objective)&&w.clearShot(u.pos,pos,b.objective);
    };
    const bool clear=(attack||repair)&&d<=sightRange(u)&&clearFromHere(target);
    float stop=b.kind==Capture?(p.vehicle?145.f:105.f):b.kind==Mount?55.f:b.kind==Return?240.f:repair?110.f:attack&&clear?reach*.68f:attack?std::max(70.f,reach*.25f):30.f;
    if(b.kind==Defend)stop=b.objective>=0?180.f:150.f;
    if(b.kind==Capture&&p.vehicle&&!enemyNear&&d<=stop+6&&tick%30==id%30)order.actions.push_back({Action::Interact,u.aim});
    if(b.kind==Mount&&!p.vehicle&&d<105&&tick%30==id%30)order.actions.push_back({Action::Interact,u.aim});
    if(armored&&teamHasEngineer&&!captureRole&&!p.vehicle&&!enemyNear&&hqDist<spawnRadius-20&&b.kind!=Capture&&b.kind!=Mount&&tick%120==id%120&&w.canRedeploy(id)){
        for(auto v:{Object::MicrowaveTank,Object::HeavyTank,Object::FlamethrowerTank,Object::MediumTank,Object::LightTank})if(w.canAfford(p.team,Players::deploymentCost(Object::PistolSoldier,v))){order.deploy=Object::PistolSoldier;order.vehicle=v;return order;}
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
    if(tick>=b.nextPath||std::abs(b.pathStop-stop)>32){b.path=route(w,in,u,target,stop);b.nextPath=tick+90+(id%5)*7;b.pathStop=stop;}
    while(!b.path.empty()&&dist(u.pos,b.path.front())<19)b.path.erase(b.path.begin());
    Vec waypoint=b.path.empty()?target:b.path.front();float move=angle(u.pos,waypoint);bool moving=d>stop+5;
    // Local collision sensing and alternate headings, not remote enemy knowledge.
    if(moving){for(float offset:{0.f,35.f,-35.f,70.f,-70.f,110.f,-110.f,180.f}){auto dir=AnnihilationProtocol::forward(move+offset);Vec next{u.pos.x+dir.x*20,u.pos.y+dir.y*20};if(!w.blockedUnit(u,next,move+offset)){move+=offset;break;}}}
    // Predict from observed motion, not from a hidden unit's current state.
    Vec aimTarget=target;
    if(attack&&clear&&(velocity.x!=0.f||velocity.y!=0.f)){
        const float travel=std::min(.8f,d/std::max(1.f,unitSpec(u.type).shotSpeed));
        const Vec predicted{target.x+velocity.x*travel,target.y+velocity.y*travel};
        if(clearFromHere(predicted))aimTarget=predicted;
    }
    float aim=move;
    if(attack||repair)aim=p.vehicle?angle(u.pos,aimTarget):infantryAim(u,aimTarget);
    if(attack&&clear&&d<reach*.48f&&!aggressive&&!moving){move=angle(target,u.pos);moving=true;}
    else if(attack&&clear&&!p.vehicle&&!moving&&d<reach*.8f&&((tick/90+id)%3==0)){move=aim+((tick/180+id)%2?90.f:-90.f);moving=true;}
    if(p.vehicle){float turn=std::remainder(move-u.heading,360.f);order.input.turn=moving?std::clamp(turn/22.f,-1.f,1.f):0;order.input.throttle=moving&&std::abs(turn)<40?1.f:0.f;if(b.stuck>=2&&tick%120<22)order.input.throttle=-.65f;}
    else if(moving){float delta=std::remainder(move-aim,360.f)*AnnihilationProtocol::pi/180.f;order.input.throttle=std::cos(delta);order.input.turn=std::sin(delta);}
    order.input.aim=std::remainder(aim,360.f);order.input.aimChanged=true;
    if(attack&&clear&&d<reach*.94f&&!empty){order.input.fire=!p.vehicle||std::abs(std::remainder(aim-u.aim,360.f))<7.f;if(!p.vehicle&&p.sentry&&isAssault(u.type)&&d<220&&tick%60==id%60)order.actions.push_back({Action::Sentry,aim});}
    if(engineer&&!p.vehicle&&isEngineer(u.type)){
        if(p.repairSelected!=repair)order.actions.push_back({repair?Action::SecondaryTurret:Action::MainTurret,aim});
        if(repair&&clear&&d<Players::repairRange){order.input.fire=true;b.stuck=0;}
    }
    if(!attack&&u.nextMainAmmo().loaded()<u.nextMainAmmo().capacity()/2&&u.nextMainAmmo().remaining()&&tick%60==id%60)order.actions.push_back({Action::Reload,0});
    return order;
}
}


