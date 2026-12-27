#include "config.h"

#include <ESPmDNS.h>

#include "wifi_manager.h"

WiFiClient wifiClient;
static unsigned long lastWiFiAttempt = 0;

// ESP-IDF disconnect reasons (esp_wifi_types.h) for the common failure causes
static const char *wifiDisconnectReasonText(uint8_t reason)
{
  switch (reason)
  {
    case 2:   return "auth expired";
    case 15:  return "4-way handshake timeout (wrong password?)";
    case 200: return "beacon timeout (weak signal / AP gone)";
    case 201: return "no AP found (wrong SSID or 5GHz-only network?)";
    case 202: return "auth failed (wrong password?)";
    case 203: return "association failed";
    default:  return "";
  }
}

// Fired from the WiFi task the moment the driver gives up on an attempt,
// so we get the "why" immediately rather than on our 30s poll
static void onWiFiDisconnected(WiFiEvent_t event, WiFiEventInfo_t info)
{
  uint8_t reason = info.wifi_sta_disconnected.reason;
  const char *text = wifiDisconnectReasonText(reason);
  Serial.print("WiFi disconnected, reason ");
  Serial.print(reason);
  if (*text)
  {
    Serial.print(": ");
    Serial.print(text);
  }
  Serial.println();
}

void connectToWiFi()
{
  Serial.print("WiFi connecting to ");
  Serial.println(SSID);

  // WPA passwords are 8+ characters; an empty PWD means an open network
  if (PWD[0] != '\0' && strlen(PWD) < 8)
    Serial.println("WARNING: PWD is 1-7 characters, but WPA needs 8+ - check config.h");

  // Station mode: join an existing Wi-Fi network as a client (not broadcast our own AP)
  WiFi.mode(WIFI_STA);
  // Set hostname before begin so DHCP registers it
  WiFi.setHostname(hostname);
  // Register before begin so we catch the first failed attempt
  WiFi.onEvent(onWiFiDisconnected, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.begin(SSID, PWD);
  lastWiFiAttempt = millis();
}

bool wifiEnsureConnected()
{
  wl_status_t status = WiFi.status();
  static bool wasConnected = false;
  if (status == WL_CONNECTED)
  {
    if (!wasConnected)
    {
      wasConnected = true;
      Serial.print("WiFi connected, IP ");
      Serial.print(WiFi.localIP());
      Serial.print(", RSSI ");
      Serial.print(WiFi.RSSI());
      Serial.println(" dBm");
    }

    static bool mdnsStarted = false;
    if (!mdnsStarted)
    {
      mdnsStarted = true;
      if (!MDNS.begin(hostname))
        Serial.println("mDNS start failed - try using an IP for the MQTT server instead of a hostname");
    }
    return true;
  }

  wasConnected = false;

  // Don't call reconnect every 5s - it aborts a slow association/DHCP
  if (millis() - lastWiFiAttempt > 30000)
  {
    lastWiFiAttempt = millis();
    Serial.print("WiFi not connected: ");
    Serial.println(wifiStatusText(status));
    WiFi.reconnect();
  }
  // Yield so the loop doesn't busy-spin and trip the ESP32 task watchdog
  delay(1000);
  return false;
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
