#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

#include "config.h"
#include "types.h"
#include "motors.h"
#include "sensors.h"
#include "navigator.h"
#include "web_ui.h"

WebServer        httpServer(HTTP_PORT);
WebSocketsServer wsServer(WS_PORT);

MotorController  motors;
SensorSuite      sensors;
BoatNavigator    navigator;

ControlInput     ctrl;
FaultFlags       faults;

uint32_t lastControlMs   = 0;
uint32_t lastTelemetryMs = 0;
uint32_t lastLedMs       = 0;
bool     ledState        = false;

static void handleWebSocketEvent(uint8_t clientNum, WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_CONNECTED) {
        Serial.printf("[WS] Celular #%u conectado\n", clientNum);
        ctrl.lastCmdMs = millis();
        return;
    }
    if (type == WStype_DISCONNECTED) {
        Serial.printf("[WS] Celular #%u desconectado\n", clientNum);
        if (ctrl.mode == MODE_MANUAL || ctrl.mode == MODE_BENCH_TEST) {
            ctrl.throttle   = 0.0f;
            ctrl.steering   = 0.0f;
            ctrl.benchLeft  = 0.0f;
            ctrl.benchRight = 0.0f;
            motors.stop();
        }
        return;
    }
    if (type != WStype_TEXT || length == 0) return;

    char msg[64];
    const size_t n = (length < sizeof(msg) - 1) ? length : (sizeof(msg) - 1);
    memcpy(msg, payload, n);
    msg[n] = '\0';

    const uint32_t now = millis();

    if (strncmp(msg, "J:", 2) == 0) {
        float thr = 0.0f, str = 0.0f;
        if (sscanf(msg + 2, "%f,%f", &thr, &str) == 2) {
            ctrl.throttle  = constrain(thr, -1.0f, 1.0f);
            ctrl.steering  = constrain(str, -1.0f, 1.0f);
            ctrl.lastCmdMs = now;
        }
    } else if (strncmp(msg, "M:", 2) == 0) {
        int m = atoi(msg + 2);
        if (m >= 0 && m <= 3) {
            ctrl.mode       = static_cast<BoatMode>(m);
            ctrl.throttle   = 0.0f;
            ctrl.steering   = 0.0f;
            ctrl.benchLeft  = 0.0f;
            ctrl.benchRight = 0.0f;
            ctrl.lastCmdMs  = now;
            navigator.resetState(now, sensors.data().yawDeg);
            Serial.printf("[MODE] Alterado para %d\n", m);
        }
    } else if (strncmp(msg, "P:", 2) == 0) {
        int p = atoi(msg + 2);
        if (p >= 0 && p <= 2) ctrl.profile = static_cast<SpeedProfile>(p);
    } else if (strncmp(msg, "S:", 2) == 0) {
        ctrl.stabilizerOn = (atoi(msg + 2) != 0);
    } else if (strncmp(msg, "T:", 2) == 0) {
        ctrl.trim = constrain(atof(msg + 2), -0.25f, 0.25f);
    } else if (strncmp(msg, "B:", 2) == 0) {
        float bl = 0.0f, br = 0.0f;
        if (sscanf(msg + 2, "%f,%f", &bl, &br) == 2) {
            ctrl.benchLeft  = constrain(bl, -1.0f, 1.0f);
            ctrl.benchRight = constrain(br, -1.0f, 1.0f);
            ctrl.lastCmdMs  = now;
        }
    } else if (strncmp(msg, "F:", 2) == 0) {
        int f = atoi(msg + 2);
        if (f >= 0 && f <= 2) {
            navigator.setManualMotorFault(static_cast<MotorFaultState>(f), faults);
            Serial.printf("[FDIR] Override manual de falha de motor: %d\n", f);
        }
    } else if (strcmp(msg, "CAL") == 0) {
        motors.stop();
        sensors.calibrateGyro();
        navigator.resetState(millis(), sensors.data().yawDeg);
    } else if (strcmp(msg, "STOP") == 0) {
        ctrl.mode       = MODE_MANUAL;
        ctrl.throttle   = 0.0f;
        ctrl.steering   = 0.0f;
        ctrl.benchLeft  = 0.0f;
        ctrl.benchRight = 0.0f;
        ctrl.lastCmdMs  = now;
        motors.stop();
        navigator.resetState(now, sensors.data().yawDeg);
    }
}

