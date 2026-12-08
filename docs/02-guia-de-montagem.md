# 02 — Guia de montagem

Monte com o ESP32 **desligado do USB**. O esquemático completo está em [`Esquemático/smart_doorbell.asc`](../Esquemático/smart_doorbell.asc) e renderizado em [`prints/esquematico.png`](prints/esquematico.png).

## Peças

| Qtd | Componente | Especificação |
| :---: | --- | --- |
| 1 | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| 1 | Display OLED SSD1306 | 128×64, I2C, endereço `0x3C` |
| 1 | Push button | Normalmente aberto |
| 1 | Buzzer passivo 5 V | Magnético, ~42 Ω (um buzzer ativo também serve, só sem melodia) |
| 1 | Transistor NPN | 2N2222 (ou BC547) |
| 1 | Resistor 1 kΩ | Base do transistor |
| 1 | Diodo 1N4148 | Proteção do transistor |
| 2 | Resistores 4,7 kΩ *(opcional)* | Pull-up de SDA/SCL, se o módulo OLED não tiver |
| — | Protoboard, jumpers, cabo USB | — |

## Passo a passo

1. **ESP32 na protoboard**, atravessando o canal central. Ligue o **GND** do ESP32 no trilho azul (−) e o **VIN (5 V)** no trilho vermelho (+).
2. **OLED:** VCC no **3V3**, GND no trilho (−), SDA no **GPIO21**, SCL no **GPIO22**.
3. **Botão:** um terminal no **GPIO4**, o outro no trilho (−). Não precisa de resistor: o firmware usa o pull-up interno.
4. **Transistor 2N2222** (face plana para você, pinos da esquerda para a direita: **E – B – C**): emissor no trilho (−).
5. **Resistor de 1 kΩ** entre o **GPIO25** e a **base** do transistor.
6. **Buzzer:** terminal (+) no trilho (+) 5 V, terminal (−) no **coletor** do transistor.
7. **Diodo 1N4148** em paralelo com o buzzer, invertido: **catodo (faixa) no 5 V**, anodo no coletor.
8. *(Opcional)* R1 4,7 kΩ entre SDA e 3V3; R2 4,7 kΩ entre SCL e 3V3.

> Confira a pinagem do seu transistor: o BC547 tem ordem **C – B – E**, o contrário do 2N2222.

## Tabela de ligações

| ESP32 | Componente |
| --- | --- |
| GPIO4 | Botão (outro terminal no GND) |
| GPIO25 | Resistor 1 kΩ → base do NPN |
| GPIO21 | SDA da OLED |
| GPIO22 | SCL da OLED |
| 3V3 | VCC da OLED (e pull-ups opcionais) |
| VIN (5 V) | (+) do buzzer e catodo do 1N4148 |
| GND | GND da OLED, botão e emissor do NPN |

## Checklist antes de ligar

- [ ] Nenhum fio entre 5 V e 3V3.
- [ ] OLED no **3V3**, não no 5 V.
- [ ] Emissor do transistor no GND, coletor no buzzer.
- [ ] Faixa do diodo virada para o 5 V.
- [ ] `secrets.h` preenchido antes de gravar (veja [05](05-build-e-ambiente.md)).

Depois de gravar, aperte o botão: o buzzer toca, a OLED mostra `Telegram: enviando` e depois `Telegram: OK`, e a mensagem chega no celular.
