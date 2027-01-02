#pragma once
#include "combat_units.hpp"
#include <vector>
#include <stdexcept>
namespace Entities {
// IDs survive ownership changes and are never reused during this World lifetime.
// Vereiste 31: 31. useful member variabel
// next levert bij add een nieuw ID. clear behoudt de teller zodat een oud ID niet meteen naar een andere eenheid verwijst.
// Vereiste 45: 45. useful container class
// entries bewaart de eenheden in invoegvolgorde. all geeft de simulatie leestoegang zonder de vector te kopiëren.
class Registry {
public:
    Registry() = default;
    // Vereiste 23: 23. at least 2 copy constructors
    // Bij World candidate = world in de LAN-code krijgt de kandidaat eigen eenheden.
    // Kopieer ook de ID-grenzen zodat bestaande verwijzingen dezelfde eenheden vinden.
    // De andere kopieconstructor staat in MapData (map_data.hpp).
    Registry(const Registry&) = default;
    Registry& operator=(const Registry&) = default;
    Registry(Registry&&) noexcept = default;
    Registry& operator=(Registry&&) noexcept = default;

    void clear() { entries.clear(); first=next; }
    void resetMatch() { entries.clear(); first=next=1; }
    EntityId add(Battlefield::CombatUnit value) {
        if (!next) throw std::overflow_error("Entity ID exhausted");
        value.id=next++; entries.push_back(value); return value.id;
    }
    Battlefield::CombatUnit& at(EntityId id) { return entries.at(index(id)); }
    const Battlefield::CombatUnit& at(EntityId id) const { return entries.at(index(id)); }
    const std::vector<Battlefield::CombatUnit>& all() const { return entries; }
    std::vector<Battlefield::CombatUnit>& all() { return entries; }
private:
    std::size_t index(EntityId id) const { if(id<first || id>=next) throw std::out_of_range("Entity ID"); return id-first; }
    EntityId first=1,next=1;
    std::vector<Battlefield::CombatUnit> entries;
};
}
