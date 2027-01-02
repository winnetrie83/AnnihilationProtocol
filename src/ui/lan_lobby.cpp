#include "lan_lobby.hpp"
#include "ui_text.hpp"
#include "map_file.hpp"
#include "match_map_selection.hpp"
#include "map_paths.hpp"
#include "world_renderer.hpp"
#include <algorithm>
#include <cmath>
#include <random>
namespace UI {
namespace {
constexpr Color cyan=Theme::info,amber=Theme::warning,mint=Theme::success,muted=Theme::muted,ink=Theme::background;
constexpr std::array<Color,14> teamSwatches{{{54,146,255,255},{232,71,71,255},{62,190,102,255},{88,98,110,255},{201,178,126,255},{245,140,58,255},{235,213,83,255},{166,100,218,255},{71,197,219,255},{232,125,194,255},{235,235,235,255},{126,151,65,255},{151,102,68,255},{48,52,58,255}}};
std::filesystem::path mapsPath(){return Battlefield::customMapDirectory();}
Rectangle inset(Rectangle r,float x,float y){return {r.x+x,r.y+y,r.width-2*x,r.height-2*y};}
void text(const std::string& s,Rectangle r,int size=16,Color c=RAYWHITE,bool center=false){Skin::label(s.c_str(),r,size,c,center);}
std::string colorName(unsigned c){auto name=std::string(Vehicles::teamColorNames.at(c));name[0]=char(name[0]-'a'+'A');return name;}
void swatch(Rectangle r,unsigned c){DrawRectangleRec(r,teamSwatches.at(c));DrawRectangleLinesEx(r,1,muted);}
}
LanLobby::LanLobby(const Rendering::GameAssets& source):assets(source){
    const char* names[]={"multiplayer","singleplayer","checkmark","gear","information","home","locked","trophy","arrowLeft","arrowRight","next","cross","menuList","signal3","download"};
    for(int i=0;i<IconCount;++i)symbols[i]=icons.load(assets.root()/"Lobby"/(std::string(names[i])+".png"));
}
LanLobby::~LanLobby(){clearPreview();}
void LanLobby::clearPreview(){if(preview.id)UnloadRenderTexture(preview);preview={};previewRevision=0;}
void LanLobby::open(bool host,Network::Lan& lan,const std::string& commander){
    search.cancel();
    name=commander;selectedHost.clear();hostOffset=0;
    clearPreview();hosting=host;mapIndex=0;settingsOpen=colorsOpen=false;focus=Address;chatOffset=0;chatText.clear();feedback.clear();lan.close();lan.setMapDirectory(mapsPath());
    if(host){lan.setName(name);maps=Battlefield::MapFile(mapsPath()).list();lan.host(Battlefield::MapData::teamScenario());}
}
void LanLobby::chooseMap(int direction) {
    try {
        if (search.start(Battlefield::MapFile(mapsPath()), maps, mapIndex, direction))
            feedback = "Checking map files...";
    } catch (const std::exception& e) {
        feedback = std::string("Cannot start map search: ") + e.what();
    }
}

void LanLobby::finishMapSearch(Network::Lan& lan) {
    // Vereiste 48: 48. useful exception handling
    // future::get geeft fouten van de worker hier door. De vorige kaart blijft
    // geselecteerd als het lezen faalt. Alleen de host publiceert een geldige kaart.
    std::optional<Battlefield::MapSearchResult> result;
    try {
        result = search.poll();
    } catch (const std::exception& e) {
        feedback = std::string("Map search failed: ") + e.what();
        return;
    }
    if (!result) return;
    const auto& choice = result->choice;
    const int skipped = result->skipped;
    if(!choice){
        feedback=skipped?"No other match maps (need 2+ team HQs or valid files)":"No other maps found";
        return;
    }
    const int next=choice->index;
    if(lan.setMap(choice->map,next?maps[next-1]:"Team template")){
        mapIndex=next;
        feedback=skipped?std::to_string(skipped)+" editor-only or invalid map(s) skipped":"";
    }else feedback=lan.message();
}
void LanLobby::refreshPreview(const Network::Lan& lan){
    const auto* map=lan.preview();if(!map){clearPreview();return;}
    if(preview.id&&previewRevision==lan.mapVersion()&&previewColors==lan.colors()&&previewRandom==lan.settings().randomSpawn)return;
    clearPreview();const float scale=512.f/(std::max(map->width(),map->height())*Battlefield::tile);
    const int w=std::max(1,int(map->width()*Battlefield::tile*scale)),h=std::max(1,int(map->height()*Battlefield::tile*scale));
    preview=LoadRenderTexture(w,h);if(!preview.id)return;
    previewRevision=lan.mapVersion();previewColors=lan.colors();previewRandom=lan.settings().randomSpawn;
    const Vehicles::PreviewPalette previewPalette(lan.colors());
    BeginTextureMode(preview);ClearBackground(ink);Camera2D camera{};camera.zoom=scale;BeginMode2D(camera);
    using namespace Battlefield;
    for(int y=0;y<map->height();++y)for(int x=0;x<map->width();++x){const auto& c=map->at(x,y);const auto t=assets.terrain[int(c.terrain)];DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{float(x*tile),float(y*tile),float(tile),float(tile)},{0,0},0,WHITE);}
    for(int y=0;y<map->objectRows();++y)for(int x=0;x<map->width();++x){auto c=map->at(x,y);if(previewRandom)c.team=neutralTeam;Rendering::drawObject(c,assets,float(x*tile+c.offsetX),float(map->physicalY(y)*tile+c.offsetY));}
    for(int y=0;y<map->objectRows();++y)for(int x=0;x<map->width();++x){auto c=map->at(x,y);if(previewRandom)c.team=neutralTeam;Rendering::drawObjectOverlay(c,assets,float(x*tile+c.offsetX),float(map->physicalY(y)*tile+c.offsetY));}
    EndMode2D();
    // HQ markers remain legible on large maps even when the sprites are tiny.
    for(int y=0;y<map->objectRows();++y)for(int x=0;x<map->width();++x){const auto& c=map->at(x,y);if(c.object==Object::MainBuilding&&c.team<neutralTeam){float px=(x*tile+c.offsetX)*scale,py=(map->physicalY(y)*tile+c.offsetY)*scale;Color color=previewRandom?Theme::muted:teamSwatches[lan.colors()[c.team]];DrawCircleLines(int(px),int(py),std::max(6.f,spawnRadius*scale),color);DrawCircle(int(px),int(py),4,color);UI::drawText(TextFormat("HQ %u",unsigned(c.team)+1),int(px+6),int(py-10),10,color);}}
    EndTextureMode();
}
void LanLobby::section(const Skin& skin,Rectangle r,const char* title,Icon icon,int size)const{
    skin.header(r);
    Skin::icon(symbols[icon],{r.x+12,r.y+7,22,22},RAYWHITE);text(title,{r.x+41,r.y+3,r.width-50,30},size);
}
bool LanLobby::button(const Skin& skin,Rectangle r,const char* title,Icon icon,Color accent,bool enabled)const{
    const bool hit=skin.buttonFace(r,accent,enabled);
    const float i=std::max(0.f,std::min(23.f,r.height-10));if(icon!=IconCount)Skin::icon(symbols[icon],{r.x+8,r.y+(r.height-i)/2,i,i},enabled?RAYWHITE:muted);
    const float start=icon==IconCount?5:i+13;
    text(title,{r.x+start,r.y+3,r.width-start-5,r.height-6},18,enabled?RAYWHITE:muted,true);
    return hit;
}
void LanLobby::input(const Skin& skin,Rectangle r,std::string& value,Focus field,const char* hint,bool enabled){
    if(enabled&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(GetMousePosition(),r))focus=field;
    if(enabled&&focus==field){for(int c=GetCharPressed();c;c=GetCharPressed())if(c>=32&&c<=126&&value.size()<(field==Chat?160u:field==Address?15u:10u)&&(field!=Address||((c>='0'&&c<='9')||c=='.')))value+=char(c);if(IsKeyPressed(KEY_BACKSPACE)&&!value.empty())value.pop_back();if(IsKeyDown(KEY_LEFT_CONTROL)&&IsKeyPressed(KEY_A))value.clear();}
    skin.field(r,enabled&&focus==field);
    if(enabled&&focus!=field&&CheckCollisionPointRec(GetMousePosition(),r))DrawRectangleLinesEx(r,1,Fade(Theme::glow,Theme::glowStrength));
    text(value.empty()?hint:value,inset(r,9,3),16,value.empty()?muted:RAYWHITE);
}
bool LanLobby::draw(Network::Lan& lan,Battlefield::World& world,const Skin& skin,int sw,int sh){
    using State=Network::Lan::State;
    const bool active=lan.state()==State::HostLobby||lan.state()==State::ClientLobby;
    if (hosting && lan.state() == State::HostLobby) finishMapSearch(lan);
    else search.cancel();
    if(active)refreshPreview(lan);else {clearPreview();settingsOpen=colorsOpen=false;}
    DrawRectangleRec({0,0,float(sw),float(sh)},Theme::background);
    const float w=float(sw),h=float(sh),m=12,g=10;
    // Wide command-console header. Actual tank sprites instead of baked concept art.
    skin.panel({m,6,w-2*m,70});
    Skin::icon(assets.unitBody(Battlefield::Object::HeavyTank,0),{20,7,72,64},Fade(WHITE,.85f));
    Skin::icon(assets.unitBody(Battlefield::Object::MammothTank,1),{w-92,7,72,64},Fade(WHITE,.85f));
    text("ANNIHILATION PROTOCOL",{110,5,w-220,40},34,RAYWHITE,true);
    text(lan.singleplayer()?"SINGLEPLAYER / COMMAND LOBBY":"LAN MULTIPLAYER / COMMAND LOBBY",{110,46,w-220,25},18,Theme::muted,true);
    if(!active){
        Rectangle r{m,86,w*.62f-m,h-155},details{r.x+r.width+g,86,w-r.width-2*m-g,h-155};
        section(skin,r,"LAN SERVER BROWSER",Players,22);section(skin,details,"HOST DETAILS",Info,20);
        if(!hosting&&(lan.state()==State::Offline||lan.state()==State::Failed)){
            lan.browse();const auto& hosts=lan.hosts();
            text("Commander: "+name,{r.x+14,r.y+42,r.width-28,28},18);
            text("HOST / ADDRESS",{r.x+14,r.y+74,r.width*.50f,25},14,muted);text("USED / FREE",{r.x+r.width*.54f,r.y+74,r.width*.24f,25},14,muted);text("PING",{r.x+r.width*.81f,r.y+74,r.width*.17f,25},14,muted);
            int visible=std::max(1,int((r.height-155)/35));Rectangle list{r.x+10,r.y+100,r.width-20,visible*35.f};if(CheckCollisionPointRec(GetMousePosition(),list))hostOffset-=int(GetMouseWheelMove());hostOffset=std::clamp(hostOffset,0,std::max(0,int(hosts.size())-visible));
            const Network::HostInfo* selected=nullptr;for(auto& host:hosts)if(host.address==selectedHost&&host.port==selectedPort)selected=&host;
            for(int i=hostOffset;i<int(hosts.size())&&i<hostOffset+visible;++i){auto& host=hosts[i];float y=list.y+(i-hostOffset)*35;Rectangle row{list.x,y,list.width,32};if(skin.buttonFace(row,selected==&host?Theme::start:Theme::button)){selectedHost=host.address;selectedPort=host.port;selected=&host;}text(host.name+" / "+host.address,{row.x+8,y,row.width*.52f-8,32},15);text(TextFormat("%d / %d",host.used,host.free),{row.x+row.width*.54f,y,row.width*.24f,32},15);text(TextFormat("%d ms",host.ping),{row.x+row.width*.81f,y,row.width*.18f,32},14,mint);}
            if(hosts.empty())text("Searching for LAN hosts...",{r.x+15,r.y+115,r.width-30,30},18,muted,true);
            if(selected){text(selected->name,{details.x+14,details.y+48,details.width-28,32},24);text("Map: "+selected->map,{details.x+14,details.y+90,details.width-28,30},18);text("Skirmish / Last Team Standing",{details.x+14,details.y+125,details.width-28,30},16);text(TextFormat("%d teams | %d occupied | %d free",selected->teams,selected->used,selected->free),{details.x+14,details.y+160,details.width-28,30},16);}
            else text("Select a host",{details.x+14,details.y+48,details.width-28,32},18,muted);
            bool connect=button(skin,{r.x+14,r.y+r.height-46,r.width-28,34},"JOIN HOST",Play,Theme::start,selected&&selected->free>0);
            text("Direct IPv4 address",{details.x+14,details.y+210,details.width-28,24},17);input(skin,{details.x+14,details.y+238,details.width-28,34},address,Address,"127.0.0.1");
            bool direct=button(skin,{details.x+14,details.y+280,details.width-28,34},"DIRECT JOIN",Play,Theme::download,!address.empty());
            if(connect){address=selectedHost;lan.setName(name);lan.join(address,selectedPort);}else if(direct){lan.setName(name);lan.join(address);}
        }else if(hosting&&lan.state()==State::Failed){if(button(skin,{r.x+20,r.y+115,r.width-40,40},"RETRY HOSTING",Play,Theme::download))open(true,lan,name);}
        else text("Connecting to LAN host...",{r.x+20,r.y+90,r.width-40,45},20,cyan,true);
        text(lan.message(),{details.x+10,details.y+details.height-44,details.width-20,34},15,lan.state()==State::Failed?RED:muted,true);
        if(button(skin,{m,h-52,144,36},"BACK",Left,muted)||IsKeyPressed(KEY_ESCAPE)){search.cancel();lan.close();return true;}return false;
    }
    const bool free=!settingsOpen&&!colorsOpen;
    const float top=86,chatH=std::clamp(h*.27f,150.f,300.f),bottom=h-24-g-chatH,mainH=bottom-top,leftW=std::floor((w-2*m-2*g)*.28f),rightW=std::floor((w-2*m-2*g)*.24f),centerW=w-2*m-2*g-leftW-rightW;
    Rectangle left{m,top,leftW,mainH},center{left.x+left.width+g,top,centerW,mainH},right{center.x+center.width+g,top,rightW,mainH};
    section(skin,left,"BATTLEFIELD",Home,18);section(skin,center,"PLAYER ROSTER",Players,18);section(skin,right,"MATCH INTEL",Info,18);
    const float previewHeight=std::max(60.f,left.height-167);
    Rectangle area{left.x+10,left.y+46,left.width-20,previewHeight};skin.field(area);
    if(lan.preview()&&preview.id){const float scale=std::min((area.width-8)/preview.texture.width,(area.height-8)/preview.texture.height);float pw=preview.texture.width*scale,ph=preview.texture.height*scale;DrawTexturePro(preview.texture,{0,0,float(preview.texture.width),-float(preview.texture.height)},{area.x+(area.width-pw)/2,area.y+(area.height-ph)/2,pw,ph},{0,0},0,WHITE);}
    else{Skin::icon(symbols[Lock],{area.x+area.width/2-20,area.y+area.height/2-44,40,40},muted);text(lan.downloadingMap()?"Receiving map...":"Preview locked",{area.x+5,area.y+area.height/2,area.width-10,22},17,muted,true);if(lan.downloadingMap())skin.bar({area.x+15,area.y+area.height/2+27,area.width-30,12},lan.downloadPercent()/100.f,false,true);}
    const float mapY=area.y+area.height+7;
    if (hosting) {
        const bool selectable = free && !search.busy();
        if (button(skin,{left.x+10,mapY,30,30},"",Left,cyan,selectable)) chooseMap(-1);
        if (button(skin,{left.x+left.width-40,mapY,30,30},"",Right,cyan,selectable)) chooseMap(1);
    }
    text(lan.mapTitle(),{left.x+(hosting?44:10),mapY,left.width-(hosting?88:20),30},21,RAYWHITE,true);
    text(TextFormat("%d x %d tiles   |   %d teams",lan.mapWidth(),lan.mapHeight(),int(lan.teams().size())),{left.x+10,mapY+32,left.width-20,24},15,muted,true);
    if(search.busy())text("LOADING MAP...",{left.x+10,mapY+60,left.width-20,31},18,cyan,true);
    else if(lan.preview())text("MAP INSTALLED",{left.x+10,mapY+60,left.width-20,31},18,mint,true);
    else if(button(skin,{left.x+10,mapY+58,left.width-20,36},lan.downloadingMap()?TextFormat("DOWNLOADING %d%%",lan.downloadPercent()):"DOWNLOAD MAP",Download,Theme::download,free&&!lan.downloadingMap()))lan.downloadMap();
    const auto& roster=lan.roster();auto own=std::find_if(roster.begin(),roster.end(),[&](const auto& s){return s.id==lan.localId();});const bool ready=own!=roster.end()&&own->ready,verified=own!=roster.end()&&own->mapPercent==100&&lan.preview();
    const float rowH=std::min(45.f,(center.height-76)/Battlefield::maxPlayers),cw=center.width-20;
    auto col=[&](float fraction){return center.x+10+cw*fraction;};
    text("PLAYER",{col(.06f),top+43,cw*.28f,23},14,muted);text("COLOR",{col(.34f),top+43,cw*.20f,23},14,muted);text("PING / AI LEVEL",{col(.55f),top+43,cw*.21f,23},12,muted);text("MAP",{col(.76f),top+43,cw*.10f,23},12,muted);text("READY",{col(.87f),top+43,cw*.13f,23},14,muted);
    for(int row=0;row<Battlefield::maxPlayers;++row){const float y=top+70+row*rowH;Rectangle r{center.x+9,y,center.width-18,rowH-2};skin.field(r);
        auto slot=std::find_if(roster.begin(),roster.end(),[&](const auto& s){return s.id==unsigned(row+1);});
        if(slot==roster.end()||slot->locked){text(TextFormat("%d   %s",row+1,slot!=roster.end()?"Locked":lan.singleplayer()?"Local slot":"Open slot"),{r.x+8,y,cw*.32f,r.height},15,muted);if(hosting){if(button(skin,{col(.34f),y+2,cw*.24f,r.height-4},slot==roster.end()?"LOCK":"UNLOCK",IconCount,Theme::button,free))lan.setSlot(row+1,slot==roster.end()?-1:0);if(button(skin,{col(.60f),y+2,cw*.36f,r.height-4},"ADD AI",IconCount,Theme::download,free))lan.setSlot(row+1,1);}continue;}
        const unsigned color=lan.colors()[slot->team];DrawRectangleRec({r.x,y,3,r.height},teamSwatches[color]);
        text(std::to_string(row+1),{col(.012f),y,cw*.04f,r.height},14,muted);
        if(slot->ai){
            const auto profile=Battlefield::aiName(slot->ai),difficulty=Battlefield::aiDifficultyName(slot->difficulty);
            const Rectangle pr{col(.06f),y+2,cw*.26f,r.height-4},tr{col(.34f),y+2,cw*.20f,r.height-4},
                            dr{col(.56f),y+2,cw*.24f,r.height-4},rr{col(.82f),y+2,cw*.16f,r.height-4};
            if(hosting){
                if(button(skin,pr,profile,IconCount,Theme::button,free))lan.setSlot(slot->id,slot->ai%Battlefield::aiTypes+1);
                if(button(skin,tr,colorName(color).c_str(),IconCount,Theme::download,free))lan.cycleBotTeam(slot->id);
                if(button(skin,dr,difficulty,IconCount,Theme::button,free))lan.cycleBotDifficulty(slot->id);
                if(button(skin,rr,"X",IconCount,Theme::warning,free))lan.setSlot(slot->id,0);
            }else{
                text(profile,pr,15);text(colorName(color),tr,14);text(difficulty,dr,14,cyan);skin.check(rr,true);
            }
            continue;
        }
        std::string player=slot->name+(slot->id==1?" [H]":"")+(slot->id==lan.localId()?" (you)":"");text(player,{col(.06f),y,cw*.27f,r.height},17);
        Rectangle cr{col(.34f),y+3,cw*.20f,r.height-6};if(slot->id==lan.localId()&&button(skin,cr,"",IconCount,cyan,free))colorsOpen=true;
        const float sq=std::max(4.f,std::min(18.f,cr.height-4));swatch({cr.x+4,cr.y+(cr.height-sq)/2,sq,sq},color);text(colorName(color),{cr.x+sq+8,cr.y,cr.width-sq-10,cr.height},14);
        text(slot->pingMs<0?"--":std::to_string(slot->pingMs)+" ms",{col(.55f),y,cw*.10f,r.height},13,slot->pingMs<0?muted:slot->pingMs<100?mint:amber);
        Rectangle mr{col(.65f),y,cw*.21f,r.height};if(slot->mapPercent==100)text("Installed",mr,14,mint);else if(slot->mapPercent<0)text("Required",mr,14,amber);else {text(TextFormat("DL %d%%",slot->mapPercent),{mr.x,mr.y,mr.width,mr.height*.65f},14,cyan);skin.bar({mr.x,mr.y+mr.height*.68f,mr.width-5,std::max(3.f,mr.height*.22f)},slot->mapPercent/100.f,false,true);}
        const float checkSize=std::min(19.f,r.height-2);skin.check({col(.90f),y+(r.height-checkSize)/2,checkSize,checkSize},slot->ready);
    }
    float ry=right.y+47;const float row=std::clamp((right.height-137)/11.f,12.f,32.f);
    auto info=[&](const std::string& key,const std::string& val,Color color=Theme::text){text(key,{right.x+10,ry,right.width*.49f-10,row},15,muted);text(val,{right.x+right.width*.48f,ry,right.width*.52f-10,row},15,color);ry+=row;};
    info("Game type","Skirmish");info("Victory","Last team standing");info("HQ radius","300 px");info("Fog of war",lan.settings().fog?"Enabled":"Disabled");info("Capture","Enabled",mint);info("Construction","Enabled",mint);info("Friendly fire","Disabled");info("Credits",std::to_string(lan.settings().stock[0]));info("Metal / EL",std::to_string(lan.settings().stock[1])+" / "+std::to_string(lan.settings().stock[2]));info("Oil",std::to_string(lan.settings().stock[3]));info("Players",std::to_string(std::count_if(roster.begin(),roster.end(),[](const auto& s){return !s.locked;}))+" / "+std::to_string(Battlefield::maxPlayers));
    if(hosting){Rectangle soloBox{right.x+10,right.y+right.height-79,right.width-20,31};if(button(skin,soloBox,lan.singleplayer()?"SINGLEPLAYER: ON":"SINGLEPLAYER: OFF",IconCount,lan.singleplayer()?Theme::ready:Theme::button,free)){if(!lan.setSingleplayer(!lan.singleplayer()))feedback="Disconnect clients before switching to singleplayer.";else feedback.clear();}skin.check({soloBox.x+5,soloBox.y+6,18,18},lan.singleplayer());}
    if(hosting&&button(skin,{right.x+10,right.y+right.height-43,right.width-20,33},"GAME SETTINGS",Gear,cyan,free)){draft=lan.settings();draftColors=lan.colors();focus=None;settingsOpen=true;}
    if(!hosting)text("Host controls settings",{right.x+10,right.y+right.height-40,right.width-20,30},14,muted,true);
    // Chat / action strip: keep all input within its own area.
    Rectangle chat{m,bottom+g,w*.59f-2*m,chatH-g},actions{chat.x+chat.width+g,bottom+g,w-chat.width-2*m-g,chatH-g};
    section(skin,chat,"LOBBY CHAT",List,16);const auto& messages=lan.chat();
    Rectangle history{chat.x+10,chat.y+40,chat.width-20,chat.height-82};skin.field(history);
    const int lineHeight=20,visible=std::max(1,int((history.height-8)/lineHeight));
    if(free&&CheckCollisionPointRec(GetMousePosition(),history))chatOffset-=int(GetMouseWheelMove());
    chatOffset=std::clamp(chatOffset,0,std::max(0,int(messages.size())-visible));
    int end=std::max(0,int(messages.size())-chatOffset),first=std::max(0,end-visible);
    for(int i=first;i<end;++i){const auto& line=messages[i];text(line.name+":  "+line.text,{history.x+8,history.y+4+(i-first)*float(lineHeight),history.width-16,float(lineHeight)},15,RAYWHITE);}
    if(messages.empty())text("No messages yet. Say hello!",inset(history,8,4),15,muted,true);
    const float inputY=chat.y+chat.height-34;
    input(skin,{chat.x+10,inputY,chat.width-90,26},chatText,Chat,"Type a message...",free);if(button(skin,{chat.x+chat.width-75,inputY,65,26},"SEND",IconCount,cyan,free&&!chatText.empty())||(free&&focus==Chat&&!chatText.empty()&&IsKeyPressed(KEY_ENTER))){lan.sendChat(chatText);chatText.clear();chatOffset=0;}
    section(skin,actions,"MATCH CONTROL",Play,16);const float aw=(actions.width-28)/3,ay=actions.y+43;
    if(button(skin,{actions.x+8,ay,aw,49},ready?"NOT READY":"READY",Check,Theme::ready,free&&verified))lan.setReady(!ready);
    if(button(skin,{actions.x+14+aw,ay,aw,49},hosting?"START MATCH":"HOST STARTS",Play,Theme::start,free&&hosting&&!search.busy()&&lan.canStart()))lan.start(world);
    if(button(skin,{actions.x+20+aw*2,ay,aw,49},"BACK",Left,muted,free)||(free&&IsKeyPressed(KEY_ESCAPE))){search.cancel();lan.close();return true;}
    text(feedback.empty()?(hosting?"All teams need players; everyone must be ready":lan.message()):feedback,{actions.x+9,ay+55,actions.width-18,32},14,muted,true);
    skin.field({0,h-24,w,24});text(std::string(hosting?(lan.singleplayer()?"SINGLEPLAYER  |  LOCAL MATCH":"HOST  |  TCP 27643  |  ipconfig for local IP"):"CONNECTED  |  "+address+":27643"),{m,h-24,w*.60f,24},13,muted);text(TextFormat("LAN PROTOCOL %d  /  v0.5.3",Network::lanProtocol),{w*.66f,h-24,w*.34f-m,24},13,cyan,true);
    if(!free){if(settingsOpen)drawSettings(lan,skin,sw,sh);else if(colorsOpen)drawColors(lan,skin,sw,sh);}
    return false;
}
void LanLobby::drawSettings(Network::Lan& lan,const Skin& skin,int sw,int sh){
    DrawRectangle(0,0,sw,sh,Fade(BLACK,Theme::modalOpacity));const float w=std::min(640.f,float(sw-28)),h=std::min(550.f,float(sh-30));Rectangle r{(sw-w)/2,(sh-h)/2,w,h};section(skin,r,"GAME SETTINGS  /  HOST ONLY",Gear,22);
    float y=r.y+52;for(std::size_t i=0;i<draft.stock.size();++i){text(std::string("Starting ")+Economy::names[i],{r.x+16,y,w*.48f-16,32},18);const int step=i==0?100:10;const float bx=r.x+w*.50f,bw=w*.17f;if(button(skin,{bx,y,42,30},"-",IconCount,cyan,draft.stock[i]>0))draft.stock[i]=std::max(0,draft.stock[i]-step);text(std::to_string(draft.stock[i]),{bx+44,y,bw,30},19,RAYWHITE,true);if(button(skin,{bx+46+bw,y,42,30},"+",IconCount,cyan,draft.stock[i]<10000))draft.stock[i]=std::min(10000,draft.stock[i]+step);y+=36;}
    text("Fog of war (visibility)",{r.x+16,y,w*.5f-16,32},18);if(button(skin,{r.x+w*.50f,y,w*.46f,30},draft.fog?"ENABLED":"DISABLED",IconCount,draft.fog?Theme::ready:Theme::button)){draft.fog=!draft.fog;skin.selectionSound();}skin.check({r.x+w*.50f+8,y+5,20,20},draft.fog);y+=41;
    if(button(skin,{r.x+16,y,w-32,31},draft.randomSpawn?"RANDOM SPAWNS: ON":"RANDOM SPAWNS: OFF",IconCount,draft.randomSpawn?Theme::ready:Theme::button))draft.randomSpawn=!draft.randomSpawn;
    y+=37;
    text(draft.randomSpawn?"Spawn locations hidden until match starts":"MANUAL SPAWN COLOR ASSIGNMENTS",{r.x+16,y,w-32,24},17,cyan);y+=27;
    const auto& teams=lan.teams();const float cellW=(w-32)/4;for(std::size_t j=0;j<teams.size();++j){auto team=teams[j];float x=r.x+16+j*cellW;auto c=draftColors[team];if(button(skin,{x,y,cellW-5,30},TextFormat("T%d  %s",team+1,colorName(c).c_str()),IconCount,teamSwatches[c],!draft.randomSpawn))std::swap(draftColors[team],draftColors[teams[(j+1)%teams.size()]]);}
    text("Click a spawn to swap its color. Player colors stay the same.",{r.x+16,y+38,w-32,24},13,muted);
    if(button(skin,{r.x+16,r.y+h-48,(w-40)/2,35},"CANCEL",Cross,muted)||IsKeyPressed(KEY_ESCAPE))settingsOpen=false;
    if(button(skin,{r.x+w/2+4,r.y+h-48,(w-40)/2,35},"APPLY",Check,Theme::start)){if(draft.randomSpawn||lan.setSpawnColors(draftColors)){lan.setSettings(draft);feedback.clear();}else feedback="Team colors changed; reopen settings and try again.";settingsOpen=false;}
}
void LanLobby::drawColors(Network::Lan& lan,const Skin& skin,int sw,int sh){
    DrawRectangle(0,0,sw,sh,Fade(BLACK,Theme::modalOpacity));Rectangle r{sw/2.f-240,sh/2.f-160,480,320};section(skin,r,"CHOOSE YOUR TEAM COLOR",Players,20);
    const auto& slots=lan.roster();const auto own=std::find_if(slots.begin(),slots.end(),[&](const auto& s){return s.id==lan.localId();});
    for(unsigned i=0;i<14;++i){float x=r.x+16+(i%4)*112,y=r.y+52+(i/4)*48;bool enabled=lan.colorAllowed(lan.localId(),int(i));Rectangle b{x,y,105,42};if(button(skin,b,"",IconCount,teamSwatches[i],enabled)){lan.chooseColor(std::uint8_t(i));skin.selectionSound();colorsOpen=false;}swatch({x+7,y+11,20,20},i);text(colorName(i),{x+33,y,68,42},15,enabled?RAYWHITE:muted);if(own!=slots.end()&&lan.colors()[own->team]==i)DrawRectangleLinesEx(b,2,Theme::glow);}
    text("Same color = same team. New colors require a free spawn team.",{r.x+12,r.y+247,r.width-24,24},14,muted,true);
    if(button(skin,{r.x+16,r.y+279,r.width-32,28},"CLOSE",Cross,muted)||IsKeyPressed(KEY_ESCAPE))colorsOpen=false;
}
}

