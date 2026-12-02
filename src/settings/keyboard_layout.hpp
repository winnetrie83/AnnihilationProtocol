#pragma once
#include <string>
namespace Settings {
// raylib's desktop GLFW backend reports physical US-position key codes.
enum class Layout { Auto, Qwerty, Azerty };
int logicalLetterKey(char letter); // Windows active layout, or US fallback.
std::string nativeKeyLabel(int physicalKey);
const char* detectedLayout();
}
