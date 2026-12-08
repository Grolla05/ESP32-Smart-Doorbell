# 07 — Solução de problemas

| Sintoma | Causa provável | Solução |
| --- | --- | --- |
| Não compila: `secrets.h: No such file` | Faltou criar o arquivo de credenciais | Copie `secrets_example.h` para `secrets.h` na pasta do sketch |
| OLED apagada, Serial diz `OLED nao encontrada` | Fiação I2C ou endereço `0x3D` | Confira SDA=21, SCL=22, VCC no 3V3; troque `OLED_ENDERECO` para `0x3D` |
| `WiFi: conectando...` não sai | Rede 5 GHz, senha errada ou sinal fraco | Use uma rede 2,4 GHz e confira `WIFI_SSID`/`WIFI_SENHA` |
| `Telegram: falha -1` com Wi-Fi OK | Falha de conexão/TLS (CA mudou, hora, firewall) | Veja o Serial; se for certificado, atualize `telegram_ca.h` ou teste com `TELEGRAM_INSECURE` |
| `Telegram: falha 401` | Token errado ou revogado | Copie o token de novo do @BotFather |
| `Telegram: falha 400` (`chat not found`) | `chat_id` errado ou você nunca falou com o bot | Mande uma mensagem ao bot e pegue o id em `getUpdates` |
| `Telegram: falha 403` | O bot foi bloqueado ou removido do grupo | Desbloqueie ou adicione o bot de novo |
| Mensagem chega, mas o buzzer não toca | Transistor invertido ou buzzer ativo/passivo trocado | Confira E–B–C do 2N2222 e a polaridade do buzzer |
| Buzzer chia o tempo todo | Base do NPN ligada direto ao 5 V ou GPIO errado | A base vai no GPIO25 **pelo** resistor de 1 kΩ |
| Som muito baixo | Buzzer de 3 V em 5 V com duty baixo, ou buzzer piezo | Use buzzer magnético passivo; ajuste `BUZZER_DUTY` (128 = máximo) |
| Vários toques viram um só | Anti-spam de 10 s funcionando | Esperado; ajuste `COOLDOWN_MS` se quiser |
| Toques chegam com "Aviso atrasado" | O Wi-Fi caiu e a fila reenviou depois | Esperado; confira o sinal Wi-Fi |
| `Fila` não esvazia | Todas as tentativas falhando | Veja o código na OLED/Serial e use as linhas acima |
| ESP32 reinicia ao tocar | Fonte USB fraca com pico do buzzer | Use outra fonte/cabo; confira o diodo 1N4148 |
