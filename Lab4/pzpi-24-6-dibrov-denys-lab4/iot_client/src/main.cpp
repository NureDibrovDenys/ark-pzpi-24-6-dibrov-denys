#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

const char* API_URL = "http://host.wokwi.internal:8000/";

void setup() {
    Serial.begin(115200);

    Serial.println("DroneCare IoT Client");
    Serial.println("Connecting to Wi-Fi...");

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);

    unsigned long startedAt = millis();

    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - startedAt >= 20000) {
            Serial.println("\nWi-Fi connection timeout");
            return;
        }

        delay(500);
        Serial.print(".");
    }

    Serial.println("\nWi-Fi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    HTTPClient http;

    http.begin(API_URL);
    http.setTimeout(5000);

    Serial.println("Sending request to DroneCare API...");

    int statusCode = http.GET();

    if (statusCode > 0) {
        Serial.print("HTTP status: ");
        Serial.println(statusCode);

        Serial.print("Response: ");
        Serial.println(http.getString());
    } else {
        Serial.print("Request failed: ");
        Serial.println(http.errorToString(statusCode));
    }

    http.end();
}

void loop() {
    delay(1000);
}