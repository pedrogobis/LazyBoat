#include "sensors.h"
#include "config.h"
#include <Wire.h>
#include <math.h>

static float median3(float a, float b, float c) {
    if ((a >= b && a <= c) || (a <= b && a >= c)) return a;
    if ((b >= a && b <= c) || (b <= a && b >= c)) return b;
    return c;
}

void SensorSuite::begin() {
    // ADC calibrado no ESP32-C3 (GPIO0)
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_BAT_ADC, ADC_11db);

    // Ultrassonico HC-SR04
    pinMode(PIN_US_TRIG, OUTPUT);
    pinMode(PIN_US_ECHO, INPUT);
    digitalWrite(PIN_US_TRIG, LOW);

    // Barramento I2C para MPU6050
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(400000);
    Wire.setTimeOut(20);

    if (initMPU6050()) {
        _data.imuValid = true;
        calibrateGyro();
    } else {
        _data.imuValid = false;
        Serial.println("[WARN] MPU6050 nao encontrado no boot — modo degradado sem IMU pronto.");
    }

    _lastImuMs = millis();
    _lastBatMs = millis();
    _lastUsMs  = millis();
}

bool SensorSuite::initMPU6050() {
    // Verifica WHO_AM_I (0x75) -> esperado 0x68 (ou 0x70/0x72 em clones MPU6500/9250)
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x75);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(MPU6050_ADDR, (uint8_t)1) != 1) return false;
    uint8_t who = Wire.read();
    if (who == 0x00 || who == 0xFF) return false;

    // Acorda MPU6050 (PWR_MGMT_1 = 0x00)
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x6B);
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) return false;

    // Filtro passa-baixa DLPF ~44 Hz (CONFIG = 0x03) — filtra vibracao dos motores!
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x1A);
    Wire.write(0x03);
    Wire.endTransmission();

    // Giroscopio +-500 deg/s (GYRO_CONFIG = 0x08 -> 65.5 LSB/(deg/s))
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x1B);
    Wire.write(0x08);
    Wire.endTransmission();

    // Acelerometro +-4g (ACCEL_CONFIG = 0x08 -> 8192 LSB/g)
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x1C);
    Wire.write(0x08);
    Wire.endTransmission();

    return true;
}

void SensorSuite::recoverI2C() {
    Wire.end();
    pinMode(PIN_I2C_SCL, OUTPUT);
    pinMode(PIN_I2C_SDA, INPUT_PULLUP);
    for (int i = 0; i < 9; i++) {
        digitalWrite(PIN_I2C_SCL, HIGH);
        delayMicroseconds(10);
        digitalWrite(PIN_I2C_SCL, LOW);
        delayMicroseconds(10);
    }
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(400000);
    Wire.setTimeOut(20);
}

void SensorSuite::calibrateGyro() {
    if (!_data.imuValid) return;
    Serial.println("[IMU] Calibrando giroscopio (mantenha o barco parado por 0.6s)...");
    float sx = 0, sy = 0, sz = 0;
    int valid = 0;
    for (int i = 0; i < 120; i++) {
        Wire.beginTransmission(MPU6050_ADDR);
        Wire.write(0x43); // GYRO_XOUT_H
        if (Wire.endTransmission(false) == 0 && Wire.requestFrom(MPU6050_ADDR, (uint8_t)6) == 6) {
            int16_t gx = (Wire.read() << 8) | Wire.read();
            int16_t gy = (Wire.read() << 8) | Wire.read();
            int16_t gz = (Wire.read() << 8) | Wire.read();
            sx += gx / 65.5f;
            sy += gy / 65.5f;
            sz += gz / 65.5f;
            valid++;
        }
        delay(5);
    }
    if (valid > 20) {
        _gyroBiasX = sx / valid;
        _gyroBiasY = sy / valid;
        _gyroBiasZ = sz / valid;
        _data.yawDeg = 0.0f;
        Serial.printf("[IMU] Bias calibrado: X=%.2f Y=%.2f Z=%.2f deg/s\n", _gyroBiasX, _gyroBiasY, _gyroBiasZ);
    }
}

