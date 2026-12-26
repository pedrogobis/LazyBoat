# Etapa 2 — Esquema Elétrico e Guia de Montagem na Protoboard (LazyBoat V1)

Este guia foi pensado para você montar o circuito **do zero na protoboard**, aprender o porquê de cada peça e testar tudo com **segurança máxima** (sem risco de queimar seu `ESP32-C3 SuperMini`).

---

## 1. Visão Geral do Circuito (Energia + Sinais)

```mermaid
flowchart TB
    subgraph ENERGIA["Alimentação e Proteção (2S — 6,4V a 8,4V)"]
        BAT["2× 18650 em Série (2S)\nB+ (8,4V) | BM (ponto médio 4,2V) | B- (0V)"]
        BMS["Placa BMS 2S (3A/5A)\nProteção: curto, sobrecarga e descarga\nSaída protegida: P+ e P- (GND comum)"]
        CHG["Placa Carregadora USB-C 2S\n(ligada em P+ e P- da BMS)"]
        SW["Chave Gangorra\n(Interrompe P+)"]
        CAP["Capacitor Eletrolítico\n470µF / 16V (VM ↔ GND)"]
        BUCK["Regulador Step-Down Mini360\nAJUSTAR PARA 5,00V!"]
        BAT -->|"B+, BM, B-"| BMS
        BMS <-->|"P+ / P-"| CHG
        BMS -->|"P+"| SW --> VM(("Barramento VM\n6,4V – 8,4V"))
        VM --- CAP
        VM --> BUCK --> V5(("Barramento 5,0V"))
    end

    subgraph CONTROLE["Cérebro e Sensores"]
        ESP["ESP32-C3 SuperMini\n(5V, GND, 3V3)"]
        DIV_BAT["Divisor Bateria\nR1=100kΩ + R2=47kΩ\n(8,4V → 2,69V)"]
        MPU["MPU6050 (GY-521)\nInclinação / Ondas (I2C)"]
        US["HC-SR04 (5V)\nUltrassônico Frontal"]
        DIV_ECHO["Divisor ECHO\nR3=1kΩ + R4=1,5kΩ\n(5,0V → 3,00V)"]

        V5 --> ESP
        V5 --> US
        VM --> DIV_BAT -- "GPIO0 (ADC)" --> ESP
        ESP -- "3V3 + GPIO7(SDA) + GPIO10(SCL)" --> MPU
        ESP -- "GPIO1 (TRIG)" --> US
        US -- "ECHO (5V)" --> DIV_ECHO -- "GPIO20 (3,0V)" --> ESP
    end

    subgraph PROPULSAO["Propulsão Diferencial"]
        DRV["Driver Ponte H DRV8833\n(VM=7,4V | EEP=3,3V)"]
        ML["Motor DC 130 Esq. (CW)\n+ Cap. 100nF nos terminais"]
        MR["Motor DC 130 Dir. (CCW)\n+ Cap. 100nF nos terminais"]

        VM --> DRV
        ESP -- "3V3 → EEP (Ativa driver!)" --> DRV
        ESP -- "GPIO3 (IN1) / GPIO4 (IN2)" --> DRV
        ESP -- "GPIO5 (IN3) / GPIO6 (IN4)" --> DRV
        DRV -- "OUT1 / OUT2" --> ML
        DRV -- "OUT3 / OUT4" --> MR
    end
```

---

## 2. Mapa de Pinos Completo — `ESP32-C3 SuperMini`

A pinagem evita todos os pinos de *boot/strapping* (`GPIO2`, `GPIO8`, `GPIO9`) e mantém a USB nativa (`GPIO18`, `GPIO19`) livre para gravar código e ver o monitor serial:

