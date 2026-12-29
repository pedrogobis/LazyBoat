#pragma once
#include <Arduino.h>

enum BoatMode : uint8_t {
    MODE_MANUAL       = 0,
    MODE_AUTO_ECO     = 1,
    MODE_AUTO_RADICAL = 2,
    MODE_BENCH_TEST   = 3
};

enum SpeedProfile : uint8_t {
    SPEED_ECO    = 0, // 50%
    SPEED_NORMAL = 1, // 65%
    SPEED_MAX    = 2  // 75% (teto seguro p/ motores 6V)
};

enum MotorFaultState : uint8_t {
    MOTOR_OK         = 0,
    MOTOR_LEFT_DEAD  = 1, // Apenas motor direito operando
    MOTOR_RIGHT_DEAD = 2  // Apenas motor esquerdo operando
};

enum StuntType : uint8_t {
    STUNT_NONE           = 0,
    STUNT_TORNADO_360    = 1, // Piao 360 graus
    STUNT_J_TURN_180     = 2, // Cavalo-de-pau 180 graus
    STUNT_SLALOM_DRIFT   = 3, // Zigue-zague S-Drift
    STUNT_LAUNCH_CONTROL = 4  // Parada + arrancada reta travada no giro
};

enum CruisePattern : uint8_t {
    PAT_STRAIGHT = 0, // Reto pelo meio da piscina
    PAT_ZIGZAG   = 1, // Zigue-zague (+/-38 graus) no centro
    PAT_SQUARE   = 2, // Quadrado (4 lados de 90 graus) no centro
    PAT_ARC      = 3  // Circuito suave no meio da piscina
};

struct FaultFlags {
    bool imuOffline       = false;
    bool usOffline        = false;
    bool lowBattEco       = false; // < 20% -> limita velocidade e pausa radicais
    bool critBattCutoff   = false; // <= 6.4V -> corta motores p/ proteger 18650
    bool failsafeActive   = false; // Perda de sinal no modo manual
    bool rollProtection   = false; // Reducao momentanea por inclinacao lateral alta
    int8_t waveAdapt      = 0;     // +1 = Boost subindo onda, -1 = Reduzindo descendo/roll, 0 = normal
    MotorFaultState motorFault = MOTOR_OK;
};

struct SensorSnapshot {
    // Bateria
    float batteryVoltage = 7.4f;
    uint8_t batteryPct   = 50;

    // IMU (MPU6050)
    float pitchDeg       = 0.0f; // + nariz para cima
    float rollDeg        = 0.0f; // + inclinado para direita
    float yawDeg         = 0.0f; // Angulo relativo acumulado (graus)
    float yawRateDps     = 0.0f; // Velocidade angular Z (graus/s)
    bool  imuValid       = false;

    // Ultrassonico (HC-SR04)
    float distanceCm     = 200.0f;
    float closingRateCms = 0.0f; // > 0 significa objeto se aproximando rapido!
    bool  usValid        = false;
};

struct ControlInput {
    float throttle         = 0.0f; // -1.0 .. +1.0
    float steering         = 0.0f; // -1.0 (esq) .. +1.0 (dir)
    float trim             = 0.0f; // -0.25 .. +0.25
    bool  stabilizerOn     = true; // Sempre ligado quando MPU6050 esta ativo
    bool  imuEnabled       = true; // Pode ser desativado em Opcoes Avancadas
    bool  usEnabled        = true; // Pode ser desativado em Opcoes Avancadas
    float manualSpeedScale = 0.87f; // 0.30..1.00 da potencia segura maxima (PWM_HARD_CAP)
    float ecoSpeedScale    = 0.67f; // 0.30..0.85 da potencia segura maxima
    SpeedProfile profile   = SPEED_NORMAL;
    BoatMode mode          = MODE_MANUAL;
    uint32_t lastCmdMs     = 0;

    // Modo Bancada (teste individual)
    float benchLeft        = 0.0f;
    float benchRight       = 0.0f;
};
