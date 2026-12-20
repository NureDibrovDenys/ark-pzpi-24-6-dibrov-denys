#pragma once

bool connectWiFi(const char* ssid, const char* password);

bool isWiFiConnected();

void maintainWiFi(const char* ssid, const char* password);