| Pino ESP32-C3 | Conectar em | Função | Atenção / Nível de Tensão |
| :--- | :--- | :--- | :--- |
| **`5V`** | `Mini360` → `OUT+` | Alimentação principal da placa | **Medir 5,00V com multímetro antes de ligar!** |
| **`GND`** | Barramento `GND` comum | Referência de terra (0V) | **Todos os GNDs ligados juntos!** |
| **`3V3`** | `MPU6050 VCC` e `DRV8833 EEP/SLP` | Alimentação 3,3V limpa | Nunca ligue 5V ou 7,4V neste pino! |
| **`GPIO0`** | Ponto médio do Divisor da Bateria (`R1/R2`) | Leitura de carga da bateria (%) | Recebe `2,05V` a `2,69V` (seguro p/ ADC) |
| **`GPIO1`** | `HC-SR04` → `TRIG` | Disparo do pulso ultrassônico | Ligação direta (3,3V aciona o TRIG) |
| **`GPIO3`** | `DRV8833` → `IN1` (`AIN1`) | PWM Motor Esquerdo (+) | Controle de velocidade e sentido |
| **`GPIO4`** | `DRV8833` → `IN2` (`AIN2`) | PWM Motor Esquerdo (-) | Controle de velocidade e sentido |
| **`GPIO5`** | `DRV8833` → `IN3` (`BIN1`) | PWM Motor Direito (+) | Controle de velocidade e sentido |
| **`GPIO6`** | `DRV8833` → `IN4` (`BIN2`) | PWM Motor Direito (-) | Controle de velocidade e sentido |
| **`GPIO7`** | `MPU6050` → `SDA` | Dados I2C (acelerômetro/giroscópio) | Endereço padrão `0x68` |
| **`GPIO10`** | `MPU6050` → `SCL` | Clock I2C | Compartilha barramento I2C |
| **`GPIO20`** | Ponto médio do Divisor do `ECHO` (`R3/R4`) | Retorno do ultrassônico | Baixa `5,0V → 3,0V` p/ proteger o ESP32 |
| **`GPIO8`** | *(Não ligar nada)* | LED azul interno da placa | Usaremos no firmware como LED de status |
| **`GPIO2`, `GPIO9`, `GPIO21`** | *(Livres)* | `GPIO2/9` são pinos de boot | Mantenha desconectados |

---

## 3. Ligação da Placa `BMS 2S` (Proteção das Baterias 18650)

A `BMS 2S` fica **entre** o suporte das duas `18650` e todo o resto do barco (incluindo o carregador USB-C). Ela exige **3 fios** vindos do suporte de baterias e entrega **2 fios protegidos** (`P+` e `P-`):

```text
  Suporte 2× 18650 (em série)                 Placa BMS 2S (3A ou 5A)
  ┌─────────────────────────┐                 ┌───────────────────────┐
  │ (+) Célula 2 ───────────┼────────────────►│ B+   (7,4V–8,4V)      │
  │ (-) Célula 2 ──┐        │                 │                       │   ┌──► P+ (Carregador USB-C + Chave Gangorra → VM)
  │                ├────────┼────────────────►│ BM   (ponto médio)    ├───┤
  │ (+) Célula 1 ──┘        │                 │                       │   └──► P- (Carregador USB-C + GND comum do barco!)
  │ (-) Célula 1 ───────────┼────────────────►│ B-   (0V da bateria)  │
  └─────────────────────────┘                 └───────────────────────┘
```

- **Onde fica o ponto `BM` no suporte 2× 18650?** É a chapinha metálica que liga o negativo de uma pilha ao positivo da outra no próprio suporte — basta soldar um fio fino (`22 AWG`) nessa junção e levar até o pad `BM` da BMS.
- **Regra de ouro do `GND`:** o terra comum (`GND`) do barco inteiro (carregador, `Mini360`, `ESP32`, `DRV8833` e sensores) **sempre vai no `P-` da BMS — NUNCA direto no `B-`!** Se ligar algo no `B-`, você pula a proteção contra curto-circuito da BMS.
- **Primeiro despertar da BMS (muito comum!):** após encaixar as 2 pilhas `18650` pela 1ª vez, muitas placas BMS 2S ficam em modo de espera (medindo `0V` entre `P+` e `P-`). Basta conectar o cabo USB-C na **Placa Carregadora 2S** por 1–2 segundos para "acordar" a BMS e liberar os `7,4V–8,4V` na saída!