static void broadcastTelemetry() {
    const SensorSnapshot& s = sensors.data();
    char buf[280];
    snprintf(buf, sizeof(buf),
             "{\"bv\":%.2f,\"bp\":%u,\"d\":%.1f,\"p\":%.1f,\"r\":%.1f,"
             "\"ml\":%.2f,\"mr\":%.2f,\"m\":%u,\"imu\":%u,\"us\":%u,"
             "\"lb\":%u,\"cb\":%u,\"mf\":%u,\"fs\":%u,\"rp\":%u,\"wa\":%d,\"st\":\"%s\"}",
             s.batteryVoltage,
             static_cast<unsigned>(s.batteryPct),
             s.distanceCm,
             s.pitchDeg,
             s.rollDeg,
             motors.lastLeft(),
             motors.lastRight(),
             static_cast<unsigned>(ctrl.mode),
             s.imuValid ? 1U : 0U,
             s.usValid ? 1U : 0U,
             faults.lowBattEco ? 1U : 0U,
             faults.critBattCutoff ? 1U : 0U,
             static_cast<unsigned>(faults.motorFault),
             faults.failsafeActive ? 1U : 0U,
             faults.rollProtection ? 1U : 0U,
             static_cast<int>(faults.waveAdapt),
             navigator.statusText());
    wsServer.broadcastTXT(buf);
}

static void updateStatusLed(uint32_t nowMs) {
    uint32_t periodMs = 700;
    if (faults.critBattCutoff || faults.motorFault != MOTOR_OK) {
        periodMs = 120; // Alerta rapido
    } else if (ctrl.mode == MODE_AUTO_RADICAL) {
        periodMs = 220;
    } else if (ctrl.mode == MODE_AUTO_ECO) {
        periodMs = 450;
    } else if (ctrl.mode == MODE_MANUAL && !faults.failsafeActive) {
        digitalWrite(PIN_STATUS_LED, LOW); // Aceso fixo (ativo LOW no SuperMini)
        return;
    }

    if (nowMs - lastLedMs >= periodMs) {
        lastLedMs = nowMs;
        ledState = !ledState;
        digitalWrite(PIN_STATUS_LED, ledState ? LOW : HIGH);
    }
}

void setup() {
    pinMode(PIN_STATUS_LED, OUTPUT);
    digitalWrite(PIN_STATUS_LED, HIGH); // Apagado

    Serial.begin(115200);
    delay(400);
    Serial.println("\n=== LazyBoat V1 (ESP32-C3 SuperMini) iniciando ===");

    motors.begin();
    sensors.begin();
    navigator.resetState(millis(), sensors.data().yawDeg);

    // Wi-Fi Access Point otimizado para a antena ceramica do ESP32-C3 SuperMini
    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);
    WiFi.setTxPower(WIFI_POWER_8_5dBm); // Estabilidade comprovada no SuperMini!
    WiFi.setSleep(false);

    Serial.printf("[WIFI] AP '%s' ativo! Abra http://%s no celular.\n",
                  WIFI_AP_SSID, WiFi.softAPIP().toString().c_str());

    httpServer.on("/", []() {
        httpServer.send_P(200, "text/html", INDEX_HTML);
    });
    httpServer.onNotFound([]() {
        httpServer.sendHeader("Location", "/", true);
        httpServer.send(302, "text/plain", "");
    });
    httpServer.begin();

    wsServer.begin();
    wsServer.onEvent(handleWebSocketEvent);
}

void loop() {
    httpServer.handleClient();
    wsServer.loop();

    const uint32_t now = millis();

    // Atualiza sensores (IMU ~50Hz, US ~16Hz, Bateria 10Hz)
    sensors.update(now, faults);

    // Loop de controle principal a 50 Hz (20 ms)
    if (now - lastControlMs >= 20) {
        lastControlMs = now;
        navigator.update(now, ctrl, sensors.data(), faults, motors);
    }

    // Telemetria ao celular (~6.6 Hz)
    if (now - lastTelemetryMs >= 150) {
        lastTelemetryMs = now;
        broadcastTelemetry();
    }

    updateStatusLed(now);
}
