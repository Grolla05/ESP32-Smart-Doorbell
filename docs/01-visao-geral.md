# 01 — Visão geral

## Objetivo

Uma campainha comum só avisa quem está perto dela. O **Smart Doorbell** mantém o som local e acrescenta uma notificação no celular, pelo **bot do Telegram**, para você saber que alguém tocou mesmo estando em outro cômodo ou fora de casa.

O projeto ensina a usar o ESP32 como **cliente HTTPS de saída** (`WiFiClientSecure` + `HTTPClient`), um bloco que volta nos projetos de alarme (#5), controle de acesso (#7) e teclado touch (#12).

## O que ele faz

1. Lê o botão no **GPIO4** com debounce de 40 ms.
2. Ignora novos toques por **10 s** depois de um toque aceito (anti-spam).
3. Toca um **"ding-dong"** de ~2 s no buzzer passivo, acionado por um transistor NPN no **GPIO25**.
4. Quando a melodia termina, envia `🔔 Campainha! Tem alguém na porta (toque #N).` ao Telegram.
5. Se o Wi-Fi estiver fora ou o envio falhar, guarda o toque numa **fila** e tenta de novo depois; se o atraso passar de 30 s, a mensagem avisa quanto tempo atrasou.
6. Mostra numa **OLED** 128×64: Wi-Fi, contador de toques, contagem do anti-spam, resultado do último envio e tamanho da fila.

## Fluxo de um toque

```mermaid
flowchart LR
    B[Botão GPIO4] --> D{Debounce 40 ms}
    D -->|apertou| C{Anti-spam 10 s}
    C -->|bloqueado| X[Ignora]
    C -->|liberado| N[Contador++]
    N --> F[Entra na fila]
    N --> M[Buzzer: ding-dong]
    M -->|melodia acabou| E{Wi-Fi OK e backoff vencido?}
    F --> E
    E -->|sim| H[GET HTTPS api.telegram.org]
    H -->|"ok":true| S[Sai da fila]
    H -->|falhou| R[Fica na fila<br/>espera 2, 4, 8... até 60 s]
    R --> E
```

## Por que o buzzer toca antes

Uma requisição HTTPS trava o `loop()` por 1 a 2 s, quase tudo no handshake TLS. Se a mensagem saísse primeiro, quem está na porta ficaria esse tempo sem ouvir nada. Por isso a melodia começa no mesmo ciclo em que o toque é aceito, e o envio só é liberado quando ela termina.

## Limitações conhecidas

- Enquanto a requisição acontece (até 5 s de timeout), o botão não é lido. Um toque nesse intervalo cairia no anti-spam de qualquer forma.
- Não há relógio (NTP): o aviso de atraso usa tempo relativo.
- A fila fica na RAM: um reinício com toques pendentes perde esses toques.
- O ESP32 só conecta em Wi-Fi 2,4 GHz.