bool SensorSuite::readMPU6050(float dtSec) {
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(0x3B); // ACCEL_XOUT_H .. GYRO_ZOUT_L (14 bytes)
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(MPU6050_ADDR, (uint8_t)14) != 14) return false;

    int16_t axRaw = (Wire.read() << 8) | Wire.read();
    int16_t ayRaw = (Wire.read() << 8) | Wire.read();
    int16_t azRaw = (Wire.read() << 8) | Wire.read();
    (void)Wire.read(); (void)Wire.read(); // temp
    int16_t gxRaw = (Wire.read() << 8) | Wire.read();
    int16_t gyRaw = (Wire.read() << 8) | Wire.read();
    int16_t gzRaw = (Wire.read() << 8) | Wire.read();

    // Detecta leitura travada toda em zero
    if (axRaw == 0 && ayRaw == 0 && azRaw == 0) return false;

    const float ax = axRaw / 8192.0f;
    const float ay = ayRaw / 8192.0f;
    const float az = azRaw / 8192.0f;

    const float gx = (gxRaw / 65.5f) - _gyroBiasX;
    const float gy = (gyRaw / 65.5f) - _gyroBiasY;
    const float gz = (gzRaw / 65.5f) - _gyroBiasZ;

    // Angulos pelo acelerometro
    const float accelRoll  = atan2f(ay, az) * 57.29578f;
    const float accelPitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 57.29578f;

    // Filtro complementar (96% giroscopio + 4% acelerometro)
    _data.rollDeg  = 0.96f * (_data.rollDeg  + gx * dtSec) + 0.04f * accelRoll;
    _data.pitchDeg = 0.96f * (_data.pitchDeg + gy * dtSec) + 0.04f * accelPitch;

    // Integracao de Yaw com zona morta pequena contra drift
    _data.yawRateDps = (fabsf(gz) < 0.8f) ? 0.0f : gz;
    _data.yawDeg    += _data.yawRateDps * dtSec;
    return true;
}

void SensorSuite::updateBattery(uint32_t nowMs, FaultFlags& faults) {
    if (nowMs - _lastBatMs < 100) return; // 10 Hz
    _lastBatMs = nowMs;

    // Media de 8 amostras calibradas em milivolts
    uint32_t mvSum = 0;
    for (int i = 0; i < 8; i++) {
        mvSum += analogReadMilliVolts(PIN_BAT_ADC);
    }
    const float adcVolts = (mvSum / 8.0f) / 1000.0f;
    const float rawBatV  = adcVolts * BAT_DIVIDER_RATIO * BAT_CALIB_FACTOR;

    if (!_batInit) {
        _data.batteryVoltage = rawBatV;
        _batInit = true;
    } else {
        // Suavizacao EMA para nao oscilar com picos curtos de motor
        _data.batteryVoltage = 0.85f * _data.batteryVoltage + 0.15f * rawBatV;
    }

    // Se estiver ligado so na USB do PC na bancada (sem bateria 2S -> tensao < 4.5V),
    // nao aciona corte critico para permitir testes livres na mesa!
    if (_data.batteryVoltage < 4.5f) {
        _data.batteryPct      = 100;
        faults.lowBattEco     = false;
        faults.critBattCutoff = false;
        _lowBattStartMs       = 0;
        _critBattStartMs      = 0;
        return;
    }

    // Curva linear aproximada de carga Li-Ion 2S (6.40V = 0%, 8.40V = 100%)
    float pct = (_data.batteryVoltage - BAT_VOLT_EMPTY) / (BAT_VOLT_FULL - BAT_VOLT_EMPTY) * 100.0f;
    if (pct < 0.0f) pct = 0.0f;
    if (pct > 100.0f) pct = 100.0f;
    _data.batteryPct = static_cast<uint8_t>(pct + 0.5f);

    // 1) Modo ECO automatico abaixo de 20% (< 6.80V por 3 s) com histerese
    if (!faults.lowBattEco) {
        if (_data.batteryVoltage <= BAT_VOLT_LOW_ECO) {
            if (_lowBattStartMs == 0) _lowBattStartMs = nowMs;
            if (nowMs - _lowBattStartMs >= BAT_HOLD_MS) {
                faults.lowBattEco = true;
                Serial.println("[BAT] Bateria < 20%! Ativando MODO ECO automatico.");
            }
        } else {
            _lowBattStartMs = 0;
        }
    } else if (_data.batteryVoltage >= BAT_VOLT_ECO_EXIT) {
        faults.lowBattEco = false;
        _lowBattStartMs   = 0;
    }

    // 2) Corte critico de protecao das celulas 18650 (<= 6.40V por 3 s)
    if (_data.batteryVoltage <= BAT_VOLT_EMPTY) {
        if (_critBattStartMs == 0) _critBattStartMs = nowMs;
        if (nowMs - _critBattStartMs >= BAT_HOLD_MS) {
            faults.critBattCutoff = true;
        }
    } else {
        _critBattStartMs = 0;
        if (_data.batteryVoltage >= BAT_VOLT_EMPTY + 0.35f) {
            faults.critBattCutoff = false;
        }
    }
}

