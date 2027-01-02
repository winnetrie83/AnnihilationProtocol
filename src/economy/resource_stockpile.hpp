#pragma once
#include <array>
#include <algorithm>
#include <cstddef>
#include <string>
namespace Economy {
enum class ResourceType : unsigned char { Credits, Metal, Electronics, Fuel, Count };
inline constexpr std::size_t resourceCount=static_cast<std::size_t>(ResourceType::Count);
inline constexpr std::array<const char*,resourceCount> names{{"Credits","Metal","Electronics","Oil"}};
inline constexpr std::array<const char*,resourceCount> shortNames{{"CR","ME","EL","OIL"}};
constexpr std::size_t index(ResourceType t){return static_cast<std::size_t>(t);}
using ResourceCost=std::array<int,resourceCount>;
inline constexpr ResourceCost initialStock{{130,30,25,25}};
inline constexpr ResourceCost sandboxStock{{10000,10000,10000,10000}};
inline bool free(const ResourceCost& cost){for(int n:cost)if(n!=0)return false;return true;}
inline std::string costLabel(const ResourceCost& cost){
    std::string result;
    for(std::size_t i=0;i<cost.size();++i)if(cost[i]>0){if(!result.empty())result+=" + ";result+=std::to_string(cost[i])+" "+shortNames[i];}
    return result.empty()?"FREE":result;
}
// All debits are validated before any resource is removed.
class ResourceStockpile {
public:
    int amount(ResourceType type)const{return index(type)<resourceCount?stock[index(type)]:0;}
    bool canAfford(const ResourceCost& cost)const{
        for(std::size_t i=0;i<stock.size();++i)if(cost[i]<0||cost[i]>stock[i])return false;
        return true;
    }
    bool spend(const ResourceCost& cost){if(!canAfford(cost))return false;for(std::size_t i=0;i<stock.size();++i)stock[i]-=cost[i];return true;}
    void add(ResourceType type,int value){if(index(type)>=resourceCount||value<=0)return;auto& n=stock[index(type)];n+=std::min(value,999999-n);}
    void resetTo(const ResourceCost& values){for(std::size_t i=0;i<stock.size();++i)stock[i]=std::clamp(values[i],0,999999);}
    void reset(bool sandbox=false){stock=sandbox?sandboxStock:initialStock;}
private:
    ResourceCost stock=initialStock;
};
}
