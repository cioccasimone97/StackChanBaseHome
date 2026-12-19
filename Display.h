#pragma once

#include <M5StackChan.h>

constexpr int TITLE_HEIGHT = 35;
extern int screenWidth, screenHeight, centerX, centerY, bodyCenterY;
extern uint16_t ledColor;

void initDisplay();
void showMessage(const char* text);
void drawTitleBar(uint16_t color, const String& text);
void drawFooterBar(const String& text);
void updateIndicators();
void drawPanel(const String& title);
