#include "config.h"

#include "serial.h"

void connectSerial()
{
  // Start listening
  Serial.begin(115200);

  #if APP_DEBUG
    // Wait for the Serial to connect, so we don't lose debug messages in Arduino IDE
    // if they're sent before the serial connects (basically our startup messages)
    unsigned long serialStart = millis();
    // TODO: Skip this if we're not in debug mode? (so live devices don't need to wait)
    while (!Serial.available() && millis() - serialStart < 5000)
    {
      delay(10);
    }
  #endif
}