---

## 4. Esquema dos Dois Divisores de Tensão (Detalhe na Protoboard)

### 4.1 Monitor de Carga da Bateria (`GPIO0`)
Como a bateria `2S` chega a **8,4V** e o pino do ESP32 só aceita no máximo **3,3V**, dois resistores dividem a tensão proporcionalmente:

```text
  VM (6,4V a 8,4V, depois da chave)
   │
  ┌┴┐
  │ │  R1 = 100 kΩ   (alternativa: 22 kΩ)
  └┬┘
   ├──────────────► ESP32-C3 GPIO0 (2,05V a 2,69V)
   │   (opcional: capacitor 100nF daqui ao GND para leitura ultra-estável)
  ┌┴┐
  │ │  R2 = 47 kΩ    (alternativa: 10 kΩ)
  └┬┘
   │
  GND
```

- **Conta real (Lei de Ohm):** $V_{\text{GPIO0}} = V_{\text{bat}} \times \frac{47}{100 + 47} = V_{\text{bat}} \times 0{,}3197$
  - Bateria cheia (`8,40 V`) → `2,69 V` no `GPIO0` (**100%**)
  - Bateria nominal (`7,40 V`) → `2,37 V` no `GPIO0` (**~55%**)
  - Corte de proteção (`6,40 V`) → `2,05 V` no `GPIO0` (**0%** — firmware para os motores!)
- **Consumo do divisor:** apenas `0,057 mA` (praticamente zero!).

---

### 4.2 Proteção do Pino `ECHO` do `HC-SR04` (`GPIO20`)
O `HC-SR04` tradicional é alimentado em `5V` e devolve pulsos de **`5,0V`** no pino `ECHO`. Para proteger o `ESP32-C3` (que trabalha em `3,3V`):

```text
  HC-SR04 (pino ECHO — 5,0V)
   │
  ┌┴┐
  │ │  R3 = 1 kΩ
  └┬┘
   ├──────────────► ESP32-C3 GPIO20 (3,00V — seguro!)
  ┌┴┐
  │ │  R4 = 1,5 kΩ  (ou 1,8 kΩ → 3,21V)
  └┬┘
   │
  GND
```

*(Nota: se você comprar o modelo **`HC-SR04P`** de 3,3V, basta alimentar o `VCC` dele em `3V3` e ligar o `ECHO` direto no `GPIO20` sem esses dois resistores.)*

---

## 5. Os 5 Detalhes que Salvam Iniciantes (Pegadinhas Reais!)

1. **Pino `EEP` / `SLP` do `DRV8833`:**
   - Na maioria dos módulos `DRV8833`, o chip nasce **dormindo (desativado)**! Você **precisa ligar o pino `EEP` (ou `SLP`) no `3V3` do ESP32** (ou fechar o jumper de solda `J2` atrás da placa) para os motores girarem.
2. **Capacitores anti-ruído nos motores (`100 nF` cerâmico, código `104`):**
   - Motores DC com escovas geram faíscas elétricas internas que soltam ruído na alimentação e podem travar o Wi-Fi ou o `MPU6050`. Solde **1 capacitor cerâmico `100 nF`** diretamente entre os dois terminais de cada motor DC + **1 capacitor eletrolítico `470 µF / 16V`** no barramento `VM ↔ GND` (respeite a polaridade: a faixa branca com `-` vai no `GND`!).
