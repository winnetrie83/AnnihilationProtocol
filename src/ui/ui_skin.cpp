#include "ui_skin.hpp"
#include <algorithm>
#include <string>
namespace UI {
Skin::Skin(const std::filesystem::path& assets) {
    const auto root=assets/"UI Pack - Sci-fi"/"PNG";
    auto load=[&](const char* path){return cache.load(root/path);};
    normal=load("Grey/Default/button_square_header_small_rectangle_screws.png");
    hover=load("Blue/Default/button_square_header_small_rectangle_screws.png");
    disabled=normal;
    surface=load("Grey/Default/button_square_header_small_square_screws.png");
    outline=load("Grey/Default/button_square_header_notch_square.png");
    track=load("Extra/Default/bar_shadow_square_large.png");
    green=load("Green/Default/bar_square_large.png");
    red=load("Red/Default/bar_square_large.png");
    blue=load("Blue/Default/bar_square_large.png");
    line=track;
}
void Skin::stretch(Texture2D t,Rectangle r,Color tint) {
    if(r.width<=0||r.height<=0)return;
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},r,{0,0},0,tint);
}
void Skin::sliced(Texture2D t,Rectangle r,Color tint) {
    if(r.width<=0||r.height<=0)return;
    // Keep source borders intact when stretching long panels or narrow buttons.
    const int edge=std::min({16,t.width/3,t.height/3,int(r.width/2),int(r.height/2)});
    if(edge<1){stretch(t,r,tint);return;}
    NPatchInfo patch{{0,0,float(t.width),float(t.height)},edge,edge,edge,edge,NPATCH_NINE_PATCH};
    DrawTextureNPatch(t,patch,r,{0,0},0,tint);
}
void Skin::icon(Texture2D t,Rectangle r,Color tint){
    if(!t.id||t.width<=0||t.height<=0||r.width<=0||r.height<=0)return;
    const float scale=std::min(r.width/t.width,r.height/t.height);
    const float w=t.width*scale,h=t.height*scale;
    stretch(t,{r.x+(r.width-w)*.5f,r.y+(r.height-h)*.5f,w,h},tint);
}
void Skin::tooltip(const char* text,Rectangle bounds){
    const auto mouse=GetMousePosition();
    if(!CheckCollisionPointRec(mouse,bounds))return;
    const float w=std::min(float(MeasureText(text,14)+16),float(GetScreenWidth()-12));
    Rectangle r{std::clamp(mouse.x+12,6.f,std::max(6.f,float(GetScreenWidth())-w-6)),
        std::min(mouse.y+17,float(GetScreenHeight()-32)),w,25};
    DrawRectangleRec(r,{13,24,32,250});DrawRectangleLinesEx(r,1,{112,157,184,255});
    label(text,{r.x+8,r.y+2,r.width-16,r.height-4},14,RAYWHITE);
}
void Skin::label(const char* text,Rectangle r,int size,Color color,bool center) {
    if(r.width<=0||r.height<=0)return;
    size=std::min(size,int(r.height));
    while(size>9&&MeasureText(text,size)>r.width) --size;
    if(size<1)return;
    std::string shortened;
    if(MeasureText(text,size)>r.width){
        shortened=text;
        while(!shortened.empty()&&MeasureText((shortened+"...").c_str(),size)>r.width)shortened.pop_back();
        shortened+="...";
        if(MeasureText(shortened.c_str(),size)>r.width)return;
        text=shortened.c_str();
    }
    DrawText(text,int(r.x+(center?(r.width-MeasureText(text,size))/2:0)),int(r.y+(r.height-size)/2),size,color);
}
bool Skin::button(const char* text,Rectangle r,bool enabled,const Rectangle* inputClip) const {
    const bool over=CheckCollisionPointRec(GetMousePosition(),r)&&
        (!inputClip||CheckCollisionPointRec(GetMousePosition(),*inputClip));
    const bool pressed=enabled&&over&&IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    sliced(!enabled?disabled:over?hover:normal,r,!enabled?Color{105,115,113,255}:pressed?Color{180,200,180,255}:WHITE);
    label(text,{r.x+4,r.y+1,r.width-8,r.height-5},20,enabled?Color{16,29,39,255}:Color{45,53,60,255},true);
    return enabled&&over&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
void Skin::panel(Rectangle r) const {
    sliced(outline,r,{88,126,150,255});
    sliced(surface,{r.x+3,r.y+3,r.width-6,r.height-6},{36,52,64,255});
}
void Skin::field(Rectangle r,bool focused) const {
    sliced(outline,r,focused?GOLD:Color{94,136,157,255});
    sliced(surface,{r.x+2,r.y+2,r.width-4,r.height-4},{24,37,48,255});
}
void Skin::bar(Rectangle r,float fraction,bool warning,bool reload) const {
    stretch(track,r,{105,127,141,255});
    fraction=std::clamp(fraction,0.f,1.f);
    if(fraction<=0)return;
    // Crop the fill instead of distorting its width as ammunition/health changes.
    auto t=reload?blue:warning?red:green;
    DrawTexturePro(t,{0,0,t.width*fraction,float(t.height)},
                   {r.x,r.y,r.width*fraction,r.height},{0,0},0,WHITE);
}
void Skin::divider(Rectangle r) const {stretch(line,r,{91,112,112,255});}
}
