#include "navigator.h"
#include "config.h"
#include <math.h>

static float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : (v > hi ? hi : v);
}

void BoatNavigator::resetState(uint32_t nowMs, float currentYawDeg) {
    _state               = NAV_MAP_POOL;
    _poolMapped          = false;
    _stateStartMs        = nowMs;
    _targetYawDeg        = currentYawDeg;
    _startYawDeg         = currentYawDeg;
    _patternBaseYaw      = currentYawDeg;
    _headingLocked       = false;
    _activeStunt         = STUNT_NONE;
    _lastStuntEndMs      = nowMs;
    _motorAnomalyMs      = 0;
    _returnCenterUntilMs = 0;
    _pattern             = PAT_STRAIGHT;
    _patternStartMs      = nowMs;
    _legStartMs          = nowMs;
    _legIndex            = 0;
    _squareTurning       = false;
    for (int i = 0; i < 8; i++) _mapSectors[i] = 150.0f;
    _statusText          = "Navegando";
}

void BoatNavigator::pickNextPattern(uint32_t nowMs, float currentYawDeg) {
    // Gerador pseudo-aleatorio leve (xorshift32) sem repetir o mesmo padrao seguido
    _rngState ^= (_rngState << 13);
    _rngState ^= (_rngState >> 17);
    _rngState ^= (_rngState << 5);
    uint8_t next = static_cast<uint8_t>((_rngState + nowMs) % 4);
    if (next == static_cast<uint8_t>(_pattern)) next = (next + 1) % 4;
    _pattern        = static_cast<CruisePattern>(next);
    _patternStartMs = nowMs;
    _legStartMs     = nowMs;
    _legIndex       = 0;
    _squareTurning  = false;
    _patternBaseYaw = currentYawDeg;
    _targetYawDeg   = currentYawDeg;
    _turnDir        = ((_rngState & 1U) == 0) ? 1 : -1;
}

void BoatNavigator::setManualMotorFault(MotorFaultState st, FaultFlags& faults) {
    faults.motorFault = st;
    _manualFaultLock  = (st != MOTOR_OK);
    _motorAnomalyMs   = 0;
}

float BoatNavigator::radicalBatteryCap(uint8_t batteryPct) {
    // Modo RADICAL sempre no maximo com bateria cheia (>=80%) e reduz
    // progressivamente conforme a carga cai para proteger autonomia e celulas 18650.
    if (batteryPct >= 80) return PWM_HARD_CAP;
    if (batteryPct <= 10) return 0.35f;
    const float t = static_cast<float>(batteryPct - 10) / 70.0f; // 0.0 (10%) .. 1.0 (80%)
    return 0.38f + t * (PWM_HARD_CAP - 0.38f);
}

float BoatNavigator::effectiveMaxScale(const ControlInput& input, const FaultFlags& faults) const {
    float cap = clampf(input.manualSpeedScale, 0.30f, 1.00f) * PWM_HARD_CAP;

    if (faults.lowBattEco && cap > LOW_BATT_CAP) {
        cap = LOW_BATT_CAP;
    }
    return clampf(cap, 0.0f, PWM_HARD_CAP);
}

float BoatNavigator::applyWaveRollLimit(float throttle, const ControlInput& input, const SensorSnapshot& sens, FaultFlags& faults) const {
    faults.rollProtection = false;
    faults.waveAdapt      = 0;
    if (!input.imuEnabled || faults.imuOffline || !sens.imuValid) return throttle;

    const float absRoll = fabsf(sens.rollDeg);

    // 1) Prioridade maxima: protecao lateral contra inclinacao forte (roll)
    if (absRoll >= ROLL_SAFE_LIMIT_DEG) {
        faults.rollProtection = true;
        faults.waveAdapt      = -1;
        return throttle * 0.55f;
    }
    if (absRoll >= ROLL_WARN_DEG) {
        faults.rollProtection = true;
        faults.waveAdapt      = -1;
        const float k = (absRoll - ROLL_WARN_DEG) / (ROLL_SAFE_LIMIT_DEG - ROLL_WARN_DEG);
        return throttle * (1.0f - 0.35f * k);
    }

    // 2) Adaptacao bidirecional a ondas frontais (Pitch):
    //    - Subindo onda (pitch > +5 deg): ACELERA MAIS (+15% a +30%) p/ vencer a onda!
    //    - Descendo onda (pitch < -5 deg): REDUZ (-15% a -35%) p/ nao mergulhar a proa!
    if (throttle > 0.20f) {
        if (sens.pitchDeg >= PITCH_BOOST_DEG && !faults.lowBattEco) {
            const float boost = clampf(1.0f + (sens.pitchDeg - PITCH_BOOST_DEG) * 0.035f, 1.08f, 1.32f);
            faults.waveAdapt  = +1;
            return clampf(throttle * boost, -1.0f, 1.0f);
        }
        if (sens.pitchDeg <= PITCH_BRAKE_DEG) {
            const float cut  = clampf(1.0f - (fabsf(sens.pitchDeg) - fabsf(PITCH_BRAKE_DEG)) * 0.035f, 0.65f, 0.88f);
            faults.waveAdapt = -1;
            return throttle * cut;
        }
    }
    return throttle;
}

