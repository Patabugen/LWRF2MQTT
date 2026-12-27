/*
	LightwaveRF 433MHz receiver -> MQTT bridge (ESP32)

	Setup: copy config.h.example to config.h and fill in your values.
*/

#include "config.h"

#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "serial_manager.h"
#include "LwRx.h"

const byte messageLen = 10;
byte message[messageLen];

void setup()
{
  connectSerial();

  Serial.println("LWRF2MQTT Starting...");

  // WiFi must be up before anything else is set up (RF, MQTT) - nothing
  // downstream works without it.
  connectToWiFi();
  while (!wifiEnsureConnected()) {}

  // Setup the Lightwave Reciever
  lwrx_setup(RX_PIN);

  // Setup the MQTT
  mqttSetup();

  Serial.print("Publishing to: ");
  Serial.println(mqtt_topic);
}

void loop()
{
  // Abort without WiFi - we have nowhere to send incoming messages to.
  if (!wifiEnsureConnected())
  {
    // Drop RF messages received while offline rather than publishing them stale later
    if (lwrx_message())
      lwrx_getmessage(message, messageLen);
    return;
  }

  // Abort without MQTT for the same reason.
  if (!mqttEnsureConnected())
    return;

  mqttLoop();

  // If a LightwaveRF message has been received
  if (lwrx_message())
  {
    // and it isn't empty
    if (!lwrx_getmessage(message, messageLen))
      return;

    // Read the message
    char payload[messageLen * 2 + 1];
    for (byte i = 0; i < messageLen; i++)
    {
      sprintf(payload + i * 2, "%02X", message[i]);
    }
    
    // Log it to Serial and send it out on MQTT
    Serial.print("Received: ");
    Serial.println(payload);
    mqttPublish(payload);
  }
}
