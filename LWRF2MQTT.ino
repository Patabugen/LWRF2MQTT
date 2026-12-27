/*
	LightwaveRF 433MHz receiver -> MQTT bridge (ESP32)

	Setup: copy config.h.example to config.h and fill in your values.
*/

#include "config.h"

#include <WiFi.h>
#include <ESPmDNS.h>
#include <PubSubClient.h>

#include "LwRx.h"

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

const byte messageLen = 10;
byte message[messageLen];
unsigned long lastWiFiAttempt = 0;
unsigned long lastMqttAttempt = 0;

void connectToWiFi()
{
  Serial.print("WiFi connecting to ");
  Serial.println(SSID);

  // Set hostname before begin so DHCP registers it
  WiFi.setHostname(hostname);
  WiFi.begin(SSID, PWD);

  // When we started trying to connect
  unsigned long wifiStart = millis();

  // Wait until we not connected, or the 15 second timeout finishes
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < 15000)
  {
    delay(5000);
    
    Serial.print("x");
    Serial.print(" status=");
    Serial.println(wifiStatusText(WiFi.status()));
    Serial.println(WiFi.status());
  }

  // If we are still not connected, show some errors
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println();
    Serial.println("WiFi connect timed out, continuing for diagnostics");
    return;
  }

  Serial.println();
  Serial.print("WiFi hostname: ");
  Serial.println(hostname);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// Single connect path for boot and reconnect, so the last will always registers
bool connectMqtt()
{
  // Resolve first so a bad/mDNS hostname is reported distinctly from a refused connection
  IPAddress broker;
  if (!WiFi.hostByName(mqttServer, broker))
  {
    Serial.print("MQTT server did not resolve: ");
    Serial.println(mqttServer);
    return false;
  }

  Serial.print("MQTT connecting to ");
  Serial.println(broker);

  if (!mqttClient.connect(mqtt_id, mqtt_user, mqtt_password, mqtt_lwt_topic, 1, true, "offline", true))
  {
    Serial.print("MQTT connect failed, state = ");
    Serial.println(mqttClient.state());
    return false;
  }

  mqttClient.publish(mqtt_lwt_topic, "online", true);
  Serial.println("MQTT connected");
  return true;
}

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

void setup()
{
  connectSerial();

  Serial.println("LWRF2MQTT Starting...");

  // Setup the Lightwave Reciever
  lwrx_setup(RX_PIN);

  connectToWiFi();

  // If we have a hostname instead of an IP, check we can do mDNS
  if (!MDNS.begin(hostname))
  {
    Serial.println("mDNS start failed - try using an IP for the MQTT server instead of a hostname");
  }

  // Setup the MQTT
  mqttClient.setServer(mqttServer, mqttPort);
  connectMqtt();

  Serial.print("Publishing to: ");
  Serial.println(mqtt_topic);
}

void loop()
{
  // Check the WiFi is connected, and reconnect if not
  if (WiFi.status() != WL_CONNECTED)
  {
    // Only retry every 5 seconds
    if (millis() - lastWiFiAttempt > 5000)
    {
      lastWiFiAttempt = millis();
      Serial.println("WiFi lost, reconnecting ...");
      WiFi.reconnect();
    }
    delay(1000);
    return;
  }

  // Check MQTT is connected, and retry if not
  if (!mqttClient.connected())
  {
    // Retry connecting every 5 seconds
    if (millis() - lastMqttAttempt < 5000)
      return;
    lastMqttAttempt = millis();
    // If we didn't have MQTT we can't broadcast, so connect and try-again next loop
    connectMqtt();
    return;
  }

  mqttClient.loop();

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
    mqttClient.publish(mqtt_topic, payload);
  }
}

const char *wifiStatusText(wl_status_t status)
{
  switch (status)
  {
    case WL_IDLE_STATUS:      return "idle";
    case WL_NO_SSID_AVAIL:    return "no SSID available";
    case WL_SCAN_COMPLETED:   return "scan completed";
    case WL_CONNECTED:        return "connected";
    case WL_CONNECT_FAILED:   return "connect failed";
    case WL_CONNECTION_LOST:  return "connection lost";
    case WL_DISCONNECTED:     return "disconnected";
    case WL_NO_SHIELD:        return "no shield";
    default:                  return "unknown";
  }
}