#pragma once
// Copie para secrets.h (ignorado pelo Git) e preencha. NUNCA versione secrets.h.
#define WIFI_SSID  "sua-rede-2.4GHz"
#define WIFI_SENHA "sua-senha"

// Bot do Telegram: crie com o @BotFather (comando /newbot) e copie o token.
// chat_id: mande uma mensagem ao bot e abra
//   https://api.telegram.org/bot<TOKEN>/getUpdates  -> "chat":{"id": ... }
// (para grupos o id é negativo, ex.: -1001234567890).
#define TELEGRAM_TOKEN   "000000000:SEU_TOKEN_AQUI"
#define TELEGRAM_CHAT_ID "000000000"

// TLS: por padrão o certificado do servidor é validado com a raiz embutida em
// telegram_ca.h (Go Daddy G2). Só descomente se o Telegram trocar de CA e você
// precisar de um paliativo — sem validação, a conexão fica sujeita a MITM.
// #define TELEGRAM_INSECURE
