#pragma once
// Tocador de melodia NÃO bloqueante em C++ puro (sem Arduino.h).
// A melodia é uma sequência de notas {frequência, duração}; frequência 0 = pausa.
// O firmware chama atualiza(millis()) a cada loop e só reprograma o PWM do
// buzzer quando mudou() for true. Os testes avançam o tempo à mão.
#include <stdint.h>
#include <stddef.h>

struct Nota {
  uint16_t freqHz;     // 0 = silêncio
  uint16_t duracaoMs;
};

// Frequências (Hz) usadas na campainha.
enum : uint16_t { NOTA_G4 = 392, NOTA_C5 = 523, NOTA_D5 = 587, NOTA_E5 = 659, PAUSA = 0 };

// "Ding-dong, ding-dong" clássico (~2 s). Toca ANTES do envio ao Telegram.
extern const Nota MELODIA_DING_DONG[];
extern const size_t MELODIA_DING_DONG_TAM;

class Melodia {
 public:
  Melodia(const Nota* notas, size_t quantidade);

  // Começa do início (reinicia se já estava tocando).
  void inicia(uint32_t agora);
  void para();

  // Avança no tempo e retorna a frequência que deve soar agora (0 = silêncio).
  uint16_t atualiza(uint32_t agora);

  bool     tocando() const { return tocando_; }
  bool     mudou() const { return mudou_; }      // frequência mudou na última atualiza()
  size_t   indice() const { return indice_; }    // nota atual
  uint16_t frequencia() const { return freqAtual_; }
  uint32_t duracaoTotalMs() const;

 private:
  const Nota* notas_;
  size_t   qtd_;
  size_t   indice_ = 0;
  uint32_t inicioNota_ = 0;
  bool     tocando_ = false;
  bool     mudou_ = false;
  uint16_t freqAtual_ = 0;
};
