#include "network_manager.h"

#include <Arduino.h>
#include <WiFi.h>

constexpr unsigned long WIFI_TIMEOUT = 20000;

// Інтервал між спробами відновлення з'єднання
constexpr uint32_t WIFI_RECONNECT_INTERVAL = 10000;

bool isWiFiConnected() {
    return WiFi.status() == WL_CONNECTED;
}

bool connectWiFi(const char* ssid, const char* password) {
    if (isWiFiConnected()) {
        return true;
    }

    Serial.println("Connecting to Wi-Fi...");

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    unsigned long startedAt = millis();

    while (!isWiFiConnected()) {
        if (millis() - startedAt >= WIFI_TIMEOUT) {
            Serial.println("\nWi-Fi connection timeout");
            return false;
        }

        delay(500);
        Serial.print(".");
    }

    Serial.println("\nWi-Fi connected!");

    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    return true;
}


void maintainWiFi(const char* ssid, const char* password) {
    static uint32_t lastReconnectAt = 0;
    static bool reconnecting = false;

    // Перевіряємо, чи з'єднання вже відновлено
    if (isWiFiConnected()) {
        if (reconnecting) {
            Serial.println("[NETWORK] Wi-Fi connection restored");

            reconnecting = false;
        }

        return;
    }

    // Повторюємо спробу підключення через заданий інтервал
    if (!reconnecting ||
        millis() - lastReconnectAt >= WIFI_RECONNECT_INTERVAL) {

        reconnecting = true;

        lastReconnectAt = millis();

        Serial.println("[NETWORK] Reconnecting to Wi-Fi...");

        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid, password);
    }
}