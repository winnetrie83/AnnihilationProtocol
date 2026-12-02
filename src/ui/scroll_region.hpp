#pragma once
#include "raylib.h"
#include <algorithm>
namespace UI {
// Reusable vertical scroll model; all content uses one offset and clip rectangle.
struct ScrollRegion {
    float offset=0,grab=0;
    bool dragging=false;
    static float maximum(float content,float view){return std::max(0.f,content-view);}
    void clamp(float content,float view){offset=std::clamp(offset,0.f,maximum(content,view));}
    Rectangle thumb(Rectangle track,float content)const{
        const float max=maximum(content,track.height);
        const float h=max>0?std::min(track.height,std::max(24.f,track.height*track.height/content)):track.height;
        return {track.x,track.y+(max>0?(track.height-h)*offset/max:0.f),track.width,h};
    }
    void update(Rectangle body,Rectangle track,float content,Vector2 mouse,float wheel,bool pressed,bool down,bool enabled){
        clamp(content,body.height);
        const float max=maximum(content,body.height);
        if(!enabled||max<=0||!down)dragging=false;
        if(!enabled||max<=0)return;
        auto inside=[&](Rectangle r){return mouse.x>=r.x&&mouse.x<r.x+r.width&&mouse.y>=r.y&&mouse.y<r.y+r.height;};
        if(inside(body)||inside(track))offset-=wheel*42.f;
        clamp(content,body.height);
        auto t=thumb(track,content);
        if(pressed&&down&&inside(track)){
            dragging=true;grab=inside(t)?mouse.y-t.y:t.height*.5f;
        }
        if(dragging&&track.height>t.height)offset=(mouse.y-track.y-grab)/(track.height-t.height)*max;
        clamp(content,body.height);
    }
};
}