void BoatNavigator::checkMotorFaultFDIR(uint32_t nowMs, float cmdL, float cmdR,
                                        const ControlInput& input,
                                        const SensorSnapshot& sens, FaultFlags& faults) {
    if (_manualFaultLock || faults.motorFault != MOTOR_OK || !input.imuEnabled || faults.imuOffline || !sens.imuValid) {
        _motorAnomalyMs = 0;
        return;
    }

    // Se estamos mandando os dois motores para frente quase iguais e o barco dispara girando:
    const bool drivingStraight = (cmdL > 0.35f && cmdR > 0.35f && fabsf(cmdL - cmdR) < 0.18f);
    if (drivingStraight && fabsf(sens.yawRateDps) > MOTOR_FAULT_YAW_DPS) {
        const int8_t sign = (sens.yawRateDps > 0.0f) ? 1 : -1;
        if (_motorAnomalyMs == 0 || sign != _motorAnomalySign) {
            _motorAnomalyMs   = nowMs;
            _motorAnomalySign = sign;
        } else if (nowMs - _motorAnomalyMs >= MOTOR_FAULT_HOLD_MS) {
            // Giro positivo (p/ direita) andando reto -> motor direito perdeu empuxo!
            // Giro negativo (p/ esquerda) andando reto -> motor esquerdo perdeu empuxo!
            faults.motorFault = (sign > 0) ? MOTOR_RIGHT_DEAD : MOTOR_LEFT_DEAD;
            Serial.printf("[FDIR] Falha automatica detectada: %s! Ativando modo 1 motor.\n",
                          (faults.motorFault == MOTOR_LEFT_DEAD) ? "MOTOR ESQUERDO" : "MOTOR DIREITO");
            _motorAnomalyMs = 0;
        }
    } else {
        _motorAnomalyMs = 0;
    }
}

void BoatNavigator::update(uint32_t nowMs,
                           const ControlInput& input,
                           const SensorSnapshot& sens,
                           FaultFlags& faults,
                           MotorController& motors) {
    // Protecao critica absoluta de bateria 18650 (<= 6.40V)
    if (faults.critBattCutoff) {
        motors.stop();
        _statusText = "BATERIA CRITICA";
        return;
    }

    if (input.mode == MODE_BENCH_TEST) {
        faults.failsafeActive = false;
        _activeStunt          = STUNT_NONE;
        _statusText           = "Modo Bancada";
        motors.driveRaw(input.benchLeft * PROFILE_ECO, input.benchRight * PROFILE_ECO);
        return;
    }

    if (input.mode == MODE_MANUAL) {
        runManual(nowMs, input, sens, faults, motors);
    } else {
        faults.failsafeActive = false;
        runAutonomous(nowMs, (input.mode == MODE_AUTO_RADICAL), input, sens, faults, motors);
    }
}

