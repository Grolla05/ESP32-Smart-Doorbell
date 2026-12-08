# 06 — Testes

A lógica do firmware roda no PC, sem placa, porque não depende de `Arduino.h`. Os testes usam o **Unity** (ThrowTheSwitch), vendorizado em `tests/vendor/unity/`.

## Como rodar

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

O `Makefile` compila cada `tests/test_*.cpp` junto com todos os `.cpp` da pasta do sketch (`g++ -std=c++17 -Wall -Wextra -Werror`), roda um por um e para no primeiro que falhar. Fim esperado: `Todos os testes passaram.`

## O que é testado (41 testes)

| Arquivo | Testes | O que cobre |
| --- | :---: | --- |
| `test_debounce.cpp` | 5 | Ruído curto ignorado, borda única ao apertar, soltar não conta, overflow do `millis()` |
| `test_cooldown.cpp` | 6 | Primeiro toque sempre aceito, janela de 10 s exata, spam não estende a janela, contagem regressiva, overflow |
| `test_fila_notificacoes.cpp` | 9 | FIFO, cheia descarta o mais antigo, sem Wi-Fi/buzzer tocando não envia, backoff exponencial com teto, buffer circular dando a volta, item novo não herda backoff |
| `test_melodia.cpp` | 7 | Notas no tempo, pausas, loop atrasado pulando notas sem acumular erro, reinício, parada, melodia vazia, "ding-dong" padrão |
| `test_telegram.cpp` | 14 | URL-encode (reservados, UTF-8, estouro de buffer, nulo), URL completa, token/chat vazio, mensagem normal e atrasada, formatação de duração, resposta `ok` e erros |

Fica fora dos testes automáticos (teste manual na placa): Wi-Fi, handshake TLS, OLED e som do buzzer.

## CI

O GitHub Actions (`.github/workflows/ci.yml`) roda em todo push e pull request:

1. **Testes unitários (host):** `make -C tests` no Ubuntu.
2. **Compilar firmware (ESP32):** copia `secrets_example.h` para `secrets.h` e roda `arduino-cli compile --profile ci`, com cache do core.

## Como adicionar um teste

1. Coloque a lógica nova num `.h/.cpp` puro dentro de `sketch_smart_doorbell/` (sem `Arduino.h`, tempo como parâmetro).
2. Crie `tests/test_<modulo>.cpp` com `setUp()`, `tearDown()`, funções `static void test_...()` e um `main()` com `UNITY_BEGIN()` / `RUN_TEST(...)` / `UNITY_END()`.
3. Rode `make -C tests`. O `Makefile` encontra o arquivo novo sozinho.
