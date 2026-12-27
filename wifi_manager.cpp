#include "config.h"

#include <ESPmDNS.h>

#include "wifi_manager.h"

WiFiClient wifiClient;
static unsigned long lastWiFiAttempt = 0;

void connectToWiFi()
{
  Serial.print("WiFi connecting to ");
  Serial.println(SSID);

  // Station mode: join an existing Wi-Fi network as a client (not broadcast our own AP)
  WiFi.mode(WIFI_STA);
  // Set hostname before begin so DHCP registers it
  WiFi.setHostname(hostname);
  WiFi.begin(SSID, PWD);
  lastWiFiAttempt = millis();
}

bool wifiEnsureConnected()
{
  wl_status_t status = WiFi.status();
  if (status == WL_CONNECTED)
  {
    static bool mdnsStarted = false;
    if (!mdnsStarted)
    {
      mdnsStarted = true;
      if (!MDNS.begin(hostname))
        Serial.println("mDNS start failed - try using an IP for the MQTT server instead of a hostname");
    }
    return true;
  }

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
