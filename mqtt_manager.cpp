#include "config.h"

#include <PubSubClient.h>

#include "wifi_manager.h"
#include "mqtt_manager.h"

static PubSubClient mqttClient(wifiClient);
static unsigned long lastMqttAttempt = 0;

void mqttSetup()
{
  mqttClient.setServer(mqttServer, mqttPort);
}

void mqttLoop()
{
  mqttClient.loop();
}

void mqttPublish(const char *payload)
{
  mqttClient.publish(mqtt_topic, payload);
}

// PubSubClient state codes (PubSubClient.h) mapped to the likely cause
static const char *mqttStateText(int state)
{
  switch (state)
  {
    case MQTT_CONNECTION_TIMEOUT:      return "connection timeout - broker did not answer, check the port";
    case MQTT_CONNECTION_LOST:         return "network connection lost";
    case MQTT_CONNECT_FAILED:          return "connect failed - could not open TCP, wrong IP/port or broker down";
    case MQTT_DISCONNECTED:            return "disconnected";
    case MQTT_CONNECTED:               return "connected";
    case MQTT_CONNECT_BAD_PROTOCOL:    return "bad protocol - broker does not accept MQTT 3.1.1 on this port";
    case MQTT_CONNECT_BAD_CLIENT_ID:   return "bad client id - rejected by the broker (empty or disallowed)";
    case MQTT_CONNECT_UNAVAILABLE:     return "server unavailable - broker refusing connections for now";
    case MQTT_CONNECT_BAD_CREDENTIALS: return "bad username or password - check mqtt_user/mqtt_password in config.h";
    case MQTT_CONNECT_UNAUTHORIZED:    return "not authorized - broker requires credentials (check mqtt_user/mqtt_password in config.h)";
    default:                           return "unknown";
  }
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
    Serial.print("MQTT connect failed, state ");
    Serial.print(mqttClient.state());
    Serial.print(": ");
    Serial.println(mqttStateText(mqttClient.state()));
    return false;
  }

  mqttClient.publish(mqtt_lwt_topic, "online", true);
  Serial.println("MQTT connected");
  return true;
}

bool mqttEnsureConnected()
{
  // Check MQTT is connected, and retry if not
  if (!mqttClient.connected())
  {
    static bool firstAttempt = true;
    // Try immediately on first call, then retry every 5 seconds
    if (firstAttempt || millis() - lastMqttAttempt >= 5000)
    {
      firstAttempt = false;
      lastMqttAttempt = millis();
      // If we didn't have MQTT we can't broadcast, so connect and try-again next loop
      connectMqtt();
    }
    // Yield so the loop doesn't busy-spin and trip the ESP32 task watchdog
    delay(1000);
    return false;
  }
  return true;
}

