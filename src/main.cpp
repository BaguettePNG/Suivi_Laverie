#include <Arduino.h>

#include "Display.h"
#include "Web.h"

void setup()
{
  Serial.begin(115200);
  delay(200);

  // Display initialization
  /*
  initDisplay();
  */

  // Web initialization
  InitWeb();
}

void loop()
{
  /*
  ClearDisplay();
  LineDisplay();
  WriteText("Bonjour", "test", "salut", "4");
  */

  delay(2000);
}