void BoatNavigator::runManual(uint32_t nowMs,
                              const ControlInput& input,
                              const SensorSnapshot& sens,
                              FaultFlags& faults,
                              MotorController& motors) {
    _activeStunt = STUNT_NONE;

    // Failsafe de conexao: > 1s sem comando no manual -> para tudo!
    if (input.lastCmdMs == 0 || (nowMs - input.lastCmdMs > MANUAL_FAILSAFE_MS)) {
        faults.failsafeActive = true;
        _headingLocked        = false;
        _statusText           = "Failsafe (Aguardando)";
        motors.stop();
        return;
    }
    faults.failsafeActive = false;

    float throttle = input.throttle;
    float steer    = input.steering;

    // Estabilizador de ondas & linha reta (sempre ativo quando IMU habilitado e online)
    if (input.imuEnabled && !faults.imuOffline && sens.imuValid && faults.motorFault == MOTOR_OK) {
        throttle = applyWaveRollLimit(throttle, input, sens, faults);

        // Trava rumo reto quando joystick acelera sem virar
        if (fabsf(throttle) > 0.20f && fabsf(steer) < 0.08f) {
            if (!_headingLocked) {
                _targetYawDeg  = sens.yawDeg;
                _headingLocked = true;
            }
            const float yawErr = _targetYawDeg - sens.yawDeg;
            steer += clampf(yawErr * YAW_KP_STRAIGHT, -0.25f, 0.25f);
        } else {
            _headingLocked = false;
        }
    } else {
        _headingLocked        = false;
        faults.rollProtection = false;
        faults.waveAdapt      = 0;
    }

    // Mistura diferencial + trim
    float left  = clampf(throttle + steer + input.trim, -1.0f, 1.0f);
    float right = clampf(throttle - steer - input.trim, -1.0f, 1.0f);

    checkMotorFaultFDIR(nowMs, left, right, input, sens, faults);

    const float cap = effectiveMaxScale(input, faults);
    motors.drive(left, right, cap, faults.motorFault);

    if (faults.lowBattEco)                _statusText = "Manual (ECO <20%)";
    else if (faults.motorFault != MOTOR_OK) _statusText = "Manual (1 Motor)";
    else if (faults.rollProtection)       _statusText = "Manual (Estab. Onda)";
    else                                  _statusText = "Manual";
}

void BoatNavigator::startStunt(uint32_t nowMs, const SensorSnapshot& sens, const FaultFlags& faults) {
    // Alterna pelas 4 manobras radicais sem repetir seguida
    static const StuntType seq[4] = {
        STUNT_TORNADO_360,
        STUNT_J_TURN_180,
        STUNT_SLALOM_DRIFT,
        STUNT_LAUNCH_CONTROL
    };
    _activeStunt  = seq[_stuntCursor % 4];
    _stuntCursor  = (_stuntCursor + 1) % 4;
    _state        = NAV_STUNT;
    _stateStartMs = nowMs;
    _startYawDeg  = sens.yawDeg;
    _targetYawDeg = sens.yawDeg;
    _turnDir      = (_stuntCursor % 2 == 0) ? 1 : -1;

    (void)faults;
    Serial.printf("[RADICAL] Iniciando manobra #%u\n", static_cast<unsigned>(_activeStunt));
}

