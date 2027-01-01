#pragma once
#include <algorithm>
#include <cstdlib>
#include <set>
#include <utility>
namespace MapEditor {
// Elke cel krijgt per sleepbeweging één bezoek, ook bij overlappende kwasten.
class TileStroke {
    std::set<std::pair<int,int>> visited;
    int lastX=-1,lastY=-1;
public:
    bool active=false;
    void interrupt(){lastX=lastY=-1;}
    void reset(){active=false;interrupt();visited.clear();}
    template<class Paint> void extend(int x,int y,int radius,int width,int height,Paint paint){
        active=true;
        if(lastX==x&&lastY==y)return;
        int px=lastX<0?x:lastX,py=lastY<0?y:lastY;
        lastX=x;lastY=y;
        const int dx=std::abs(x-px),dy=-std::abs(y-py);
        int error=dx+dy;
        while(true){
            for(int j=std::max(0,py-radius);j<=std::min(height-1,py+radius);++j)
                for(int i=std::max(0,px-radius);i<=std::min(width-1,px+radius);++i)
                    if(visited.emplace(i,j).second)paint(i,j);
            if(px==x&&py==y)break;
            const int twice=2*error;
            if(twice>=dy){error+=dy;px+=px<x?1:-1;}
            if(twice<=dx){error+=dx;py+=py<y?1:-1;}
        }
    }
};
}
