#pragma once
#include <Arduino.h>
#include "types.h"

class MotorController {
public:
    void begin();
    void stop();

    // Comanda os 2 motores normalizados em [-1.0, +1.0], aplicando teto seguro
    // e adaptacao automatica para operacao monomotor (sculling pulsado) se houver falha.
    void drive(float leftCmd, float rightCmd, float maxScale, MotorFaultState faultState);

    // Acionamento direto p/ Modo Bancada (respeita PWM_HARD_CAP)
    void driveRaw(float leftCmd, float rightCmd);

    float lastLeft()  const { return _outLeft; }
    float lastRight() const { return _outRight; }

private:
    void writeChannel(uint8_t chA, uint8_t chB, uint8_t pinA, uint8_t pinB, float cmd);
    float _outLeft  = 0.0f;
    float _outRight = 0.0f;
};
