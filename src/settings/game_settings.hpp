#pragma once
#include "keyboard_layout.hpp"
#include "raylib.h"
#include <array>
#include <filesystem>
#include <string>
namespace Settings {
enum class Action { Forward, Backward, Left, Right, Interact, Reload, Sentry, Mine, Map, MainTurret, SecondaryTurret, Passenger, PassengerUp, PassengerDown, PassengerLeft, PassengerRight, PassengerFire, PassengerReload, Reset, Class, Team, Grid, Colliders, IDs, Sectors, Debug, FogTest, Deployment, Sprint, OrderType, OrderSend, Grenade, Count };
constexpr auto count=static_cast<std::size_t>(Action::Count);
struct Binding {const char* name;int physical;};
inline constexpr std::array<Binding,count> bindings{{
    {"Forward / drive",KEY_W},{"Backward / reverse",KEY_S},{"Left / turn left",KEY_A},{"Right / turn right",KEY_D},
    {"Interact",KEY_E},{"Reload",KEY_R},{"Deploy sentry",KEY_Q},{"Deploy mine",KEY_B},{"Tactical map",KEY_M},
    {"Main turret / primary weapon",KEY_ONE},{"Secondary turret / repair",KEY_TWO},{"Test passenger",KEY_P},
    {"Passenger aim up",KEY_UP},{"Passenger aim down",KEY_DOWN},{"Passenger aim left",KEY_LEFT},{"Passenger aim right",KEY_RIGHT},
    {"Passenger fire",KEY_RIGHT_CONTROL},{"Passenger reload",KEY_RIGHT_SHIFT},
    {"Reset training",KEY_F2},{"Scoreboard",KEY_F3},{"Change team (test)",KEY_F4},{"Grid",KEY_G},
    {"Colliders",KEY_F6},{"Entity IDs",KEY_F7},{"Spatial grid",KEY_F8},{"Debug overlay",KEY_F10},{"Fog of War (test)",KEY_F12},{"Deployment menu",KEY_F5},{"Sprint",KEY_LEFT_SHIFT},{"Cycle team order",KEY_C},{"Send team order",KEY_V},{"Grenade / plant C4",KEY_H}
}};
class GameSettings {
public:
    Layout layout=Layout::Auto;
    float master=.55f,weapons=1.f,effects=.8f,engines=.55f;
    float movement=.55f,ambience=.35f,interfaceVolume=.65f,commanderVolume=.90f;
    float music=.38f;
    bool muted=false,argusEnabled=true,musicEnabled=true;
    std::string commander="Player";
    int key(Action a) const;
    std::string label(Action a) const;
    bool down(Action a)const{return IsKeyDown(key(a));}
    bool pressed(Action a)const{return IsKeyPressed(key(a));}
    void rebind(Action a,int key);
    void resetKeys(){overrides.fill(0);}
    void setLayout(Layout value){layout=value;resetKeys();}
    static bool validKey(int key);
    bool load(const std::filesystem::path& path);
    bool save(const std::filesystem::path& path) const;
    static std::filesystem::path configPath();
private:
    int defaultKey(Action a) const;
    std::array<int,count> overrides{};
};
}

