#include "cooldown.h"

Cooldown::Cooldown(uint32_t janelaMs) : janela_(janelaMs) {}

bool Cooldown::bloqueado(uint32_t agora) const {
  return jaAceitou_ && (uint32_t)(agora - ultimoAceito_) < janela_;
}

uint32_t Cooldown::restanteMs(uint32_t agora) const {
  if (!bloqueado(agora)) return 0;
  return janela_ - (uint32_t)(agora - ultimoAceito_);
}

bool Cooldown::tenta(uint32_t agora) {
  if (bloqueado(agora)) {
    ignorados_++;
    return false;
  }
  ultimoAceito_ = agora;
  jaAceitou_ = true;
  return true;
}
