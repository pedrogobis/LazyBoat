<p align="center">
  <img src="assets/logo.jpg" alt="LazyBoat Logo" width="240" />
</p>

<h1 align="center">LazyBoat</h1>

<p align="center">
  <strong>Barco RC &amp; Autônomo DIY com ESP32-C3 SuperMini — Projeto didático de eletrônica, eficiência energética e impressão 3D em PETG.</strong>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/MCU-ESP32--C3%20SuperMini-00B4D8?style=flat-square" alt="ESP32-C3" />
  <img src="https://img.shields.io/badge/3D%20Print-PETG%20(Anycubic%20Kobra%204)-1D3557?style=flat-square" alt="PETG Kobra 4" />
  <img src="https://img.shields.io/badge/Controle-Wi--Fi%20WebApp-2A9D8F?style=flat-square" alt="Wi-Fi WebApp" />
  <img src="https://img.shields.io/badge/Vers%C3%A3o-V1%20Aerobarco%20Eficiente-E76F51?style=flat-square" alt="V1 Airboat" />
</p>

---

## Visão do Projeto

O **LazyBoat** é um projeto de aprendizado prático de eletrônica, programação embarcada e fabricação digital (impressão 3D em PETG), desenvolvido para navegação em piscina com controle pelo celular e modo autônomo.

- **V1 (Atual — Aerobarco de Alta Eficiência Energética):** arquitetura simples, sem furos abaixo da linha d'água (motores e hélices aéreos com direção diferencial), 100% focado em mínimo arrasto hidrodinâmico, monitoramento de energia e estabilidade em ondas.
- **V2 (Futuro — Estilo Iate):** evolução estética e mecânica para um modelo estilo iate com propulsão submersa vedada.

---

## Arquitetura do Sistema (V1)

> **Esquema elétrico detalhado (pino a pino para protoboard + checklist de segurança):** [`docs/ESQUEMA_ELETRICO.md`](docs/ESQUEMA_ELETRICO.md)

```mermaid
flowchart LR
    BAT["2x 18650 (7.4V)"] --> BMS["BMS 2S (3A/5A)"]
    BMS <--> CHG["Carregador USB-C 2S"]
    BMS --> SW["Chave Liga/Desliga"]
    SW --> VM["Barramento VM (6.4V-8.4V)"]
    VM --> BUCK["Regulador Buck Mini360 (5V)"]
    VM --> DRV["Driver Ponte H DRV8833"]
    VM --> DIV["Divisor de Tensão (100k + 47k)"]
    BUCK --> ESP["ESP32-C3 SuperMini"]
    DIV -- "GPIO0 (ADC)" --> ESP
    ESP -- "PWM (4 pinos)" --> DRV
    DRV --> ML["Motor DC Esquerdo (CW)"]
    DRV --> MR["Motor DC Direito (CCW)"]
    MPU["MPU6050 (Inclinação / Ondas)"] <-- "I2C (GPIO7/10)" --> ESP
    US["Ultrassônico HC-SR04"] -- "GPIO1 / GPIO20" --> ESP
    CELL["Celular (Wi-Fi WebApp)"] <-- "Wi-Fi AP + WebSocket" --> ESP
```

### Destaques Técnicos
- **Propulsão diferencial aérea (2 motores DC, sem servo e sem leme):** controle de frente, ré e curvas variando o PWM (`20 kHz`, teto seguro `75%`) entre motor esquerdo e direito — menos peças móveis e zero risco de infiltração pelo eixo.
- **Monitoramento de bateria (`GPIO0 ADC`):** mede a tensão e carga restante (%) da bateria 2S via divisor resistivo (`100kΩ + 47kΩ`) com **Modo ECO automático abaixo de `20%`** e **corte de proteção em `6,4V`**.
- **Adaptação bidirecional a ondas e estabilidade (`MPU6050`):** acelera mais (**`BOOST ONDA`**) ao subir ondas de proa (`Pitch ≥ +5°`), reduz ao descer/inclinar (**`REDUZ ONDA / ROLL`**) e trava o rumo contra marolas laterais.
- **Mapeamento 360° da piscina e navegação inteligente (`HC-SR04` + `MPU6050`):**
  - **Mapeamento 360° inicial:** estima as dimensões da piscina e navega para o centro.
  - **4 padrões aleatórios no meio da piscina (`AUTO ECO` e `RADICAL`):** *Reto no Meio*, *Zig-Zag (±38°)*, *Quadrado (90°)* e *Circuito Suave*, buscando sempre o campo mais vazio antes de encostar nas bordas.
  - **Modo `RADICAL`:** executa 4 manobras guiadas por giroscópio (*Pião 360°*, *Cavalo-de-Pau 180°*, *Slalom S-Drift* e *Launch Control*) a cada `15 s` com evasão prioritária de objetos súbitos.
