#include "keyboard_layout.hpp"
#include <array>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace Settings {
namespace {
#ifdef _WIN32
// Win32 set-1 scan codes for GLFW's US-position letter and punctuation keys.
constexpr std::array<int,26> scans{{0x1e,0x30,0x2e,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,0x31,0x18,0x19,0x10,0x13,0x1f,0x14,0x16,0x2f,0x11,0x2d,0x15,0x2c}};
int scanFor(int key){
    if(key>='A'&&key<='Z')return scans[key-'A'];
    if(key>='1'&&key<='9')return key-'1'+2;
    switch(key){case '0':return 0x0b;case ';':return 0x27;case ',':return 0x33;case '.':return 0x34;case '/':return 0x35;case '\'':return 0x28;case '[':return 0x1a;case ']':return 0x1b;case '-':return 0x0c;case '=':return 0x0d;case '\\':return 0x2b;case '`':return 0x29;default:return 0;}
}
#endif
}
int logicalLetterKey(char letter){
#ifdef _WIN32
    const auto layout=GetKeyboardLayout(0);
    const SHORT vk=VkKeyScanExW(wchar_t(letter),layout);
    if(vk!=-1){
        const unsigned scan=MapVirtualKeyExW(unsigned(vk)&255,MAPVK_VK_TO_VSC_EX,layout);
        for(int key=32;key<=96;++key)if(scan&&unsigned(scanFor(key))==scan)return key;
    }
#endif
    return letter;
}
std::string nativeKeyLabel(int key){
#ifdef _WIN32
    const int scan=scanFor(key);
    if(scan){
        const auto layout=GetKeyboardLayout(0);
        const unsigned vk=MapVirtualKeyExW(scan,MAPVK_VSC_TO_VK_EX,layout);
        const unsigned ch=MapVirtualKeyExW(vk,MAPVK_VK_TO_CHAR,layout)&0x7fffffff;
        if(ch>=32&&ch<=126)return std::string(1,char(ch));
    }
#endif
    return key>=32&&key<=96?std::string(1,char(key)):std::string{};
}
const char* detectedLayout(){
#ifdef _WIN32
    if(logicalLetterKey('A')=='Q'&&logicalLetterKey('Z')=='W')return "AZERTY (Windows)";
    if(logicalLetterKey('Y')=='Z')return "QWERTZ (Windows)";
    if(logicalLetterKey('A')=='A'&&logicalLetterKey('M')=='M')return "QWERTY (Windows)";
    return "Windows layout";
#else
    return "QWERTY fallback (select manually)";
#endif
}
}
