#pragma once
// Fila de notificações pendentes (buffer circular fixo, sem heap) em C++ puro.
// Cada toque aceito vira um item; o item só sai da fila quando o Telegram
// confirmar o envio. Se o Wi-Fi cair ou a requisição falhar, o item fica e é
// reenviado com backoff exponencial. Fila cheia descarta o toque MAIS ANTIGO
// (o mais recente é o que importa para quem está na porta).
#include <stdint.h>
#include <stddef.h>

struct Toque {
  uint32_t numero;       // contador global do toque (#1, #2, ...)
  uint32_t quandoMs;     // millis() do toque, para calcular o atraso no reenvio
  uint8_t  tentativas;   // envios que já falharam
};

class FilaNotificacoes {
 public:
  static const size_t CAPACIDADE = 8;

  // Backoff entre tentativas: base * 2^(tentativas-1), limitado em maxMs.
  explicit FilaNotificacoes(uint32_t backoffBaseMs = 2000, uint32_t backoffMaxMs = 60000);

  // Enfileira um toque. Retorna false se precisou descartar o mais antigo.
  bool adiciona(uint32_t numero, uint32_t agora);

  bool   vazia() const { return tamanho_ == 0; }
  size_t tamanho() const { return tamanho_; }
  uint32_t descartados() const { return descartados_; }

  // Item mais antigo (só válido se !vazia()).
  const Toque& primeiro() const { return itens_[inicio_]; }

  // Decide se o loop deve tentar enviar agora: há item, rede pronta,
  // nada ocupando (ex.: buzzer tocando) e o backoff já passou.
  bool deveTentar(uint32_t agora, bool wifiOk, bool ocupado) const;

  // Resultado do envio do primeiro item.
  void confirmaEnvio();               // sucesso: remove da fila
  void falhaEnvio(uint32_t agora);    // falha: mantém e agenda nova tentativa

  // Espera calculada para um item com `tentativas` falhas.
  uint32_t esperaPara(uint8_t tentativas) const;

 private:
  Toque    itens_[CAPACIDADE];
  size_t   inicio_ = 0;
  size_t   tamanho_ = 0;
  uint32_t descartados_ = 0;
  uint32_t base_;
  uint32_t max_;
  uint32_t ultimaFalha_ = 0;
};
