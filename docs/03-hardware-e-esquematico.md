# 03 — Hardware e esquemático

O arquivo [`Esquemático/smart_doorbell.asc`](../Esquemático/smart_doorbell.asc) abre no **LTspice**. O desenho segue da esquerda para a direita, em cinco módulos ligados por **rótulos de rede**: mesmo nome (`BTN`, `BUZ`, `SDA`, `SCL`, `V33`, `+5V`) = mesmo fio; o triângulo é o GND comum.

![Esquemático](prints/esquematico.png)

> Mantenha `ESP32_BELL.asy`, `OLED_I2C.asy`, `BTN.asy` e `modelos_simulacao.lib` na mesma pasta do `.asc`.

## Módulos

| Módulo | Componentes | Função |
| --- | --- | --- |
| 1 — Alimentação | V1 5 V | Representa o USB. Existe só na simulação. |
| 2 — Botão | SW1 | GPIO4 ↔ GND. O firmware liga o pull-up interno (`INPUT_PULLUP`). |
| 3 — ESP32 | XU1 | Símbolo compacto, só com os pinos usados: GPIO4, GPIO25, GPIO21, GPIO22, VIN, 3V3 e GND. |
| 4 — Buzzer | R3, Q1, R4, L1, D1 | Driver NPN: o GPIO25 (3,3 V, poucos mA) chaveia a bobina do buzzer em 5 V. |
| 5 — OLED | R1, R2, XU2 | SSD1306 em I2C; R1/R2 são pull-ups opcionais. |

## Cálculos do driver do buzzer

**Corrente na bobina.** Buzzer passivo de ~42 Ω em 5 V, com Q1 saturado (V<sub>CE(sat)</sub> ≈ 0,2 V):

I<sub>C</sub> ≈ (5 − 0,2) / 42 ≈ **114 mA**

Fica bem abaixo do limite do 2N2222 (600 mA). O BC547 (100 mA contínuo) fica no limite; prefira o 2N2222.

**Resistor de base (R3 = 1 kΩ).** Com o GPIO em 3,3 V e V<sub>BE</sub> ≈ 0,7 V:

I<sub>B</sub> ≈ (3,3 − 0,7) / 1 k ≈ **2,6 mA**

Para saturar com folga, I<sub>B</sub> precisa ser maior que I<sub>C</sub> / β. Com β mínimo ≈ 50 em 100 mA, basta ~2,3 mA, então 1 kΩ satura o transistor sem sobrecarregar o pino (o ESP32 aguenta ~20 mA por GPIO).

**Diodo D1 (1N4148).** A bobina é um indutor: quando Q1 corta, ela tenta manter a corrente e gera um pico de tensão no coletor. O diodo em antiparalelo dá caminho para essa corrente e grampeia o coletor em ~5,7 V, protegendo o transistor.

**Por que GPIO25.** Não é pino de strapping (não interfere no boot). Ele pertence ao ADC2, mas aqui é usado só como saída PWM, que funciona normalmente com Wi-Fi; a restrição do ADC2 vale só para leitura analógica.

## Simulação no LTspice

As diretivas ficam no canto inferior direito da folha:

```
.include modelos_simulacao.lib
.tran 0 6m 0 1u
```

O modelo do ESP32 (`ESP32_BELL` em `modelos_simulacao.lib`) gera no GPIO25 uma onda quadrada de 3,3 V em **659 Hz**, a nota "ding" (E5) da melodia. A bobina do buzzer é modelada por **R4 (42 Ω) + L1 (2 mH)**.

O que observar após **Run**:

- `V(BUZ)`: a onda quadrada de 659 Hz.
- `I(L1)`: corrente na bobina subindo até ~110 mA a cada pulso.
- Tensão no coletor de Q1: cai a ~0,2 V quando conduz e sobe até ~5,7 V (5 V + queda do D1) quando corta. Sem o D1, esse pico seria bem maior.

Os modelos do ESP32, da OLED e do botão são simplificados: servem para o circuito fechar e simular, não representam o comportamento interno real.

## Conferir o desenho sem abrir o LTspice

```bash
python tools/asc_render.py "Esquemático/smart_doorbell.asc" -o docs/prints/esquematico.png
```

O script renderiza o PNG e aponta fios diagonais, pontas soltas, textos sobrepostos e itens fora da grade. O esquemático atual passa com zero erros e zero avisos.
