#pragma once

#include <Arduino.h>
#include "sensor_manager.h"

struct BufferedMeasurement {
    SensorMeasurement measurement;
    String clientId;
    uint32_t elapsedMs;
};

class DataBuffer {
private:
    static constexpr size_t CAPACITY = 16;

    BufferedMeasurement items[CAPACITY];

    size_t head = 0;
    size_t count = 0;

public:
    bool push(const BufferedMeasurement& item) {
        if (isFull()) {
            return false;
        }

        size_t tail = (head + count) % CAPACITY;

        items[tail] = item;
        count++;

        return true;
    }

    const BufferedMeasurement* front() const {
        if (isEmpty()) {
            return nullptr;
        }

        return &items[head];
    }

    bool pop() {
        if (isEmpty()) {
            return false;
        }

        items[head] = BufferedMeasurement{};

        head = (head + 1) % CAPACITY;
        count--;

        return true;
    }

    bool isEmpty() const {
        return count == 0;
    }

    bool isFull() const {
        return count == CAPACITY;
    }

    size_t size() const {
        return count;
    }
};