void BoatNavigator::runStunt(uint32_t nowMs, bool hasImu, const SensorSnapshot& sens, const FaultFlags& faults,
                             float& outL, float& outR) {
    const uint32_t dt = nowMs - _stateStartMs;

    // Se estiver em modo 1 motor: adapta manobras radicais p/ Piao Monomotor ou Reversao Rapida!
    if (faults.motorFault != MOTOR_OK) {
        if (_activeStunt == STUNT_TORNADO_360 || _activeStunt == STUNT_J_TURN_180) {
            _statusText = "Radical 1M: Piao!";
            outL = 0.90f; outR = -0.90f; // drive() converte em giro continuo no motor vivo
            if (dt > 1800) {
                _state = NAV_CRUISE; _activeStunt = STUNT_NONE; _lastStuntEndMs = nowMs;
            }
        } else {
            _statusText = "Radical 1M: Snap!";
            if (dt < 550)      { outL =  0.90f; outR = -0.90f; }
            else if (dt < 1100){ outL = -0.90f; outR =  0.90f; }
            else {
                _state = NAV_CRUISE; _activeStunt = STUNT_NONE; _lastStuntEndMs = nowMs;
            }
        }
        return;
    }

    switch (_activeStunt) {
        case STUNT_TORNADO_360: {
            _statusText = "Radical: Piao 360";
            outL =  0.95f * _turnDir;
            outR = -0.95f * _turnDir;
            const float turned = fabsf(sens.yawDeg - _startYawDeg);
            const bool done = hasImu ? (turned >= 345.0f || dt > 3200) : (dt > 1550);
            if (done) {
                _state = NAV_CRUISE; _activeStunt = STUNT_NONE;
                _lastStuntEndMs = nowMs; _targetYawDeg = sens.yawDeg;
            }
            break;
        }
        case STUNT_J_TURN_180: {
            _statusText = "Radical: Cavalo-de-Pau";
            if (dt < 300) {
                // Embalo forte
                outL = 0.95f; outR = 0.95f;
            } else {
                // Freio reverso no motor interno + externo forte -> giro seco 180!
                outL = (_turnDir > 0) ?  0.95f : -0.85f;
                outR = (_turnDir > 0) ? -0.85f :  0.95f;
                const float turned = fabsf(sens.yawDeg - _startYawDeg);
                const bool done = hasImu ? (turned >= 170.0f || dt > 2200) : (dt > 1150);
                if (done) {
                    _state = NAV_CRUISE; _activeStunt = STUNT_NONE;
                    _lastStuntEndMs = nowMs; _targetYawDeg = sens.yawDeg;
                }
            }
            break;
        }
        case STUNT_SLALOM_DRIFT: {
            _statusText = "Radical: Slalom Drift";
            if (dt < 550)       { outL = 0.95f; outR = 0.25f; }
            else if (dt < 1100) { outL = 0.25f; outR = 0.95f; }
            else if (dt < 1650) { outL = 0.95f; outR = 0.25f; }
            else if (dt < 2150) { outL = 0.25f; outR = 0.95f; }
            else {
                _state = NAV_CRUISE; _activeStunt = STUNT_NONE;
                _lastStuntEndMs = nowMs; _targetYawDeg = sens.yawDeg;
            }
            break;
        }
        case STUNT_LAUNCH_CONTROL: {
            _statusText = "Radical: Launch!";
            if (dt < 320) {
                // Parada curta dramatica
                outL = 0.0f; outR = 0.0f;
            } else if (dt < 1700) {
                float corr = 0.0f;
                if (hasImu) {
                    corr = clampf((_targetYawDeg - sens.yawDeg) * YAW_KP_STRAIGHT, -0.25f, 0.25f);
                }
                outL = clampf(0.98f + corr, 0.0f, 1.0f);
                outR = clampf(0.98f - corr, 0.0f, 1.0f);
            } else {
                _state = NAV_CRUISE; _activeStunt = STUNT_NONE;
                _lastStuntEndMs = nowMs; _targetYawDeg = sens.yawDeg;
            }
            break;
        }
        default:
            _state = NAV_CRUISE;
            _activeStunt = STUNT_NONE;
            break;
    }
}

