#include "telemetry_manager.h"

#include <ArduinoJson.h>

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

    Serial.printf(
        "Telemetry session created. ID: %d\n",
        sessionId
    );

    return true;
}

bool TelemetryManager::sendMeasurement(
    const SensorMeasurement& measurement
) {
    if (!isActive()) {
        return false;
    }

    JsonDocument document;

    document["acceleration_x"] = measurement.acceleration_x;
    document["acceleration_y"] = measurement.acceleration_y;
    document["acceleration_z"] = measurement.acceleration_z;
    document["temperature_c"] = measurement.temperature_c;
    document["voltage_v"] = measurement.voltage_v;

    String body;
    serializeJson(document, body);

    String path = String("/telemetry/sessions/")
        + sessionId + "/measurements";

    ApiResponse response = api.postJson(path, body);

    Serial.printf(
        "Measurement HTTP status: %d\n",
        response.status
    );

    if (response.status != 201) {
        Serial.println(response.body);
        return false;
    }

    return true;
}

bool TelemetryManager::end() {
    if (!isActive()) {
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