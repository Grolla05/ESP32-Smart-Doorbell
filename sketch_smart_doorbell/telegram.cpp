#include "telegram.h"
#include <stdio.h>
#include <string.h>

static bool naoReservado(unsigned char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
         c == '-' || c == '_' || c == '.' || c == '~';
}

static bool falha(char* out, size_t cap) {
  if (out && cap) out[0] = '\0';
  return false;
}

bool urlEncode(const char* in, char* out, size_t cap) {
  static const char DIGITOS_HEX[] = "0123456789ABCDEF";
  if (!out || cap == 0) return false;
  if (!in) in = "";
  size_t n = 0;
  for (const unsigned char* p = (const unsigned char*)in; *p; p++) {
    if (naoReservado(*p)) {
      if (n + 1 >= cap) return falha(out, cap);
      out[n++] = (char)*p;
    } else {
      if (n + 3 >= cap) return falha(out, cap);
      out[n++] = '%';
      out[n++] = DIGITOS_HEX[*p >> 4];
      out[n++] = DIGITOS_HEX[*p & 0x0F];
    }
  }
  out[n] = '\0';
  return true;
}

// Acrescenta `s` em out[*n...], respeitando a capacidade.
static bool anexa(char* out, size_t cap, size_t* n, const char* s) {
  size_t len = strlen(s);
  if (*n + len >= cap) return false;
  memcpy(out + *n, s, len);
  *n += len;
  out[*n] = '\0';
  return true;
}

bool montaUrlTelegram(const char* token, const char* chatId, const char* texto,
                      char* out, size_t cap) {
  if (!out || cap == 0) return false;
  if (!token || !*token || !chatId || !*chatId) return falha(out, cap);
  out[0] = '\0';
  size_t n = 0;
  if (!anexa(out, cap, &n, "https://api.telegram.org/bot") ||
      !anexa(out, cap, &n, token) ||
      !anexa(out, cap, &n, "/sendMessage?chat_id="))
    return falha(out, cap);
  if (!urlEncode(chatId, out + n, cap - n)) return falha(out, cap);
  n += strlen(out + n);
  if (!anexa(out, cap, &n, "&text=")) return falha(out, cap);
  if (!urlEncode(texto, out + n, cap - n)) return falha(out, cap);
  return true;
}

bool formataDuracao(uint32_t ms, char* out, size_t cap) {
  if (!out || cap == 0) return false;
  uint32_t s = ms / 1000;
  int r;
  if (s < 60)
    r = snprintf(out, cap, "%lu s", (unsigned long)s);
  else if (s < 3600)
    r = snprintf(out, cap, "%lu min", (unsigned long)(s / 60));
  else
    r = snprintf(out, cap, "%lu h %02lu min", (unsigned long)(s / 3600),
                 (unsigned long)((s % 3600) / 60));
  if (r < 0 || (size_t)r >= cap) return falha(out, cap);
  return true;
}

bool montaMensagem(uint32_t numeroToque, uint32_t atrasoMs, char* out, size_t cap) {
  if (!out || cap == 0) return false;
  int r;
  if (atrasoMs < ATRASO_AVISO_MS) {
    r = snprintf(out, cap, "\xF0\x9F\x94\x94 Campainha! Tem alguém na porta (toque #%lu).",
                 (unsigned long)numeroToque);
  } else {
    char dur[24];
    if (!formataDuracao(atrasoMs, dur, sizeof dur)) return falha(out, cap);
    r = snprintf(out, cap,
                 "\xF0\x9F\x94\x94 Campainha! Tem alguém na porta (toque #%lu).\n"
                 "\xE2\x9A\xA0\xEF\xB8\x8F Aviso atrasado: tocou há %s (Wi-Fi estava fora).",
                 (unsigned long)numeroToque, dur);
  }
  if (r < 0 || (size_t)r >= cap) return falha(out, cap);
  return true;
}

bool respostaTelegramOk(int codigoHttp, const char* corpo) {
  if (codigoHttp != 200 || !corpo) return false;
  // A API responde JSON compacto: {"ok":true,"result":{...}}. Aceita espaço após ':'.
  const char* p = strstr(corpo, "\"ok\"");
  if (!p) return false;
  p += 4;
  while (*p == ' ') p++;
  if (*p != ':') return false;
  p++;
  while (*p == ' ') p++;
  return strncmp(p, "true", 4) == 0;
}
