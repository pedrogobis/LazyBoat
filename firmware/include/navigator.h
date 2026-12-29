#pragma once
#include <Arduino.h>
#include "types.h"
#include "motors.h"

class BoatNavigator {
public:
    void resetState(uint32_t nowMs, float currentYawDeg);
    void update(uint32_t nowMs,
                const ControlInput& input,
                const SensorSnapshot& sens,
                FaultFlags& faults,
                MotorController& motors);

    const char* statusText() const { return _statusText; }
    StuntType   activeStunt() const { return _activeStunt; }

    // Calcula o teto de potencia dinamico do modo RADICAL conforme a bateria
    static float radicalBatteryCap(uint8_t batteryPct);

    // Permite simular ou limpar falha de motor pelo Modo Bancada
    void setManualMotorFault(MotorFaultState st, FaultFlags& faults);

private:
    enum NavState : uint8_t {
        NAV_MAP_POOL = 0,  // Mapeamento inicial 360 deg (estima dimensoes e direcao do centro!)
        NAV_CRUISE,        // Executa padroes variados no centro (Reto, Zig-Zag, Quadrado, Arco)
        NAV_EVADE_BACKUP,
        NAV_SEEK_SWEEP,    // Varredura panoramica (~215 deg) p/ achar o campo mais vazio
        NAV_SEEK_ALIGN,    // Gira direto p/ o angulo do centro / campo mais vazio
        NAV_STUNT
    };

    float effectiveMaxScale(const ControlInput& input, const FaultFlags& faults) const;
    float applyWaveRollLimit(float throttle, const ControlInput& input, const SensorSnapshot& sens, FaultFlags& faults) const;
    void  checkMotorFaultFDIR(uint32_t nowMs, float cmdL, float cmdR, const ControlInput& input, const SensorSnapshot& sens, FaultFlags& faults);

    void runManual(uint32_t nowMs, const ControlInput& input, const SensorSnapshot& sens, FaultFlags& faults, MotorController& motors);
    void runAutonomous(uint32_t nowMs, bool radicalMode, const ControlInput& input, const SensorSnapshot& sens, FaultFlags& faults, MotorController& motors);
    void pickNextPattern(uint32_t nowMs, float currentYawDeg);
    void startStunt(uint32_t nowMs, const SensorSnapshot& sens, const FaultFlags& faults);
    void runStunt(uint32_t nowMs, bool hasImu, const SensorSnapshot& sens, const FaultFlags& faults, float& outL, float& outR);

    NavState      _state            = NAV_CRUISE;
    uint32_t      _stateStartMs     = 0;
    float         _targetYawDeg     = 0.0f;
    float         _startYawDeg      = 0.0f;
    int8_t        _turnDir          = 1;     // +1 dir, -1 esq
    float         _bestOpenYawDeg   = 0.0f;
    float         _bestOpenDistCm   = 0.0f;
    bool          _headingLocked    = false;

    // Mapeamento 360 deg da piscina (8 setores de 45 deg)
    bool          _poolMapped       = false;
    float         _mapSectors[8]    = {200, 200, 200, 200, 200, 200, 200, 200};
    float         _estPoolWcm       = 400.0f;
    float         _estPoolHcm       = 300.0f;
    uint32_t      _patternLegMs     = 1300;
    uint32_t      _returnCenterUntilMs = 0;

    // Padroes aleatorios de passeio no centro (Reto, Zig-Zag, Quadrado, Arco)
    CruisePattern _pattern          = PAT_STRAIGHT;
    uint32_t      _patternStartMs   = 0;
    uint32_t      _legStartMs       = 0;
    uint8_t       _legIndex         = 0;
    bool          _squareTurning    = false;
    float         _patternBaseYaw   = 0.0f;
    uint32_t      _rngState         = 0x13579BDF;

    // Timer de 15 segundos oculto para manobras radicais
    uint32_t      _lastStuntEndMs   = 0;
    StuntType     _activeStunt      = STUNT_NONE;
    uint8_t       _stuntCursor      = 0;

    // Detector FDIR de falha de 1 motor
    uint32_t      _motorAnomalyMs   = 0;
    int8_t        _motorAnomalySign = 0;
    bool          _manualFaultLock  = false;

    const char*   _statusText       = "Pronto";
};
