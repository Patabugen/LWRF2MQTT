#pragma once

#include <Arduino.h>
#include <WiFi.h>

extern WiFiClient wifiClient;

void connectToWiFi();
bool wifiEnsureConnected();
const char *wifiStatusText(wl_status_t status);
