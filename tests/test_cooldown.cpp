#include "unity.h"
#include "cooldown.h"

void setUp() {}
void tearDown() {}

static void test_primeiro_toque_sempre_aceito() {
  Cooldown c(10000);
  TEST_ASSERT_FALSE(c.bloqueado(0));
  TEST_ASSERT_TRUE(c.tenta(0));   // mesmo em t=0 (boot)
}

static void test_toques_dentro_da_janela_sao_ignorados() {
  Cooldown c(10000);
  TEST_ASSERT_TRUE(c.tenta(1000));
  TEST_ASSERT_FALSE(c.tenta(1500));
  TEST_ASSERT_FALSE(c.tenta(10999));
  TEST_ASSERT_EQUAL_UINT32(2, c.ignorados());
}

static void test_libera_exatamente_apos_janela() {
  Cooldown c(10000);
  c.tenta(1000);
  TEST_ASSERT_TRUE(c.bloqueado(10999));
  TEST_ASSERT_FALSE(c.bloqueado(11000));
  TEST_ASSERT_TRUE(c.tenta(11000));
}

static void test_toque_ignorado_nao_estende_janela() {
  Cooldown c(10000);
  c.tenta(0);
  c.tenta(9000);                  // spam no fim da janela
  TEST_ASSERT_TRUE(c.tenta(10000));
}

static void test_restante_conta_regressiva() {
  Cooldown c(10000);
  TEST_ASSERT_EQUAL_UINT32(0, c.restanteMs(0));
  c.tenta(500);
  TEST_ASSERT_EQUAL_UINT32(10000, c.restanteMs(500));
  TEST_ASSERT_EQUAL_UINT32(4000, c.restanteMs(6500));
  TEST_ASSERT_EQUAL_UINT32(0, c.restanteMs(10500));
}

static void test_overflow_de_millis() {
  Cooldown c(10000);
  TEST_ASSERT_TRUE(c.tenta(0xFFFFF000u));        // ~4 s antes do estouro
  TEST_ASSERT_FALSE(c.tenta(0x00000100u));       // ~4,3 s depois: ainda bloqueado
  TEST_ASSERT_TRUE(c.tenta(0xFFFFF000u + 10000u)); // passa pelo zero e libera
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_primeiro_toque_sempre_aceito);
  RUN_TEST(test_toques_dentro_da_janela_sao_ignorados);
  RUN_TEST(test_libera_exatamente_apos_janela);
  RUN_TEST(test_toque_ignorado_nao_estende_janela);
  RUN_TEST(test_restante_conta_regressiva);
  RUN_TEST(test_overflow_de_millis);
  return UNITY_END();
}
