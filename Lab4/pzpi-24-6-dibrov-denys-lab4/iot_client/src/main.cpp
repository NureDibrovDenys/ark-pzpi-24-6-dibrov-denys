#include <Arduino.h>

#include "sensor_manager.h"
#include "network_manager.h"
#include "api_client.h"
#include "telemetry_manager.h"
#include "secrets.h"

#include <WiFi.h>

constexpr const char* WIFI_SSID = "Wokwi-GUEST";
constexpr const char* WIFI_PASSWORD = "";

constexpr const char* API_BASE_URL =
    "http://host.wokwi.internal:8000";

constexpr int MEASUREMENT_LIMIT = 5;

// Інтервал отримання вимірювань і повторних спроб надсилання
constexpr uint32_t MEASUREMENT_INTERVAL = 2000;
constexpr uint32_t SEND_INTERVAL = 1000;

ApiClient api(API_BASE_URL);
TelemetryManager telemetry(api);

enum class ClientState {
    IDLE,
    MEASURING,
    COMPLETED,
    ERROR
};

ClientState state = ClientState::IDLE;

int collectedMeasurements = 0;
int sentMeasurements = 0;

uint32_t lastMeasurementAt = 0;
uint32_t lastSendAttemptAt = 0;

// Отримання вимірювання з датчиків та збереження в буфері
void collectMeasurement() {
    if (collectedMeasurements >= MEASUREMENT_LIMIT) {
        return;
    }

    SensorMeasurement measurement{};

    if (!readSensors(measurement)) {
        Serial.println("Invalid sensor measurement");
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

    // Зберігаємо вимірювання в буфері перед надсиланням
    if (!telemetry.enqueueMeasurement(measurement)) {
        Serial.println("Failed to add measurement to buffer");
        return;
    }

    collectedMeasurements++;

    Serial.printf(
        "Measurements collected: %d/%d\n",
        collectedMeasurements,
        MEASUREMENT_LIMIT
    );
}

// Надсилання накопичених вимірювань
void sendBufferedMeasurements() {
    // Якщо немає даних для надсилання, очікуємо нових вимірювань
    if (telemetry.pendingCount() == 0
        && collectedMeasurements < MEASUREMENT_LIMIT) {
        return;
    }

    // За відсутності з'єднання залишаємо дані в буфері
    if (!isWiFiConnected()) {
        Serial.println("No Wi-Fi connection. Waiting...");
        return;
    }

    // Повторна авторизація у разі втрати токена
    if (!api.isAuthenticated()) {
        if (!api.login(API_EMAIL, API_PASSWORD)) {
            Serial.println("Authentication failed. Retrying...");
            return;
        }
    }

    // Надсилаємо перше вимірювання з буфера
    if (telemetry.pendingCount() > 0) {
    
        FlushResult result = telemetry.flushOne();

      
        if (result == FlushResult::SENT) {
            sentMeasurements++;

            Serial.printf(
                "Measurements sent: %d/%d\n",
                sentMeasurements,
                MEASUREMENT_LIMIT
            );
        }
        else if (result == FlushResult::RETRY_LATER) {
            Serial.println("Transmission will be retried");
        }
        else if (result == FlushResult::REJECTED) {
            Serial.println("Measurement rejected by server");
            state = ClientState::ERROR;
            return;
        }
    }

    // Завершуємо сесію після підтвердження всіх вимірювань
    if (collectedMeasurements == MEASUREMENT_LIMIT
        && sentMeasurements == MEASUREMENT_LIMIT
        && telemetry.pendingCount() == 0) {

        EndResult result = telemetry.end();

        if (result == EndResult::COMPLETED) {
            state = ClientState::COMPLETED;

            Serial.println("[INFO] Telemetry collection completed");
        }
        else if (result == EndResult::RETRY_LATER) {
            Serial.println("[SESSION] Completion will be retried");
        }
        else if (result == EndResult::REJECTED) {
            state = ClientState::ERROR;

            Serial.println("[ERROR] Session completion rejected");
        }
    }
}

void setup() {
    Serial.begin(115200);

    Serial.println("DroneCare IoT Client");

    // Ініціалізація датчиків
    if (!initSensors()) {
        Serial.println("Sensor initialization failed");
        state = ClientState::ERROR;
        return;
    }

    // Підключення до мережі
    if (!connectWiFi(WIFI_SSID, WIFI_PASSWORD)) {
        state = ClientState::ERROR;
        return;
    }

    // Авторизація на сервері
    if (!api.login(API_EMAIL, API_PASSWORD)) {
        Serial.println("Authentication failed");
        state = ClientState::ERROR;
        return;
    }

    Serial.println("Authentication successful");

    // Створення телеметричної сесії
    if (!telemetry.start(SERVICE_SESSION_ID)) {
        Serial.println("Telemetry session creation failed");
        state = ClientState::ERROR;
        return;
    }

    lastMeasurementAt = millis();
    lastSendAttemptAt = millis();

    state = ClientState::MEASURING;
}

void loop() {
    if (state != ClientState::MEASURING) {
        delay(1000);
        return;
    }

    // Перевіряємо та за необхідності відновлюємо Wi-Fi
    maintainWiFi(WIFI_SSID, WIFI_PASSWORD);

    // // Тимчасова імітація втрати Wi-Fi для тестування
    // static bool testStarted = false;
    // static uint32_t offlineStartedAt = 0;

    // if (!testStarted && sentMeasurements == 1) {
    //     testStarted = true;
    //     offlineStartedAt = millis();

    //     Serial.println("[TEST] Disconnecting Wi-Fi");

    //     WiFi.disconnect(true, false);
    // }

    // Через 8 секунд дозволяємо відновлення з'єднання
    // if (!testStarted || millis() - offlineStartedAt >= 8000) {
    //     maintainWiFi(WIFI_SSID, WIFI_PASSWORD);
    // }

    // Отримуємо вимірювання через заданий інтервал
    if (millis() - lastMeasurementAt >= MEASUREMENT_INTERVAL) {
        lastMeasurementAt = millis();

        collectMeasurement();
    }

    // Періодично надсилаємо дані з буфера
    if (millis() - lastSendAttemptAt >= SEND_INTERVAL) {
        sendBufferedMeasurements();

        lastSendAttemptAt = millis();
    }

    delay(20);
}