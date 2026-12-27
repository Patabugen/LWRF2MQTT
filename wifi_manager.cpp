#include "config.h"

#include "wifi_manager.h"

WiFiClient wifiClient;
static unsigned long lastWiFiAttempt = 0;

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

bool wifiEnsureConnected()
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
    return false;
  }
  return true;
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
