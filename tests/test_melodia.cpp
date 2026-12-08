#include "unity.h"
#include "melodia.h"

void setUp() {}
void tearDown() {}

static const Nota TRES[] = {{440, 100}, {0, 50}, {880, 200}};

static void test_parada_ate_iniciar() {
  Melodia m(TRES, 3);
  TEST_ASSERT_FALSE(m.tocando());
  TEST_ASSERT_EQUAL_UINT16(0, m.atualiza(1000));
  TEST_ASSERT_FALSE(m.mudou());
}

static void test_sequencia_de_notas_no_tempo() {
  Melodia m(TRES, 3);
  m.inicia(1000);
  TEST_ASSERT_TRUE(m.tocando());
  TEST_ASSERT_TRUE(m.mudou());
  TEST_ASSERT_EQUAL_UINT16(440, m.frequencia());
  TEST_ASSERT_EQUAL_UINT16(440, m.atualiza(1099));
  TEST_ASSERT_FALSE(m.mudou());
  TEST_ASSERT_EQUAL_UINT16(0, m.atualiza(1100));     // pausa
  TEST_ASSERT_TRUE(m.mudou());
  TEST_ASSERT_EQUAL_size_t(1, m.indice());
  TEST_ASSERT_EQUAL_UINT16(880, m.atualiza(1150));
  TEST_ASSERT_EQUAL_UINT16(880, m.atualiza(1349));
  TEST_ASSERT_TRUE(m.tocando());
  TEST_ASSERT_EQUAL_UINT16(0, m.atualiza(1350));     // acabou
  TEST_ASSERT_FALSE(m.tocando());
  TEST_ASSERT_TRUE(m.mudou());
}

static void test_loop_atrasado_pula_notas_sem_acumular_erro() {
  Melodia m(TRES, 3);
  m.inicia(0);
  TEST_ASSERT_EQUAL_UINT16(880, m.atualiza(160));    // pulou 440 e pausa de uma vez
  TEST_ASSERT_EQUAL_size_t(2, m.indice());
  TEST_ASSERT_EQUAL_UINT16(0, m.atualiza(350));      // fim calculado do início, não de 160
  TEST_ASSERT_FALSE(m.tocando());
}

static void test_reinicia_no_meio() {
  Melodia m(TRES, 3);
  m.inicia(0);
  m.atualiza(160);
  m.inicia(500);
  TEST_ASSERT_EQUAL_size_t(0, m.indice());
  TEST_ASSERT_EQUAL_UINT16(440, m.frequencia());
  TEST_ASSERT_EQUAL_UINT16(0, m.atualiza(600));
}

static void test_para_silencia() {
  Melodia m(TRES, 3);
  m.inicia(0);
  m.para();
  TEST_ASSERT_FALSE(m.tocando());
  TEST_ASSERT_TRUE(m.mudou());
  TEST_ASSERT_EQUAL_UINT16(0, m.atualiza(10));
}

static void test_melodia_vazia_nao_toca() {
  Melodia m(nullptr, 0);
  m.inicia(0);
  TEST_ASSERT_FALSE(m.tocando());
  TEST_ASSERT_EQUAL_UINT32(0, m.duracaoTotalMs());
}

static void test_ding_dong_padrao() {
  TEST_ASSERT_EQUAL_size_t(7, MELODIA_DING_DONG_TAM);
  Melodia m(MELODIA_DING_DONG, MELODIA_DING_DONG_TAM);
  TEST_ASSERT_EQUAL_UINT32(2050, m.duracaoTotalMs());
  TEST_ASSERT_EQUAL_UINT16(NOTA_E5, MELODIA_DING_DONG[0].freqHz);  // "ding" agudo
  TEST_ASSERT_EQUAL_UINT16(NOTA_G4, MELODIA_DING_DONG[MELODIA_DING_DONG_TAM - 1].freqHz);
  m.inicia(0);
  TEST_ASSERT_TRUE(m.atualiza(2049) == NOTA_G4);
  TEST_ASSERT_TRUE(m.tocando());
  m.atualiza(2050);
  TEST_ASSERT_FALSE(m.tocando());
  // Ding sempre mais agudo que o dong seguinte
  TEST_ASSERT_TRUE(MELODIA_DING_DONG[0].freqHz > MELODIA_DING_DONG[2].freqHz);
  TEST_ASSERT_TRUE(MELODIA_DING_DONG[4].freqHz > MELODIA_DING_DONG[6].freqHz);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_parada_ate_iniciar);
  RUN_TEST(test_sequencia_de_notas_no_tempo);
  RUN_TEST(test_loop_atrasado_pula_notas_sem_acumular_erro);
  RUN_TEST(test_reinicia_no_meio);
  RUN_TEST(test_para_silencia);
  RUN_TEST(test_melodia_vazia_nao_toca);
  RUN_TEST(test_ding_dong_padrao);
  return UNITY_END();
}
