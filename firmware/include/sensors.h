#pragma once
#include <Arduino.h>
#include "types.h"

class SensorSuite {
public:
    void begin();
    void update(uint32_t nowMs, FaultFlags& faults);
    void calibrateGyro();

    const SensorSnapshot& data() const { return _data; }

private:
    bool initMPU6050();
    bool readMPU6050(float dtSec);
    void recoverI2C();
    void updateBattery(uint32_t nowMs, FaultFlags& faults);
    void updateUltrasonic(uint32_t nowMs, FaultFlags& faults);

    SensorSnapshot _data;

    // Bateria
    bool     _batInit         = false;
    uint32_t _lastBatMs       = 0;
    uint32_t _lowBattStartMs  = 0;
    uint32_t _critBattStartMs = 0;

    // IMU
    uint32_t _lastImuMs       = 0;
    uint32_t _lastImuRetryMs  = 0;
    uint8_t  _imuFailCount    = 0;
    float    _gyroBiasZ       = 0.0f;
    float    _gyroBiasX       = 0.0f;
    float    _gyroBiasY       = 0.0f;

    // Ultrassonico (filtro mediana de 3 amostras + taxa de aproximacao)
    uint32_t _lastUsMs        = 0;
    uint8_t  _usFailCount     = 0;
    float    _usBuf[3]        = {150.0f, 150.0f, 150.0f};
    uint8_t  _usBufIdx        = 0;
    float    _prevFilteredCm  = 150.0f;
    uint32_t _prevUsValidMs   = 0;
};
