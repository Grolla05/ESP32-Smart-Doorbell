<div align="center">

# 🔔 Smart Doorbell

**Campainha inteligente com ESP32: toca um "ding-dong" no buzzer e avisa no Telegram, por HTTPS, que tem alguém na porta**

[![Arduino](https://img.shields.io/badge/Arduino-ESP32-00979D?style=for-the-badge&logo=Arduino&logoColor=white)](https://www.arduino.cc/)
[![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)](https://isocpp.org/)
[![Telegram](https://img.shields.io/badge/Telegram-Bot%20API-26A5E4?style=for-the-badge&logo=telegram&logoColor=white)](https://core.telegram.org/bots/api)
[![CI](https://github.com/Grolla05/ESP32-Smart-Doorbell/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Smart-Doorbell/actions/workflows/ci.yml)
[![MIT License](https://img.shields.io/badge/License-MIT-green.svg?style=for-the-badge)](LICENSE)

</div>

---

> **Status:** 🟡 software pronto. Firmware, esquemático e **41 testes automatizados** da lógica estão prontos, e o CI compila o firmware para ESP32 a cada push. **Falta só** montar o circuito com base no esquemático LTspice e testar na placa. Os pontos a conferir estão em [Limitações](#️-segurança-e-limitações).

## 📋 Descrição

O **Smart Doorbell** transforma um botão comum em uma campainha conectada. Quando alguém aperta o botão, o ESP32 toca uma melodia de campainha num buzzer passivo e, logo em seguida, manda uma mensagem pelo **bot do Telegram** para o seu celular: *"🔔 Campainha! Tem alguém na porta (toque #3)."*. Uma tela OLED mostra o estado do Wi-Fi, o contador de toques e o resultado do último envio.

A notificação sai por **HTTPS** (`WiFiClientSecure` + `HTTPClient`) com o certificado do servidor **validado** por uma CA raiz embutida no firmware. Se o Wi-Fi cair, o toque não se perde: ele entra numa **fila** e é reenviado quando a rede voltar, com aviso de que chegou atrasado.

Este é o projeto #3 da trilha de projetos ESP32: o primeiro a usar o ESP32 como **cliente HTTPS de saída**. A função `enviaTelegram()` será reaproveitada nos projetos de alarme, controle de acesso e teclado touch.

---

## ⚙️ Componentes Utilizados

| Quantidade | Componente | Especificação |
|:---:|---|---|
| 1x | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| 1x | Display OLED SSD1306 | 128×64, I2C (GPIO21 = SDA, GPIO22 = SCL), endereço `0x3C` |
| 1x | Push button | Botão da campainha (GPIO4) |
| 1x | Buzzer passivo 5 V | Magnético, ~42 Ω (um buzzer ativo também funciona, só sem melodia) |
| 1x | Transistor NPN | 2N2222 ou BC547 |
| 1x | Resistor 1 kΩ | Base do transistor |
| 1x | Diodo 1N4148 | Proteção contra o pico indutivo do buzzer |
| 2x | Resistores 4,7 kΩ *(opcional)* | Pull-up de SDA/SCL (muitos módulos já trazem) |
| — | Jumpers, protoboard, cabo USB, fonte 5 V | — |

---

## 🔌 Pinagem

```
ESP32 DevKit
├── GPIO4  ← botão                 [INPUT_PULLUP, outro terminal em GND]
├── GPIO25 → 1 kΩ → base do NPN    [PWM LEDC do buzzer]
├── GPIO21 ↔ SDA da OLED
├── GPIO22 → SCL da OLED
├── 3V3    → VCC da OLED
├── VIN 5V → (+) do buzzer e catodo do 1N4148
├── GND    → GND comum (OLED, botão, emissor do NPN)
└── USB    → alimentação 5 V

NPN 2N2222:  coletor ← (−) do buzzer e anodo do 1N4148 · emissor → GND
```

O GPIO25 não é pino de strapping, então não interfere no boot. Ele pertence ao ADC2, mas aqui é usado só como saída PWM, que funciona normalmente com o Wi-Fi ligado (a restrição do ADC2 vale apenas para leitura analógica).

---

## 🖼️ Esquemático

O arquivo `Esquemático/smart_doorbell.asc` abre no **LTspice** e traz o esquema dividido em módulos (alimentação e botão, ESP32, OLED e driver do buzzer), ligados por rótulos de rede (`BTN`, `BUZ`, `BASE`, `COL`, `SDA`, `SCL`, `V33`: mesmo nome = mesmo fio), com uma legenda "COMO MONTAR" na própria folha. O ESP32, a OLED e o botão são símbolos próprios (`.asy`) e a simulação usa modelos simplificados (`modelos_simulacao.lib`); **mantenha todos esses arquivos na mesma pasta** `Esquemático/`.

A simulação transitória (`.tran 6m`) gera no GPIO25 uma onda quadrada de 659 Hz (a nota "ding") e mostra o NPN chaveando a bobina do buzzer e o diodo grampeando o pico de tensão no coletor quando o transistor corta. A bobina é modelada por R4 (42 Ω) + L1 (2 mH).

Coloque as fotos e capturas do projeto em `circuit_images/` (por exemplo `image_simulador.png` e `Circuito_real.jpg`).

---

## 💻 Como Funciona

### Fluxo de um toque

```
botão ──debounce 40 ms──► anti-spam 10 s ──► contador++ ──► fila
                                                  │
                                    buzzer "ding-dong" (~2 s, sem bloquear)
                                                  │
                         melodia acabou + Wi-Fi OK + backoff vencido?
                                                  │
                       GET https://api.telegram.org/bot<TOKEN>/sendMessage
                                                  │
                       "ok":true → sai da fila   |   falhou → tenta de novo (2 s, 4 s, 8 s... até 60 s)
```

### Buzzer antes do envio

Uma requisição HTTPS trava o `loop()` por 1 a 2 s (handshake TLS). Se o envio viesse primeiro, quem está na porta ficaria esperando o som. Por isso a melodia começa **no mesmo ciclo** em que o botão é aceito, e a fila só envia quando `campainha.tocando()` fica falso:

```cpp
if (fila.deveTentar(agora, WiFi.status() == WL_CONNECTED, campainha.tocando()))
  processaFila();
```

A melodia é tocada por `Melodia` (em `melodia.cpp`), um tocador **não bloqueante**: cada nota é um par `{frequência, duração}` e o `.ino` só reprograma o PWM (`ledcChangeFrequency`/`ledcWrite`, API LEDC do core 3.x) quando a nota muda.

### Anti-spam

Depois de um toque aceito, a classe `Cooldown` ignora novos toques por 10 s (a OLED mostra "Aguarde Ns"). Toques ignorados não estendem a janela e a conta usa aritmética sem sinal, então continua certa quando o `millis()` estoura (~49 dias).

### Fila de reenvio

`FilaNotificacoes` é um buffer circular de 8 posições, sem alocação dinâmica. Cada item guarda o número do toque, o instante em que aconteceu e quantas tentativas falharam. Se a fila encher, o toque **mais antigo** é descartado. Quando um toque espera mais de 30 s, a mensagem ganha um aviso: *"⚠️ Aviso atrasado: tocou há 5 min (Wi-Fi estava fora)."*.

### Mensagem e URL

`montaMensagem()`, `urlEncode()` e `montaUrlTelegram()` (em `telegram.cpp`) montam a URL em buffers fixos, sem `String`. O texto é codificado byte a byte (RFC 3986), então emoji e acentos viram `%F0%9F%94%94`, `%C3%A9` etc. A resposta só conta como sucesso com HTTP 200 **e** `"ok":true` no JSON (`respostaTelegramOk()`).

### Certificado TLS

O firmware valida o certificado de `api.telegram.org` com a raiz **Go Daddy Root Certificate Authority – G2** (válida até 2037), embutida em `telegram_ca.h`. A cadeia foi conferida com `openssl s_client` em dezembro de 2026. Se um dia o Telegram trocar de CA, atualize esse arquivo; como paliativo, `#define TELEGRAM_INSECURE` no `secrets.h` desliga a validação (`setInsecure()`), o que deixa a conexão sujeita a ataque man-in-the-middle.

---

## 🧪 Testes e CI

Toda a lógica de decisão está fora do `.ino`, em C++ puro e sem `Arduino.h`, com o tempo entrando como parâmetro. Assim ela roda no PC, sem placa, com o framework **Unity** vendorizado em `tests/vendor/`:

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

| Arquivo | Testes | O que cobre |
|---|:---:|---|
| `tests/test_debounce.cpp` | 5 | Ruído curto ignorado, borda única ao apertar, soltar não conta, overflow do `millis()` |
| `tests/test_cooldown.cpp` | 6 | Primeiro toque sempre aceito, janela de 10 s exata, spam não estende a janela, contagem regressiva, overflow |
| `tests/test_fila_notificacoes.cpp` | 9 | FIFO, fila cheia descarta o mais antigo, sem Wi-Fi/buzzer tocando não envia, backoff exponencial com teto, buffer circular dando a volta |
| `tests/test_melodia.cpp` | 7 | Sequência de notas no tempo, pausas, loop atrasado pulando notas sem acumular erro, reinício, melodia "ding-dong" padrão |
| `tests/test_telegram.cpp` | 14 | URL-encode (reservados, UTF-8, estouro de buffer), URL completa, mensagem normal e atrasada, formatação de duração, resposta `ok` e erros |

O **GitHub Actions** (`.github/workflows/ci.yml`) roda a suíte e compila o firmware com `arduino-cli compile --profile ci` (core ESP32 3.1.1 e bibliotecas com versão fixa em `sketch_smart_doorbell/sketch.yaml`) em todo push e pull request.

---

## 🗂️ Estrutura dos Arquivos

```
smart_doorbell/
├── README.md                          # Esta documentação
├── LICENSE                            # MIT
├── post_linkedin.txt                  # Rascunho de post
├── .gitignore                         # Ignora secrets.h e artefatos
├── .github/
│   ├── workflows/ci.yml               # Testes + compilação do firmware
│   └── PULL_REQUEST_TEMPLATE.md
├── Esquemático/
│   ├── smart_doorbell.asc             # Esquema (LTspice)
│   ├── ESP32_BELL.asy, OLED_I2C.asy   # Símbolos do ESP32 e da OLED
│   ├── BTN.asy                        # Símbolo do botão
│   └── modelos_simulacao.lib          # Modelos simplificados p/ simulação
├── sketch_smart_doorbell/
│   ├── sketch_smart_doorbell.ino      # Firmware (hardware, rede e desenho)
│   ├── debounce.h / .cpp              # Debounce do botão (C++ puro)
│   ├── cooldown.h / .cpp              # Anti-spam de 10 s (C++ puro)
│   ├── fila_notificacoes.h / .cpp     # Fila de reenvio com backoff (C++ puro)
│   ├── telegram.h / .cpp              # URL-encode, URL e mensagem (C++ puro)
│   ├── melodia.h / .cpp               # Tocador de melodia não bloqueante (C++ puro)
│   ├── telegram_ca.h                  # CA raiz do api.telegram.org
│   ├── sketch.yaml                    # Core e bibliotecas fixados (CI)
│   ├── secrets_example.h              # Modelo das credenciais (versionado)
│   └── secrets.h                      # Suas credenciais (NÃO versionado)
├── tests/
│   ├── test_*.cpp                     # 41 testes Unity
│   ├── vendor/unity/                  # Unity (single-file)
│   └── Makefile
└── circuit_images/                    # Fotos e capturas da montagem
```

---

## 🚀 Como Usar

1. **Crie o bot:** no Telegram, fale com o **@BotFather**, envie `/newbot` e copie o token.
2. **Descubra o `chat_id`:** mande qualquer mensagem para o seu bot e abra `https://api.telegram.org/bot<TOKEN>/getUpdates`; o número está em `"chat":{"id": ...}` (em grupos ele é negativo).
3. **Instale o suporte ao ESP32** na Arduino IDE (Gerenciador de Placas → `esp32` da Espressif, 3.x).
4. **Instale as bibliotecas** pelo Gerenciador de Bibliotecas: `Adafruit GFX Library`, `Adafruit SSD1306` e `Adafruit BusIO`. `WiFiClientSecure` e `HTTPClient` já vêm com o core. As versões testadas estão em `sketch_smart_doorbell/sketch.yaml`.
5. **Monte o circuito** conforme a pinagem e o esquemático.
6. **Preencha as credenciais:** copie `sketch_smart_doorbell/secrets_example.h` para `secrets.h` (mesma pasta) e informe Wi-Fi 2,4 GHz, token e `chat_id`. Esse arquivo está no `.gitignore`; **nunca** suba-o para o GitHub.
7. **Abra o sketch** `sketch_smart_doorbell/sketch_smart_doorbell.ino`, selecione `Tools → Board → ESP32 Dev Module` e a porta COM.
8. **Faça upload** (`Ctrl+U`) e abra o Serial Monitor em 115200.
9. **Teste:** aperte o botão. O buzzer toca, a OLED mostra "Telegram: enviando" e depois "OK", e a mensagem chega no celular. Desligue o roteador, aperte de novo e religue: a mensagem chega com o aviso de atraso.

---

## ⚠️ Segurança e Limitações

* **Credenciais:** o token do bot dá controle total sobre ele. Fica só em `secrets.h`; o repositório é público. Se vazar, gere outro no @BotFather (`/revoke`).
* **Bloqueio durante o envio:** enquanto a requisição HTTPS acontece (até 5 s de timeout), o botão não é lido. Um toque nesse intervalo se perde, mas ele cairia na janela do anti-spam de qualquer forma.
* **Hora do toque:** não há relógio (NTP); o aviso de atraso usa o tempo relativo desde o toque.
* **Fila na RAM:** se o ESP32 reiniciar com toques na fila, eles se perdem.
* **CA do Telegram:** se o Telegram mudar a cadeia de certificados, o envio passa a falhar com erro de TLS (veja o Serial). Atualize `telegram_ca.h`.
* **Corrente do buzzer:** com 42 Ω a 5 V a bobina puxa ~120 mA, dentro do limite do 2N2222 (600 mA) e do BC547 (100 mA contínuo, no limite). Para buzzers de menor resistência, prefira o 2N2222.
* **Wi-Fi:** o ESP32 só conecta em 2,4 GHz.

---

## 🔧 Personalização

* **Anti-spam:** `COOLDOWN_MS` (no `.ino`).
* **Melodia:** edite `MELODIA_DING_DONG` em `melodia.cpp` (pares `{frequência, duração}`; `PAUSA` = silêncio).
* **Texto da mensagem e limite do aviso de atraso:** `montaMensagem()` e `ATRASO_AVISO_MS` em `telegram.h`.
* **Backoff do reenvio:** `FilaNotificacoes fila(2000, 60000)` (base e teto em ms).
* **Volume:** `BUZZER_DUTY` (50 % = mais alto).
* **Endereço da OLED:** `OLED_ENDERECO` (`0x3C` ou `0x3D`).
* **Pinos:** `PIN_BOTAO`, `PIN_BUZZER`, `PIN_SDA`, `PIN_SCL`.
* Depois de mexer na lógica, rode `make -C tests`.
* **Próximos passos:** foto com ESP32-CAM anexada à mensagem, hora real via NTP e fila persistida na flash (`Preferences`).

*Desenvolvido por Felipe Grolla*
