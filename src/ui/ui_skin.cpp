#include "ui_skin.hpp"
#include <algorithm>
#include <string>
namespace UI {
Skin::Skin(const std::filesystem::path& assets) {
    const auto root=assets/"UI Pack"/"PNG";
    auto load=[&](const char* path){return cache.load(root/path);};
    normal=load("Grey/Default/button_rectangle_depth_flat.png");
    hover=load("Green/Default/button_rectangle_depth_flat.png");
    disabled=normal;
    surface=load("Extra/Default/input_rectangle.png");
    outline=load("Extra/Default/input_outline_rectangle.png");
    track=load("Grey/Default/slide_horizontal_grey.png");
    green=load("Green/Default/slide_horizontal_color.png");
    red=load("Red/Default/slide_horizontal_color.png");
    blue=load("Blue/Default/slide_horizontal_color.png");
    line=load("Extra/Default/divider.png");
}
void Skin::stretch(Texture2D t,Rectangle r,Color tint) {
    if(r.width<=0||r.height<=0)return;
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},r,{0,0},0,tint);
}
void Skin::sliced(Texture2D t,Rectangle r,Color tint) {
    if(r.width<=0||r.height<=0)return;
    // Keep source borders intact when stretching long panels or narrow buttons.
    const int edge=std::min({10,t.width/3,t.height/3,int(r.width/2),int(r.height/2)});
    if(edge<1){stretch(t,r,tint);return;}
    NPatchInfo patch{{0,0,float(t.width),float(t.height)},edge,edge,edge,edge,NPATCH_NINE_PATCH};
    DrawTextureNPatch(t,patch,r,{0,0},0,tint);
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
    label(text,{r.x+4,r.y+1,r.width-8,r.height-5},20,enabled?Color{21,34,32,255}:Color{45,53,52,255},true);
    return enabled&&over&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
void Skin::panel(Rectangle r) const {
    sliced(outline,r,{95,119,119,255});
    sliced(surface,{r.x+3,r.y+3,r.width-6,r.height-6},{35,46,48,255});
}
void Skin::field(Rectangle r,bool focused) const {
    sliced(outline,r,focused?GOLD:Color{110,132,132,255});
    sliced(surface,{r.x+2,r.y+2,r.width-4,r.height-4},{21,29,32,255});
}
void Skin::bar(Rectangle r,float fraction,bool warning,bool reload) const {
    DrawTexturePro(track,{0,track.height*.25f,float(track.width),track.height*.5f},r,{0,0},0,{70,82,85,255});
    fraction=std::clamp(fraction,0.f,1.f);
    if(fraction<=0)return;
    // Crop the fill instead of distorting its width as ammunition/health changes.
    auto t=reload?blue:warning?red:green;
    DrawTexturePro(t,{0,t.height*.25f,t.width*fraction,t.height*.5f},
                   {r.x,r.y,r.width*fraction,r.height},{0,0},0,WHITE);
}
void Skin::divider(Rectangle r) const {stretch(line,r,{91,112,112,255});}
}
