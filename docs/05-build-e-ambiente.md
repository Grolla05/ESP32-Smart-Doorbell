# 05 — Build e ambiente

## Arduino IDE

1. **Placa:** Gerenciador de Placas → `esp32` da Espressif, versão **3.x** (o CI usa **3.1.1**).
2. **Bibliotecas** (Gerenciador de Bibliotecas):

| Biblioteca | Versão testada |
| --- | --- |
| Adafruit GFX Library | 1.11.11 |
| Adafruit SSD1306 | 2.5.13 |
| Adafruit BusIO | 1.16.2 |

`WiFi`, `WiFiClientSecure`, `HTTPClient` e `Wire` já vêm com o core. As versões ficam fixadas em `sketch_smart_doorbell/sketch.yaml`.

3. **Placa e porta:** `Tools → Board → ESP32 Dev Module`, partição padrão, e a porta COM do seu ESP32.

## Bot do Telegram

1. No Telegram, abra o **@BotFather**, envie `/newbot`, escolha nome e usuário, e copie o **token** (formato `123456789:ABC...`).
2. Mande qualquer mensagem para o seu bot.
3. Abra no navegador `https://api.telegram.org/bot<TOKEN>/getUpdates` e copie o número em `"chat":{"id": ...}`. Em grupos o id é negativo (ex.: `-1001234567890`); adicione o bot ao grupo antes.

## `secrets.h`

Copie `sketch_smart_doorbell/secrets_example.h` para `sketch_smart_doorbell/secrets.h` e preencha:

```cpp
#define WIFI_SSID        "sua-rede-2.4GHz"
#define WIFI_SENHA       "sua-senha"
#define TELEGRAM_TOKEN   "123456789:ABC..."
#define TELEGRAM_CHAT_ID "123456789"
// #define TELEGRAM_INSECURE   // só se a CA do Telegram mudar (ver 04)
```

> **Atenção:** o `secrets.h` está no `.gitignore` e nunca deve ser versionado, porque o repositório é público. O token dá controle total sobre o bot; se vazar, revogue no @BotFather (`/revoke`).

## Upload

Abra `sketch_smart_doorbell/sketch_smart_doorbell.ino`, clique em **Upload** (`Ctrl+U`) e abra o Serial Monitor em **115200**. Mensagens úteis:

```
[campainha] toque #1
[telegram] toque #1 enviado
[campainha] ignorado (anti-spam, faltam 7340 ms)
[telegram] erro: connection refused
```

## Linha de comando (igual ao CI)

```bash
cp sketch_smart_doorbell/secrets_example.h sketch_smart_doorbell/secrets.h   # só para compilar
arduino-cli compile --profile ci sketch_smart_doorbell
```

O perfil `ci` do `sketch.yaml` instala o core e as bibliotecas nas versões fixadas.
