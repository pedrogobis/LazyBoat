# Guia de Impressão 3D (PETG — Anycubic Kobra 4) e Montagem — LazyBoat V1 Catamarã

Todos os **10 arquivos `.stl`** em [`cad/stl/`](stl/) já foram exportados **pré-orientados na posição ideal de impressão sobre `Z = 0`**. Basta importar no fatiador (Anycubic Slicer Next / OrcaSlicer / PrusaSlicer) sem precisar rotacionar!

![Vistas CAD](lazyboat_v1_catamaran_views.png)

---

## 1. Resumo Hidrostático e Validação CAD (OpenCASCADE B-Rep)

- **Dimensões montadas:** `320,0 mm (C) × 252,8 mm (L) × 162,4 mm (A)`
- **Empuxo total (flutuabilidade dos 2 cascos):** **`1.824 g`** (`912 cm³` por casco — câmaras estanques independentes na proa e popa)
- **Peso estimado em PETG (3–4 perímetros + 15–20% gyroid):** `~795 g` *(ou `1.104 g` se impresso 100% maciço)*
- **Peso estimado da eletrônica + 2× 18650 + parafusos:** `~260 g`
- **Calado estimado (peso total ~1.055 g):** **`57,8%` submerso (`42,2%` de reserva de flutuabilidade)** — alta margem contra ondas e curvas rápidas!
- **Auditoria B-Rep (`gemcad_check_step`):**
  - `10/10` sólidos B-Rep válidos (`0` shells abertas, `0` slivers)
  - `0` colisões (`0,0 mm³` de interferência nos 45 pares testados)
  - `100%` conectado mecanicamente (`0` folgas/peças flutuando)
  - `10/10` peças aprovadas em espessura mínima de parede FDM (`≥ 1,70 mm`)

---

## 2. Peças para Imprimir (`cad/stl/`)

| Arquivo STL | Dimensão na Mesa (X × Y × Z) | Orientação Pré-Aplicada | Suportes | Cor Sugerida (PETG) |
| :--- | :---: | :--- | :---: | :--- |
| `hull_left_bow.stl` | `60,0 × 62,4 × 160,0 mm` | Em pé sobre a antepara plana (`X=0`), bico p/ cima | **Não** *(use brim 6 mm)* | Branco |
| `hull_left_stern.stl` | `60,0 × 62,8 × 160,0 mm` | Em pé sobre a antepara plana (`X=0`), popa p/ cima | **Não** *(use brim 6 mm)* | Branco |
| `hull_right_bow.stl` | `60,0 × 62,4 × 160,0 mm` | Em pé sobre a antepara plana (`X=0`), bico p/ cima | **Não** *(use brim 6 mm)* | Branco |
| `hull_right_stern.stl` | `60,0 × 62,8 × 160,0 mm` | Em pé sobre a antepara plana (`X=0`), popa p/ cima | **Não** *(use brim 6 mm)* | Branco |
| `hull_key_left.stl` | `20,0 × 22,0 × 20,0 mm` | Plana na mesa | **Não** | Ciano / Branco |
| `hull_key_right.stl` | `20,0 × 22,0 × 20,0 mm` | Plana na mesa | **Não** | Ciano / Branco |
| `bridge_electronics_pod.stl` | `183,0 × 238,0 × 36,0 mm` | Base 100% plana na mesa (flange 45° autoportante) | **Não** *(0,84% overhang)* | Branco |
| `pod_lid_translucent_teal.stl` | `147,0 × 121,4 × 4,0 mm` | Invertida (face lisa na mesa, friso p/ cima) | **Não** | PETG Translúcido / Verde-Água |
| `pylon_duct_left.stl` | `97,8 × 76,8 × 34,0 mm` | Deitada sobre a face traseira plana do duto | **Mínimo** *(apenas sob a aba da base)* | Cinza Escuro / Preto |
| `pylon_duct_right.stl` | `97,8 × 76,8 × 34,0 mm` | Deitada sobre a face traseira plana do duto | **Mínimo** *(apenas sob a aba da base)* | Cinza Escuro / Preto |

---

## 3. Perfil Recomendado de PETG (Anycubic Kobra 4)

Para peças **estanques (à prova d'água)** em PETG:
- **Bico:** `0,4 mm` | **Altura de camada:** `0,20 mm`
- **Paredes (Perímetros):** **`4` paredes** (garante vedação entre linhas e resistência estrutural)
- **Camadas topo/fundo:** `5` camadas (`1,0 mm`)
- **Preenchimento (Infill):** `15%–20% Gyroid` (leve e isotrópico)
- **Fluxo (Flow):** `+2%` (ex.: `1.00` → `1.02`) nos cascos para fechar micro-poros
- **Temperatura PETG:** `235–245 °C` bico / `75–80 °C` mesa | Ventoinha baixa (`20–40%`) para máxima fusão entre camadas
- **Aderência:** Ativar **Brim externo de 6 mm** nos 4 módulos de casco (`hull_*_bow` e `hull_*_stern`) para total firmeza durante a impressão vertical de 160 mm.

---

## 4. Ferragens e Vedação para Montagem

- **Fixação direta no PETG (sem insertos de latão):** todos os `22` furos roscados dos cascos (`16`) e da tampa (`6`) foram ajustados para **`Ø2,85 mm`**, permitindo roscar parafusos `M3` diretamente no PETG com aperto firme *(dica: rosqueie devagar na 1ª vez para abrir o fio da rosca sem espanar)*.
- **Parafusos M3 (inox ou zincados com proteção na cabeça):**
  - `8× M3 × 12 mm` (fixam a ponte dianteira nos cascos de proa)
  - `8× M3 × 16 mm` (atravessam a base dos pylons + ponte traseira + cascos de popa)
  - `6× M3 × 10 mm` (fixam a tampa transparente no pod de eletrônica)
  - `2× M3 × 6 mm` (parafusos de trava dos motores DC 130/180 no topo das naceles)
- **Vedação da tampa:** tira de EVA `2 mm` ou cordão de silicone `Ø2,0 mm` assentado no canal contínuo da tampa.
- **Cola para unir Proa + Popa + Chaveta (`hull_key_*`):** cola epóxi bicomponente ou cola instantânea + vedação com silicone neutro ao redor da junta `X=0`.
- **Passagem dos fios dos motores (2 furos traseiros `Ø6 mm`):** passar os fios e vedar o furo com silicone neutro ou cola quente depois de testar a bancada.
