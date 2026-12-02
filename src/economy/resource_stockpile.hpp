#pragma once
#include <array>
#include <algorithm>
#include <cstddef>
#include <string>
namespace Economy {
enum class ResourceType : unsigned char { Credits, Metal, Electronics, Fuel, Count };
inline constexpr std::size_t resourceCount=static_cast<std::size_t>(ResourceType::Count);
inline constexpr std::array<const char*,resourceCount> names{{"Credits","Metal","Electronics","Fuel"}};
inline constexpr std::array<const char*,resourceCount> shortNames{{"CR","ME","EL","FU"}};
constexpr std::size_t index(ResourceType t){return static_cast<std::size_t>(t);}
using ResourceCost=std::array<int,resourceCount>;
inline constexpr ResourceCost initialStock{{100,20,25,20}};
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
    void reset(){stock=initialStock;}
private:
    ResourceCost stock=initialStock;
};
}
