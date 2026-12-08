#pragma once
// Montagem da requisição do bot do Telegram em C++ puro (sem Arduino.h).
// Tudo escreve em buffers fixos fornecidos pelo chamador (sem String/heap) e
// retorna false se o resultado não couber; nesse caso `out` fica vazio ("").
#include <stdint.h>
#include <stddef.h>

// Percent-encoding (RFC 3986): mantém A-Z a-z 0-9 - _ . ~ e codifica o resto
// byte a byte em %XX maiúsculo (UTF-8 de emoji/acentos vira vários %XX).
bool urlEncode(const char* in, char* out, size_t cap);

// https://api.telegram.org/bot<token>/sendMessage?chat_id=<id>&text=<texto codificado>
bool montaUrlTelegram(const char* token, const char* chatId, const char* texto,
                      char* out, size_t cap);

// Texto da notificação. `atrasoMs` = quanto tempo o toque esperou na fila;
// a partir de 30 s acrescenta um aviso de envio atrasado.
bool montaMensagem(uint32_t numeroToque, uint32_t atrasoMs, char* out, size_t cap);

// Formata uma duração em texto curto: "45 s", "3 min", "2 h 05 min".
bool formataDuracao(uint32_t ms, char* out, size_t cap);

// true se o HTTP respondeu 200 e o corpo JSON traz "ok":true.
bool respostaTelegramOk(int codigoHttp, const char* corpo);

// Atraso a partir do qual a mensagem avisa que foi reenviada.
static const uint32_t ATRASO_AVISO_MS = 30000;