- **Resiliência a falhas (FDIR):** opera em **modo monomotor (remada pulsada com reverso)** se 1 motor parar, **modo por tempo** se o `MPU6050` desconectar, **patrulha segura** se o ultrassônico falhar e **failsafe de 1 s** se perder o celular.
- **Controle pelo celular sem app externo:** Wi-Fi AP (`LazyBoat`, `http://192.168.4.1`) com joystick virtual WebSocket, telemetria ao vivo, alertas FDIR e Modo Bancada.

---

## Lista de Compras (BOM — V1)

| Qtd | Componente | Especificação Recomendada | Função & Conceito Aprendido |
| :-: | :--- | :--- | :--- |
| 1 | **ESP32-C3 SuperMini** *(já possui)* | RISC-V, Wi-Fi/BLE, USB-C | Controlador principal, Wi-Fi WebApp, PWM e I2C |
| 1 | **Driver de Motor `DRV8833`** | 2 canais, 2.7V–10.8V, 1.5A/canal | Ponte H com MOSFETs (controle de sentido + PWM) |
| 2 | **Motores DC 130 ou 180** | 6V–7.4V, eixo 2mm | Propulsão aérea diferencial |
| 1 par | **Hélices leves (1 CW + 1 CCW)** | 55mm–65mm, furo 2mm | Empuxo aéreo com cancelamento de torque |
| 2 | **Baterias `18650`** | Li-Ion 3.7V (~2000mAh) + suporte 2S | Alimentação 7.4V nominal (8.4V carregada) |
| 1 | **Placa `BMS 2S` (3A ou 5A)** | Proteção 2S (`B+`, `BM`, `B-` → `P+`/`P-`) | Proteção por hardware contra curto-circuito, sobrecarga e descarga profunda |
| 1 | **Placa carregadora USB-C `2S`** | Módulo 2S 8.4V Type-C (ligado em `P+`/`P-`) | Recarga segura com carregador comum de celular |
| 1 | **Regulador Step-Down (Buck)** | `Mini360` ou `MP1584` (ajustar para **5.0V**) | Regulação eficiente para alimentar o ESP32 sem brownout |
| 1 | **Sensor `INA219`** | Módulo I2C (até 26V / 3.2A) | Medição de carga da bateria (V), corrente (A) e potência (W) |
| 1 | **Sensor `MPU6050`** | Módulo GY-521 (I2C, 3.3V–5V) | Detecção de inclinação/ondas (pitch/roll) e rumo (yaw) |
| 1 | **Sensor Ultrassônico** | `HC-SR04P` ou `RCWL-1601` *(prefira versão 3.3V)* | Detecção da borda da piscina no modo autônomo |
| 1 | **Chave Liga/Desliga** | Mini chave gangorra (3A+) | Corte geral de energia |
| 1 kit | **Capacitores de filtragem** | 1x 470µF–1000µF (16V) + 3x cerâmico 100nF | Filtragem de ruído dos motores e picos de corrente |
| 1 kit | **Prototipagem e fixação** | Mini protoboard, jumpers, fio 22AWG, parafusos M3 inox, borracha EVA/silicone | Testes de bancada, montagem e vedação da tampa |

> **Nota sobre o sensor ultrassônico:** Se comprar o `HC-SR04` tradicional (5V), use um divisor de tensão com 2 resistores (`1kΩ` + `2kΩ`) no pino `ECHO` para limitar o sinal a `3.3V` e proteger o ESP32-C3. As versões `HC-SR04P` e `RCWL-1601` operam nativamente em `3.3V`.

---

## Pinagem Preliminar (ESP32-C3 SuperMini)

Pinagem planejada para evitar os pinos de *boot/strapping* (`GPIO2`, `GPIO8`, `GPIO9`) e manter a USB nativa (`GPIO18`, `GPIO19`) livre para gravação e monitor serial:

