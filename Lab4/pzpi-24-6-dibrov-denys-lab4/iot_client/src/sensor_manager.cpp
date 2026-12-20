#include "sensor_manager.h"

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <math.h>

constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;
constexpr int TEMPERATURE_PIN = 27;
constexpr int VOLTAGE_PIN = 34;

Adafruit_MPU6050 mpu;

OneWire oneWire(TEMPERATURE_PIN);
DallasTemperature temperatureSensor(&oneWire);

bool initSensors() {
    Wire.begin(SDA_PIN, SCL_PIN);

    if (!mpu.begin(0x68, &Wire)) {
        Serial.println("MPU6050 initialization failed");
        return false;
    }

    Serial.println("MPU6050 initialized");

    temperatureSensor.begin();

    if (temperatureSensor.getDeviceCount() == 0) {
        Serial.println("DS18B20 not found");
        return false;
    }

    Serial.println("DS18B20 initialized");

    pinMode(VOLTAGE_PIN, INPUT);
    analogReadResolution(12);

    Serial.println("Voltage input initialized");

    return true;
}

bool readSensors(SensorMeasurement& measurement) {
    Wire.beginTransmission(0x68);

    if (Wire.endTransmission() != 0) {
        return false;
    }

    sensors_event_t acceleration;
    sensors_event_t gyroscope;
    sensors_event_t temperature;

    if (!mpu.getEvent(
        &acceleration,
        &gyroscope,
        &temperature
    )) {
        return false;
    }

    measurement.acceleration_x = acceleration.acceleration.x;
    measurement.acceleration_y = acceleration.acceleration.y;
    measurement.acceleration_z = acceleration.acceleration.z;

    temperatureSensor.requestTemperatures();

    measurement.temperature_c =
        temperatureSensor.getTempCByIndex(0);

    int rawVoltage = analogRead(VOLTAGE_PIN);

    // Моделювання напруги в діапазоні 0–5 В.
    measurement.voltage_v = rawVoltage * 5.0f / 4095.0f;

    return isfinite(measurement.acceleration_x)
        && isfinite(measurement.acceleration_y)
        && isfinite(measurement.acceleration_z)
        && isfinite(measurement.temperature_c)
        && measurement.temperature_c >= -55.0f
        && measurement.temperature_c <= 125.0f
        && measurement.voltage_v >= 0.0f
        && measurement.voltage_v <= 5.0f;
}