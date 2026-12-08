/*
 * Campainha Inteligente com Notificação — ESP32 + Telegram + OLED SSD1306
 * Autor: Felipe Grolla
 *
 *   GPIO4  -> botão da campainha (outro lado no GND, INPUT_PULLUP)
 *   GPIO25 -> resistor 1 kΩ -> base do NPN (2N2222/BC547)
 *             coletor -> buzzer passivo -> 5V (VIN) | emissor -> GND
 *             diodo 1N4148 em antiparalelo com o buzzer (proteção)
 *   GPIO21 -> SDA da OLED          GPIO22 -> SCL da OLED
 *   3V3    -> VCC da OLED          GND    -> GND comum
 *
 * Fluxo de um toque:
 *   botão (debounce 40 ms) -> anti-spam (10 s) -> contador++ -> entra na fila
 *   -> buzzer toca "ding-dong" (não bloqueante) -> SÓ DEPOIS da melodia a fila
 *   envia ao Telegram (HTTPS bloqueia ~1–2 s; se fosse antes, o som travaria).
 *   Wi-Fi fora ou erro HTTP: o toque fica na fila e é reenviado com backoff.
 *
 * Lógica testável (sem Arduino.h, coberta em tests/):
 *   debounce.h · cooldown.h · fila_notificacoes.h · telegram.h · melodia.h
 * Credenciais: copie secrets_example.h para secrets.h e preencha.
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"
#include "telegram_ca.h"
#include "debounce.h"
#include "cooldown.h"
#include "fila_notificacoes.h"
#include "telegram.h"
#include "melodia.h"

#define OLED_LARGURA   128
#define OLED_ALTURA     64
#define OLED_ENDERECO 0x3C

const uint8_t PIN_SDA    = 21;
const uint8_t PIN_SCL    = 22;
const uint8_t PIN_BOTAO  = 4;
const uint8_t PIN_BUZZER = 25;

#define WIFI_RETRY_MS      10000UL
#define FRAME_MS             100UL
#define COOLDOWN_MS        10000UL
#define HTTP_TIMEOUT_MS     5000UL
#define BUZZER_RES_BITS        8
#define BUZZER_DUTY          128   // 50 % de 8 bits: volume máximo do buzzer passivo

Adafruit_SSD1306 display(OLED_LARGURA, OLED_ALTURA, &Wire, -1);
Debounce         botao(40, true);
Cooldown         antiSpam(COOLDOWN_MS);
FilaNotificacoes fila(2000, 60000);
Melodia          campainha(MELODIA_DING_DONG, MELODIA_DING_DONG_TAM);

uint32_t ultimaTentativaWiFi = 0;
uint32_t ultimoFrame         = 0;
uint32_t totalToques         = 0;
uint32_t enviados            = 0;
bool     oledOk              = false;

void desenhar();   // usada em processaFila() antes da definição

enum class StatusEnvio : uint8_t { Nenhum, Enviando, Ok, Falhou };
StatusEnvio statusEnvio = StatusEnvio::Nenhum;
int         ultimoCodigoHttp = 0;

// ---------------------------------------------------------------- Wi-Fi
// Não bloqueante: tenta de novo a cada WIFI_RETRY_MS, nunca trava o loop.
void garantirWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (ultimaTentativaWiFi != 0 && millis() - ultimaTentativaWiFi < WIFI_RETRY_MS) return;
  ultimaTentativaWiFi = millis();
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
}

// ---------------------------------------------------------------- Buzzer
void buzzerTom(uint16_t freq) {
  if (freq == 0) {
    ledcWrite(PIN_BUZZER, 0);
  } else {
    ledcChangeFrequency(PIN_BUZZER, freq, BUZZER_RES_BITS);
    ledcWrite(PIN_BUZZER, BUZZER_DUTY);
  }
}

// ---------------------------------------------------------------- Telegram
// Envia uma mensagem; retorna true só se o Telegram respondeu "ok":true.
// Reaproveitável nos projetos #5, #7 e #12 (mesma assinatura).
bool enviaTelegram(const char* texto) {
  static char url[512];
  if (!montaUrlTelegram(TELEGRAM_TOKEN, TELEGRAM_CHAT_ID, texto, url, sizeof url)) {
    Serial.println(F("[telegram] URL nao coube no buffer"));
    ultimoCodigoHttp = 0;
    return false;
  }

  WiFiClientSecure cliente;
#ifdef TELEGRAM_INSECURE
  cliente.setInsecure();   // sem validar certificado: só como paliativo
#else
  cliente.setCACert(TELEGRAM_ROOT_CA);
#endif
  cliente.setTimeout(HTTP_TIMEOUT_MS / 1000);

  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(cliente, url)) {
    ultimoCodigoHttp = 0;
    return false;
  }
  int codigo = http.GET();
  ultimoCodigoHttp = codigo;
  bool ok = false;
  if (codigo > 0) {
    String corpo = http.getString();
    ok = respostaTelegramOk(codigo, corpo.c_str());
    if (!ok) Serial.printf("[telegram] HTTP %d: %s\n", codigo, corpo.c_str());
  } else {
    Serial.printf("[telegram] erro: %s\n", http.errorToString(codigo).c_str());
  }
  http.end();
  return ok;
}

// Tenta enviar o toque mais antigo da fila (chamado só quando deveTentar()).
void processaFila() {
  const Toque& t = fila.primeiro();
  char msg[200];
  montaMensagem(t.numero, millis() - t.quandoMs, msg, sizeof msg);

  statusEnvio = StatusEnvio::Enviando;
  desenhar();   // mostra "enviando..." antes do bloqueio da requisição

  if (enviaTelegram(msg)) {
    fila.confirmaEnvio();
    enviados++;
    statusEnvio = StatusEnvio::Ok;
    Serial.printf("[telegram] toque #%lu enviado\n", (unsigned long)t.numero);
  } else {
    fila.falhaEnvio(millis());
    statusEnvio = StatusEnvio::Falhou;
  }
}

// ---------------------------------------------------------------- OLED
void desenhar() {
  if (!oledOk) return;
  uint32_t agora = millis();
  display.clearDisplay();
  display.setTextColor(WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  if (WiFi.status() == WL_CONNECTED)
    display.printf("WiFi OK %ddBm", WiFi.RSSI());
  else
    display.print("WiFi: conectando...");

  display.setCursor(0, 14);
  display.print("Toques:");
  display.setTextSize(2);
  display.setCursor(48, 12);
  display.printf("%lu", (unsigned long)totalToques);

  display.setTextSize(1);
  display.setCursor(0, 34);
  if (campainha.tocando())
    display.print(">> DING-DONG <<");
  else if (antiSpam.bloqueado(agora))
    display.printf("Aguarde %lus", (unsigned long)((antiSpam.restanteMs(agora) + 999) / 1000));
  else
    display.print("Pronta");

  display.setCursor(0, 46);
  switch (statusEnvio) {
    case StatusEnvio::Nenhum:   display.print("Telegram: -"); break;
    case StatusEnvio::Enviando: display.print("Telegram: enviando"); break;
    case StatusEnvio::Ok:       display.print("Telegram: OK"); break;
    case StatusEnvio::Falhou:   display.printf("Telegram: falha %d", ultimoCodigoHttp); break;
  }

  display.setCursor(0, 56);
  display.printf("Fila:%u Env:%lu", (unsigned)fila.tamanho(), (unsigned long)enviados);
  display.display();
}

// ---------------------------------------------------------------- setup/loop
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOTAO, INPUT_PULLUP);

  // API LEDC do core 3.x: canal escolhido automaticamente pelo pino.
  ledcAttach(PIN_BUZZER, NOTA_E5, BUZZER_RES_BITS);
  ledcWrite(PIN_BUZZER, 0);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ENDERECO);
  if (!oledOk) Serial.println(F("OLED nao encontrada: campainha segue funcionando sem tela."));
  else { display.clearDisplay(); display.display(); }

  WiFi.mode(WIFI_STA);
  garantirWiFi();
}

void loop() {
  uint32_t agora = millis();
  garantirWiFi();

  botao.atualiza(digitalRead(PIN_BOTAO), agora);
  if (botao.pressionou()) {
    if (antiSpam.tenta(agora)) {
      totalToques++;
      if (!fila.adiciona(totalToques, agora))
        Serial.println(F("[fila] cheia: descartei o toque mais antigo"));
      campainha.inicia(agora);            // som PRIMEIRO
      if (campainha.mudou()) buzzerTom(campainha.frequencia());
      Serial.printf("[campainha] toque #%lu\n", (unsigned long)totalToques);
    } else {
      Serial.printf("[campainha] ignorado (anti-spam, faltam %lu ms)\n",
                    (unsigned long)antiSpam.restanteMs(agora));
    }
  }

  campainha.atualiza(agora);
  if (campainha.mudou()) buzzerTom(campainha.frequencia());

  // Envio só com a melodia terminada: o HTTPS bloqueia o loop por ~1–2 s.
  if (fila.deveTentar(agora, WiFi.status() == WL_CONNECTED, campainha.tocando()))
    processaFila();

  if (millis() - ultimoFrame >= FRAME_MS) {
    ultimoFrame = millis();
    desenhar();
  }
}
