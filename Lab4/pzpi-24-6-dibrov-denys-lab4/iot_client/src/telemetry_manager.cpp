#include "telemetry_manager.h"

#include <ArduinoJson.h>

#include <esp_random.h>


static String generateUUID() {
    uint8_t bytes[16];

    esp_fill_random(bytes, sizeof(bytes));

    // UUID версії 4
    bytes[6] = (bytes[6] & 0x0F) | 0x40;
    bytes[8] = (bytes[8] & 0x3F) | 0x80;

    char uuid[37];

    snprintf(
        uuid, sizeof(uuid),
        "%02x%02x%02x%02x-"
        "%02x%02x-%02x%02x-"
        "%02x%02x-%02x%02x%02x%02x%02x%02x",
        bytes[0], bytes[1], bytes[2], bytes[3],
        bytes[4], bytes[5], bytes[6], bytes[7],
        bytes[8], bytes[9], bytes[10], bytes[11],
        bytes[12], bytes[13], bytes[14], bytes[15]
    );

    return String(uuid);
}

TelemetryManager::TelemetryManager(ApiClient& api)
    : api(api) {
}

bool TelemetryManager::start(int serviceSessionId) {
    if (isActive() || serviceSessionId <= 0) {
        return false;
    }

    JsonDocument document;

    document["service_session_id"] = serviceSessionId;
    document["description"] = "DroneCare IoT telemetry";

    String body;
    serializeJson(document, body);

    ApiResponse response = api.postJson(
        "/telemetry/sessions",
        body
    );

    Serial.printf(
        "Create telemetry session HTTP status: %d\n",
        response.status
    );

    if (response.status != 201) {
        Serial.println(response.body);
        return false;
    }

    JsonDocument result;

    if (deserializeJson(result, response.body)) {
        Serial.println("Invalid telemetry session response");
        return false;
    }

    int createdId = result["id"] | 0;

    if (createdId <= 0) {
        return false;
    }

    sessionId = createdId;

    sessionStartedAt = millis();

    Serial.printf(
        "Telemetry session created. ID: %d\n",
        sessionId
    );

    return true;
}


bool TelemetryManager::enqueueMeasurement(
    const SensorMeasurement& measurement
) {
    if (!isActive() || buffer.isFull()) {
        return false;
    }

    BufferedMeasurement item{};

    item.measurement = measurement;
    item.clientId = generateUUID();
    item.elapsedMs = millis() - sessionStartedAt;

    if (!buffer.push(item)) {
        return false;
    }

    Serial.printf(
        "Measurement buffered. Pending: %u\n",
        static_cast<unsigned>(buffer.size())
    );

    return true;
}

FlushResult TelemetryManager::flushOne() {
    if (!isActive()) {
        return FlushResult::REJECTED;
    }

    const BufferedMeasurement* item = buffer.front();

    if (item == nullptr) {
        return FlushResult::EMPTY;
    }

    JsonDocument document;

    document["client_measurement_id"] = item->clientId;
    document["elapsed_ms"] = item->elapsedMs;

    document["acceleration_x"] = item->measurement.acceleration_x;
    document["acceleration_y"] = item->measurement.acceleration_y;
    document["acceleration_z"] = item->measurement.acceleration_z;
    document["temperature_c"] = item->measurement.temperature_c;
    document["voltage_v"] = item->measurement.voltage_v;

    String body;
    serializeJson(document, body);

    String path = String("/telemetry/sessions/")
        + sessionId + "/measurements";

    ApiResponse response = api.postJson(path, body);

    Serial.printf(
        "Measurement HTTP status: %d\n",
        response.status
    );

    if (response.status == 200 || response.status == 201) {
        buffer.pop();

        Serial.printf(
            "Measurement confirmed. Pending: %u\n",
            static_cast<unsigned>(buffer.size())
        );

        return FlushResult::SENT;
    }

    if (response.status <= 0
        || response.status == 401
        || response.status == 408
        || response.status == 429
        || response.status >= 500) {

        Serial.println("Measurement retained in buffer");

        return FlushResult::RETRY_LATER;
    }

    Serial.println(response.body);

    return FlushResult::REJECTED;
}

size_t TelemetryManager::pendingCount() const {
    return buffer.size();
}


bool TelemetryManager::end() {
   if (!isActive() || !buffer.isEmpty()) {
        return false;
    }

    String path = String("/telemetry/sessions/")
        + sessionId + "/end";

    ApiResponse response = api.postJson(path, "{}");

    Serial.printf(
        "End telemetry session HTTP status: %d\n",
        response.status
    );

    if (response.status != 200) {
        Serial.println(response.body);
        return false;
    }

    Serial.printf(
        "Telemetry session %d completed\n",
        sessionId
    );

    sessionId = 0;

    return true;
}

bool TelemetryManager::isActive() const {
    return sessionId > 0;
}

int TelemetryManager::getSessionId() const {
    return sessionId;
}