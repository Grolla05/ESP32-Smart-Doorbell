#include "fila_notificacoes.h"

FilaNotificacoes::FilaNotificacoes(uint32_t backoffBaseMs, uint32_t backoffMaxMs)
    : base_(backoffBaseMs), max_(backoffMaxMs) {}

bool FilaNotificacoes::adiciona(uint32_t numero, uint32_t agora) {
  bool semPerda = true;
  if (tamanho_ == CAPACIDADE) {
    inicio_ = (inicio_ + 1) % CAPACIDADE;
    tamanho_--;
    descartados_++;
    semPerda = false;
  }
  size_t fim = (inicio_ + tamanho_) % CAPACIDADE;
  itens_[fim] = Toque{numero, agora, 0};
  tamanho_++;
  return semPerda;
}

uint32_t FilaNotificacoes::esperaPara(uint8_t tentativas) const {
  if (tentativas == 0) return 0;
  uint32_t espera = base_;
  for (uint8_t i = 1; i < tentativas; i++) {
    if (espera >= max_ / 2) return max_;
    espera *= 2;
  }
  return espera < max_ ? espera : max_;
}

bool FilaNotificacoes::deveTentar(uint32_t agora, bool wifiOk, bool ocupado) const {
  if (vazia() || !wifiOk || ocupado) return false;
  uint8_t t = primeiro().tentativas;
  if (t == 0) return true;
  return (uint32_t)(agora - ultimaFalha_) >= esperaPara(t);
}

void FilaNotificacoes::confirmaEnvio() {
  if (vazia()) return;
  inicio_ = (inicio_ + 1) % CAPACIDADE;
  tamanho_--;
}

void FilaNotificacoes::falhaEnvio(uint32_t agora) {
  if (vazia()) return;
  Toque& t = itens_[inicio_];
  if (t.tentativas < 255) t.tentativas++;
  ultimaFalha_ = agora;
}
