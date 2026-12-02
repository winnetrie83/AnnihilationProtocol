#include "world.hpp"

namespace Battlefield {
namespace {
struct DestructionRule { Object wreck; unsigned hits; };
DestructionRule ruleFor(Object object) {
    switch (object) {
    case Object::WoodCrate: return {Object::WoodCrateWreck, 2};
    case Object::MetalCrate: return {Object::MetalCrateWreck, 4};
    case Object::RedBarrel: return {Object::RedBarrelWreck, 1};
    case Object::GreenBarrel: return {Object::GreenBarrelWreck, 2};
    case Object::BlackBarrel: return {Object::BlackBarrelWreck, 2};
    case Object::RustBarrel: return {Object::RustBarrelWreck, 2};
    default: return {Object::None, 0};
    }
}
}

// Vereiste 29: 29. useful member function
// Verwerkt een inslag in de lokale simulatie; de oorspronkelijke kaart blijft intact.
void World::damageObject(int index) {
    const int x = index % map.width(), y = index / map.width();
    Cell cell = map.at(x,y);
    const auto rule = ruleFor(cell.object);
    if (!rule.hits) return;
    auto& hits = objectHits.at(static_cast<std::size_t>(index));
    if (++hits < rule.hits) return;
    if(pickups.size()<2048)pickups.push_back({{float(x*tile+cell.offsetX),float(y*tile+cell.offsetY)},20});
    cell.object = rule.wreck;
    cell.solid = false;
    map.setCell(x,y,cell);
    emit(Engine::EventType::ObjectDestroyed,{float(x*tile+cell.offsetX),float(y*tile+cell.offsetY)});
    ++destroyed;
}
} // namespace Battlefield
