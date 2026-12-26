#pragma once
#include <Arduino.h>

// =============================================================================
// 1. PINAGEM ESP32-C3 SUPERMINI (Alinhada a docs/ESQUEMA_ELETRICO.md)
// =============================================================================
constexpr uint8_t PIN_BAT_ADC    = 0;   // GPIO0  (ADC1_CH0) — Divisor 100k + 47k
constexpr uint8_t PIN_US_TRIG    = 1;   // GPIO1  — HC-SR04 TRIG
constexpr uint8_t PIN_ML_IN1     = 3;   // GPIO3  — DRV8833 IN1 (Motor Esquerdo +)
constexpr uint8_t PIN_ML_IN2     = 4;   // GPIO4  — DRV8833 IN2 (Motor Esquerdo -)
constexpr uint8_t PIN_MR_IN1     = 5;   // GPIO5  — DRV8833 IN3 (Motor Direito +)
constexpr uint8_t PIN_MR_IN2     = 6;   // GPIO6  — DRV8833 IN4 (Motor Direito -)
constexpr uint8_t PIN_I2C_SDA    = 7;   // GPIO7  — MPU6050 SDA
constexpr uint8_t PIN_STATUS_LED = 8;   // GPIO8  — LED azul interno (ativo LOW)
constexpr uint8_t PIN_I2C_SCL    = 10;  // GPIO10 — MPU6050 SCL
constexpr uint8_t PIN_US_ECHO    = 20;  // GPIO20 — HC-SR04 ECHO (via divisor 1k + 1.5k)

// =============================================================================
// 2. REDE WI-FI (Access Point do Barco)
// =============================================================================
constexpr char WIFI_AP_SSID[] = "LazyBoat";
constexpr char WIFI_AP_PASS[] = "lazyboat123"; // Minimo 8 caracteres
constexpr uint16_t HTTP_PORT  = 80;
constexpr uint16_t WS_PORT    = 81;

// =============================================================================
// 3. MOTORES & PWM (Protecao para motores DC 130 6V em bateria 2S 8,4V)
// =============================================================================
constexpr uint32_t PWM_FREQ_HZ   = 20000; // 20 kHz (silencioso, fora da faixa audivel)
constexpr uint8_t  PWM_RES_BITS  = 8;     // 0..255
constexpr float    PWM_HARD_CAP  = 0.75f; // Teto seguro (~6,0-6,3V medios em 8,4V)
constexpr float    PROFILE_ECO   = 0.50f;
constexpr float    PROFILE_NORM  = 0.65f;
constexpr float    PROFILE_MAX   = 0.75f;
constexpr float    LOW_BATT_CAP  = 0.45f; // Teto automatico quando bateria < 20%
constexpr float    MOTOR_DEADBAND = 0.08f; // Evita zumbido parado

// Inversao logica rapida se algum motor girar ao contrario na montagem
constexpr bool INVERT_MOTOR_LEFT  = false;
constexpr bool INVERT_MOTOR_RIGHT = false;

// =============================================================================
// 4. MONITOR DE BATERIA 2S (Divisor R1 = 100k, R2 = 47k)
// =============================================================================
constexpr float BAT_R1_KOHM        = 100.0f;
constexpr float BAT_R2_KOHM        = 47.0f;
constexpr float BAT_DIVIDER_RATIO  = (BAT_R1_KOHM + BAT_R2_KOHM) / BAT_R2_KOHM; // 3.1277
constexpr float BAT_CALIB_FACTOR   = 1.00f; // Ajuste fino apos conferir com multimetro
constexpr float BAT_VOLT_FULL      = 8.40f; // 100%
constexpr float BAT_VOLT_EMPTY     = 6.40f; // 0% (corte de protecao das 18650!)
constexpr float BAT_VOLT_LOW_ECO   = 6.80f; // ~20% -> ativa MODO ECO automatico
constexpr float BAT_VOLT_ECO_EXIT  = 7.05f; // Histerese (~32%) para sair do ECO
constexpr uint32_t BAT_HOLD_MS     = 3000;  // 3 s sustentados p/ evitar falso disparo por pico

// =============================================================================
// 5. SENSORES, ESTABILIZADOR & FDIR (Deteccao de Falhas)
// =============================================================================
constexpr uint8_t  MPU6050_ADDR          = 0x68;
constexpr uint32_t US_PING_INTERVAL_MS   = 60;    // ~16 Hz
constexpr uint32_t US_TIMEOUT_US         = 22000; // ~375 cm max
constexpr uint8_t  US_FAIL_LIMIT         = 12;    // 12 timeouts seguidos -> falha US
constexpr float    ROLL_WARN_DEG         = 10.0f; // Inicio de reducao por inclinacao lateral
constexpr float    ROLL_SAFE_LIMIT_DEG   = 16.0f; // Limite forte de protecao lateral (roll)
constexpr float    PITCH_BOOST_DEG       = 5.0f;  // Nariz subindo onda -> ACELERA MAIS (boost!)
constexpr float    PITCH_BRAKE_DEG       = -5.0f; // Nariz descendo onda -> REDUZ p/ nao mergulhar
constexpr float    YAW_KP_STRAIGHT       = 0.022f;// Ganho P de correcao de rumo contra marolas
constexpr float    MOTOR_FAULT_YAW_DPS   = 52.0f; // Giro inesperado sustentado (deg/s)
constexpr uint32_t MOTOR_FAULT_HOLD_MS   = 1600;  // 1.6 s -> detecta falha de 1 motor

// =============================================================================
// 6. NAVEGACAO AUTONOMA & MANOBRAS RADICAIS (Timer 15s oculto na UI)
// =============================================================================
constexpr uint32_t MANUAL_FAILSAFE_MS    = 1000;  // Para motores se celular sumir > 1s
constexpr uint32_t RADICAL_INTERVAL_MS   = 15000; // 15 segundos padrao (oculto da UI)
constexpr float    AUTO_WALL_SLOW_CM     = 130.0f;// Comeca a desacelerar longe da borda
constexpr float    AUTO_WALL_AVOID_CM    = 95.0f; // Busca campo aberto bem antes da borda!
constexpr float    AUTO_WALL_BACKUP_CM   = 35.0f; // Da re curta se objeto/borda muito perto
constexpr float    AUTO_OPEN_WATER_CM    = 210.0f;// Distancia considerada "campo bem aberto"
constexpr float    AUTO_EMERG_CLOSING_CMS = 85.0f;// Objeto entrando rapido na frente (cm/s)
constexpr float    AUTO_STUNT_CLEAR_CM   = 110.0f;// Espaco livre minimo p/ iniciar manobra
constexpr float    AUTO_STUNT_ABORT_CM   = 65.0f; // Aborta manobra se algo surgir na frente
