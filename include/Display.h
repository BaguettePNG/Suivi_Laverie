#ifndef __Display_H__
#define __Display_H__

#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include "CONFIG.h"

extern Adafruit_SSD1306 display;

bool initDisplay();
void ClearDisplay();
void LineDisplay();
void WriteText(const char* text_1, const char* text_2, const char* text_3, const char* text_4);

#endif // __Display_H__