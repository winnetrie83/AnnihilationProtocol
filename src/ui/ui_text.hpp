#pragma once
#include "raylib.h"
namespace UI {
// One font and one spacing rule for both drawing and measuring text.
void drawText(const char* text,int x,int y,int size,Color color);
int measureText(const char* text,int size);
}
