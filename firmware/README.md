# Firmware — LazyBoat (ESP32-C3 SuperMini / PlatformIO)

Projeto estruturado para **VS Code + extensão PlatformIO IDE**.

---

## Como Abrir e Gravar no ESP32-C3 SuperMini

1. Instale a extensão **PlatformIO IDE** no VS Code.
2. Abra a pasta `firmware/` no VS Code (`File → Open Folder → LazyBoat/firmware`).
3. **IMPORTANTE:** Desligue a chave gangorra da bateria antes de conectar o cabo USB-C do ESP32-C3 ao computador!
4. Clique em **Upload (`→`)** na barra inferior do PlatformIO *(ou rode `pio run -t upload` no terminal)*.
5. Para ver os logs de diagnóstico e calibração, abra o **Serial Monitor** em **`115200 baud`**.

---

## Como Usar no Celular

1. Ligue o barco (na bancada pela USB ou com a bateria 2S via `Mini360` regulado em `5,00V`).
2. Mantenha o barco parado por ~1 segundo ao ligar para a calibração automática do giroscópio (`MPU6050`).
3. No celular, conecte na rede Wi-Fi:
   - **Rede:** `LazyBoat`
   - **Senha:** `lazyboat123`
4. Abra o navegador e acesse: **`http://192.168.4.1`**

---

## Estrutura do Código

| Arquivo | Responsabilidade |
| :--- | :--- |
| [`platformio.ini`](platformio.ini) | Configuração da placa `ESP32-C3 SuperMini` (USB CDC habilitado) e biblioteca `WebSockets` |
| [`include/config.h`](include/config.h) | Pinagem, divisor de tensão (`100k/47k`), teto seguro PWM (`75%`), timer de `15 s` do modo Radical e limiares FDIR |
| [`include/types.h`](include/types.h) | Modos de operação, perfis de potência, flags de falhas (`FaultFlags`) e telemetria |
| [`src/motors.cpp`](src/motors.cpp) | Controle PWM `20 kHz` para `DRV8833` + **modo monomotor (remada pulsada com reverso)** |
| [`src/sensors.cpp`](src/sensors.cpp) | Leitura calibrada de bateria (`GPIO0`), driver `MPU6050` (com recuperação I2C) e `HC-SR04` (filtro mediana + taxa de aproximação) |
| [`src/navigator.cpp`](src/navigator.cpp) | Controle Manual estabilizado, Autônomo `ECO`, Autônomo `RADICAL` (4 manobras a cada 15 s), Radar Giroscópico e FDIR automático |
| [`include/web_ui.h`](include/web_ui.h) | WebApp náutico embarcado (leme joystick radial, acelerador, inclinômetro marítimo, status dos motores, Opções Avançadas e Modo Bancada) |
| [`src/main.cpp`](src/main.cpp) | Wi-Fi AP otimizado (`8.5 dBm` p/ SuperMini), HTTP + WebSocket, loop de controle a `50 Hz` e LED de status |

---

## Calibração Rápida na 1ª Ligação

1. **Ajuste da bateria:** Abra **`⚙ OPÇÕES AVANÇADAS`** no final da tela do celular e habilite o **Modo Bancada** para ver a tensão exata da bateria `2S` na tela principal. Compare com o multímetro e, se houver diferença, ajuste `BAT_CALIB_FACTOR` em [`include/config.h`](include/config.h).
2. **Sentido dos motores:** Com o **Modo Bancada** habilitado, segure `Motor Esq FRENTE` e `Motor Dir FRENTE` (sem hélices ou com cuidado). Se algum soprar ar para o lado errado, troque `INVERT_MOTOR_LEFT` ou `INVERT_MOTOR_RIGHT` para `true` em [`include/config.h`](include/config.h) (ou inverta os 2 fios no `DRV8833`).
3. **Teste de resiliência (FDIR):** No painel de **Modo Bancada** você pode clicar em `Simular Esq Morto` ou `Simular Dir Morto` para ver na prática o barco operando com 1 único motor (o ponto correspondente no quadro `Motores` muda de verde para vermelho)!
4. **Preview local no navegador:** Para testar a interface sem precisar gravar o ESP32, abra [`simulator/web_ui_preview.html`](../simulator/web_ui_preview.html) ou o simulador 2D da piscina em [`simulator/index.html`](../simulator/index.html).
