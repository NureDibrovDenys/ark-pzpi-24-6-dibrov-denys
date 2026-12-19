#include <Arduino.h>

#include "sensor_manager.h"
#include "network_manager.h"
#include "api_client.h"
#include "telemetry_manager.h"
#include "secrets.h"

constexpr const char* WIFI_SSID = "Wokwi-GUEST";
constexpr const char* WIFI_PASSWORD = "";

constexpr const char* API_BASE_URL =
    "http://host.wokwi.internal:8000";

constexpr int MEASUREMENT_LIMIT = 5;

ApiClient api(API_BASE_URL);
TelemetryManager telemetry(api);

enum class ClientState {
    IDLE,
    MEASURING,
    COMPLETED,
    ERROR
};

ClientState state = ClientState::IDLE;

int sentMeasurements = 0;

void setup() {
    Serial.begin(115200);

    Serial.println("DroneCare IoT Client");

    if (!initSensors()) {
        Serial.println("Sensor initialization failed");
        state = ClientState::ERROR;
        return;
    }

    if (!connectWiFi(WIFI_SSID, WIFI_PASSWORD)) {
        state = ClientState::ERROR;
        return;
    }

    if (!api.login(API_EMAIL, API_PASSWORD)) {
        Serial.println("Authentication failed");
        state = ClientState::ERROR;
        return;
    }

    Serial.println("Authentication successful");

    if (!telemetry.start(SERVICE_SESSION_ID)) {
        Serial.println("Telemetry session creation failed");
        state = ClientState::ERROR;
        return;
    }

    state = ClientState::MEASURING;
}

void loop() {
    if (state != ClientState::MEASURING) {
        delay(1000);
        return;
    }

    SensorMeasurement measurement{};

    if (!readSensors(measurement)) {
        Serial.println("Invalid sensor measurement");
        delay(2000);
        return;
    }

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

    if (!telemetry.sendMeasurement(measurement)) {
        Serial.println("Measurement transmission failed");
        state = ClientState::ERROR;
        return;
    }

    sentMeasurements++;

    Serial.printf(
        "Measurements sent: %d/%d\n",
        sentMeasurements,
        MEASUREMENT_LIMIT
    );

    if (sentMeasurements >= MEASUREMENT_LIMIT) {
        if (telemetry.end()) {
            state = ClientState::COMPLETED;
            Serial.println("Telemetry collection completed");
        } else {
            state = ClientState::ERROR;
            Serial.println("Telemetry session completion failed");
        }

        return;
    }

    delay(2000);
}