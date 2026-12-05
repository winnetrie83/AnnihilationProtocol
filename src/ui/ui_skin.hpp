#pragma once
#include "texture_cache.hpp"
#include "audio_cache.hpp"
#include "ui_text.hpp"
#include "ui_theme.hpp"
namespace UI {
// All menus and the editor share one texture/font/audio owner.
class Skin {
public:
    explicit Skin(const std::filesystem::path& assets);
    ~Skin();
    bool button(const char* label,Rectangle bounds,bool enabled=true,const Rectangle* inputClip=nullptr) const;
    bool buttonFace(Rectangle bounds,Color accent,bool enabled=true,const Rectangle* inputClip=nullptr) const;
    void drawMainMenuBackground(int width,int height) const;
    void panel(Rectangle bounds) const;
    void header(Rectangle bounds) const;
    void field(Rectangle bounds,bool focused=false) const;
    void bar(Rectangle bounds,float fraction,bool warning=false,bool reload=false) const;
    void divider(Rectangle bounds) const;
    void check(Rectangle bounds,bool checked) const;
    void cursor() const;
    void volume(float value) { uiVolume=value; }
    void selectionSound() const;
    unsigned textureCount() const {return cache.size();}
    static void icon(Texture2D texture,Rectangle bounds,Color tint=WHITE);
    static void tooltip(const char* text,Rectangle bounds);
    static void label(const char* text,Rectangle bounds,int preferred,Color color=RAYWHITE,bool centered=false);
private:
    Resources::TextureCache cache;
    Resources::AudioCache audio;
    Texture2D normal{},hover{},positive{},primary{},danger{},surface{},outline{},heading{},track{},green{},red{},blue{},checked{},unchecked{},pointer{},menuBackground{};
    Font font{};
    Sound click{},change{};
    float uiVolume=.55f;
    void play(Sound sound) const;
    static void stretch(Texture2D t,Rectangle bounds,Color tint=WHITE);
    static void sliced(Texture2D t,Rectangle bounds,Color tint=WHITE,int border=8);
};
}
