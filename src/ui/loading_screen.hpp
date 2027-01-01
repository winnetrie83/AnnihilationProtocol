#pragma once
#include "ui_theme.hpp"
#include <algorithm>
#include <filesystem>
#include <iterator>

namespace UI {
// The first frame precedes GameAssets and Skin, so this screen owns its two
// optional resources only until the last loading frame has been presented.
class LoadingScreen {
    Texture2D backdrop{};
    Font typeface{};
    static constexpr const char* tips[]={
        "Only engineers on foot can capture platforms.",
        "Stay inside the ring. Extra engineers do not speed up capture.",
        "Build a Radar Station to unlock the tactical map.",
        "Repair tanks and buildings with energy. It recharges automatically.",
        "Fire the microwave beam in bursts. An overheated beam must cool completely.",
        "Exploding crates destroy the supplies inside.",
        "Protect your HQ to keep reinforcements coming."
    };
    const char* tip=tips[GetRandomValue(0,int(std::size(tips))-1)];

    void release(){
        if(backdrop.id)UnloadTexture(backdrop);
        if(typeface.texture.id)UnloadFont(typeface);
        backdrop={};
        typeface={};
    }

    void drawBackdrop(int w,int h) const {
        ClearBackground(Theme::background);
        if(!backdrop.id||backdrop.width<=0||backdrop.height<=0)return;
        const float scale=std::max(float(w)/backdrop.width,float(h)/backdrop.height);
        const float sw=w/scale,sh=h/scale;
        const Rectangle crop{(backdrop.width-sw)*.5f,(backdrop.height-sh)*.35f,sw,sh};
        DrawTexturePro(backdrop,crop,{0,0,float(w),float(h)},{0,0},0,WHITE);
        // Keep the horizon bright and shade only the ground behind the text.
        const int fadeStart=h*57/100;
        DrawRectangleGradientV(0,fadeStart,w,h-fadeStart,{9,11,15,0},{9,11,15,245});
    }

public:
    LoadingScreen(){
        std::error_code error;
        auto root=std::filesystem::path(GetApplicationDirectory())/"assets";
#ifndef AP_PORTABLE_RELEASE
        if(!std::filesystem::exists(root,error))root=ANNIHILATION_PROTOCOL_ASSETS;
#endif
        const auto image=root/Theme::assetFolder/"iron_dawn.png";
        if(std::filesystem::is_regular_file(image,error)){
            backdrop=LoadTexture(image.string().c_str());
            if(backdrop.id)SetTextureFilter(backdrop,TEXTURE_FILTER_BILINEAR);
        }
        for(const auto& path:{root/"UI Pack - Sci-fi/Font/Kenney Future.ttf",
                             root/"UI Pack/Font/Kenney Future.ttf",root/Theme::assetFolder/"Kenney Future.ttf"}){
            if(!std::filesystem::is_regular_file(path,error))continue;
            const Font font=LoadFontEx(path.string().c_str(),72,nullptr,0);
            if(!font.texture.id||font.texture.id==GetFontDefault().texture.id)continue;
            typeface=font;
            SetTextureFilter(typeface.texture,TEXTURE_FILTER_BILINEAR);
            break;
        }
    }
    LoadingScreen(const LoadingScreen&)=delete;
    LoadingScreen& operator=(const LoadingScreen&)=delete;
    ~LoadingScreen(){release();}

    void draw(float fraction,const char* stage){
        const int w=std::max(1,GetScreenWidth()),h=std::max(1,GetScreenHeight());
        const int pad=w/18,width=w-2*pad;
        const float scale=std::min(h/800.f,w/1000.f);
        const float progress=std::clamp(fraction,0.f,1.f);
        const Font font=typeface.texture.id?typeface:GetFontDefault();
        auto measure=[&](const char* text,float size){
            return MeasureTextEx(font,text,size,size*.045f).x;
        };
        auto label=[&](const char* text,float x,float y,float size,Color tint){
            DrawTextEx(font,text,{x,y},size,size*.045f,tint);
        };
        BeginDrawing();
        drawBackdrop(w,h);

        const float title=50*scale;
        label("ANNIHILATION",pad,h-210*scale,title,Theme::text);
        label("PROTOCOL",pad+measure("ANNIHILATION",title)+title*.46f,h-210*scale,title,Theme::glow);

        const int barY=h-int(99*scale),thickness=std::max(2,int(7*scale));
        const float detail=22*scale;
        const char* percent=TextFormat("%d%%",int(progress*100));
        const float percentX=w-pad-measure(percent,detail);
        if(!stage)stage="Loading";
        const float stageSize=detail*std::min(1.f,(percentX-pad-detail)/std::max(1.f,measure(stage,detail)));
        label(stage,pad,barY-35*scale,stageSize,Theme::text);
        label(percent,percentX,barY-35*scale,detail,Theme::glow);
        DrawRectangle(pad,barY,width,thickness,{78,77,78,255});
        const int filled=int(width*progress);
        if(filled>0)DrawRectangleGradientH(pad,barY,filled,thickness,Theme::start,Theme::glow);
        for(int i=1;i<10;++i)DrawRectangle(pad+width*i/10,barY,1,thickness,{12,14,18,150});

        const float small=17*scale;
        const float tipX=pad+measure("FIELD TIP",small)+small;
        const float tipSize=small*std::min(1.f,(w-pad-tipX)/std::max(1.f,measure(tip,small)));
        label("FIELD TIP",pad,h-66*scale,small,Theme::glow);
        label(tip,tipX,h-66*scale,tipSize,Theme::muted);
        EndDrawing();
        if(progress>=1.f)release();
    }
};
}
