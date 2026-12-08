#pragma once
// Anti-spam da campainha em C++ puro (sem Arduino.h): testável no host.
// Depois de um toque aceito, novos toques são ignorados durante `janelaMs`.
// Robusto ao overflow de millis() (aritmética sem sinal).
#include <stdint.h>

class Cooldown {
 public:
  explicit Cooldown(uint32_t janelaMs = 10000);

  // Pedido de toque no instante `agora`. Retorna true se aceito (e reinicia a janela).
  bool tenta(uint32_t agora);

  // true enquanto a janela de bloqueio ainda está correndo.
  bool bloqueado(uint32_t agora) const;

  // Milissegundos que faltam para liberar (0 se livre).
  uint32_t restanteMs(uint32_t agora) const;

  // Quantos toques foram descartados pelo anti-spam desde o início.
  uint32_t ignorados() const { return ignorados_; }

 private:
  uint32_t janela_;
  uint32_t ultimoAceito_ = 0;
  bool     jaAceitou_ = false;
  uint32_t ignorados_ = 0;
};
