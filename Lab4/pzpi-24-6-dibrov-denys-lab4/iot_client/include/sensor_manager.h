#pragma once

struct SensorMeasurement {
    float acceleration_x;
    float acceleration_y;
    float acceleration_z;
    float temperature_c;
    float voltage_v;
};

bool initSensors();

bool readSensors(SensorMeasurement& measurement);