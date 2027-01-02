#include "lan.hpp"
#include "fixed_step.hpp"
#include "team_color.hpp"
#include "map_file.hpp"
#include <sstream>
#include <iomanip>
#include <limits>
#include <random>
#include <numeric>
#include <locale>
#include <cstring>
namespace Network {
using namespace Battlefield;
namespace {
constexpr int protocol=lanProtocol;
constexpr std::size_t chunkSize=16384,maxMapBytes=32*1024*1024;
std::uint64_t hashBytes(const std::string& data){std::uint64_t h=14695981039346656037ull;for(unsigned char c:data){h^=c;h*=1099511628211ull;}return h;}
bool safeText(const std::string& value,std::size_t limit){return !value.empty()&&value.size()<=limit&&std::all_of(value.begin(),value.end(),[](unsigned char c){return c>=32&&c<=126;});}
bool commanderName(const std::string& value){return safeText(value,10)&&value.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_- ")==std::string::npos&&value.find_first_not_of(' ')!=std::string::npos;}
bool safeName(const std::string& value){return safeText(value,32)&&value.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==std::string::npos;}
void putSettings(std::ostream& out,const MatchSettings& settings){for(int n:settings.stock)out<<' '<<n;out<<' '<<settings.fog<<' '<<settings.randomSpawn;}
bool getSettings(std::istream& in,MatchSettings& settings){for(int& n:settings.stock)if(!(in>>n)||n<0||n>10000)return false;int fog;if(!(in>>fog)||fog<0||fog>1)return false;settings.fog=fog;int random;if(!(in>>random)||random<0||random>1)return false;settings.randomSpawn=random;return true;}
std::ostringstream writer(){std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(std::numeric_limits<float>::max_digits10);return o;}
std::istringstream reader(const std::string& line){std::istringstream i(line);i.imbue(std::locale::classic());return i;}
bool end(std::istream& i){i>>std::ws;return i.eof();}
bool contains(const std::vector<std::uint8_t>& teams,int t){return t>=0&&t<neutralTeam&&std::find(teams.begin(),teams.end(),t)!=teams.end();}
void putInput(std::ostream& o,const Vehicles::Input& x){o<<' '<<x.throttle<<' '<<x.turn<<' '<<x.aim<<' '<<x.fire<<' '<<x.aimChanged<<' '<<x.sprint;}
bool getInput(std::istream& i,Vehicles::Input& x){int fire,changed,sprint;if(!(i>>x.throttle>>x.turn>>x.aim>>fire>>changed>>sprint)||!std::isfinite(x.throttle)||!std::isfinite(x.turn)||!std::isfinite(x.aim)||std::abs(x.throttle)>1||std::abs(x.turn)>1||std::abs(x.aim)>360||fire<0||fire>1||changed<0||changed>1||sprint<0||sprint>1)return false;x.fire=fire;x.aimChanged=changed;x.sprint=sprint;return true;}
void putRequest(std::ostream& o,const Request& r){o<<' '<<int(r.kind)<<' '<<r.a<<' '<<r.b<<' '<<r.aim;}
bool getRequest(std::istream& i,Request& r){int kind;if(!(i>>kind>>r.a>>r.b>>r.aim)||kind<0||kind>3||!std::isfinite(r.aim)||std::abs(r.aim)>360)return false;r.kind=Request::Kind(kind);
    if(r.kind==Request::Action)return (r.a>=0&&r.a<=int(Action::SecondaryTurret))||r.a==int(Action::Grenade); // local-only passenger test forbidden
    if(r.kind==Request::Order)return r.a>=0&&r.b>=0&&r.a<maxMapSize*tile&&r.b<maxMapSize*tile&&r.aim>=0&&r.aim<float(TeamOrderType::Count)&&std::floor(r.aim)==r.aim;
    if(r.kind==Request::Build)return r.a>=0&&r.a<maxMapSize*maxMapSize*maxObjectLayers;
    return r.a>=int(Object::PistolSoldier)&&r.a<=int(Object::PhantomSoldier)&&(r.b==0||(r.b>=0&&r.b<int(objectCatalog.size())&&isTank(Object(r.b))));
}
void putMap(std::ostream& o,const MapData& m){o<<' '<<m.width()<<' '<<m.height()<<' '<<m.layers();for(int y=0;y<m.objectRows();++y)for(int x=0;x<m.width();++x){const auto& c=m.at(x,y);o<<' '<<int(c.terrain)<<' '<<int(c.object)<<' '<<c.rotation<<' '<<c.solid<<' '<<c.offsetX<<' '<<c.offsetY<<' '<<c.sizePercent<<' '<<int(c.team)<<' '<<c.unmanned<<' '<<c.linkGroup<<' '<<c.prefabTerrain<<' '<<int(c.walkMode)<<' '<<c.seeThrough<<' '<<c.slippery<<' '<<c.sticky<<' '<<c.canExplode<<' '<<c.indestructible<<' '<<c.lootType<<' '<<c.lootAmount<<' '<<c.prefabId<<' '<<c.terrainPrefabId<<' '<<std::max(0,c.drawOrder)<<' '<<c.opacity<<' '<<int(c.terrainUnderlay)<<' '<<c.terrainRotation<<' '<<c.terrainUnderlayRotation<<' '<<int(c.lootMode)<<' '<<c.lootMin<<' '<<c.lootRespawn;}o<<' '<<m.barriers().size();for(auto b:m.barriers())o<<' '<<b.x<<' '<<b.y<<' '<<b.w<<' '<<b.h<<' '<<b.prefabId;o<<' '<<m.creatorLayers().size();for(auto style:m.creatorLayers())o<<' '<<int(style.mode)<<' '<<style.seeThrough<<' '<<style.opacity<<' '<<style.interactive;}
MapData getMap(std::istream& i){int w,h,layers;if(!(i>>w>>h>>layers)||layers<1||layers>maxObjectLayers||w<minMapSize||w>maxMapSize||h<minMapSize||h>maxMapSize)throw std::runtime_error("Invalid LAN map size");MapData m(w,h);m.ensureLayers(layers);
    for(int y=0;y<h*layers;++y)for(int x=0;x<w;++x){int t,o,r,s,ox,oy,z,team,u,link,painted,mode,see,slip,stick,explode,indestructible,loot,amount,prefab,terrainPrefab,drawOrder,opacity,underlay,terrainRotation,underlayRotation,lootMode,lootMin,lootRespawn;if(!(i>>t>>o>>r>>s>>ox>>oy>>z>>team>>u>>link>>painted>>mode>>see>>slip>>stick>>explode>>indestructible>>loot>>amount>>prefab>>terrainPrefab>>drawOrder>>opacity>>underlay>>terrainRotation>>underlayRotation>>lootMode>>lootMin>>lootRespawn)||lootMode<0||lootMode>2||lootMin<0||lootMin>amount||lootRespawn<0||lootRespawn>600||terrainRotation<0||terrainRotation>3||underlayRotation<0||underlayRotation>3||drawOrder<0||drawOrder>maxDrawOrder||opacity<1||opacity>100||underlay<0||underlay>=int(terrainCatalog.size())||prefab<0||prefab>maxPrefabId||terrainPrefab<0||terrainPrefab>maxPrefabId||mode<0||mode>3||see<0||see>1||slip<0||slip>1||stick<0||stick>1||explode<0||explode>1||indestructible<0||indestructible>1||loot<0||loot>3||amount<0||amount>1000||t<0||t>=int(terrainCatalog.size())||o<0||o>=int(objectCatalog.size())||r<0||r>3||s<0||s>1||ox<0||ox>=tile||oy<0||oy>=tile||z<50||z>200||team<0||team>neutralTeam||u<0||u>1||link<0||link>maxMapSize*maxMapSize||(o==0&&link)||painted<0||painted>1)throw std::runtime_error("Invalid LAN map cell");Cell c;c.terrain=Terrain(t);c.object=Object(o);c.rotation=r;c.solid=s;c.offsetX=ox;c.offsetY=oy;c.sizePercent=z;c.team=std::uint8_t(team);c.unmanned=u;c.linkGroup=link;c.prefabTerrain=painted;c.walkMode=WalkMode(mode);c.seeThrough=see;c.slippery=slip;c.sticky=stick;c.canExplode=explode;c.indestructible=indestructible;c.lootType=loot;c.lootAmount=amount;c.lootMode=LootMode(lootMode);c.lootMin=lootMin;c.lootRespawn=lootRespawn;c.prefabId=prefab;c.terrainPrefabId=terrainPrefab;c.drawOrder=drawOrder;c.opacity=opacity;c.terrainUnderlay=Terrain(underlay);c.terrainRotation=terrainRotation;c.terrainUnderlayRotation=underlayRotation;m.setCell(x,y,c);}
    int n;if(!(i>>n)||n<0||n>maxBarrierBlocks)throw std::runtime_error("Invalid barriers");for(int k=0;k<n;++k){BarrierBlock b;if(!(i>>b.x>>b.y>>b.w>>b.h>>b.prefabId))throw std::runtime_error("Invalid barrier");m.addBarrier(b);}
    int layerCount;if(!(i>>layerCount)||layerCount<0||layerCount>maxCreatorLayers)throw std::runtime_error("Invalid creator layers");
    std::vector<CreatorLayer> styles;
    for(int k=0;k<layerCount;++k){int mode,see,opacity,interactive;if(!(i>>mode>>see>>opacity>>interactive)||interactive<0||interactive>1||mode<1||mode>3||see<0||see>1||opacity<1||opacity>100)throw std::runtime_error("Invalid creator layer");styles.push_back({WalkMode(mode),see!=0,opacity,interactive!=0});}
    m.setCreatorLayers(std::move(styles));m.validateMatch();return m;}
std::string serializeMap(const MapData& map){auto o=writer();putMap(o,map);return o.str();}
std::string cacheName(std::uint64_t hash){std::ostringstream o;o<<"lan_"<<std::hex<<hash;return o.str();}
bool getColors(std::istream& i,std::array<std::uint8_t,14>& colors){std::array<bool,14> used{};for(auto& c:colors){int v;if(!(i>>v)||v<0||v>=14||used[v])return false;used[v]=true;c=std::uint8_t(v);}return true;}
void putColors(std::ostream& o,const std::array<std::uint8_t,14>& colors){for(auto c:colors)o<<' '<<int(c);}
// A periodic diagnostic checksum of replicated gameplay state. No local UI or audio state.
std::uint64_t stateDigest(const World& world){
    std::uint64_t hash=14695981039346656037ull;
    auto mix=[&](std::uint64_t v){hash^=v;hash*=1099511628211ull;};
    auto real=[&](float v){std::uint32_t bits=0;if(v!=0.f)std::memcpy(&bits,&v,sizeof(bits));mix(bits);};
    auto vec=[&](Vec p){real(p.x);real(p.y);};
    auto ammo=[&](const Weapons::Ammunition& a){mix(a.loaded());mix(a.remaining());mix(a.unlimited());real(a.reloadProgress());};
    mix(world.matchFinished());mix(world.winningTeam());mix(world.metrics().ticks);
    for(int t=0;t<neutralTeam;++t){mix(world.teamEliminated(t));for(std::size_t i=0;i<Economy::resourceCount;++i)mix(world.resources(t,Economy::ResourceType(i)));}
    for(PlayerId id=1;id<=Players::Roster::capacity;++id)if(world.hasPlayer(id)){
        const auto& p=world.playerState(id);mix(id);mix(p.team);mix(p.infantry);mix(p.vehicle);mix(p.passenger);mix(p.awaitingDeployment);real(p.respawnRemaining);real(p.deathRemaining);mix(p.sentry);mix(p.mines);mix(p.grenades);mix(p.c4);
        mix(p.emptyTrigger);mix(p.repairSelected);real(p.repairEnergy);real(p.repairRechargeDelay);mix(p.repairDepleted);
        real(p.repairProgress);mix(p.repairTarget);mix(p.repairSite);
        mix(p.stats.kills);mix(p.stats.deaths);mix(p.stats.damage);mix(p.stats.vehiclesDestroyed);mix(p.stats.vehiclesCaptured);mix(p.stats.damageReceived);mix(p.stats.structuresDestroyed);mix(p.stats.sitesCaptured);mix(p.stats.repairHP);mix(p.stats.shots);mix(p.stats.hits);
        for(auto amount:p.stats.collected)mix(amount);
    }
    for(const auto& u:world.units()){
        if(u.type==Object::MicrowaveTank){real(u.microwave.heat);mix(u.microwave.overheated);}
        real(u.burnRemaining);real(u.burnClock);real(u.suppression);real(u.disruption);mix(u.burnOwner);mix(u.burnTeam);
        mix(u.id);mix(u.linkGroup);mix(int(u.type));mix(u.team);mix(u.health);mix(u.deploymentPlaceholder);mix(u.dispersed);real(u.wreckAge);real(u.ejectionTime);vec(u.ejectionVelocity);vec(u.pos);vec(u.surfaceVelocity);real(u.heading);real(u.aim);real(u.cooldown);real(u.size);mix(u.controller);mix(u.aboard);mix(u.unmanned);mix(u.crew.driver());mix(u.crew.passenger());mix(int(u.crew.driverSlot()));mix(u.spreadSeed);mix(u.nextBarrel);ammo(u.ammo);ammo(u.rightBarrel);ammo(u.secondary.ammo);real(u.secondary.aim);real(u.secondary.targetAim);real(u.secondary.cooldown);mix(u.secondary.turning);real(u.passiveRepair);real(u.captureProgress);mix(u.capturingTeam);real(u.stillness);mix(u.camouflaged);real(u.stamina);mix(u.sprinting);mix(u.sprintExhausted);
    }
    const auto& map=world.mapData();mix(map.width());mix(map.height());
    for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){const auto& c=map.at(x,y);mix(int(c.object));mix(c.linkGroup);mix(c.team);mix(c.structureHealth);real(c.buildRemaining);real(c.captureProgress);mix(c.capturingTeam);real(c.lootRemaining);mix(c.lootCycle);}
    for(const auto& shot:world.projectiles()){vec(shot.pos);real(shot.heading);real(shot.life);mix(shot.team);mix(shot.source);mix(shot.owner);mix(shot.damage);mix(shot.phantomPistol);mix(int(shot.type));vec(shot.beamStart);real(shot.speed);real(shot.beamRange);real(shot.beamWidth);real(shot.beamAge);real(shot.beamDuration);
        if(Weapons::areaBeam(shot.type)){
            for(const auto& ray:shot.rays){
                real(ray.length);mix(ray.stopped);mix(ray.contact.unit);mix(ray.contact.object);
            }
            mix(shot.pulses.size());
            for(const auto& pulse:shot.pulses){
                real(pulse.front);mix(pulse.creditedHit);
                for(const auto& hit:pulse.hits){mix(hit.unit);mix(hit.object);}
            }
        }
    }
    for(const auto& mine:world.mines()){vec(mine.pos);real(mine.armTime);mix(mine.team);mix(mine.active);mix(mine.owner);}
    for(const auto& c:world.charges()){mix(c.site);vec(c.pos);mix(c.team);mix(c.owner);real(float(c.remaining));}
    for(const auto& g:world.grenades()){vec(g.from);vec(g.to);mix(g.team);mix(g.owner);mix(g.smoke);real(g.elapsed);}
    for(const auto& s:world.smokeZones()){vec(s.pos);real(s.remaining);}
    for(const auto& mark:world.scorchMarks()){vec(mark.pos);real(mark.remaining);}
    for(const auto& f:world.fireZones()){vec(f.pos);mix(f.team);mix(f.owner);real(f.remaining);}
    for(const auto& o:world.teamOrders()){vec(o.pos);mix(o.team);mix(o.issuer);mix(int(o.type));mix(o.tick);}
    for(const auto& drop:world.salvage()){vec(drop.pos);mix(drop.amount);mix(int(drop.type));}
    return hash;
}
}
void Lan::close(){reconnectCandidate.close();history.clear();recovering=waitingForPeer=false;resumeToken=0;reconnectElapsed=retryDelay=candidateAge=0.f;connectionPing=-1;serverAddress.clear();discovery.close();solo=false;slotTypes.fill(0);botTeams.fill(0);botDifficulty.fill(1);matchBots.clear();commanderAI.reset();listener.close();server.close();for(auto& p:peers){p.tcp.close();p.resumeToken=0;p.team=0;p.id=0;p.ready=p.hello=p.installed=p.transferring=false;p.confirmed=p.sent=0;p.pingMs=-1;p.awaitingPing=false;p.pingToken=0;p.name.clear();p.silent=0;p.input={};p.requests.clear();}mode=State::Offline;available.clear();lobby.clear();local=1;tick=0;ownTeam=0;deployed=deploymentResolved=dirty=false;timer=serverSilent=accumulated=0;ownInput={};ownRequests.clear();frames.clear();status.clear();notice.clear();deploymentNotice.clear();std::iota(palette.begin(),palette.end(),0);Vehicles::assignTeamColors(palette);revision=mapHash=rulesRevision=totalBytes=0;width=height=0;mapBytes.clear();received.clear();installed=downloading=false;ownReady=false;options={};chatLines.clear();title="Team template";}
void Lan::fail(const std::string& message){close();mode=State::Failed;status=message;}
void Lan::prepareMap(const std::string& name){title=name;mapBytes=serializeMap(map);mapHash=hashBytes(mapBytes);totalBytes=mapBytes.size();width=map.width();height=map.height();++revision;++rulesRevision;installed=true;for(auto& p:peers){p.installed=p.transferring=p.ready=false;p.confirmed=p.sent=0;}dirty=true;}
bool Lan::host(const MapData& m,unsigned short port){close();try{m.validateMatch();map=m;available=m.spawnTeams();ownTeam=available.front();prepareMap("Team template");}catch(const std::exception& e){fail(e.what());return false;}portNumber=port;solo=!listener.listen(port);bool discovered=!solo&&discovery.open(true);mode=State::HostLobby;status=solo?"LAN port unavailable - local play only":discovered?"Listening for LAN players":"LAN via IP only: "+discovery.error();publishLobby();return true;}
bool Lan::join(const std::string& address,unsigned short port){close();serverAddress=address;portNumber=port;if(!server.connect(address,port)){fail(server.error());return false;}mode=State::ClientConnecting;status="Connecting to host...";auto o=writer();o<<"H "<<protocol<<' '<<std::quoted(playerName);server.send(o.str());return true;}
bool Lan::setMap(const MapData& m,const std::string& name){if(mode!=State::HostLobby||!safeText(name,32))return false;try{m.validateMatch();}catch(const std::exception& e){status=e.what();return false;}map=m;available=m.spawnTeams();if(!contains(available,ownTeam))ownTeam=available.front();for(auto& p:peers)if(p.hello&&!contains(available,p.team))p.team=available.back();for(unsigned id=2;id<=maxPlayers;++id)if(!contains(available,botTeams[id]))botTeams[id]=available.back();prepareMap(name);ownReady=false;status="Map changed; players must ready again";return true;}
void Lan::setName(const std::string& name){if(commanderName(name)){playerName=name;if(isHost())dirty=true;}}
void Lan::chooseTeam(std::uint8_t team){if(!contains(available,team))return;if(mode==State::HostLobby){ownTeam=team;ownReady=false;dirty=true;}else if(mode==State::ClientLobby)server.send("T "+std::to_string(team));}
bool Lan::selectColor(std::uint8_t& team,int color){if(color<0||color>=14)return false;auto match=std::find(palette.begin(),palette.end(),color);auto target=std::uint8_t(match-palette.begin());if(contains(available,target)){team=target;return true;} // Unassigned colors can claim a vacant map team.
    for(auto t:available){bool occupied=ownTeam==t&& &team!=&ownTeam;for(auto& p:peers)if(p.hello&&p.tcp.open()&&p.team==t&& &team!=&p.team)occupied=true;for(unsigned id=2;id<=maxPlayers;++id)if(slotTypes[id]>0&&botTeams[id]==t&& &team!=&botTeams[id])occupied=true;if(!occupied){std::swap(palette[t],palette[target]);team=t;return true;}}return false;}
void Lan::chooseColor(std::uint8_t color){if(mode==State::HostLobby){if(selectColor(ownTeam,color)){ownReady=false;dirty=true;}}else if(mode==State::ClientLobby)server.send("U "+std::to_string(color));}
void Lan::setReady(bool value){if(mode==State::HostLobby){ownReady=value;dirty=true;}else if(mode==State::ClientLobby&&(!value||installed))server.send(std::string("R ")+(value?"1":"0")+" "+std::to_string(rulesRevision));}
void Lan::swapColor(std::uint8_t team){if(mode!=State::HostLobby||!contains(available,team))return;auto it=std::find(available.begin(),available.end(),team);auto other=available[(it-available.begin()+1)%available.size()];std::swap(palette[team],palette[other]);auto swapTeam=[&](std::uint8_t& t){if(t==team)t=other;else if(t==other)t=team;};swapTeam(ownTeam);for(unsigned id=2;id<=maxPlayers;++id)if(slotTypes[id]>0)swapTeam(botTeams[id]);for(auto& p:peers){swapTeam(p.team);p.ready=false;}ownReady=false;++rulesRevision;dirty=true;}
void Lan::randomColors(){if(mode!=State::HostLobby)return;auto old=palette;std::vector<std::uint8_t> colors;for(auto t:available)colors.push_back(palette[t]);std::mt19937 rng(std::random_device{}());std::shuffle(colors.begin(),colors.end(),rng);for(std::size_t i=0;i<available.size();++i)palette[available[i]]=colors[i];auto remap=[&](std::uint8_t& t){if(contains(available,t))t=std::uint8_t(std::find(palette.begin(),palette.end(),old[t])-palette.begin());};remap(ownTeam);for(unsigned id=2;id<=maxPlayers;++id)if(slotTypes[id]>0)remap(botTeams[id]);for(auto& p:peers){remap(p.team);p.ready=false;}ownReady=false;++rulesRevision;dirty=true;}
bool Lan::setSpawnColors(const std::array<std::uint8_t,14>& colors){
    if(mode!=State::HostLobby)return false;
    auto old=palette;std::array<bool,14> used{};
    for(auto c:colors){if(c>=14||used[c])return false;used[c]=true;}
    for(auto t:available){auto target=std::find(colors.begin(),colors.end(),old[t]);if(!contains(available,int(target-colors.begin())))return false;}
    palette=colors;
    auto remap=[&](std::uint8_t& t){if(contains(available,t))t=std::uint8_t(std::find(palette.begin(),palette.end(),old[t])-palette.begin());};
    remap(ownTeam);for(unsigned id=2;id<=maxPlayers;++id)if(slotTypes[id]>0)remap(botTeams[id]);for(auto& p:peers){remap(p.team);p.ready=false;}ownReady=false;++rulesRevision;dirty=true;return true;
}
void Lan::setSettings(const MatchSettings& value){if(mode!=State::HostLobby)return;for(int n:value.stock)if(n<0||n>10000)return;options=value;++rulesRevision;ownReady=false;for(auto& p:peers)p.ready=false;dirty=true;}
void Lan::addChat(const std::string& name,const std::string& message){chatLines.push_back({name,message});if(chatLines.size()>50)chatLines.erase(chatLines.begin());}
void Lan::sendChat(const std::string& message){if(!safeText(message,160))return;auto o=writer();if(mode==State::HostLobby){addChat(playerName,message);o<<"J "<<std::quoted(playerName)<<' '<<std::quoted(message);broadcast(o.str());}else if(mode==State::ClientLobby){o<<"J "<<std::quoted(message);server.send(o.str());}}
void Lan::findLocalMap(){auto tryMap=[&](const MapData& candidate){if(hashBytes(serializeMap(candidate))!=mapHash)return false;map=candidate;installed=true;return true;};if(!tryMap(MapData::teamScenario())&&!mapDirectory.empty()){MapFile files(mapDirectory);std::vector<std::string> candidates{title,cacheName(mapHash)};try{for(const auto& name:files.list())if(std::find(candidates.begin(),candidates.end(),name)==candidates.end())candidates.push_back(name);}catch(const std::exception&){}for(const auto& name:candidates)if(safeName(name)){try{if(tryMap(files.load(name)))break;}catch(const std::exception&){} }}if(installed)server.send("V "+std::to_string(revision)+" "+std::to_string(mapHash));}
void Lan::downloadMap(){if(mode!=State::ClientLobby||installed||downloading)return;received.clear();downloading=true;server.send("Q "+std::to_string(revision));status="Downloading map from host";}
void Lan::sendChunk(Peer& p){if(!p.transferring||p.confirmed>=mapBytes.size())return;auto bytes=mapBytes.substr(p.confirmed,chunkSize);auto o=writer();o<<"M "<<revision<<' '<<p.confirmed<<' '<<std::quoted(bytes);p.sent=p.confirmed+bytes.size();p.tcp.send(o.str());}
void Lan::broadcast(const std::string& line){for(auto& p:peers)if(p.hello&&p.tcp.open())p.tcp.send(line);}
bool Lan::setSingleplayer(bool value){if(mode!=State::HostLobby)return false;if(value==solo)return true;if(value){for(auto& p:peers)if(p.tcp.open())return false;listener.close();discovery.close();}else{if(!listener.listen(portNumber)){status=listener.error();return false;}if(!discovery.open(true))status="LAN via IP only: "+discovery.error();else status="Listening for LAN players";}solo=value;dirty=true;return true;}
int Lan::slotType(unsigned id)const{return id<=maxPlayers?slotTypes[id]:-1;}
unsigned Lan::freeSlots()const{unsigned count=0;if(!solo)for(unsigned id=2;id<=maxPlayers;++id)if(slotTypes[id]==0&&!peers[id-2].tcp.open())++count;return count;}
bool Lan::setSlot(unsigned id,int type){if(mode!=State::HostLobby||id<2||id>maxPlayers||type< -1||type>aiTypes||peers[id-2].tcp.open())return false;if(slotTypes[id]<=0&&type>0){botDifficulty[id]=1;for(auto t:available){bool used=ownTeam==t;for(auto& p:peers)if(p.hello&&p.team==t)used=true;for(unsigned j=2;j<=maxPlayers;++j)if(slotTypes[j]>0&&botTeams[j]==t)used=true;if(!used){botTeams[id]=t;break;}botTeams[id]=available.back();}}slotTypes[id]=type;ownReady=false;dirty=true;return true;}
bool Lan::cycleBotDifficulty(unsigned id){
    if(mode!=State::HostLobby||id<2||id>maxPlayers||slotTypes[id]<=0)return false;
    botDifficulty[id]=(botDifficulty[id]+1)%aiDifficulties;ownReady=false;++rulesRevision;for(auto& p:peers)p.ready=false;dirty=true;return true;
}
std::vector<std::pair<unsigned,AIDebug>> Lan::aiDebug(const World& world)const{
    std::vector<std::pair<unsigned,AIDebug>> result;
    if(mode!=State::HostMatch)return result;
    // Do not leak rival AI intelligence through the debug panel.
    for(const auto& bot:matchBots)if(world.hasPlayer(bot.id)&&(!options.fog||world.playerState(bot.id).team==world.team()))result.emplace_back(bot.id,commanderAI.debug(bot.id));
    return result;
}
bool Lan::cycleBotTeam(unsigned id){if(mode!=State::HostLobby||id<2||id>maxPlayers||slotTypes[id]<=0)return false;auto it=std::find(available.begin(),available.end(),botTeams[id]);botTeams[id]=available[(it-available.begin()+1)%available.size()];ownReady=false;dirty=true;return true;}
bool Lan::colorAllowed(unsigned id,int color)const{for(auto t:available)if(palette[t]==color)return true;for(auto t:available){bool used=false;for(auto& s:lobby)if(!s.locked&&s.id!=id&&s.team==t)used=true;if(!used)return true;}return false;}
void Lan::browse(){if(mode==State::Offline||mode==State::Failed){if(discovery.open(false))discovery.poll();if(!discovery.error().empty())status=discovery.error();else if(mode==State::Offline)status="Searching local network; direct IP also available";}}
void Lan::publishLobby(){lobby={{1,ownTeam,ownReady,100,playerName,0}};for(auto& p:peers)if(p.hello&&p.tcp.open())lobby.push_back({p.id,p.team,p.ready,p.installed?100:p.transferring?std::min(99,int(p.confirmed*100/totalBytes)):-1,p.name,p.pingMs});for(unsigned id=2;id<=maxPlayers;++id){if(slotTypes[id]>0)lobby.push_back({id,botTeams[id],true,100,std::string("[AI] ")+aiName(slotTypes[id])+" "+std::to_string(id),-1,slotTypes[id],false,botDifficulty[id]});else if(slotTypes[id]<0)lobby.push_back({id,available.front(),false,-1,"Locked",-1,0,true});}std::sort(lobby.begin(),lobby.end(),[](auto& a,auto& b){return a.id<b.id;});for(auto& p:peers)if(p.hello&&p.tcp.open()){auto o=writer();o<<"L "<<protocol<<' '<<p.id<<' '<<available.size();for(auto t:available)o<<' '<<int(t);putColors(o,palette);o<<' '<<revision<<' '<<mapHash<<' '<<totalBytes<<' '<<width<<' '<<height<<' '<<std::quoted(title);putSettings(o,options);o<<' '<<rulesRevision<<' '<<lobby.size();for(auto s:lobby)o<<' '<<s.id<<' '<<int(s.team)<<' '<<s.ready<<' '<<s.mapPercent<<' '<<std::quoted(s.name)<<' '<<s.pingMs<<' '<<s.ai<<' '<<s.locked<<' '<<s.difficulty;p.tcp.send(o.str());}dirty=false;}
bool Lan::canStart()const{if(mode!=State::HostLobby||!ownReady)return false;std::vector<std::uint8_t> occupied{ownTeam};unsigned count=1;for(const auto& p:peers)if(p.hello&&p.tcp.open()){if(!p.ready||!p.installed)return false;++count;occupied.push_back(p.team);}for(unsigned id=2;id<=maxPlayers;++id)if(slotTypes[id]>0){++count;occupied.push_back(botTeams[id]);}if(count<2)return false;for(auto t:available)if(!contains(occupied,t))return false;return true;}
bool Lan::start(World& world){
    if(!canStart())return false;
    auto finalPalette=palette;
    if(options.randomSpawn){std::vector<std::uint8_t> colors;for(auto team:available)colors.push_back(palette[team]);std::mt19937 rng(std::random_device{}());std::shuffle(colors.begin(),colors.end(),rng);for(std::size_t j=0;j<available.size();++j)finalPalette[available[j]]=colors[j];}
    auto finalTeam=[&](std::uint8_t t){return std::uint8_t(std::find(finalPalette.begin(),finalPalette.end(),palette[t])-finalPalette.begin());};
    std::vector<std::uint8_t> teams{finalTeam(ownTeam)};std::vector<std::string> names{playerName};
    std::vector<std::pair<Peer*,unsigned>> assignments;std::vector<MatchBot> bots;
    unsigned id=1;for(auto& p:peers)if(p.hello&&p.tcp.open()){assignments.push_back({&p,++id});teams.push_back(finalTeam(p.team));names.push_back(p.name);}
    for(unsigned slot=2;slot<=maxPlayers;++slot)if(slotTypes[slot]>0){bots.push_back({++id,slotTypes[slot],botDifficulty[slot]});teams.push_back(finalTeam(botTeams[slot]));names.push_back("[AI] "+std::to_string(slot));}
    // Do not change lobby IDs or expose the random assignment if spawning fails.
    try{World candidate=world;candidate.startLanMatch(map,teams,1);candidate.setInitialResources(options.stock);for(unsigned j=0;j<names.size();++j)candidate.setCallsign(j+1,names[j]);world=std::move(candidate);}catch(const std::exception& e){status=e.what();return false;}
    ownTeam=teams.front();for(auto& item:assignments){item.first->id=item.second;item.first->team=teams[item.second-1];}
    matchBots=std::move(bots);commanderAI.reset();for(const auto& bot:matchBots)commanderAI.registerBot(bot.id,bot.profile,bot.difficulty);palette=finalPalette;Vehicles::assignTeamColors(palette);
    std::mt19937_64 tokenGenerator(std::random_device{}());
    for(auto& p:peers)if(p.hello&&p.tcp.open()){p.resumeToken=tokenGenerator();if(!p.resumeToken)p.resumeToken=1;auto o=writer();o<<"S "<<protocol<<' '<<p.id<<' '<<teams.size();for(auto t:teams)o<<' '<<int(t);putColors(o,palette);o<<' '<<revision<<' '<<mapHash;putSettings(o,options);for(auto& name:names)o<<' '<<std::quoted(name);o<<' '<<p.resumeToken;p.tcp.send(o.str());}
    for(auto& p:peers)if(!p.hello)p.tcp.close();
    discovery.close();mode=State::HostMatch;local=1;tick=0;accumulated=0;status=solo?"Singleplayer match started":"LAN match started";return true;
}
void Lan::receivePeer(Peer& p,const std::string& line){auto i=reader(line);char tag;if(!(i>>tag)){p.tcp.close();return;}if(tag=='K'&&end(i))return;
    if(tag=='P'&&p.hello){unsigned token;if((i>>token)&&end(i)){if(p.awaitingPing&&token==p.pingToken){p.pingMs=int(std::clamp<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-p.pingSent).count(),0,30000));p.awaitingPing=false;dirty=true;}return;}p.tcp.close();return;}
    if(!p.hello){int v;std::string name;if(mode==State::HostLobby&&tag=='H'&&(i>>v>>std::quoted(name))&&v==protocol&&commanderName(name)&&end(i)){p.hello=true;p.team=available.back();auto used=[&](const std::string& n){if(n==playerName)return true;for(auto& other:peers)if(&other!=&p&&other.hello&&other.name==n)return true;return false;};p.name=name;if(used(name)){std::mt19937 rng(std::random_device{}());int start=int(rng()%90);for(int j=0;j<90;++j){auto candidate=name+std::to_string(10+(start+j)%90);if(!used(candidate)){p.name=candidate;break;}}}p.ready=false;p.installed=false;dirty=true;return;}p.tcp.close();return;}
    if(mode==State::HostLobby){
        if(tag=='J'){std::string message;if((i>>std::quoted(message))&&end(i)&&safeText(message,160)){addChat(p.name,message);auto o=writer();o<<"J "<<std::quoted(p.name)<<' '<<std::quoted(message);broadcast(o.str());return;}}
        if(tag=='Q'||tag=='A'||tag=='V'||tag=='X'){std::uint64_t rev,value=0;if(!(i>>rev)||(tag!='Q'&&tag!='X'&&!(i>>value))||!end(i)){p.tcp.close();return;}if(rev!=revision)return; // Ignore acknowledgements for a replaced map.
            if(tag=='X'){p.transferring=p.installed=p.ready=false;p.confirmed=p.sent=0;dirty=true;return;}
            if(tag=='Q'&&!p.installed&&!p.transferring){p.confirmed=p.sent=0;p.transferring=true;p.ready=false;sendChunk(p);dirty=true;return;}
            if(tag=='A'&&p.transferring&&value==p.sent&&value>p.confirmed){p.confirmed=std::size_t(value);sendChunk(p);dirty=true;return;}
            if(tag=='V'&&value==mapHash){p.installed=true;p.transferring=false;p.confirmed=totalBytes;dirty=true;return;}
            return;
        }
        if(tag=='R'){int value;std::uint64_t rule;if(!(i>>value>>rule)||!end(i)||(value!=0&&value!=1)){p.tcp.close();return;}if(rule==rulesRevision){p.ready=value&&p.installed;dirty=true;}return;}
        int v;if(!(i>>v)||!end(i)){p.tcp.close();return;}if(tag=='T'&&contains(available,v)){p.team=std::uint8_t(v);p.ready=false;dirty=true;return;}if(tag=='U'){if(selectColor(p.team,v)){p.ready=false;dirty=true;}return;}p.tcp.close();return;
    }
    if(mode==State::HostMatch){if(tag=='J'){std::string value;if((i>>std::quoted(value))&&end(i))return;}if(tag=='R'){int value;std::uint64_t rule;if((i>>value>>rule)&&end(i))return;}if(tag=='T'||tag=='U'){int value;if((i>>value)&&end(i))return;}if(tag=='I'){Vehicles::Input input;if(getInput(i,input)&&end(i)){p.input=input;return;}}else if(tag=='C'){Request r;if(getRequest(i,r)&&end(i)&&p.requests.size()<32){p.requests.push_back(r);return;}}}p.tcp.close();
}
void Lan::receiveServer(World& world,const std::string& line){auto i=reader(line);char tag;if(!(i>>tag))throw std::runtime_error("Invalid host message");if(tag=='K'&&end(i))return;
    if(tag=='E'&&mode==State::ClientConnecting)throw std::runtime_error("LAN lobby is full (12 players)");
    if(tag=='W'&&mode==State::ClientMatch){int value;if((i>>value)&&end(i)&&(value==0||value==1)){waitingForPeer=value;return;}throw std::runtime_error("Invalid pause status");}
    if(tag=='N'&&mode==State::ClientMatch){int ms;if((i>>ms)&&end(i)&&ms>=0&&ms<=30000){connectionPing=ms;return;}throw std::runtime_error("Invalid ping result");}
    if(tag=='Z'&&mode==State::ClientMatch&&recovering){unsigned sequence;if((i>>sequence)&&end(i)&&sequence>=tick){recovering=false;reconnectElapsed=retryDelay=0.f;status="LAN connection restored";return;}throw std::runtime_error("Invalid reconnect response");}
    if(tag=='P'){unsigned token;if((i>>token)&&end(i)){server.send("P "+std::to_string(token));return;}throw std::runtime_error("Invalid ping");}
    if(tag=='L'&&(mode==State::ClientConnecting||mode==State::ClientLobby)){int v,n,id;if(!(i>>v>>id>>n)||v!=protocol||id<2||id>maxPlayers||n<2||n>maxTeams)throw std::runtime_error("Incompatible LAN lobby");std::vector<std::uint8_t> teams;for(int j=0;j<n;++j){int t;if(!(i>>t)||t<0||t>=14||contains(teams,t))throw std::runtime_error("Invalid lobby team");teams.push_back(std::uint8_t(t));}
        std::uint64_t rev,hash;std::size_t bytes;int w,h;std::string name;MatchSettings next;
        if(!getColors(i,palette)||!(i>>rev>>hash>>bytes>>w>>h>>std::quoted(name))||rev==0||bytes==0||bytes>maxMapBytes||w<minMapSize||w>maxMapSize||h<minMapSize||h>maxMapSize||!safeText(name,32)||!getSettings(i,next)||!(i>>rulesRevision>>n)||n<1||n>maxPlayers)throw std::runtime_error("Invalid lobby metadata");
        std::vector<Slot> slots;std::array<bool,maxPlayers+1> used{};for(int j=0;j<n;++j){int p,t,r,percent,ping,ai,locked,difficulty;std::string player;if(!(i>>p>>t>>r>>percent>>std::quoted(player)>>ping>>ai>>locked>>difficulty)||p<1||p>maxPlayers||used[p]||!contains(teams,t)||r<0||r>1||percent< -1||percent>100||ping< -1||ping>30000||ai<0||ai>aiTypes||locked<0||locked>1||difficulty<0||difficulty>=aiDifficulties||!safeText(player,24))throw std::runtime_error("Invalid lobby slot");used[p]=true;slots.push_back({unsigned(p),std::uint8_t(t),bool(r),percent,player,ping,ai,bool(locked),difficulty});}if(!end(i)||!used[id])throw std::runtime_error("Invalid lobby data");local=unsigned(id);available=std::move(teams);lobby=std::move(slots);options=next;mode=State::ClientLobby;
        if(revision!=rev||mapHash!=hash){revision=rev;mapHash=hash;totalBytes=bytes;width=w;height=h;title=name;installed=downloading=false;received.clear();findLocalMap();status=installed?"Map installed":"Map required - click Download map";}return;
    }
    if(tag=='M'&&mode==State::ClientLobby){std::uint64_t rev;std::size_t offset;std::string bytes;if(!(i>>rev>>offset>>std::quoted(bytes))||!end(i))throw std::runtime_error("Invalid map chunk");if(rev!=revision)return;if(!downloading||offset!=received.size()||bytes.empty()||bytes.size()>chunkSize||offset+bytes.size()>totalBytes)throw std::runtime_error("Invalid map transfer");received+=bytes;server.send("A "+std::to_string(revision)+" "+std::to_string(received.size()));if(received.size()==totalBytes){if(hashBytes(received)!=mapHash)throw std::runtime_error("Map checksum mismatch");auto stream=reader(received);auto candidate=getMap(stream);if(!end(stream)||candidate.width()!=width||candidate.height()!=height||candidate.spawnTeams()!=available)throw std::runtime_error("Invalid downloaded map");if(!mapDirectory.empty()){try{MapFile(mapDirectory).save(cacheName(mapHash),candidate);}catch(const std::exception& e){downloading=false;received.clear();status=std::string("Cannot save map: ")+e.what();server.send("X "+std::to_string(revision));return;}}map=std::move(candidate);installed=true;downloading=false;received.clear();server.send("V "+std::to_string(revision)+" "+std::to_string(mapHash));status="Map installed";}return;}
    if(tag=='J'&&mode==State::ClientLobby){std::string name,message;if((i>>std::quoted(name)>>std::quoted(message))&&end(i)&&safeText(name,24)&&safeText(message,160)){addChat(name,message);return;}throw std::runtime_error("Invalid chat");}
    if(tag=='S'&&mode==State::ClientLobby){int v,id,n;if(!(i>>v>>id>>n)||v!=protocol||n<2||n>maxPlayers||id<2||id>n)throw std::runtime_error("Invalid match start");std::vector<std::uint8_t> teams;for(int j=0;j<n;++j){int t;if(!(i>>t)||!contains(available,t))throw std::runtime_error("Invalid match team");teams.push_back(std::uint8_t(t));}std::uint64_t rev,hash;if(!getColors(i,palette)||!(i>>rev>>hash)||!getSettings(i,options)||!installed||rev!=revision||hash!=mapHash)throw std::runtime_error("Match map not installed");std::vector<std::string> names;for(int j=0;j<n;++j){std::string name;if(!(i>>std::quoted(name))||!safeText(name,24))throw std::runtime_error("Invalid match player name");names.push_back(name);}if(!(i>>resumeToken)||!resumeToken||!end(i))throw std::runtime_error("Invalid match names or resume token");Vehicles::assignTeamColors(palette);World candidate=world;candidate.startLanMatch(map,teams,unsigned(id));candidate.setInitialResources(options.stock);for(unsigned j=0;j<names.size();++j)candidate.setCallsign(j+1,names[j]);world=std::move(candidate);local=unsigned(id);mode=State::ClientMatch;tick=0;status="LAN match started";return;}
    if((tag=='F'||tag=='D')&&mode==State::ClientMatch&&frames.size()<600){frames.push_back(line);return;}throw std::runtime_error("Unexpected host message");
}
void Lan::poll(World& world,float dt){if(mode==State::Offline||mode==State::Failed)return;timer+=dt;bool heartbeat=timer>=1.f;if(heartbeat)timer=0;
    if(isHost()){
        if(mode==State::HostLobby&&!solo){if(heartbeat)discovery.open(true);auto o=writer();o<<protocol<<' '<<portNumber<<' '<<std::quoted(playerName)<<' '<<std::quoted(title)<<' '<<std::count_if(lobby.begin(),lobby.end(),[](const auto& s){return !s.locked;})<<' '<<freeSlots()<<' '<<available.size();discovery.poll(o.str());if(!discovery.error().empty())status="LAN discovery: "+discovery.error();}
        if(mode==State::HostLobby&&!solo)for(unsigned j=0;j<peers.size();++j){auto& p=peers[j];if(slotTypes[j+2]==0&&!p.tcp.open()&&listener.accept(p.tcp)){p.id=j+2;p.hello=p.ready=p.installed=p.transferring=false;p.confirmed=p.sent=0;p.pingMs=-1;p.awaitingPing=false;p.pingToken=0;p.name.clear();p.silent=0;p.requests.clear();p.input={};}}
        if(mode==State::HostLobby&&!solo&&freeSlots()==0){
            Tcp extra;
            if(listener.accept(extra)){std::vector<std::string> ignored;extra.send("E");extra.poll(ignored);extra.close();}
        }
        for(auto& p:peers){
            if(!p.tcp.open()){
                if(mode==State::HostLobby&&p.hello){p.hello=false;dirty=true;}
                continue;
            }
            std::vector<std::string> messages;p.silent+=dt;
            const bool connected=p.tcp.poll(messages)&&p.silent<=15.f;
            if(!messages.empty())p.silent=0.f;
            if(connected){for(auto& m:messages){receivePeer(p,m);if(!p.tcp.open())break;}}
            else p.tcp.close();
            if(!p.tcp.open()){
                p.input={};p.requests.clear();
                if(mode==State::HostLobby){p.hello=false;dirty=true;}
                continue;
            }
            if(heartbeat&&p.hello){
                p.tcp.send("K");++p.pingToken;p.awaitingPing=true;
                p.pingSent=std::chrono::steady_clock::now();p.tcp.send("P "+std::to_string(p.pingToken));
                if(mode==State::HostMatch&&p.pingMs>=0)p.tcp.send("N "+std::to_string(p.pingMs));
            }
        }
        if(mode==State::HostMatch&&!solo&&!world.matchFinished())pollReconnectHost(world,dt);
        if(mode==State::HostLobby&&dirty)publishLobby();
    }else{
        if(recovering){pollReconnectClient(world,dt);return;}
        if(!server.open()&&mode==State::ClientMatch&&world.matchFinished())return;
        std::vector<std::string> messages;serverSilent+=dt;const bool connected=server.poll(messages)&&serverSilent<=15.f;
        if(!messages.empty())serverSilent=0;
        try{for(auto& m:messages)receiveServer(world,m);}catch(const std::exception& e){fail(e.what());return;}
        if(!connected){if(mode==State::ClientMatch&&!frames.empty())advance(world,0);if(mode==State::ClientMatch&&world.matchFinished()){server.close();return;}if(mode==State::ClientMatch&&resumeToken){retryConnection();return;}auto why=server.error();fail(why.empty()?"Host connection timed out":why);return;}
        if(heartbeat&&server.ready())server.send("K");
    }
}
bool Lan::retryConnection(){
    if(mode!=State::ClientMatch||!resumeToken||serverAddress.empty())return false;
    server.close();frames.clear();recovering=true;reconnectElapsed=retryDelay=0.f;serverSilent=0.f;ownInput={};
    deploymentResolved=true;deployed=false;deploymentNotice="Connection interrupted; retry deployment after reconnect";
    status="Reconnecting to host...";
    return true;
}
void Lan::pollReconnectClient(World& world,float dt){
    reconnectElapsed+=dt;retryDelay-=dt;
    if(reconnectElapsed>25.f){fail("Reconnect deadline expired");return;}
    if(!server.open()&&retryDelay<=0.f){
        retryDelay=1.f;serverSilent=0.f;
        if(server.connect(serverAddress,portNumber)){
            auto o=writer();o<<"Z "<<protocol<<' '<<resumeToken<<' '<<tick;server.send(o.str());
        }
    }
    if(!server.open())return;
    std::vector<std::string> messages;serverSilent+=dt;
    const bool connected=server.poll(messages)&&serverSilent<4.f;
    try{for(auto& message:messages)receiveServer(world,message);}
    catch(const std::exception& e){fail(e.what());return;}
    if(!connected)server.close();
    if(!recovering&&!connected){retryConnection();return;}
}
void Lan::pollReconnectHost(World& world,float dt){
    auto missing=[&]{return std::any_of(peers.begin(),peers.end(),[](const Peer& p){return p.hello&&!p.tcp.open();});};
    if(missing()&&!waitingForPeer){
        waitingForPeer=true;reconnectElapsed=0.f;accumulated=0.f;ownInput={};
        for(auto& p:peers){p.input={};p.requests.clear();}
        broadcast("W 1");status="Waiting for disconnected LAN player";
    }
    if(waitingForPeer){
        reconnectElapsed+=dt;
        if(reconnectElapsed>25.f){fail("Player reconnect deadline expired");return;}
    }
    if(!reconnectCandidate.open()&&listener.accept(reconnectCandidate))candidateAge=0.f;
    if(reconnectCandidate.open()){
        candidateAge+=dt;std::vector<std::string> messages;
        if(!reconnectCandidate.poll(messages)||candidateAge>3.f){reconnectCandidate.close();}
        else if(!messages.empty()){
            auto i=reader(messages.front());char tag;int version;std::uint64_t token;unsigned last;
            if(messages.size()!=1||!(i>>tag>>version>>token>>last)||tag!='Z'||version!=protocol||!end(i)||last>tick||tick-last>history.size()){reconnectCandidate.close();}
            else{
                auto p=std::find_if(peers.begin(),peers.end(),[&](const Peer& peer){return peer.hello&&!peer.tcp.open()&&peer.resumeToken==token;});
                if(p==peers.end())reconnectCandidate.close();
                else{
                    p->tcp.swap(reconnectCandidate);p->silent=0.f;p->input={};p->requests.clear();p->awaitingPing=false;
                    auto o=writer();o<<"Z "<<tick;p->tcp.send(o.str());
                    for(const auto& frame:history)if(frame.tick>last)p->tcp.send(frame.line);
                    p->tcp.send("D "+std::to_string(tick)+" "+std::to_string(stateDigest(world)));
                    p->tcp.send("W "+std::to_string(waitingForPeer));
                }
            }
        }
    }
    if(waitingForPeer&&!missing()){
        waitingForPeer=false;reconnectElapsed=0.f;status="LAN connection restored";broadcast("W 0");
    }
}
void Lan::updateInput(Vehicles::Input input){if(!inMatch()||reconnecting())return;input.aim=std::remainder(input.aim,360.f);ownInput=input;if(mode==State::ClientMatch){auto o=writer();o<<'I';putInput(o,input);server.send(o.str());}}
void Lan::request(Request r){if(!inMatch()||reconnecting())return;r.aim=std::remainder(r.aim,360.f);auto o=writer();o<<'C';putRequest(o,r);if(mode==State::ClientMatch)server.send(o.str());else if(ownRequests.size()<32)ownRequests.push_back(r);}
std::string Lan::frame(World& world){auto o=writer();unsigned n=1;for(auto& p:peers)if(p.hello&&p.tcp.open())++n;n+=unsigned(matchBots.size());o<<"F "<<tick+1<<' '<<n;auto add=[&](unsigned id,Vehicles::Input input,std::vector<Request>& requests){o<<' '<<id;putInput(o,input);o<<' '<<requests.size();for(auto r:requests)putRequest(o,r);requests.clear();};add(1,ownInput,ownRequests);for(auto& p:peers)if(p.hello&&p.tcp.open())add(p.id,p.input,p.requests);
    for(auto bot:matchBots){auto order=commanderAI.decide(world,bot.id,bot.profile,tick,bot.difficulty);std::vector<Request> requests;
        if(order.deploy!=Object::None)requests.push_back({Request::Deploy,int(order.deploy),int(order.vehicle),0});
        if(order.build>=0)requests.push_back({Request::Build,order.build,0,0});
        for(auto action:order.actions)requests.push_back({Request::Action,int(action.first),0,action.second});
        add(bot.id,order.input,requests);
    }return o.str();}
