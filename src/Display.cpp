#include <Arduino.h>
#include "Display.h"

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

bool initDisplay()
{
	Wire.begin(OLED_SDA, OLED_SCL);

	if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
	{
		Serial.println(F("SSD1306 allocation/init failed"));
		return false;
	}

	display.clearDisplay();
	display.display();

	Serial.println("SSD1306 initialized");
	return true;
}

void ClearDisplay()
{
  display.clearDisplay();
  display.display();
}

void LineDisplay()
{
  display.drawLine(SCREEN_WIDTH / 2, 0, SCREEN_WIDTH / 2, SCREEN_HEIGHT - 1, SSD1306_WHITE);
  display.drawLine(0, SCREEN_HEIGHT / 2, SCREEN_WIDTH - 1, SCREEN_HEIGHT / 2, SSD1306_WHITE);
  display.setCursor(0, 0);
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.display();
}

void WriteText(const char* text_1, const char* text_2, const char* text_3, const char* text_4)
{
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  const char* t1 = text_1 ? text_1 : "";
  const char* t2 = text_2 ? text_2 : "";
  const char* t3 = text_3 ? text_3 : "";
  const char* t4 = text_4 ? text_4 : "";

  auto drawCentered = [](const char* text, int16_t centerX, int16_t centerY)
  {
    int16_t x1 = 0;
    int16_t y1 = 0;
    uint16_t width = 0;
    uint16_t height = 0;

    display.getTextBounds(text, 0, 0, &x1, &y1, &width, &height);

    int16_t x = centerX - static_cast<int16_t>(width) / 2;
    int16_t y = centerY - static_cast<int16_t>(height) / 2;

    display.setCursor(x, y);
    display.print(text);
  };

  drawCentered(t1, SCREEN_WIDTH / 4, SCREEN_HEIGHT / 4);
  drawCentered(t2, (SCREEN_WIDTH * 3) / 4, SCREEN_HEIGHT / 4);
  drawCentered(t3, SCREEN_WIDTH / 4, (SCREEN_HEIGHT * 3) / 4);
  drawCentered(t4, (SCREEN_WIDTH * 3) / 4, (SCREEN_HEIGHT * 3) / 4);

  display.display();
}

