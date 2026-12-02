#pragma once
#include "raylib.h"
#include <algorithm>
namespace UI {
// Single source of truth for drawing, clipping, camera and hit testing.
struct GameLayout {
    Rectangle top, field, side, bottom;
    static GameLayout forWindow(int width,int height) {
        constexpr int gap=8, topHeight=54, bottomHeight=112;
        const int sideWidth=std::clamp(width/5,224,310);
        const int middleY=gap+topHeight+gap;
        const int bottomY=height-gap-bottomHeight;
        const int middleHeight=std::max(1,bottomY-gap-middleY);
        return {{gap,gap,float(width-2*gap),topHeight},
                {gap,float(middleY),float(std::max(1,width-sideWidth-3*gap)),float(middleHeight)},
                {float(width-gap-sideWidth),float(middleY),float(sideWidth),float(middleHeight)},
                {gap,float(bottomY),float(width-2*gap),bottomHeight}};
    }
    Vector2 cameraCenter() const { return {field.x+field.width*.5f,field.y+field.height*.5f}; }
    bool contains(Vector2 p) const {
        return p.x>=field.x&&p.x<field.x+field.width&&p.y>=field.y&&p.y<field.y+field.height;
    }
};
// A press beginning in UI never turns into a shot by dragging into the field.
class FieldPointer {
public:
    bool update(bool inside,bool pressed,bool down) {
        if(!down) ownsPress=false;
        else if(pressed) ownsPress=inside;
        return inside&&down&&ownsPress;
    }
    void reset(){ownsPress=false;}
private: bool ownsPress=false;
};
}
