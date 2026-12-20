#pragma once

#include "api_client.h"
#include "sensor_manager.h"
#include "data_buffer.h"

enum class FlushResult {
    EMPTY,
    SENT,
    RETRY_LATER,
    REJECTED
};

enum class EndResult {
    COMPLETED,
    RETRY_LATER,
    REJECTED
};

class TelemetryManager {
private:
    ApiClient& api;

    int sessionId = 0;
    uint32_t sessionStartedAt = 0;

    DataBuffer buffer;

public:
    explicit TelemetryManager(ApiClient& api);

    bool start(int serviceSessionId);

    bool enqueueMeasurement(
        const SensorMeasurement& measurement
    );

    FlushResult flushOne();

    size_t pendingCount() const;

    EndResult end();

    bool isActive() const;
    int getSessionId() const;
};