void SensorSuite::updateUltrasonic(uint32_t nowMs, FaultFlags& faults) {
    if (nowMs - _lastUsMs < US_PING_INTERVAL_MS) return;
    _lastUsMs = nowMs;

    digitalWrite(PIN_US_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_US_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_US_TRIG, LOW);

    const uint32_t durUs = pulseIn(PIN_US_ECHO, HIGH, US_TIMEOUT_US);
    if (durUs == 0) {
        if (_usFailCount < 250) _usFailCount++;
        if (_usFailCount >= US_FAIL_LIMIT) {
            _data.usValid    = false;
            faults.usOffline = true;
        }
        return;
    }

    const float rawCm = (durUs * 0.0343f) * 0.5f;
    if (rawCm < 2.0f || rawCm > 380.0f) return;

    _usFailCount     = 0;
    _data.usValid    = true;
    faults.usOffline = false;

    // Filtro mediana de 3 amostras rejeita respingos da piscina
    _usBuf[_usBufIdx] = rawCm;
    _usBufIdx = (_usBufIdx + 1) % 3;
    const float filtCm = median3(_usBuf[0], _usBuf[1], _usBuf[2]);

    // Velocidade de aproximacao (cm/s) p/ detectar objetos entrando subitamente na frente
    if (_prevUsValidMs > 0 && nowMs > _prevUsValidMs) {
        const float dtSec = (nowMs - _prevUsValidMs) / 1000.0f;
        if (dtSec > 0.02f && dtSec < 0.5f) {
            const float instRate = (_prevFilteredCm - filtCm) / dtSec;
            _data.closingRateCms = 0.6f * _data.closingRateCms + 0.4f * instRate;
        }
    }
    _prevFilteredCm = filtCm;
    _prevUsValidMs  = nowMs;
    _data.distanceCm = filtCm;
}

void SensorSuite::update(uint32_t nowMs, FaultFlags& faults) {
    // 1) IMU a ~50 Hz com recuperacao automatica em caso de travamento I2C
    if (nowMs - _lastImuMs >= 20) {
        const float dtSec = (nowMs - _lastImuMs) / 1000.0f;
        _lastImuMs = nowMs;

        if (_data.imuValid) {
            if (readMPU6050(dtSec)) {
                _imuFailCount     = 0;
                faults.imuOffline = false;
            } else {
                _imuFailCount++;
                if (_imuFailCount >= 10) {
                    Serial.println("[FDIR] MPU6050 parou de responder! Tentando recuperar I2C...");
                    recoverI2C();
                    if (initMPU6050()) {
                        _imuFailCount = 0;
                        Serial.println("[FDIR] MPU6050 recuperado com sucesso!");
                    } else {
                        _data.imuValid    = false;
                        faults.imuOffline = true;
                        _lastImuRetryMs   = nowMs;
                        Serial.println("[FDIR] MPU6050 offline -> ativando modo degradado por tempo!");
                    }
                }
            }
        } else {
            faults.imuOffline = true;
            // Tenta reconectar discretamente a cada 5 segundos
            if (nowMs - _lastImuRetryMs >= 5000) {
                _lastImuRetryMs = nowMs;
                recoverI2C();
                if (initMPU6050()) {
                    _data.imuValid    = true;
                    faults.imuOffline = false;
                    _imuFailCount     = 0;
                    Serial.println("[FDIR] MPU6050 voltou online!");
                }
            }
        }
    }

    // 2) Bateria (10 Hz)
    updateBattery(nowMs, faults);

    // 3) Ultrassonico (~16 Hz)
    updateUltrasonic(nowMs, faults);
}
