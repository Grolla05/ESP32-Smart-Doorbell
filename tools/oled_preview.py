#!/usr/bin/env python3
"""
oled_preview.py — gera PNGs ilustrativos da tela OLED (128x64) da campainha,
reproduzindo o layout de desenhar() no .ino (posições em pixels iguais).
Fonte aproximada (Consolas/DejaVu Mono), não é a fonte 5x7 da Adafruit GFX.

Uso: python tools/oled_preview.py [pasta_saida]   (padrão: docs/prints)
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFont

ESCALA = 4
FONTES = ["C:/Windows/Fonts/consola.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"]


def fonte(px):
    for f in FONTES:
        if os.path.isfile(f):
            return ImageFont.truetype(f, px)
    return ImageFont.load_default()


def tela(linhas, contador):
    # Desenha em 2x (256x128) para os glifos ficarem legíveis; posições = .ino x2.
    k = 2
    img = Image.new("1", (128 * k, 64 * k), 0)
    d = ImageDraw.Draw(img)
    d.fontmode = "1"
    p, g = fonte(9 * k), fonte(17 * k)
    d.text((0, -1 * k), linhas[0], font=p, fill=1)
    d.text((0, 13 * k), "Toques:", font=p, fill=1)
    d.text((48 * k, 9 * k), str(contador), font=g, fill=1)
    d.text((0, 33 * k), linhas[1], font=p, fill=1)
    d.text((0, 45 * k), linhas[2], font=p, fill=1)
    d.text((0, 55 * k), linhas[3], font=p, fill=1)
    grande = img.convert("RGB").resize((128 * ESCALA, 64 * ESCALA), Image.NEAREST)
    # pinta os pixels acesos no azul-claro típico do SSD1306 e põe moldura
    px = grande.load()
    for y in range(grande.height):
        for x in range(grande.width):
            px[x, y] = (120, 200, 255) if px[x, y][0] else (8, 10, 18)
    moldura = Image.new("RGB", (grande.width + 32, grande.height + 32), (30, 30, 30))
    moldura.paste(grande, (16, 16))
    return moldura


TELAS = {
    "oled_pronta.png": (["WiFi OK -58dBm", "Pronta", "Telegram: OK", "Fila:0 Env:3"], 3),
    "oled_tocando.png": (["WiFi OK -58dBm", ">> DING-DONG <<", "Telegram: -", "Fila:1 Env:3"], 4),
    "oled_sem_wifi.png": (["WiFi: conectando...", "Aguarde 7s", "Telegram: falha -1", "Fila:2 Env:4"], 6),
}

if __name__ == "__main__":
    saida = sys.argv[1] if len(sys.argv) > 1 else "docs/prints"
    os.makedirs(saida, exist_ok=True)
    for nome, (linhas, n) in TELAS.items():
        tela(linhas, n).save(os.path.join(saida, nome))
        print(os.path.join(saida, nome))
