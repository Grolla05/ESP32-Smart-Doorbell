#include "unity.h"
#include "fila_notificacoes.h"

void setUp() {}
void tearDown() {}

static void test_comeca_vazia_e_nao_tenta() {
  FilaNotificacoes f;
  TEST_ASSERT_TRUE(f.vazia());
  TEST_ASSERT_FALSE(f.deveTentar(0, true, false));
}

static void test_fifo_preserva_ordem() {
  FilaNotificacoes f;
  f.adiciona(1, 100);
  f.adiciona(2, 200);
  f.adiciona(3, 300);
  TEST_ASSERT_EQUAL_UINT32(1, f.primeiro().numero);
  f.confirmaEnvio();
  TEST_ASSERT_EQUAL_UINT32(2, f.primeiro().numero);
  TEST_ASSERT_EQUAL_UINT32(200, f.primeiro().quandoMs);
  f.confirmaEnvio();
  f.confirmaEnvio();
  TEST_ASSERT_TRUE(f.vazia());
  f.confirmaEnvio();  // confirmar com fila vazia não quebra
  TEST_ASSERT_EQUAL_size_t(0, f.tamanho());
}

static void test_sem_wifi_ou_ocupado_nao_tenta() {
  FilaNotificacoes f;
  f.adiciona(1, 0);
  TEST_ASSERT_FALSE(f.deveTentar(10, false, false));  // Wi-Fi caído
  TEST_ASSERT_FALSE(f.deveTentar(10, true, true));    // buzzer ainda tocando
  TEST_ASSERT_TRUE(f.deveTentar(10, true, false));
}

static void test_cheia_descarta_mais_antigo() {
  FilaNotificacoes f;
  for (uint32_t i = 1; i <= FilaNotificacoes::CAPACIDADE; i++)
    TEST_ASSERT_TRUE(f.adiciona(i, i * 10));
  TEST_ASSERT_FALSE(f.adiciona(99, 1000));
  TEST_ASSERT_EQUAL_size_t(FilaNotificacoes::CAPACIDADE, f.tamanho());
  TEST_ASSERT_EQUAL_UINT32(1, f.descartados());
  TEST_ASSERT_EQUAL_UINT32(2, f.primeiro().numero);
  // o último a sair é o mais recente
  for (size_t i = 1; i < FilaNotificacoes::CAPACIDADE; i++) f.confirmaEnvio();
  TEST_ASSERT_EQUAL_UINT32(99, f.primeiro().numero);
}

static void test_backoff_exponencial_com_teto() {
  FilaNotificacoes f(2000, 60000);
  TEST_ASSERT_EQUAL_UINT32(0, f.esperaPara(0));
  TEST_ASSERT_EQUAL_UINT32(2000, f.esperaPara(1));
  TEST_ASSERT_EQUAL_UINT32(4000, f.esperaPara(2));
  TEST_ASSERT_EQUAL_UINT32(8000, f.esperaPara(3));
  TEST_ASSERT_EQUAL_UINT32(32000, f.esperaPara(5));
  TEST_ASSERT_EQUAL_UINT32(60000, f.esperaPara(6));
  TEST_ASSERT_EQUAL_UINT32(60000, f.esperaPara(255));
}

static void test_falha_mantem_item_e_respeita_backoff() {
  FilaNotificacoes f(2000, 60000);
  f.adiciona(7, 0);
  f.falhaEnvio(1000);
  TEST_ASSERT_EQUAL_size_t(1, f.tamanho());
  TEST_ASSERT_EQUAL_UINT8(1, f.primeiro().tentativas);
  TEST_ASSERT_FALSE(f.deveTentar(2999, true, false));
  TEST_ASSERT_TRUE(f.deveTentar(3000, true, false));
  f.falhaEnvio(3000);
  TEST_ASSERT_FALSE(f.deveTentar(6999, true, false));
  TEST_ASSERT_TRUE(f.deveTentar(7000, true, false));
  f.confirmaEnvio();
  TEST_ASSERT_TRUE(f.vazia());
}

static void test_item_novo_apos_sucesso_tenta_na_hora() {
  FilaNotificacoes f(2000, 60000);
  f.adiciona(1, 0);
  f.falhaEnvio(100);
  f.confirmaEnvio();
  f.adiciona(2, 150);
  TEST_ASSERT_TRUE(f.deveTentar(150, true, false));  // sem herdar backoff do anterior
}

static void test_wraparound_do_buffer_circular() {
  FilaNotificacoes f;
  for (uint32_t ciclo = 0; ciclo < 3; ciclo++) {
    for (uint32_t i = 0; i < 5; i++) f.adiciona(ciclo * 10 + i, 0);
    for (uint32_t i = 0; i < 5; i++) {
      TEST_ASSERT_EQUAL_UINT32(ciclo * 10 + i, f.primeiro().numero);
      f.confirmaEnvio();
    }
  }
  TEST_ASSERT_TRUE(f.vazia());
  TEST_ASSERT_EQUAL_UINT32(0, f.descartados());
}

static void test_falha_com_fila_vazia_e_inofensiva() {
  FilaNotificacoes f;
  f.falhaEnvio(10);
  TEST_ASSERT_TRUE(f.vazia());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_comeca_vazia_e_nao_tenta);
  RUN_TEST(test_fifo_preserva_ordem);
  RUN_TEST(test_sem_wifi_ou_ocupado_nao_tenta);
  RUN_TEST(test_cheia_descarta_mais_antigo);
  RUN_TEST(test_backoff_exponencial_com_teto);
  RUN_TEST(test_falha_mantem_item_e_respeita_backoff);
  RUN_TEST(test_item_novo_apos_sucesso_tenta_na_hora);
  RUN_TEST(test_wraparound_do_buffer_circular);
  RUN_TEST(test_falha_com_fila_vazia_e_inofensiva);
  return UNITY_END();
}