bool Lan::apply(World& world,const std::string& line){auto i=reader(line);char tag;unsigned sequence,n;if(!(i>>tag>>sequence>>n)||tag!='F'||sequence!=tick+1||n!=world.playerCount())return false;struct Batch{PlayerId id;Vehicles::Input input;std::vector<Request> requests;};std::vector<Batch> batches;batches.reserve(n);std::array<bool,maxPlayers+1> used{};
    for(unsigned j=0;j<n;++j){Batch b{};unsigned count;if(!(i>>b.id)||b.id<1||b.id>maxPlayers||used[b.id]||!world.hasPlayer(b.id)||!getInput(i,b.input)||!(i>>count)||count>32)return false;used[b.id]=true;for(unsigned k=0;k<count;++k){Request r;if(!getRequest(i,r))return false;b.requests.push_back(r);}batches.push_back(std::move(b));}if(!end(i))return false;
    std::vector<PlayerInput> inputs;inputs.reserve(n);for(auto& b:batches){for(auto r:b.requests){const char* result=nullptr;switch(r.kind){case Request::Action:result=world.command(b.id,Action(r.a),r.aim);break;case Request::Build:result=world.startConstruction(b.id,r.a);break;case Request::Deploy:result=world.deployPlayer(b.id,Object(r.a),Object(r.b));break;case Request::Order:result=world.issueTeamOrder(b.id,TeamOrderType(int(r.aim)),{float(r.a),float(r.b)});break;}if(b.id==local){
            if(r.kind==Request::Deploy){deploymentResolved=true;deployed=!result;deploymentNotice=result?result:"Deployment complete";}
            else notice=result?result:"Construction started";
        }}inputs.push_back({b.id,b.input});}world.stepPlayers(inputs,Engine::FixedStep::interval);++tick;return true;
}
unsigned Lan::advance(World& world,float dt){
    unsigned count=0;
    if(mode==State::HostMatch){
        if(world.matchFinished()||waitingForPeer)return 0;
        accumulated+=std::clamp(dt,0.f,.1f);
        while(accumulated>=Engine::FixedStep::interval&&!world.matchFinished()){
            auto line=frame(world);if(!apply(world,line)){fail("Host frame validation failed");return count;}
            // Een lokale partij heeft geen netwerkclient die kan hervatten.
            // Vermijd de volledige kaartcontrole elke seconde en de replaykopieën.
            if (!solo) {
                history.push_back({tick,line});
                if (history.size()>240) history.pop_front();
                broadcast(line);
                if (tick%60==0 || world.matchFinished())
                    broadcast("D "+std::to_string(tick)+" "+std::to_string(stateDigest(world)));
            }
            accumulated-=Engine::FixedStep::interval;++count;
        }
    }else if(mode==State::ClientMatch){
        // Move the queue out so error handling may safely clear the session.
        auto queued=std::move(frames);frames.clear();
        for(const auto& line:queued){
            if(!line.empty()&&line.front()=='D'){
                auto i=reader(line);char tag;unsigned sequence;std::uint64_t digest;
                if(!(i>>tag>>sequence>>digest)||!end(i)||sequence!=tick||digest!=stateDigest(world)){fail("LAN simulation desynchronized; use identical game builds and assets");return count;}
            }else{if(!apply(world,line)){fail("LAN simulation frame mismatch");return count;}++count;}
        }
    }
    return count;
}
}

