#include "unity.h"
#include "telegram.h"
#include <string.h>

void setUp() {}
void tearDown() {}

static void test_urlencode_mantem_nao_reservados() {
  char out[64];
  TEST_ASSERT_TRUE(urlEncode("AZaz09-_.~", out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("AZaz09-_.~", out);
}

static void test_urlencode_espaco_e_reservados() {
  char out[64];
  TEST_ASSERT_TRUE(urlEncode("a b&c=d?e/#+%", out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("a%20b%26c%3Dd%3Fe%2F%23%2B%25", out);
}

static void test_urlencode_utf8_emoji_e_acento() {
  char out[64];
  TEST_ASSERT_TRUE(urlEncode("\xF0\x9F\x94\x94 é\n", out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("%F0%9F%94%94%20%C3%A9%0A", out);
}

static void test_urlencode_estouro_retorna_vazio() {
  char out[6];
  TEST_ASSERT_FALSE(urlEncode("abc d", out, sizeof out));  // precisaria de 8 bytes
  TEST_ASSERT_EQUAL_STRING("", out);
  TEST_ASSERT_TRUE(urlEncode("abcde", out, sizeof out));   // cabe exato (5 + '\0')
  TEST_ASSERT_FALSE(urlEncode("abcdef", out, sizeof out));
}

static void test_urlencode_nulo_vira_vazio() {
  char out[4] = "xyz";
  TEST_ASSERT_TRUE(urlEncode(nullptr, out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("", out);
}

static void test_monta_url_completa() {
  char url[256];
  TEST_ASSERT_TRUE(montaUrlTelegram("123:ABC-def", "-1001234", "Oi mundo!", url, sizeof url));
  TEST_ASSERT_EQUAL_STRING(
      "https://api.telegram.org/bot123:ABC-def/sendMessage?chat_id=-1001234&text=Oi%20mundo%21",
      url);
}

static void test_monta_url_sem_token_ou_chat_falha() {
  char url[128] = "lixo";
  TEST_ASSERT_FALSE(montaUrlTelegram("", "1", "x", url, sizeof url));
  TEST_ASSERT_EQUAL_STRING("", url);
  TEST_ASSERT_FALSE(montaUrlTelegram("t", nullptr, "x", url, sizeof url));
}

static void test_monta_url_buffer_pequeno_falha() {
  char url[60];
  TEST_ASSERT_FALSE(montaUrlTelegram("123:ABC", "42", "texto longo demais para caber aqui",
                                     url, sizeof url));
  TEST_ASSERT_EQUAL_STRING("", url);
}

static void test_mensagem_normal() {
  char msg[160];
  TEST_ASSERT_TRUE(montaMensagem(3, 0, msg, sizeof msg));
  TEST_ASSERT_EQUAL_STRING("\xF0\x9F\x94\x94 Campainha! Tem alguém na porta (toque #3).", msg);
  TEST_ASSERT_TRUE(montaMensagem(4, ATRASO_AVISO_MS - 1, msg, sizeof msg));
  TEST_ASSERT_NULL(strstr(msg, "atrasado"));
}

static void test_mensagem_atrasada_avisa_tempo() {
  char msg[200];
  TEST_ASSERT_TRUE(montaMensagem(12, 5u * 60u * 1000u + 20000u, msg, sizeof msg));
  TEST_ASSERT_NOT_NULL(strstr(msg, "(toque #12)"));
  TEST_ASSERT_NOT_NULL(strstr(msg, "tocou há 5 min"));
  TEST_ASSERT_NOT_NULL(strstr(msg, "Wi-Fi estava fora"));
}

static void test_mensagem_buffer_pequeno() {
  char msg[10];
  TEST_ASSERT_FALSE(montaMensagem(1, 0, msg, sizeof msg));
  TEST_ASSERT_EQUAL_STRING("", msg);
}

static void test_formata_duracao() {
  char d[24];
  TEST_ASSERT_TRUE(formataDuracao(45999, d, sizeof d));
  TEST_ASSERT_EQUAL_STRING("45 s", d);
  TEST_ASSERT_TRUE(formataDuracao(60000, d, sizeof d));
  TEST_ASSERT_EQUAL_STRING("1 min", d);
  TEST_ASSERT_TRUE(formataDuracao(3599999, d, sizeof d));
  TEST_ASSERT_EQUAL_STRING("59 min", d);
  TEST_ASSERT_TRUE(formataDuracao(2u * 3600000u + 5u * 60000u, d, sizeof d));
  TEST_ASSERT_EQUAL_STRING("2 h 05 min", d);
}

static void test_resposta_ok() {
  TEST_ASSERT_TRUE(respostaTelegramOk(200, "{\"ok\":true,\"result\":{\"message_id\":5}}"));
  TEST_ASSERT_TRUE(respostaTelegramOk(200, "{\"ok\" : true}"));
}

static void test_resposta_erro() {
  TEST_ASSERT_FALSE(respostaTelegramOk(401, "{\"ok\":false,\"error_code\":401}"));
  TEST_ASSERT_FALSE(respostaTelegramOk(200, "{\"ok\":false}"));
  TEST_ASSERT_FALSE(respostaTelegramOk(200, ""));
  TEST_ASSERT_FALSE(respostaTelegramOk(200, nullptr));
  TEST_ASSERT_FALSE(respostaTelegramOk(-1, nullptr));   // HTTPC_ERROR_CONNECTION_REFUSED
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_urlencode_mantem_nao_reservados);
  RUN_TEST(test_urlencode_espaco_e_reservados);
  RUN_TEST(test_urlencode_utf8_emoji_e_acento);
  RUN_TEST(test_urlencode_estouro_retorna_vazio);
  RUN_TEST(test_urlencode_nulo_vira_vazio);
  RUN_TEST(test_monta_url_completa);
  RUN_TEST(test_monta_url_sem_token_ou_chat_falha);
  RUN_TEST(test_monta_url_buffer_pequeno_falha);
  RUN_TEST(test_mensagem_normal);
  RUN_TEST(test_mensagem_atrasada_avisa_tempo);
  RUN_TEST(test_mensagem_buffer_pequeno);
  RUN_TEST(test_formata_duracao);
  RUN_TEST(test_resposta_ok);
  RUN_TEST(test_resposta_erro);
  return UNITY_END();
}
