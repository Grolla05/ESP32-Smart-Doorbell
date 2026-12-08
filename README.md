<div align="center">

<img src="docs/prints/esquematico.png" alt="Esquemático do Smart Doorbell" width="720">

# Smart Doorbell

**Campainha inteligente com ESP32: toca um "ding-dong" no buzzer e avisa no Telegram, por HTTPS, que tem alguém na porta.**

[![CI](https://github.com/Grolla05/ESP32-Smart-Doorbell/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Smart-Doorbell/actions/workflows/ci.yml)
![ESP32](https://img.shields.io/badge/placa-ESP32-red)
![Arduino](https://img.shields.io/badge/framework-Arduino%20(C%2B%2B)-teal)
![LTspice](https://img.shields.io/badge/esquem%C3%A1tico-LTspice-blue)
[![Licença MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-green)](LICENSE)

[**🔌 Esquemático**](Esquemático/smart_doorbell.asc) · [**📖 Documentação**](docs/README.md) · [**🛠️ Guia de montagem**](docs/02-guia-de-montagem.md)

</div>

---

## 👋 Bem-vindo

O **Smart Doorbell** transforma um botão comum em uma campainha conectada: quando alguém aperta, o buzzer toca e o seu celular recebe uma mensagem do bot do Telegram. Ele usa o ESP32 como **cliente HTTPS** (`WiFiClientSecure` + `HTTPClient`), com o certificado do servidor validado. É o projeto #3 do portfólio **ESP32 Projects**, e a função `enviaTelegram()` daqui será reaproveitada nos projetos de alarme, controle de acesso e teclado touch.

## 📸 Telas

| Esquemático (LTspice) | Tela OLED: pronta |
| :---: | :---: |
| ![Esquemático](docs/prints/esquematico.png) | ![Tela OLED pronta](docs/prints/oled_pronta.png) |
| **Tela OLED: tocando** | **Tela OLED: sem Wi-Fi (fila)** |
| ![Tela OLED tocando](docs/prints/oled_tocando.png) | ![Tela OLED sem Wi-Fi](docs/prints/oled_sem_wifi.png) |

> Todos os prints estão em [docs/prints/](docs/prints/). As telas da OLED são ilustrativas (geradas por `tools/oled_preview.py` com o mesmo layout do firmware). Fotos da montagem real ficam em [circuit_images/](circuit_images/) (pendente).

## ✨ Destaques

- Notificação pelo **bot do Telegram** via HTTPS, com a CA raiz validada (`setInsecure()` só como opção)
- Melodia **não bloqueante** no buzzer, que toca **antes** do envio (o handshake TLS trava o loop por 1–2 s)
- **Anti-spam** de 10 s e debounce de 40 ms no botão
- **Fila de reenvio** com backoff exponencial: se o Wi-Fi cair, o toque chega depois, com aviso de atraso
- Lógica em C++ puro, sem `Arduino.h`, com **41 testes Unity** e CI que compila o firmware

## 🚀 Começar

**Montar:** siga o esquemático em `Esquemático/smart_doorbell.asc` e o passo a passo em [docs/02-guia-de-montagem.md](docs/02-guia-de-montagem.md).

**Gravar:** copie `sketch_smart_doorbell/secrets_example.h` para `secrets.h`, preencha Wi-Fi, token e `chat_id` do bot, abra `sketch_smart_doorbell/sketch_smart_doorbell.ino` no Arduino IDE (placa *ESP32 Dev Module*, core 3.x) e envie. Bibliotecas e versões em [docs/05-build-e-ambiente.md](docs/05-build-e-ambiente.md).

**Testar no PC:** `make -C tests` (Linux/CI) ou `mingw32-make -C tests` (Windows/MSYS2).

## 📚 Documentação

Toda a parte técnica está em [**docs/**](docs/README.md): [visão geral](docs/01-visao-geral.md), [guia de montagem](docs/02-guia-de-montagem.md), [hardware e esquemático](docs/03-hardware-e-esquematico.md), [arquitetura do firmware](docs/04-arquitetura.md), [build e ambiente](docs/05-build-e-ambiente.md), [testes](docs/06-testes.md), [solução de problemas](docs/07-solucao-de-problemas.md) e [como contribuir](docs/09-contribuindo.md).

## 👥 Autor

| [<img src="https://github.com/Grolla05.png" width="80"><br>**Felipe Grolla Freitas**](https://github.com/Grolla05) |
| :---: |

<div align="center">

Parte do portfólio **ESP32 Projects** · [Licença MIT](LICENSE)

</div>
