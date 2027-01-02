#pragma once
#include "tank.hpp"
#include "ammunition.hpp"
#include <array>
namespace Vehicles {
enum class TurretSlot { Main, Secondary };
struct TurretLayout {
    float offset, baseScale, barrelScale, barrelHeight, barrelWidth, spacing;
    int barrels;
    float tipOffset=0; // Lateral offset from the sprite pivot in texture pixels.
};
// Offset is measured along the hull's forward axis, in world pixels at 100%.
// The two Mammoth mounts sit on the two square panels of the original hull.
inline constexpr TurretLayout turretLayout(TankType type, TurretSlot slot=TurretSlot::Main) {
    switch (type) {
    case TankType::Light: return {0,.48f*.496f,.48f*.90f,56,32,0,1};
    case TankType::Medium: return {0,52.f/76.f*.576f,52.f/76.f,64,28,0,1};
    case TankType::Heavy: return {0,52.f/76.f*.656f,52.f/76.f*1.08f,60,24,0,1};
    case TankType::Flamethrower: return {0,52.f/76.f*.576f,52.f/76.f,60,24,0,1};
    case TankType::Microwave: return {0,52.f/76.f*.656f,52.f/76.f*1.08f,60,32,0,1};
    case TankType::Mammoth:
        // SpecialBarrel4 points down. Its tip is centred on x=10 rather
        // than the x=14 pivot. Drawing rotates it 180° and mirrors barrel 1.
        return slot==TurretSlot::Secondary ? TurretLayout{26,.62f*.48f,.62f*.90f,60,24,0,1}
                                          : TurretLayout{-21,.62f*.736f,.62f,72,28,9,2,4};
    }
    return {};
}
// Kenney SpecialBarrel sprites point down: the mount is near the top.
// Keep rendering and projectile muzzle geometry in the same coordinate system.
inline constexpr float specialBarrelMount=.20f;
inline constexpr float specialBarrelRotation=180.f;
inline Vec turretPosition(Vec hull,float heading,float size,TankType type,TurretSlot slot) {
    return AnnihilationProtocol::Transform2D{hull,heading,size}.point({0,turretLayout(type,slot).offset});
}
inline Vec barrelPosition(Vec center,float aim,float size,const TurretLayout& layout,int index) {
    const float offset=(index-(layout.barrels-1)*.5f)*2*layout.spacing;
    return AnnihilationProtocol::Transform2D{center,aim,size}.point({offset,0});
}
inline Vec muzzlePosition(Vec barrel,float aim,float size,const TurretLayout& layout,int index=0) {
    const float forward=layout.barrelHeight*(1.f-specialBarrelMount);
    const float side=index==0?layout.tipOffset:-layout.tipOffset;
    return AnnihilationProtocol::Transform2D{barrel,aim,size*layout.barrelScale}.point({side,forward});
}
inline Weapons::Ammunition mainAmmo(TankType type) {
    switch(type) {
    case TankType::Light: return Weapons::Ammunition(Weapons::AmmoSpec{1,32,.65f});
    case TankType::Medium: return Weapons::Ammunition(Weapons::AmmoSpec{1,28,.85f});
    case TankType::Heavy: return Weapons::Ammunition(Weapons::AmmoSpec{1,24,1.1f});
    case TankType::Flamethrower: return Weapons::Ammunition(Weapons::ProjectileType::Flame);
    case TankType::Microwave: return Weapons::Ammunition(Weapons::ProjectileType::Microwave);
    case TankType::Mammoth: return Weapons::Ammunition(Weapons::AmmoSpec{1,24,1.4f});
    }
    return Weapons::Ammunition(Weapons::ProjectileType::CannonShell);
}
inline constexpr auto magAmmo=Weapons::ammoSpec(Weapons::ProjectileType::Mag);
inline constexpr float magInterval=.14f, magRange=320.f, magSpeed=650.f;
inline constexpr int magDamage=16;
struct SecondaryTurret { float aim=0, cooldown=0; Weapons::Ammunition ammo{magAmmo}; float recoil=0, targetAim=0; bool turning=false; };
inline constexpr float turretSpeed(TankType type){
    switch(type){case TankType::Light:return 420.f;case TankType::Flamethrower:case TankType::Medium:return 300.f;case TankType::Microwave:case TankType::Heavy:return 210.f;case TankType::Mammoth:return 150.f;}
    return 300.f;
}
// The first occupant drives. Passenger admission reserves the MAG exclusively.
// This state has no keyboard/network dependencies, for later LAN use.
class MammothCrew {
public:
    TurretSlot driverSlot() const { return selected; }
    unsigned driver() const { return driverId; }
    unsigned passenger() const { return passengerId; }
    bool enterDriver(unsigned id) {
        if (!id || driverId) return false;
        driverId=id; selected=TurretSlot::Main; return true;
    }
    bool select(TurretSlot slot) {
        if (!driverId || (slot==TurretSlot::Secondary && passengerId)) return false;
        selected=slot; return true;
    }
    bool enterPassenger(unsigned id) {
        if (!driverId || !id || id==driverId || passengerId) return false;
        passengerId=id; selected=TurretSlot::Main; return true;
    }
    bool leavePassenger(unsigned id) {
        if (!id || id!=passengerId) return false;
        passengerId=0; return true;
    }
    void reset() { driverId=passengerId=0; selected=TurretSlot::Main; }
private:
    TurretSlot selected=TurretSlot::Main;
    unsigned driverId=0, passengerId=0;
};
}
