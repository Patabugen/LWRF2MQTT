#pragma once

#include <Arduino.h>

void mqttSetup();
bool connectMqtt();
bool mqttEnsureConnected();
void mqttLoop();
void mqttPublish(const char *payload);