| Pino ESP32-C3 | Conexão | Observação |
| :--- | :--- | :--- |
| `5V` / `GND` | Saída do Buck 5V | Ajustar o Buck com multímetro para 5.0V antes de conectar |
| `3V3` | VCC de `MPU6050`, `INA219` e `HC-SR04P` | Alimentação lógica 3.3V limpa |
| `GPIO3`, `GPIO4` | `DRV8833` — `AIN1`, `AIN2` | PWM Motor Esquerdo |
| `GPIO5`, `GPIO6` | `DRV8833` — `BIN1`, `BIN2` | PWM Motor Direito |
| `GPIO7` | Barramento I2C — `SDA` | Compartilhado por `INA219` (`0x40`) e `MPU6050` (`0x68`) |
| `GPIO10` | Barramento I2C — `SCL` | Compartilhado por `INA219` e `MPU6050` |
| `GPIO1` | Ultrassônico — `TRIG` | Disparo do pulso |
| `GPIO20` | Ultrassônico — `ECHO` | Retorno do pulso (3.3V) |
| `GPIO0` | Divisor da Bateria (`100kΩ + 47kΩ`) | Leitura ADC da carga da bateria (`2,05V` a `2,69V`) |
| `GPIO8` | LED interno da placa | Indicador de status Wi-Fi / Autônomo |

---

## Design Escolhido — V1 Catamarã Hidrodinâmico (CAD Pronto para PETG)

O modelo escolhido para a **V1** foi a **Opção 1 — Catamarã Hidrodinâmico (320 mm modular)**, priorizando estabilidade em curvas (baixa e alta velocidade), baixo arrasto e facilidade de impressão em PETG na **Anycubic Kobra 4**.

- **Código paramétrico (Build123d):** [`cad/lazyboat_v1_catamaran.py`](cad/lazyboat_v1_catamaran.py)
- **Modelo CAD neutro (STEP):** [`cad/lazyboat_v1_catamaran.step`](cad/lazyboat_v1_catamaran.step)
- **10 STLs pré-orientados para fatiar:** [`cad/stl/`](cad/stl/)
- **Guia completo de impressão PETG e montagem:** [`cad/PRINT_GUIDE.md`](cad/PRINT_GUIDE.md)

| Vistas Ortogonais + Isométrica (CAD) | Corte Interno (`XZ`) |
| :---: | :---: |
| ![Vistas CAD](cad/lazyboat_v1_catamaran_views.png) | ![Corte CAD](cad/lazyboat_v1_catamaran_section_views.png) |

<details>
<summary>Ver os 3 estudos visuais iniciais (conceitos comparados antes da modelagem)</summary>

| Opção 1 — Catamarã *(Escolhido)* | Opção 2 — Monocasco Aero | Opção 3 — Trimarã "Hydro-Wing" |
| :---: | :---: | :---: |
| ![Catamarã](assets/design_01_catamaran.jpg) | ![Monocasco](assets/design_02_monohull.jpg) | ![Trimarã](assets/design_03_trimaran.jpg) |

</details>

---

## Firmware, Controle pelo Celular e Simulador Web

- **Projeto PlatformIO (`ESP32-C3 SuperMini`):** [`firmware/`](firmware/) — guia de gravação e calibração em [`firmware/README.md`](firmware/README.md)
- **Simulador Interativo de Piscina (HTML5/JS):** [`simulator/index.html`](simulator/index.html) — abra no navegador para testar o controle de celular, os modos `Manual`, `Auto ECO` e `RADICAL (15 s)`, lançar bolas/obstáculos na água e injetar falhas FDIR ao vivo!
- **WebApp embarcado (`http://192.168.4.1`, Wi-Fi `LazyBoat`):** joystick virtual WebSocket, telemetria em tempo real, perfis `ECO / NORMAL / MAX`, `Manual / Auto ECO / Auto RADICAL / Modo Bancada` e adaptações automáticas a falhas (**FDIR**: bateria `<20%`, falha de 1 motor, falha de `MPU6050`, falha de `HC-SR04`).

---

## Roadmap

- [x] Definir arquitetura eletrônica e sensores (ESP32-C3, DRV8833, MPU6050, Ultrassônico, Monitor de bateria ADC)
- [x] Criar identidade visual, documentação inicial e estudos de design V1
- [x] Escolher o modelo V1 (Catamarã) e modelar o casco 3D paramétrico otimizado para PETG (Anycubic Kobra 4)
- [x] Documentar esquema elétrico completo, divisores de tensão e checklist de bancada (`docs/ESQUEMA_ELETRICO.md`)
- [x] Desenvolver firmware PlatformIO + WebApp + mapeamento 360°, ondas bidirecionais e resiliência FDIR (`firmware/`)
- [x] Criar simulador web interativo de piscina 2D + tela do celular + injeção de falhas (`simulator/index.html`)
- [ ] Montar circuito de bancada e validar sensores (I2C + PWM + ultrassônico)
- [ ] Imprimir casco em PETG, vedar tampa e realizar testes na piscina
- [ ] **V2:** Evolução para o design estilo Iate
