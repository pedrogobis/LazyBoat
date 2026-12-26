#include "motors.h"
#include "config.h"
#include <math.h>

static constexpr uint8_t CH_ML_1 = 0;
static constexpr uint8_t CH_ML_2 = 1;
static constexpr uint8_t CH_MR_1 = 2;
static constexpr uint8_t CH_MR_2 = 3;

static float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : (v > hi ? hi : v);
}

void MotorController::begin() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcAttach(PIN_ML_IN1, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcAttach(PIN_ML_IN2, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcAttach(PIN_MR_IN1, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcAttach(PIN_MR_IN2, PWM_FREQ_HZ, PWM_RES_BITS);
#else
    ledcSetup(CH_ML_1, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcSetup(CH_ML_2, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcSetup(CH_MR_1, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcSetup(CH_MR_2, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcAttachPin(PIN_ML_IN1, CH_ML_1);
    ledcAttachPin(PIN_ML_IN2, CH_ML_2);
    ledcAttachPin(PIN_MR_IN1, CH_MR_1);
    ledcAttachPin(PIN_MR_IN2, CH_MR_2);
#endif
    stop();
}

void MotorController::writeChannel(uint8_t chA, uint8_t chB, uint8_t pinA, uint8_t pinB, float cmd) {
    cmd = clampf(cmd, -PWM_HARD_CAP, PWM_HARD_CAP);
    if (fabsf(cmd) < MOTOR_DEADBAND) {
        cmd = 0.0f;
    }
    const uint32_t duty = static_cast<uint32_t>(fabsf(cmd) * 255.0f);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    if (cmd > 0.0f) {
        ledcWrite(pinA, duty);
        ledcWrite(pinB, 0);
    } else if (cmd < 0.0f) {
        ledcWrite(pinA, 0);
        ledcWrite(pinB, duty);
    } else {
        ledcWrite(pinA, 0);
        ledcWrite(pinB, 0);
    }
#else
    if (cmd > 0.0f) {
        ledcWrite(chA, duty);
        ledcWrite(chB, 0);
    } else if (cmd < 0.0f) {
        ledcWrite(chA, 0);
        ledcWrite(chB, duty);
    } else {
        ledcWrite(chA, 0);
        ledcWrite(chB, 0);
    }
#endif
}

void MotorController::stop() {
    driveRaw(0.0f, 0.0f);
}

void MotorController::driveRaw(float leftCmd, float rightCmd) {
    float l = clampf(leftCmd, -PWM_HARD_CAP, PWM_HARD_CAP);
    float r = clampf(rightCmd, -PWM_HARD_CAP, PWM_HARD_CAP);
    _outLeft  = l;
    _outRight = r;

    if (INVERT_MOTOR_LEFT)  l = -l;
    if (INVERT_MOTOR_RIGHT) r = -r;

    writeChannel(CH_ML_1, CH_ML_2, PIN_ML_IN1, PIN_ML_IN2, l);
    writeChannel(CH_MR_1, CH_MR_2, PIN_MR_IN1, PIN_MR_IN2, r);
}

void MotorController::drive(float leftCmd, float rightCmd, float maxScale, MotorFaultState faultState) {
    maxScale = clampf(maxScale, 0.0f, PWM_HARD_CAP);

    if (faultState == MOTOR_OK) {
        driveRaw(clampf(leftCmd, -1.0f, 1.0f) * maxScale,
                 clampf(rightCmd, -1.0f, 1.0f) * maxScale);
        return;
    }

    // =========================================================================
    // OPERACAO MONOMOTOR (Limp-Home / Remada Pulsada com Reverso)
    // Converte o desejo (avanco + curva) em pulsos inteligentes no motor vivo:
    // - Para girar p/ lado oposto ao motor vivo: empurra p/ frente.
    // - Para girar p/ lado do motor vivo: puxa em reverso.
    // - Para andar reto: alterna pulso p/ frente (avanca) + micro-pulso re (alinha)!
    // =========================================================================
    const float desiredThrottle = clampf((leftCmd + rightCmd) * 0.5f, -1.0f, 1.0f);
    const float desiredSteer    = clampf((leftCmd - rightCmd) * 0.5f, -1.0f, 1.0f); // + = direita

    // Sinal geometrico: motor direito vivo empurra o bico p/ esquerda (-steer) quando vai p/ frente
    const float fwdSteerSign = (faultState == MOTOR_LEFT_DEAD) ? -1.0f : +1.0f;

    float singleCmd = 0.0f;
    if (fabsf(desiredThrottle) < 0.12f && fabsf(desiredSteer) < 0.12f) {
        singleCmd = 0.0f;
    } else if (fabsf(desiredSteer) > 0.30f) {
        // Giro intencional: frente gira p/ um lado, reverso gira p/ o outro!
        singleCmd = (desiredSteer * fwdSteerSign > 0.0f) ? fabsf(desiredSteer) : -fabsf(desiredSteer);
    } else {
        // Avanco ou re em linha reta: ciclo de "remada" de 700 ms (480 ms avanco + 220 ms correcao reversa)
        const uint32_t phase = millis() % 700;
        const float mag = fmaxf(0.45f, fabsf(desiredThrottle));
        if (desiredThrottle >= 0.0f) {
            singleCmd = (phase < 480) ? mag : (-mag * 0.65f);
        } else {
            singleCmd = (phase < 480) ? -mag : (mag * 0.65f);
        }
    }

    const float scaled = clampf(singleCmd, -1.0f, 1.0f) * maxScale;
    if (faultState == MOTOR_LEFT_DEAD) {
        driveRaw(0.0f, scaled);
    } else {
        driveRaw(scaled, 0.0f);
    }
}
