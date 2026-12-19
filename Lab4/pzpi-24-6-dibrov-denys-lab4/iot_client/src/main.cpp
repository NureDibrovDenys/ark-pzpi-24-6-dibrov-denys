#include <Arduino.h>
#include <ArduinoJson.h>

#include "sensor_manager.h"
#include "network_manager.h"
#include "api_client.h"
#include "secrets.h"

constexpr const char* WIFI_SSID = "Wokwi-GUEST";
constexpr const char* WIFI_PASSWORD = "";

constexpr const char* API_BASE_URL =
    "http://host.wokwi.internal:8000";

ApiClient api(API_BASE_URL);

bool sensorsReady = false;

void setup() {
    Serial.begin(115200);

    Serial.println("DroneCare IoT Client");

    sensorsReady = initSensors();

    if (!sensorsReady) {
        Serial.println("Sensor initialization failed");
    }

    if (!connectWiFi(WIFI_SSID, WIFI_PASSWORD)) {
        return;
    }

    Serial.println("Authenticating...");

    if (!api.login(API_EMAIL, API_PASSWORD)) {
        Serial.println("Authentication failed");
        return;
    }

    Serial.println("Authentication successful");

    ApiResponse response = api.get("/auth/me");

    Serial.printf(
        "GET /auth/me status: %d\n",
        response.status
    );

    if (response.status == 200) {
        JsonDocument user;

        if (!deserializeJson(user, response.body)) {
            Serial.printf(
                "Authenticated user ID: %d\n",
                user["id"].as<int>()
            );
        }

        Serial.println("Protected API access confirmed");
    } else {
        Serial.println("Protected API access failed");
    }
}

void loop() {
    if (!sensorsReady) {
        delay(1000);
        return;
    }

    SensorMeasurement measurement{};

    if (readSensors(measurement)) {
        Serial.println("\n=== Telemetry measurement ===");

        Serial.printf("Acceleration X: %.3f m/s2\n",
                      measurement.acceleration_x);

        Serial.printf("Acceleration Y: %.3f m/s2\n",
                      measurement.acceleration_y);

        Serial.printf("Acceleration Z: %.3f m/s2\n",
                      measurement.acceleration_z);

        Serial.printf("Temperature: %.2f C\n",
                      measurement.temperature_c);

        Serial.printf("Voltage: %.2f V\n",
                      measurement.voltage_v);
    } else {
        Serial.println("Invalid sensor measurement");
    }

    delay(2000);
}