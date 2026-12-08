# 04 — Arquitetura do firmware

## Separação: lógica pura × `.ino`

Toda decisão fica em arquivos `.h/.cpp` em **C++ puro**, sem `#include <Arduino.h>`, com o tempo (`millis()`) entrando como parâmetro. Assim a lógica roda no PC nos testes. O `.ino` só lê pinos, fala com a rede e desenha.

| Arquivo | Responsabilidade |
| --- | --- |
| `debounce.h/.cpp` | Filtra o ruído do botão (janela de 40 ms); `pressionou()` é true só no ciclo da borda. |
| `cooldown.h/.cpp` | Anti-spam: `Cooldown::tenta(agora)` aceita um toque e bloqueia os próximos por 10 s. Toques ignorados não estendem a janela; seguro no overflow do `millis()`. |
| `fila_notificacoes.h/.cpp` | Buffer circular de 8 toques, sem heap. `deveTentar(agora, wifiOk, ocupado)`, `confirmaEnvio()`, `falhaEnvio(agora)`, backoff exponencial. Cheia → descarta o mais antigo. |
| `telegram.h/.cpp` | `urlEncode()` (RFC 3986, byte a byte em UTF-8), `montaUrlTelegram()`, `montaMensagem()` (aviso de atraso ≥ 30 s), `formataDuracao()`, `respostaTelegramOk()`. Tudo em buffers fixos, sem `String`. |
| `melodia.h/.cpp` | Tocador não bloqueante de notas `{freqHz, duracaoMs}` (`PAUSA` = 0 Hz); `MELODIA_DING_DONG` com ~2 s. |
| `telegram_ca.h` | CA raiz que assina `api.telegram.org` (Go Daddy Root CA – G2, válida até 2037). |
| `sketch_smart_doorbell.ino` | Pinos, LEDC, Wi-Fi, `enviaTelegram()`, OLED e o `loop()`. |

## O `loop()`

```cpp
garantirWiFi();                                   // reconexão a cada 10 s, sem bloquear
botao.atualiza(digitalRead(PIN_BOTAO), agora);
if (botao.pressionou() && antiSpam.tenta(agora)) {
  totalToques++;
  fila.adiciona(totalToques, agora);
  campainha.inicia(agora);                        // som PRIMEIRO
}
campainha.atualiza(agora);
if (campainha.mudou()) buzzerTom(campainha.frequencia());
if (fila.deveTentar(agora, WiFi.status() == WL_CONNECTED, campainha.tocando()))
  processaFila();                                 // HTTPS: bloqueia ~1–2 s
desenhar();                                       // a cada 100 ms
```

O buzzer usa a **API LEDC do core 3.x**: `ledcAttach(pino, freq, 8)` no `setup()`, depois `ledcChangeFrequency()` + `ledcWrite(pino, 128)` (50 %) a cada nota e `ledcWrite(pino, 0)` nas pausas. O PWM só é reprogramado quando a nota muda (`mudou()`).

## Fila de reenvio

| Evento | O que acontece |
| --- | --- |
| Toque aceito | Entra no fim da fila com número, instante e 0 tentativas. |
| Envio OK (`HTTP 200` + `"ok":true`) | `confirmaEnvio()` tira o item da fila. |
| Envio falhou | `falhaEnvio(agora)`: tentativas++ e próxima tentativa só depois de 2 s × 2<sup>n−1</sup>, com teto de 60 s. |
| Wi-Fi fora ou buzzer tocando | `deveTentar()` retorna false; nada é enviado. |
| Fila cheia (8) | O toque mais antigo é descartado; o mais recente é o que importa. |

## Telegram por HTTPS

A URL segue a Bot API:

```
https://api.telegram.org/bot<TOKEN>/sendMessage?chat_id=<ID>&text=<texto URL-encoded>
```

`enviaTelegram(texto)` monta a URL num buffer de 512 bytes, abre um `WiFiClientSecure` com `setCACert(TELEGRAM_ROOT_CA)`, faz o `GET` com `HTTPClient` (timeouts de 5 s) e devolve true só com `"ok":true` na resposta. A assinatura é simples de propósito, para ser copiada nos projetos #5, #7 e #12.

### Certificado

A cadeia de `api.telegram.org` foi conferida com `openssl s_client` em dezembro de 2026: servidor → GoDaddy TLS Intermediate CA DV – R1v1 → GoDaddy TLS Root CA – R1 → **Go Daddy Root Certificate Authority – G2**. O firmware confia só nessa raiz. Se o Telegram trocar de CA, atualize `telegram_ca.h`; como paliativo, `#define TELEGRAM_INSECURE` no `secrets.h` usa `setInsecure()`, sem validar o servidor (sujeito a man-in-the-middle).

## Tela OLED

| Linha (y) | Conteúdo |
| --- | --- |
| 0 | `WiFi OK -58dBm` ou `WiFi: conectando...` |
| 12–14 | `Toques:` + contador em fonte 2× |
| 34 | `>> DING-DONG <<`, `Aguarde Ns` (anti-spam) ou `Pronta` |
| 46 | `Telegram: -` / `enviando` / `OK` / `falha <código>` |
| 56 | `Fila:<n> Env:<enviados>` |

Antes de cada envio a tela é redesenhada com `Telegram: enviando`, para não parecer travada durante o handshake. Se a OLED não responder no boot, a campainha continua funcionando sem tela.