void BoatNavigator::runAutonomous(uint32_t nowMs, bool radicalMode,
                                  const ControlInput& input,
                                  const SensorSnapshot& sens,
                                  FaultFlags& faults,
                                  MotorController& motors) {
    const bool hasImu = (input.imuEnabled && !faults.imuOffline && sens.imuValid);
    const bool hasUs  = (input.usEnabled  && !faults.usOffline  && sens.usValid);
    const uint32_t dt = nowMs - _stateStartMs;

    // 1) Se o ultrassonico falhar completamente: Patrulha Segura lentissima (evita batida cega)
    if (!hasUs) {
        _activeStunt = STUNT_NONE;
        _statusText  = "Auto Seguro (Sem US!)";
        const float safeCap = fminf(LOW_BATT_CAP, 0.35f);
        motors.drive(0.60f, 0.42f, safeCap, faults.motorFault);
        return;
    }

    // 2) Deteccao de objeto entrando subitamente na frente (prioridade maxima!)
    const bool suddenObject = (sens.distanceCm < 75.0f && sens.closingRateCms > AUTO_EMERG_CLOSING_CMS);
    const bool tooClose     = (sens.distanceCm < AUTO_WALL_BACKUP_CM);
    const bool wallAhead    = (sens.distanceCm < AUTO_WALL_AVOID_CM);

    if (_state == NAV_STUNT && (sens.distanceCm < AUTO_STUNT_ABORT_CM || suddenObject)) {
        Serial.println("[AUTO] Objeto na frente durante manobra! Abortando p/ evasao!");
        _activeStunt  = STUNT_NONE;
        _state        = NAV_EVADE_BACKUP;
        _stateStartMs = nowMs;
        _startYawDeg  = sens.yawDeg;
    }

    float outL = 0.0f;
    float outR = 0.0f;

    // Se entrou no autonomo sem IMU ou em 1 motor, pula o mapeamento 360 e vai direto p/ cruzeiro!
    if (_state == NAV_MAP_POOL && (!hasImu || faults.motorFault != MOTOR_OK)) {
        _poolMapped = true;
        _state      = NAV_CRUISE;
        pickNextPattern(nowMs, sens.yawDeg);
    }

    switch (_state) {
        case NAV_MAP_POOL: {
            // Mapeamento 360 graus inicial: mede 8 setores e estima dimensoes + direcao do centro!
            _statusText = "Mapeando Piscina 360";
            outL =  0.72f;
            outR = -0.72f;

            const float swept = fabsf(sens.yawDeg - _startYawDeg);
            int sec = static_cast<int>(fmodf(swept + 22.5f, 360.0f) / 45.0f);
            if (sec >= 0 && sec < 8) {
                if (sens.distanceCm > _mapSectors[sec] || swept < 45.0f) {
                    _mapSectors[sec] = sens.distanceCm;
                }
            }

            if (swept >= 352.0f || dt >= 3200) {
                _poolMapped = true;
                // Dimensoes estimadas (frente+tras e dir+esq + comprimento do barco ~32cm)
                _estPoolWcm = _mapSectors[0] + _mapSectors[4] + 32.0f;
                _estPoolHcm = _mapSectors[2] + _mapSectors[6] + 32.0f;
                const float minDim = fminf(_estPoolWcm, _estPoolHcm);
                _patternLegMs = static_cast<uint32_t>(clampf(minDim * 4.5f, 950.0f, 1900.0f));

                // Vetor estimado para o centro da piscina no referencial inicial
                const float dxC = (_mapSectors[0] - _mapSectors[4]) * 0.5f;
                const float dyC = (_mapSectors[2] - _mapSectors[6]) * 0.5f;
                const float distToCenter = sqrtf(dxC * dxC + dyC * dyC);

                if (distToCenter > 45.0f) {
                    const float relAngDeg = atan2f(dyC, dxC) * 57.29578f;
                    _targetYawDeg        = _startYawDeg + relAngDeg;
                    _returnCenterUntilMs = nowMs + static_cast<uint32_t>(clampf(distToCenter * 12.0f, 900.0f, 2200.0f));
                    _state               = NAV_SEEK_ALIGN;
                    _stateStartMs        = nowMs;
                } else {
                    // Ja esta perto do centro! Aponta para o setor mais aberto e inicia padroes!
                    int bestSec = 0;
                    for (int i = 1; i < 8; i++) {
                        if (_mapSectors[i] > _mapSectors[bestSec]) bestSec = i;
                    }
                    _targetYawDeg = _startYawDeg + bestSec * 45.0f;
                    _state        = NAV_SEEK_ALIGN;
                    _stateStartMs = nowMs;
                    _returnCenterUntilMs = nowMs + 800;
                }
                Serial.printf("[MAP] Piscina estimada: %.0f x %.0f cm | distCentro=%.0f cm | leg=%ums\n",
                              _estPoolWcm, _estPoolHcm, distToCenter, static_cast<unsigned>(_patternLegMs));
            }
            break;
        }

        case NAV_CRUISE: {
            if (tooClose || suddenObject) {
                _state          = NAV_EVADE_BACKUP;
                _stateStartMs   = nowMs;
                _startYawDeg    = sens.yawDeg;
                _bestOpenDistCm = 0.0f;
                _bestOpenYawDeg = sens.yawDeg;
                _statusText     = suddenObject ? "Evasao Rapida!" : "Freando (Borda)";
                break;
            }
            if (wallAhead) {
                // Antecipa a ~95cm da borda e varre p/ encontrar o campo mais vazio (meio da piscina)!
                _state          = NAV_SEEK_SWEEP;
                _stateStartMs   = nowMs;
                _startYawDeg    = sens.yawDeg;
                _bestOpenDistCm = 0.0f;
                _bestOpenYawDeg = sens.yawDeg;
                _turnDir        = -_turnDir;
                _statusText     = "Buscando Campo Livre";
                break;
            }

            // Timer de 15s para manobras radicais (apenas no Modo RADICAL, bateria > 20%, frente livre!)
            if (radicalMode && !faults.lowBattEco &&
                (nowMs - _lastStuntEndMs >= RADICAL_INTERVAL_MS) &&
                sens.distanceCm >= AUTO_STUNT_CLEAR_CM) {
                startStunt(nowMs, sens, faults);
                break;
            }

            // Velocidade base de cruzeiro
            float baseThr = radicalMode ? 0.88f : 0.68f;
            if (sens.distanceCm < AUTO_WALL_SLOW_CM) {
                baseThr *= 0.65f;
            }
            baseThr = applyWaveRollLimit(baseThr, input, sens, faults);

            // Se ainda estiver retornando p/ o meio da piscina apos mapeamento ou desvio:
            if (nowMs < _returnCenterUntilMs) {
                float corr = (hasImu && faults.motorFault == MOTOR_OK)
                    ? clampf((_targetYawDeg - sens.yawDeg) * YAW_KP_STRAIGHT, -0.28f, 0.28f)
                    : 0.0f;
                outL = clampf(baseThr + corr + input.trim, -1.0f, 1.0f);
                outR = clampf(baseThr - corr - input.trim, -1.0f, 1.0f);
                _statusText = "Centralizando";
                if (nowMs + 40 >= _returnCenterUntilMs) {
                    pickNextPattern(nowMs, sens.yawDeg);
                }
                break;
            }

            // Execucao dos 4 padroes aleatorios no meio da piscina (Reto, Zig-Zag, Quadrado, Arco)!
            const uint32_t legDt = nowMs - _legStartMs;
            float steerBias = 0.0f;

            if (_pattern == PAT_STRAIGHT) {
                _statusText = radicalMode ? "Radical: Reto Centro" : "ECO: Reto Centro";
                if (legDt >= _patternLegMs * 2) {
                    pickNextPattern(nowMs, sens.yawDeg);
                }
            } else if (_pattern == PAT_ZIGZAG) {
                _statusText = radicalMode ? "Radical: Zig-Zag" : "ECO: Zig-Zag";
                const float zigAng = (_legIndex % 2 == 0) ? 38.0f : -38.0f;
                _targetYawDeg = _patternBaseYaw + zigAng;
                if (!hasImu) steerBias = (_legIndex % 2 == 0) ? 0.22f : -0.22f;
                if (legDt >= _patternLegMs) {
                    _legStartMs = nowMs;
                    _legIndex++;
                    if (_legIndex >= 4) pickNextPattern(nowMs, sens.yawDeg);
                }
            } else if (_pattern == PAT_SQUARE) {
                _statusText = radicalMode ? "Radical: Quadrado" : "ECO: Quadrado";
                if (!_squareTurning) {
                    if (legDt >= _patternLegMs) {
                        _squareTurning = true;
                        _legStartMs    = nowMs;
                        _targetYawDeg += 90.0f * _turnDir;
                    }
                } else {
                    const float err = _targetYawDeg - sens.yawDeg;
                    const bool turnDone = hasImu ? (fabsf(err) <= 10.0f || legDt >= 1100) : (legDt >= 620);
                    if (turnDone) {
                        _squareTurning = false;
                        _legStartMs    = nowMs;
                        _legIndex++;
                        if (_legIndex >= 4) pickNextPattern(nowMs, sens.yawDeg);
                    } else {
                        const float d = hasImu ? ((err > 0.0f) ? 1.0f : -1.0f) : static_cast<float>(_turnDir);
                        outL =  0.72f * d;
                        outR = -0.72f * d;
                        break;
                    }
                }
            } else { // PAT_ARC (Circuito suave mantendo no miolo da piscina)
                _statusText = radicalMode ? "Radical: Circuito" : "ECO: Circuito";
                steerBias   = 0.22f * _turnDir;
                _targetYawDeg = sens.yawDeg;
                if (legDt >= _patternLegMs * 3) {
                    pickNextPattern(nowMs, sens.yawDeg);
                }
            }

            float corr = steerBias;
            if (hasImu && faults.motorFault == MOTOR_OK && _pattern != PAT_ARC) {
                corr += clampf((_targetYawDeg - sens.yawDeg) * YAW_KP_STRAIGHT, -0.32f, 0.32f);
            }
            outL = clampf(baseThr + corr + input.trim, -1.0f, 1.0f);
            outR = clampf(baseThr - corr - input.trim, -1.0f, 1.0f);

            if (faults.lowBattEco)                  _statusText = "Auto ECO (Bat <20%)";
            else if (faults.motorFault != MOTOR_OK) _statusText = "Auto (1 Motor)";
            break;
        }

        case NAV_EVADE_BACKUP: {
            _statusText = "Evasao: Re!";
            outL = -0.80f;
            outR = -0.80f;
            if (dt >= 400) {
                _state          = NAV_SEEK_SWEEP;
                _stateStartMs   = nowMs;
                _startYawDeg    = sens.yawDeg;
                _bestOpenDistCm = 0.0f;
                _bestOpenYawDeg = sens.yawDeg;
                _turnDir        = -_turnDir;
            }
            break;
        }

        case NAV_SEEK_SWEEP: {
            _statusText = "Buscando Campo Livre";
            outL =  0.76f * _turnDir;
            outR = -0.76f * _turnDir;

            const float sweptDeg = fabsf(sens.yawDeg - _startYawDeg);

            if (hasImu && faults.motorFault == MOTOR_OK) {
                if (sweptDeg >= 65.0f && sens.distanceCm > _bestOpenDistCm) {
                    _bestOpenDistCm = sens.distanceCm;
                    _bestOpenYawDeg = sens.yawDeg;
                }
                const bool hugeOpenFound = (sweptDeg >= 95.0f && sens.distanceCm >= AUTO_OPEN_WATER_CM);
                const bool fullSweepDone = (sweptDeg >= 215.0f || dt >= 1900);
                if (hugeOpenFound) {
                    _state               = NAV_CRUISE;
                    _stateStartMs        = nowMs;
                    _targetYawDeg        = sens.yawDeg;
                    _returnCenterUntilMs = nowMs + 1200; // Entra p/ o meio antes de sortear padrao!
                } else if (fullSweepDone) {
                    _state               = NAV_SEEK_ALIGN;
                    _stateStartMs        = nowMs;
                    _targetYawDeg        = (_bestOpenDistCm > 40.0f) ? _bestOpenYawDeg : (_startYawDeg + 150.0f * _turnDir);
                    _returnCenterUntilMs = nowMs + 1300;
                }
            } else {
                if ((dt >= 550 && sens.distanceCm >= 180.0f) || dt >= 1350) {
                    _state               = NAV_CRUISE;
                    _stateStartMs        = nowMs;
                    _targetYawDeg        = sens.yawDeg;
                    _returnCenterUntilMs = nowMs + 1100;
                }
            }
            break;
        }

        case NAV_SEEK_ALIGN: {
            _statusText = "Indo p/ Centro Livre";
            const float err = _targetYawDeg - sens.yawDeg;
            if (fabsf(err) <= 10.0f || dt >= 1500) {
                _state        = NAV_CRUISE;
                _stateStartMs = nowMs;
                _targetYawDeg = sens.yawDeg;
                if (nowMs >= _returnCenterUntilMs) {
                    pickNextPattern(nowMs, sens.yawDeg);
                }
            } else {
                const float dir = (err > 0.0f) ? 1.0f : -1.0f;
                outL =  0.74f * dir;
                outR = -0.74f * dir;
            }
            break;
        }

        case NAV_STUNT: {
            runStunt(nowMs, hasImu, sens, faults, outL, outR);
            // Protecao de roll continua ativa mesmo durante manobras!
            if (hasImu && fabsf(sens.rollDeg) > ROLL_SAFE_LIMIT_DEG) {
                faults.rollProtection = true;
                outL *= 0.55f;
                outR *= 0.55f;
            }
            break;
        }
    }

    checkMotorFaultFDIR(nowMs, outL, outR, input, sens, faults);

    // Teto de potencia do autonomo:
    // - RADICAL: sempre no maximo (PWM_HARD_CAP) e reduz gradualmente conforme a bateria cai!
    // - ECO: usa a velocidade configurada em Opcoes Avancadas (com protecao ECO <20%).
    float cap = 0.0f;
    if (radicalMode) {
        cap = radicalBatteryCap(sens.batteryPct);
    } else {
        cap = clampf(input.ecoSpeedScale, 0.30f, 0.85f) * PWM_HARD_CAP;
        if (faults.lowBattEco && cap > LOW_BATT_CAP) cap = LOW_BATT_CAP;
    }
    motors.drive(outL, outR, cap, faults.motorFault);
}
