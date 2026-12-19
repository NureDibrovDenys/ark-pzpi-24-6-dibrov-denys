#pragma once

#include "api_client.h"
#include "sensor_manager.h"

class TelemetryManager {
private:
    ApiClient& api;
    int sessionId = 0;

public:
    explicit TelemetryManager(ApiClient& api);

    bool start(int serviceSessionId);

    bool sendMeasurement(
        const SensorMeasurement& measurement
    );

    bool end();

    bool isActive() const;

    int getSessionId() const;
};