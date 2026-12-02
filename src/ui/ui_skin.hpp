#pragma once
#include "texture_cache.hpp"
namespace UI {
// UI textures are owned by the skin, which lives inside GameApplication::run.
// All menus and the editor share it; no per-frame texture loading.
class Skin {
public:
    explicit Skin(const std::filesystem::path& assets);
    bool button(const char* label,Rectangle bounds,bool enabled=true,const Rectangle* inputClip=nullptr) const;
    void panel(Rectangle bounds) const;
    void field(Rectangle bounds,bool focused=false) const;
    void bar(Rectangle bounds,float fraction,bool warning=false,bool reload=false) const;
    void divider(Rectangle bounds) const;
    unsigned textureCount() const {return cache.size();}
    static void icon(Texture2D texture,Rectangle bounds,Color tint=WHITE);
    static void tooltip(const char* text,Rectangle bounds);
    static void label(const char* text,Rectangle bounds,int preferred,Color color=RAYWHITE,bool centered=false);
private:
    Resources::TextureCache cache;
    Texture2D normal{},hover{},disabled{},surface{},outline{},track{},green{},red{},blue{},line{};
    static void stretch(Texture2D t,Rectangle bounds,Color tint=WHITE);
    static void sliced(Texture2D t,Rectangle bounds,Color tint=WHITE);
};
}
