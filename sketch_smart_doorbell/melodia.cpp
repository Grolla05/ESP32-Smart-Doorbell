#include "melodia.h"

const Nota MELODIA_DING_DONG[] = {
    {NOTA_E5, 300}, {PAUSA, 50}, {NOTA_C5, 500}, {PAUSA, 150},
    {NOTA_D5, 300}, {PAUSA, 50}, {NOTA_G4, 700},
};
const size_t MELODIA_DING_DONG_TAM = sizeof(MELODIA_DING_DONG) / sizeof(MELODIA_DING_DONG[0]);

Melodia::Melodia(const Nota* notas, size_t quantidade) : notas_(notas), qtd_(quantidade) {}

uint32_t Melodia::duracaoTotalMs() const {
  uint32_t total = 0;
  for (size_t i = 0; i < qtd_; i++) total += notas_[i].duracaoMs;
  return total;
}

void Melodia::inicia(uint32_t agora) {
  mudou_ = false;
  if (!notas_ || qtd_ == 0) {
    para();
    return;
  }
  indice_ = 0;
  inicioNota_ = agora;
  tocando_ = true;
  uint16_t f = notas_[0].freqHz;
  mudou_ = (f != freqAtual_);
  freqAtual_ = f;
}

void Melodia::para() {
  mudou_ = (freqAtual_ != 0);
  tocando_ = false;
  freqAtual_ = 0;
  indice_ = 0;
}

uint16_t Melodia::atualiza(uint32_t agora) {
  mudou_ = false;
  if (!tocando_) return 0;
  uint16_t antes = freqAtual_;
  // Pode pular várias notas se o loop atrasou (ex.: travou numa requisição).
  while (tocando_ && (uint32_t)(agora - inicioNota_) >= notas_[indice_].duracaoMs) {
    inicioNota_ += notas_[indice_].duracaoMs;
    indice_++;
    if (indice_ >= qtd_) {
      tocando_ = false;
      indice_ = 0;
      freqAtual_ = 0;
    } else {
      freqAtual_ = notas_[indice_].freqHz;
    }
  }
  mudou_ = (freqAtual_ != antes);
  return freqAtual_;
}
