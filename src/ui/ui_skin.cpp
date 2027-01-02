#include "ui_skin.hpp"
#include <algorithm>
#include <cmath>
#include <string>
namespace UI {
namespace {
// Vereiste 12: 12. no globals, but statics if needed
// Skin bezit het lettertype. De tekenfuncties delen op de UI-thread alleen
// deze lokale statische handle, die Skin vóór UnloadFont weer leegmaakt.
Font& sharedFont() {
    static Font handle{};
    return handle;
}
Font activeFont() {
    const auto& font = sharedFont();
    return font.texture.id ? font : GetFontDefault();
}
float spacing(int size){return std::max(.5f,size/32.f);}
}
void drawText(const char* text,int x,int y,int size,Color color){
    if(Theme::same(color,RAYWHITE)||Theme::same(color,WHITE))color=Theme::text;
    else if(Theme::same(color,LIGHTGRAY)||Theme::same(color,GRAY))color=Theme::muted;
    else if(Theme::same(color,GOLD))color=Theme::warning;
    else if(Theme::same(color,GREEN)||Theme::same(color,LIME))color=Theme::success;
    else if(Theme::same(color,RED))color=Theme::error;
    if(size>0)DrawTextEx(activeFont(),text,{float(x),float(y)},float(size),spacing(size),color);
}
int measureText(const char* text,int size){
    return size>0?int(std::ceil(MeasureTextEx(activeFont(),text,float(size),spacing(size)).x)):0;
}
Skin::Skin(const std::filesystem::path& assets) {
    const auto root=assets/Theme::assetFolder;
    auto load=[&](const char* path){return cache.load(root/path);};
    normal=load("button_grey.png");hover=load("button_blue.png");positive=load("button_green.png");primary=load("button_yellow.png");danger=load("button_red.png");
    surface=load("panel.png");outline=load("field.png");heading=load("header.png");
    track=load("bar_track.png");green=load("bar_green.png");red=load("bar_red.png");blue=load("bar_blue.png");
    checked=load("checked.png");unchecked=load("unchecked.png");pointer=load("cursor.png");
    // Optional decoration: a missing background must not prevent the game from starting.
    try {
        const auto path=root/Theme::mainMenuBackground;
        if(std::filesystem::is_regular_file(path))menuBackground=cache.load(path);
    } catch(const std::exception& e) {
        TraceLog(LOG_WARNING,"Main menu background unavailable: %s",e.what());
    }
    if(IsAudioDeviceReady()){click=audio.load((root/"click.ogg").string());change=audio.load((root/"switch.ogg").string());}
    // Use the font from the user's original Kenney UIPack. It is not duplicated in the update ZIP.
    for(const auto& path:{assets/"UI Pack - Sci-fi/Font/Kenney Future.ttf",assets/"UI Pack/Font/Kenney Future.ttf",root/"Kenney Future.ttf"}){
        if(!std::filesystem::is_regular_file(path))continue;
        int glyphs[224];for(int i=0;i<224;++i)glyphs[i]=32+i;
        Font loaded=LoadFontEx(path.string().c_str(),64,glyphs,224);
        if(loaded.texture.id&&loaded.texture.id!=GetFontDefault().texture.id){font=loaded;SetTextureFilter(font.texture,TEXTURE_FILTER_BILINEAR);sharedFont()=font;break;}
    }
    if(!font.texture.id)TraceLog(LOG_WARNING,"Kenney Future.ttf missing or invalid; extract UIPack.zip into assets/ or place the supplied font in assets/UITheme/");
}
Skin::~Skin(){sharedFont()={};if(font.texture.id)UnloadFont(font);}
void Skin::stretch(Texture2D t,Rectangle r,Color tint) {
    if(r.width<=0||r.height<=0||!t.id)return;
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},r,{0,0},0,tint);
}
void Skin::sliced(Texture2D t,Rectangle r,Color tint,int border) {
    if(r.width<=0||r.height<=0||!t.id)return;
    const int edge=std::min({border,t.width/3,t.height/3,int(r.width/2),int(r.height/2)});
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
    const float w=std::min(float(measureText(text,14)+16),float(GetScreenWidth()-12));
    Rectangle r{std::clamp(mouse.x+12,6.f,std::max(6.f,float(GetScreenWidth())-w-6)),std::min(mouse.y+17,float(GetScreenHeight()-32)),w,25};
    DrawRectangleRec(r,Theme::row);DrawRectangleLinesEx(r,1,Theme::edge);
    label(text,{r.x+8,r.y+2,r.width-16,r.height-4},14,RAYWHITE);
}
void Skin::label(const char* text,Rectangle r,int size,Color color,bool center) {
    if(r.width<=0||r.height<=0)return;
    size=std::min(size,int(r.height));
    while(size>9&&measureText(text,size)>r.width) --size;
    if(size<1)return;
    std::string shortened;
    if(measureText(text,size)>r.width){
        shortened=text;
        while(!shortened.empty()&&measureText((shortened+"...").c_str(),size)>r.width){
            // Remove a whole UTF-8 code point rather than leaving a broken character.
            auto end=shortened.size()-1;while(end>0&&(static_cast<unsigned char>(shortened[end])&0xc0)==0x80)--end;shortened.resize(end);
        }
        shortened+="...";
        if(measureText(shortened.c_str(),size)>r.width)return;
        text=shortened.c_str();
    }
    drawText(text,int(r.x+(center?(r.width-measureText(text,size))/2:0)),int(r.y+(r.height-size)/2),size,color);
}
void Skin::play(Sound sound) const {if(sound.frameCount&&uiVolume>0&&IsAudioDeviceReady()){SetSoundVolume(sound,uiVolume*.65f);PlaySound(sound);}}
void Skin::selectionSound() const {play(change);}
bool Skin::buttonFace(Rectangle r,Color accent,bool enabled,const Rectangle* inputClip) const {
    const bool over=enabled&&CheckCollisionPointRec(GetMousePosition(),r)&&(!inputClip||CheckCollisionPointRec(GetMousePosition(),*inputClip));
    Texture2D t=normal;
    if(enabled){
        if(Theme::same(accent,Theme::start))t=primary;
        else if(Theme::same(accent,Theme::ready))t=positive;
        else if(Theme::same(accent,Theme::download))t=hover;
    }
    const bool pressed=over&&IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    // Glow is only drawn for interactive, hovered controls. Keep the original Kenney bevel visible.
    if(over){
        for(int i=Theme::hoverRadius;i>=1;--i)DrawRectangleLinesEx({r.x-i,r.y-i,r.width+2*i,r.height+2*i},1,Fade(Theme::glow,Theme::glowStrength*(Theme::hoverRadius+1-i)/float(Theme::hoverRadius)));
    }
    const Color tint=!enabled?Color{125,125,125,255}:pressed?Color{215,215,215,255}:WHITE;
    Rectangle face=r;if(pressed){face.y+=Theme::pressedOffset;face.height=std::max(1.f,face.height-Theme::pressedOffset);}
    sliced(t,face,tint,Theme::buttonBorder);
    if(over)DrawRectangleLinesEx({r.x+2,r.y+2,r.width-4,r.height-4},pressed?2.f:1.f,Fade(Theme::glow,pressed?Theme::glowStrength:Theme::glowStrength*.75f));
    const bool hit=over&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT);if(hit)play(click);return hit;
}
bool Skin::button(const char* text,Rectangle r,bool enabled,const Rectangle* inputClip) const {
    const bool hit=buttonFace(r,Theme::button,enabled,inputClip);
    label(text,{r.x+5,r.y+1,r.width-10,r.height-6},20,enabled?Theme::text:Theme::muted,true);
    return hit;
}
void Skin::drawMainMenuBackground(int width,int height) const {
    if(!menuBackground.id||menuBackground.width<=0||menuBackground.height<=0||width<=0||height<=0)return;
    // Cover the viewport without stretching the image; crop equally from opposite edges.
    const float scale=std::max(float(width)/menuBackground.width,float(height)/menuBackground.height);
    const float sourceWidth=width/scale,sourceHeight=height/scale;
    const Rectangle source{(menuBackground.width-sourceWidth)*.5f,(menuBackground.height-sourceHeight)*.5f,sourceWidth,sourceHeight};
    DrawTexturePro(menuBackground,source,{0,0,float(width),float(height)},{0,0},0,WHITE);
}
void Skin::panel(Rectangle r) const {sliced(surface,r,WHITE,Theme::panelBorder);}
void Skin::header(Rectangle r) const {
    // The Kenney header sprite is a COMPLETE panel. Preserve the 34px title area
    // and bottom bevel, and stretch only the body. Do not overlay a second panel.
    if(r.width<=0||r.height<=0)return;
    NPatchInfo patch{{0,0,float(heading.width),float(heading.height)},Theme::headerLeft,Theme::headerTop,Theme::headerRight,Theme::headerBottom,NPATCH_NINE_PATCH};
    DrawTextureNPatch(heading,patch,r,{0,0},0,WHITE);
}
void Skin::field(Rectangle r,bool focused) const {
    sliced(outline,r,WHITE,Theme::fieldBorder);
    if(focused)DrawRectangleLinesEx(r,2,Fade(Theme::glow,Theme::glowStrength));
}
void Skin::bar(Rectangle r,float fraction,bool warning,bool reload) const {
    if(r.width<=0||r.height<=0)return;
    sliced(track,r,WHITE,5);
    fraction=std::clamp(fraction,0.f,1.f);if(fraction<=0)return;
    auto t=reload?blue:warning?red:green;
    sliced(t,{r.x,r.y,r.width*fraction,r.height},WHITE,6);
}
void Skin::divider(Rectangle r) const {DrawRectangleRec(r,Fade(Theme::edge,.75f));}
void Skin::check(Rectangle r,bool value) const {icon(value?checked:unchecked,r);}
void Skin::cursor() const {
    const auto p=GetMousePosition();
    // Pointer's original transparent margin places its tip at (20,16) in the 64px image.
    stretch(pointer,{p.x-15,p.y-12,48,48});
}
}