3. **Motor de `6V` ligado em bateria `2S` (`8,4V`):**
   - Não tem problema ligar o `VM` do `DRV8833` nos `8,4V` da bateria! No firmware vamos limitar o PWM máximo para **~75%** (tensão média efetiva `≤ 6,0V`), protegendo os motores DC 130 contra superaquecimento e economizando bateria.
4. **NUNCA ligue o cabo USB no computador com a chave da bateria ligada ao mesmo tempo (na bancada):**
   - Quando for gravar código via USB-C no ESP32-C3, **desligue a chave gangorra da bateria** (ou desconecte o fio `5V` que vem do `Mini360`). Isso evita conflito de alimentação entre a porta USB do PC e o regulador `Mini360`.
5. **Segurança da bateria `18650` + `BMS 2S`:**
   - Use sempre **2 pilhas `18650` idênticas** (mesma marca, capacidade e estado), nunca misture pilhas diferentes e **sempre carregue com a tampa aberta, chave gangorra desligada e sob supervisão**. Se a BMS cortar a saída (`0V` em `P+`/`P-`) após um teste, verifique se não há curto antes de dar o pulso de 1–2 s no carregador USB-C para rearmá-la.

---

## 6. Checklist de Segurança (Antes de Ligar pela 1ª Vez!)

Siga esta ordem exata na bancada — leva 3 minutos e garante zero fumaça:

1. **Valide a `BMS 2S` primeiro:** solde `B+`, `BM` e `B-` do suporte na BMS (sem as pilhas encaixadas). Insira as 2 `18650` respeitando a polaridade, dê um toque rápido com o carregador USB-C em `P+`/`P-` para acordar a BMS e confirme `7,0V–8,4V` entre `P+` e `P-` no multímetro.
2. **Regule o `Mini360` isolado:** ligue APENAS a saída `P+`/`P-` da BMS (via chave) na entrada `IN+`/`IN-` do `Mini360`, **sem nada conectado na saída**. Meça `OUT+`/`OUT-` com o multímetro e gire o parafusinho do potenciômetro devagar até ler **`5,00 V`** (aceitável: `4,95V` a `5,05V`).
3. **Desligue a chave gangorra** e confira todos os fios `GND` ligados juntos no `P-` da BMS (terra comum).
4. **Confira a polaridade do capacitor `470 µF`:** perna mais curta / faixa `-` no `GND`, perna longa no `VM` (`+`).
5. **Ligue a chave sem os motores primeiro:** confira se o LED do `ESP32-C3` e do `MPU6050` acendem e se nada está esquentando ao toque.
6. **Conecte os 2 motores no `DRV8833` por último** (com as hélices ainda fora do eixo para o primeiro teste!). Se algum motor girar para o lado invertido, basta inverter os 2 fios dele em `OUT1/OUT2` (ou trocar no código).

---

## 7. Ordem Sugerida de Montagem na Protoboard

1. **Barramentos:** monte o trilho `GND` (azul, vindo de `P-` da BMS) e `5V` (vermelho) na protoboard. Mantenha o `VM` (`7,4V`) separado do trilho de `5V`!
2. **Energia e Proteção:** `2× 18650` → `BMS 2S` (`B+`, `BM`, `B-`) → `P+`/`P-` (Carregador USB-C 2S + `Chave`) → `VM` + `Capacitor 470µF` → `Mini360` (já ajustado para `5,00V`) → trilho `5V`.
3. **Cérebro:** encaixe o `ESP32-C3 SuperMini` (`5V` e `GND`).
4. **Sensores:** ligue o `MPU6050` (`3V3`, `GND`, `GPIO7`, `GPIO10`), o `HC-SR04` (`5V`, `GND`, `GPIO1`, `ECHO` via divisor para `GPIO20`) e o divisor da bateria (`VM` → `100kΩ/47kΩ` → `GPIO0`).
5. **Driver e Motores:** ligue o `DRV8833` (`VM`, `GND`, `EEP → 3V3`, `GPIO3–6`) e por fim os 2 motores DC com seus capacitores `100nF`.
