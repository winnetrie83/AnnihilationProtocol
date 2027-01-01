#include "spatial_audio.hpp"
#include "tactical_intel.hpp"
#include <cstdlib>

namespace Resources {
namespace {
enum Surface { Grass, Sand, Concrete, Wood, Metal };

Surface surface(int id){
    using namespace Battlefield;
    if(id<shooterTerrainStart){
        if(id==0||id==5)return Grass;
        if(id==4||id==6||(id>=27&&id<=34))return Sand;
        return Concrete;
    }
    if(id>=roofTerrainStart)return Metal;
    // Use sprite numbers. Missing entries on the source sheet skip catalogue IDs.
    const int n=std::atoi(terrainCatalog.at(id).sprite+5);
    if(n<=4||n==17||n==18)return Grass;
    if(n==5||n==6||(n>=13&&n<=16))return Sand;
    if((n>=42&&n<=47)||(n>=69&&n<=74)||(n>=96&&n<=101))return Wood;
    if((n>=271&&n<=413&&(n-1)%27<9)&&n!=340)return Metal;
    return Concrete;
}
Surface atFeet(const Battlefield::MapData& map,AnnihilationProtocol::Vec pos){
    using namespace Battlefield;
    const int x=std::clamp(int(pos.x/tile),0,map.width()-1);
    const int y=std::clamp(int(pos.y/tile),0,map.height()-1);
    int floor=int(map.at(x,y).terrain),order=-1;
    // Creator floors can be offset into an adjacent cell. A roof above
    // the player must never replace the material under their boots.
    for(int row=0;row<map.objectRows();row+=map.height())
        for(int j=std::max(y-1,0);j<=std::min(y+1,map.height()-1);++j)
            for(int i=std::max(x-1,0);i<=std::min(x+1,map.width()-1);++i){
                const auto& c=map.at(i,j+row);
                if(!isTileObject(c.object)||c.movementMode()!=WalkMode::OnTop||c.drawOrder<order)continue;
                const auto mid=map.position(i,j+row,c),extent=c.objectHalfExtents();
                if(std::abs(pos.x-mid.x)>extent.x||std::abs(pos.y-mid.y)>extent.y)continue;
                order=c.drawOrder;
                const int id=int(c.object);
                floor=id>=roofObjectStart?roofTerrainStart+id-roofObjectStart:
                      id>=baseTileObjectStart?id-baseTileObjectStart:shooterTerrainStart+id-shooterObjectStart;
            }
    return surface(floor);
}
}

void SpatialAudio::loadEffects(const std::filesystem::path& assets){
    const auto effects=assets/"Annihilation Protocol Sounds"/"Effects";
    const auto foley=assets/"Foley Sounds"/"Audio";
    const auto impactRoot=assets/"Impact Sounds"/"Audio";
    const auto sci=assets/"Sci-Fi Sounds"/"Audio";
    auto variants=[&](auto& samples,const auto& folder,const std::string& stem,int first,const char* extension){
        for(std::size_t i=0;i<samples.size();++i)
            samples[i]=custom(folder/(stem+std::to_string(first+i)+extension));
    };
    variants(steps[Grass],impactRoot,"footstep_grass_00",0,".ogg");
    variants(steps[Sand],effects,"step_sand_",0,".wav");
    variants(steps[Concrete],impactRoot,"footstep_concrete_00",0,".ogg");
    variants(steps[Wood],impactRoot,"footstep_wood_00",0,".ogg");
    variants(steps[Metal],effects,"step_metal_",0,".wav");
    using M=Engine::ImpactMaterial;
    variants(hits[unsigned(M::Other)],impactRoot,"impactGeneric_light_00",0,".ogg");
    variants(hits[unsigned(M::Metal)],impactRoot,"impactMetal_medium_00",0,".ogg");
    variants(hits[unsigned(M::Wood)],impactRoot,"impactPlank_medium_00",0,".ogg");
    variants(hits[unsigned(M::Stone)],impactRoot,"impactMining_00",0,".ogg");
    variants(hits[unsigned(M::Flesh)],impactRoot,"impactPunch_medium_00",0,".ogg");
    variants(gear,foley/"Helmet","pickup",1,".ogg");
    variants(place,foley/"Helmet","setDown",1,".ogg");
    variants(debris,foley/"Plating","platesHit",1,".ogg");
    variants(latch,foley/"Plating","platesSlide",2,".ogg");
    variants(stone,foley/"Rocks","stoneHit",1,".ogg");
    variants(flyby,foley/"Woosh","woosh",1,".ogg");
    tankBlast=custom(effects/"tank_blast.wav");
    hurt=custom(effects/"hurt.wav");fall=custom(effects/"fall.wav");
    eject=custom(effects/"ejection.wav");splinters=custom(effects/"splinters.wav");
    mine=custom(sci/"explosionCrunch_004.ogg");
    rocket=custom(sci/"explosionCrunch_002.ogg");
    shell=custom(sci/"lowFrequency_explosion_001.ogg");
    metalBreak=custom(impactRoot/"impactMetal_heavy_001.ogg");
    woodOpen=custom(impactRoot/"impactWood_light_001.ogg");
    hack=custom(sci/"forceField_002.ogg");
}

void SpatialAudio::event(const Engine::Event& e,Vec listener,const Settings::GameSettings& settings,
                         Battlefield::Object source){
    if(!enabled||settings.muted||settings.master<=0)return;
    using E=Engine::EventType;
    using P=Weapons::ProjectileType;
    auto vary=[&](float amount){return std::uniform_real_distribution<float>(1.f-amount,1.f+amount)(random);};
    if(e.type==E::TankDestroyed||e.type==E::UnitDestroyed||e.type==E::InfantryKilled||e.type==E::RobotDestroyed){
        for(auto& voice:voices)if(e.entity&&voice.sourceEntity==e.entity)StopSound(voice.sound);
        pruneVoices();
    }
    Sound sound{};
    float gain=settings.effects,pitch=vary(.06f),range=640.f;
    switch(e.type){
    case E::WeaponFired:{
        if(Weapons::areaBeam(e.projectile))return; // Continuous weapon channels own the entire burst.
        // Each Mammoth barrel fires separately. Its legacy sample contains two reports.
        const auto i=std::size_t(source==Battlefield::Object::MammothTank&&e.projectile==P::CannonShell?
                                 WeaponAudio::Heavy:weaponAudio(source,e.projectile));
        sound=choose(shots[i]);
        if(!sound.frameCount)sound=fallback.at(std::size_t(e.projectile));
        gain=settings.weapons*.65f;pitch=vary(.03f);
        break;}
    case E::WeaponReloaded:
        sound=choose(reloads[std::size_t(weaponAudio(source,e.projectile))]);
        if(!sound.frameCount)sound=reloadFallback;
        gain*=.55f;break;
    case E::ProjectileImpact:
        if(Weapons::areaBeam(e.projectile))return;
        if(Weapons::explosive(e.projectile)){
            sound=e.projectile==P::CannonShell?shell:rocket;gain*=.54f;
        }else{
            // A whole shotgun pattern at one location needs only one impact.
            if(impactDelay>0||attenuation(e.position,listener,range)<=0)return;
            impactDelay=.024f;
            if(e.variant<hits.size())sound=choose(hits[e.variant]);
            if(!sound.frameCount)sound=impact;
            gain*=.32f;
        }
        break;
    case E::TankDestroyed:{
        const auto type=Battlefield::Object(e.variant&0xffffu);
        if(Battlefield::isTank(type))pitch=std::clamp(1.48f-Battlefield::unitSpec(type).radius*e.scale*.020f,.72f,1.14f);
        sound=tankBlast.frameCount?tankBlast:heavyExplosion;
        range=840.f;gain*=.72f;
        play(choose(debris),e.position,listener,settings.effects*.18f,480.f,.8f);
        break;}
    case E::UnitDestroyed:sound=heavyExplosion;gain*=.6f;break;
    case E::MineExploded:sound=mine;gain*=.63f;break;
    case E::ObjectDestroyed:
        play(choose(stone),e.position,listener,gain*.21f,380.f,.8f);
        sound=heavyExplosion;gain*=.6f;break;
    case E::BarrelDestroyed:case E::CrateDestroyed:
        sound=(e.variant&1u)?metalBreak:splinters;
        if(e.variant&2u){
            play(sound,e.position,listener,gain*.22f,370.f,pitch);
            sound=explosion;
        }
        gain*=.58f;break;
    case E::CrateOpened:sound=(e.variant&1u)?choose(latch):woodOpen;gain*=.36f;range=230.f;break;
    case E::InfantryHit:
        if(hurtDelay>0||attenuation(e.position,listener,250.f)<=0)return;
        hurtDelay=.46f;sound=hurt;range=250.f;gain*=.41f;pitch=vary(.12f);break;
    case E::InfantryKilled:sound=fall;gain*=.56f;range=370.f;break;
    case E::RobotDestroyed:sound=choose(debris);pitch*=.77f;gain*=.5f;break;
    case E::VehicleEntered:sound=enter;gain*=.6f;break;
    case E::VehicleExited:sound=leave;gain*=.6f;break;
    case E::VehicleEjected:sound=eject;gain*=.57f;break;
    case E::UnitCaptured:sound=hack;gain*=.30f;range=280.f;break;
    case E::SentryDeployed:case E::ConstructionStarted:sound=choose(place);gain*=.45f;break;
    case E::SentryDismantled:case E::ConstructionReady:sound=choose(latch);gain*=.4f;break;
    case E::MinePlaced:sound=choose(place);gain*=.36f;range=150.f;break;
    default:return;
    }
    const bool reload=e.type==E::WeaponReloaded;
    play(sound,e.position,listener,gain,range,pitch,reload?e.entity:0,e.projectile==P::Mag,
         (e.type==E::WeaponFired||reload)?e.entity:0);
}

bool SpatialAudio::audibleUnit(const Battlefield::World& world,const UI::TacticalIntel& intel,
                               const Battlefield::CombatUnit& u){
    if(!u.present()||!u.alive())return false;
    return u.team==world.team()||(!u.camouflaged&&intel.detects(u)&&!world.concealed(u.pos));
}

void SpatialAudio::updateFootstepsAndRockets(const Battlefield::World& world,const UI::TacticalIntel& intel,
                                             const Settings::GameSettings& settings,bool active,float dt){
    if(!enabled)return;
    if(!active){walkers.clear();hurtDelay=impactDelay=flybyDelay=0;return;}
    hurtDelay=std::max(0.f,hurtDelay-dt);
    impactDelay=std::max(0.f,impactDelay-dt);
    flybyDelay=std::max(0.f,flybyDelay-dt);
    const auto listener=world.playerPosition();
    for(auto& w:walkers)w.seen=false;
    if(settings.movement>0)for(const auto& u:world.units()){
        if(!Battlefield::isPlayableClass(u.type)||u.ejectionTime>0.f||
           attenuation(u.pos,listener,235.f)<=0||!audibleUnit(world,intel,u))continue;
        auto found=std::find_if(walkers.begin(),walkers.end(),[&](const Step& w){return w.id==u.id;});
        if(found==walkers.end()){
            walkers.push_back({u.id,u.pos,0,false,true});
            continue;
        }
        auto& step=*found;step.seen=true;
        const float distance=std::hypot(u.pos.x-step.last.x,u.pos.y-step.last.y);
        step.last=u.pos;
        if(distance>24.f){step.walked=0;continue;} // Teleport, ejection or respawn.
        step.walked+=distance;
        if(step.walked<28.f)continue;
        step.walked-=28.f;
        const float level=settings.movement*(u.camouflaged?.12f:.42f);
        const float pitch=std::uniform_real_distribution<float>(.93f,1.07f)(random);
        play(choose(steps[atFeet(world.mapData(),u.pos)]),u.pos,listener,level,235.f,pitch);
        step.gear=!step.gear;
        if(step.gear)play(choose(gear),u.pos,listener,level*.18f,160.f,pitch);
    }
    walkers.erase(std::remove_if(walkers.begin(),walkers.end(),[](const Step& w){return !w.seen;}),walkers.end());
    if(flybyDelay>0||settings.weapons<=0)return;
    for(const auto& shot:world.projectiles()){
        using P=Weapons::ProjectileType;
        if((shot.type!=P::BazookaRocket&&shot.type!=P::TurretRocket)||shot.source==world.controlled().id)continue;
        const Vec dir=AnnihilationProtocol::forward(shot.heading);
        const float dx=listener.x-shot.pos.x,dy=listener.y-shot.pos.y;
        if(dx*dir.x+dy*dir.y<=0||std::hypot(dx,dy)>110.f||!intel.sees(shot.pos))continue;
        play(choose(flyby),shot.pos,listener,settings.weapons*.55f,210.f,shot.type==P::TurretRocket?.84f:1.04f);
        flybyDelay=.48f;break;
    }
}
}
