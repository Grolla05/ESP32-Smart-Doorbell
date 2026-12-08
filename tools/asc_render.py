#!/usr/bin/env python3
"""
asc_render.py — renderiza um esquemático LTspice (.asc) em PNG e aponta
problemas de legibilidade. Serve para conferir o desenho sem abrir o LTspice
(o print real do LTspice é tirado depois, um por vez).

Uso:
    python tools/asc_render.py Esquemático/projeto.asc [-o saida.png] [--scale 1.5]

Símbolos: procura <nome>.asy na pasta do .asc e depois na biblioteca do
LTspice instalada (lib.zip em C:/Program Files/ADI/LTspice ou LTSPICE_LIB).

Checagens (impressas no terminal, código de saída 1 se houver erro):
  - fio diagonal                       (erro)
  - ponto fora da grade de 16          (aviso)
  - ponta de fio solta                 (erro)
  - símbolos sobrepostos               (erro)
  - textos sobrepostos                 (aviso)
  - fio passando por cima de símbolo   (aviso)
"""
import argparse
import math
import os
import re
import sys
import zipfile
from PIL import Image, ImageDraw, ImageFont

GRID = 16
LTSPICE_DIRS = [
    os.environ.get("LTSPICE_LIB", ""),
    r"C:/Program Files/ADI/LTspice",
    r"C:/Program Files/LTC/LTspiceXVII",
]

# --------------------------------------------------------------------------- símbolos
_zip = None
_zip_names = {}


def _abrir_lib():
    global _zip
    if _zip is not None:
        return
    for d in LTSPICE_DIRS:
        p = os.path.join(d, "lib.zip") if d else ""
        if p and os.path.isfile(p):
            _zip = zipfile.ZipFile(p)
            for n in _zip.namelist():
                if n.lower().endswith(".asy"):
                    _zip_names[n.lower()] = n
            return
    _zip = False


def ler_asy(nome, pasta):
    nome = nome.replace("\\", "/")
    local = os.path.join(pasta, nome + ".asy")
    if os.path.isfile(local):
        return open(local, encoding="latin-1").read()
    base = os.path.join(pasta, os.path.basename(nome) + ".asy")
    if os.path.isfile(base):
        return open(base, encoding="latin-1").read()
    _abrir_lib()
    if _zip:
        chave = ("lib/sym/" + nome + ".asy").lower()
        if chave in _zip_names:
            return _zip.read(_zip_names[chave]).decode("latin-1")
    return None


class Simbolo:
    def __init__(self, texto):
        self.linhas, self.rets, self.circs, self.arcos = [], [], [], []
        self.pinos, self.textos, self.janelas = [], [], {}
        pino = None
        for ln in (texto or "").splitlines():
            t = ln.split()
            if not t:
                continue
            k = t[0]
            try:
                if k == "LINE":
                    self.linhas.append(tuple(map(int, t[2:6])))
                elif k == "RECTANGLE":
                    self.rets.append(tuple(map(int, t[2:6])))
                elif k == "CIRCLE":
                    self.circs.append(tuple(map(int, t[2:6])))
                elif k == "ARC":
                    self.arcos.append(tuple(map(int, t[2:10])))
                elif k == "PIN":
                    pino = [int(t[1]), int(t[2]), ""]
                    self.pinos.append(pino)
                elif k == "PINATTR" and t[1] == "PinName" and pino is not None:
                    pino[2] = " ".join(t[2:])
                elif k == "WINDOW":
                    self.janelas[int(t[1])] = (int(t[2]), int(t[3]))
                elif k == "TEXT":
                    self.textos.append((int(t[1]), int(t[2]), " ".join(t[5:]).lstrip(";")))
            except (ValueError, IndexError):
                pass
        self.vazio = texto is None

    def bbox(self):
        xs, ys = [], []
        for x1, y1, x2, y2 in self.linhas + self.rets + self.circs:
            xs += [x1, x2]; ys += [y1, y2]
        for a in self.arcos:
            xs += [a[0], a[2]]; ys += [a[1], a[3]]
        for x, y, _ in self.pinos:
            xs.append(x); ys.append(y)
        if not xs:
            return (-16, -16, 16, 16)
        return (min(xs), min(ys), max(xs), max(ys))


def transformar(x, y, rot):
    if rot.startswith("M"):
        x = -x
    ang = int(rot[1:] or 0)
    for _ in range((ang // 90) % 4):
        x, y = -y, x
    return x, y


# --------------------------------------------------------------------------- .asc
def ler_asc(caminho):
    pasta = os.path.dirname(os.path.abspath(caminho))
    fios, flags, simbolos, textos = [], [], [], []
    atual = None
    with open(caminho, encoding="latin-1") as f:
        for ln in f:
            ln = ln.rstrip("\n\r")
            t = ln.split()
            if not t:
                continue
            k = t[0]
            if k == "WIRE":
                fios.append(tuple(map(int, t[1:5])))
            elif k == "FLAG":
                flags.append((int(t[1]), int(t[2]), " ".join(t[3:])))
            elif k == "IOPIN":
                pass
            elif k == "SYMBOL":
                atual = {"nome": t[1], "x": int(t[2]), "y": int(t[3]), "rot": t[4],
                         "inst": "", "valor": "", "janelas": {}}
                atual["sym"] = Simbolo(ler_asy(t[1], pasta))
                simbolos.append(atual)
            elif k == "WINDOW" and atual is not None:
                atual["janelas"][int(t[1])] = (int(t[2]), int(t[3]))
            elif k == "SYMATTR" and atual is not None:
                if t[1] == "InstName":
                    atual["inst"] = " ".join(t[2:])
                elif t[1] == "Value":
                    atual["valor"] = " ".join(t[2:])
            elif k == "TEXT":
                m = re.match(r"TEXT\s+(-?\d+)\s+(-?\d+)\s+\S+\s+\d+\s+(.*)", ln)
                if m:
                    corpo = m.group(3)
                    diretiva = corpo.startswith("!")
                    textos.append((int(m.group(1)), int(m.group(2)),
                                   corpo[1:].replace("\\n", "\n"), diretiva))
    return fios, flags, simbolos, textos


# --------------------------------------------------------------------------- checagens
def pinos_absolutos(s):
    out = []
    for px, py, nome in s["sym"].pinos:
        dx, dy = transformar(px, py, s["rot"])
        out.append((s["x"] + dx, s["y"] + dy, nome))
    return out


def bbox_simbolo(s):
    x1, y1, x2, y2 = s["sym"].bbox()
    pts = [transformar(x, y, s["rot"]) for x, y in ((x1, y1), (x2, y2))]
    xs = [s["x"] + p[0] for p in pts]; ys = [s["y"] + p[1] for p in pts]
    return (min(xs), min(ys), max(xs), max(ys))


def sobrepoe(a, b, folga=0):
    return not (a[2] + folga <= b[0] or b[2] + folga <= a[0] or
                a[3] + folga <= b[1] or b[3] + folga <= a[1])


def ponto_no_segmento(p, f):
    x, y = p; x1, y1, x2, y2 = f
    if x1 == x2 == x and min(y1, y2) <= y <= max(y1, y2):
        return True
    if y1 == y2 == y and min(x1, x2) <= x <= max(x1, x2):
        return True
    return False


def checar(fios, flags, simbolos, textos_px):
    erros, avisos = [], []
    pinos = [p for s in simbolos for p in pinos_absolutos(s)]
    pontos_pino = {(x, y) for x, y, _ in pinos}
    pontos_flag = {(x, y) for x, y, _ in flags}

    for s in simbolos:
        if s["sym"].vazio:
            avisos.append(f"símbolo '{s['nome']}' ({s['inst']}) não encontrado: desenhado como caixa")
    for f in fios:
        if f[0] != f[2] and f[1] != f[3]:
            erros.append(f"fio diagonal {f}")
        for v in f:
            if v % GRID:
                avisos.append(f"fio fora da grade de {GRID}: {f}")
                break
    for s in simbolos:
        if s["x"] % GRID or s["y"] % GRID:
            avisos.append(f"{s['inst']} fora da grade de {GRID} ({s['x']},{s['y']})")
    # pontas soltas
    for i, f in enumerate(fios):
        for p in ((f[0], f[1]), (f[2], f[3])):
            if p in pontos_pino or p in pontos_flag:
                continue
            outros = [g for j, g in enumerate(fios) if j != i and ponto_no_segmento(p, g)]
            if not outros:
                erros.append(f"ponta de fio solta em {p}")
    # pinos desconectados
    for x, y, nome in pinos:
        ligado = (x, y) in pontos_flag or any(ponto_no_segmento((x, y), f) for f in fios)
        if not ligado:
            avisos.append(f"pino '{nome or '?'}' em ({x},{y}) sem ligação")
    # símbolos sobrepostos
    caixas = [(s["inst"], bbox_simbolo(s)) for s in simbolos]
    for i in range(len(caixas)):
        for j in range(i + 1, len(caixas)):
            if sobrepoe(caixas[i][1], caixas[j][1], folga=-2):
                erros.append(f"símbolos sobrepostos: {caixas[i][0]} e {caixas[j][0]}")
    # fio cruzando símbolo (exceto chegando no pino)
    for f in fios:
        for nome, (x1, y1, x2, y2) in caixas:
            ix1, iy1, ix2, iy2 = x1 + 4, y1 + 4, x2 - 4, y2 - 4
            if ix1 >= ix2 or iy1 >= iy2:
                continue
            if f[1] == f[3] and iy1 < f[1] < iy2 and min(f[0], f[2]) < ix1 and max(f[0], f[2]) > ix2:
                avisos.append(f"fio horizontal atravessa {nome}: {f}")
            if f[0] == f[2] and ix1 < f[0] < ix2 and min(f[1], f[3]) < iy1 and max(f[1], f[3]) > iy2:
                avisos.append(f"fio vertical atravessa {nome}: {f}")
    # textos sobrepostos
    for i in range(len(textos_px)):
        for j in range(i + 1, len(textos_px)):
            if sobrepoe(textos_px[i][1], textos_px[j][1]):
                avisos.append(f"textos sobrepostos: '{textos_px[i][0]}' e '{textos_px[j][0]}'")
    return erros, avisos


# --------------------------------------------------------------------------- desenho
def fonte(tam):
    for nome in ("DejaVuSans.ttf", "arial.ttf", "C:/Windows/Fonts/arial.ttf",
                 "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(nome, tam)
        except OSError:
            continue
    return ImageFont.load_default()


def renderizar(caminho, saida, escala):
    fios, flags, simbolos, textos = ler_asc(caminho)
    xs, ys = [], []
    for f in fios:
        xs += [f[0], f[2]]; ys += [f[1], f[3]]
    for x, y, _ in flags:
        xs.append(x); ys.append(y)
    for s in simbolos:
        b = bbox_simbolo(s); xs += [b[0], b[2]]; ys += [b[1], b[3]]
    for x, y, t, _ in textos:
        xs.append(x); ys.append(y)
    if not xs:
        sys.exit("esquemático vazio")
    margem = 96
    ox, oy = min(xs) - margem, min(ys) - margem
    W = int((max(xs) - ox + margem * 3) * escala)
    H = int((max(ys) - oy + margem) * escala)
    img = Image.new("RGB", (W, H), "white")
    d = ImageDraw.Draw(img)
    f_txt, f_peq = fonte(int(14 * escala)), fonte(int(11 * escala))
    P = lambda x, y: ((x - ox) * escala, (y - oy) * escala)
    lw = max(1, int(2 * escala))
    textos_px = []

    def texto(x, y, t, cor="black", fnt=None, ancora="la"):
        fnt = fnt or f_txt
        xy = P(x, y)
        d.multiline_text(xy, t, fill=cor, font=fnt, anchor=ancora if "\n" not in t else None)
        bb = d.multiline_textbbox(xy, t, font=fnt, anchor=ancora if "\n" not in t else None)
        textos_px.append((t.split("\n")[0][:30], bb))

    # grade leve
    for gx in range(int(ox // GRID) * GRID, int(ox + W / escala), GRID * 4):
        d.line([P(gx, oy), P(gx, oy + H / escala)], fill=(242, 242, 242))
    for gy in range(int(oy // GRID) * GRID, int(oy + H / escala), GRID * 4):
        d.line([P(ox, gy), P(ox + W / escala, gy)], fill=(242, 242, 242))

    for s in simbolos:
        sym, X, Y, R = s["sym"], s["x"], s["y"], s["rot"]
        T = lambda x, y: P(*(lambda p: (X + p[0], Y + p[1]))(transformar(x, y, R)))
        cor = (0, 0, 160)
        if sym.vazio:
            b = bbox_simbolo(s)
            d.rectangle([P(b[0], b[1]), P(b[2], b[3])], outline="red", width=lw)
        for x1, y1, x2, y2 in sym.linhas:
            d.line([T(x1, y1), T(x2, y2)], fill=cor, width=lw)
        for x1, y1, x2, y2 in sym.rets:
            a, b = T(x1, y1), T(x2, y2)
            d.rectangle([min(a[0], b[0]), min(a[1], b[1]), max(a[0], b[0]), max(a[1], b[1])], outline=cor, width=lw)
        for x1, y1, x2, y2 in sym.circs:
            a, b = T(x1, y1), T(x2, y2)
            d.ellipse([min(a[0], b[0]), min(a[1], b[1]), max(a[0], b[0]), max(a[1], b[1])], outline=cor, width=lw)
        for x1, y1, x2, y2, x3, y3, x4, y4 in sym.arcos:
            a, b = T(x1, y1), T(x2, y2)
            caixa = [min(a[0], b[0]), min(a[1], b[1]), max(a[0], b[0]), max(a[1], b[1])]
            cx, cy = (caixa[0] + caixa[2]) / 2, (caixa[1] + caixa[3]) / 2
            s3, s4 = T(x3, y3), T(x4, y4)
            a1 = math.degrees(math.atan2(s3[1] - cy, s3[0] - cx))
            a2 = math.degrees(math.atan2(s4[1] - cy, s4[0] - cx))
            if caixa[2] > caixa[0] and caixa[3] > caixa[1]:
                d.arc(caixa, a2, a1, fill=cor, width=lw)
        for px, py, nome in sym.pinos:
            q = T(px, py)
            d.rectangle([q[0] - 2, q[1] - 2, q[0] + 2, q[1] + 2], outline=(160, 0, 0))
        for tx, ty, t in sym.textos:
            q = transformar(tx, ty, R)
            texto(X + q[0], Y + q[1], t, cor=(0, 0, 160), fnt=f_peq)
        # nome e valor
        for idx, val in ((0, s["inst"]), (3, s["valor"])):
            if not val:
                continue
            jx, jy = s["janelas"].get(idx) or sym.janelas.get(idx) or (24, -24 if idx == 0 else 8)
            q = transformar(jx, jy, R) if idx not in s["janelas"] else (jx, jy)
            texto(X + q[0], Y + q[1], val, fnt=f_txt)

    for f in fios:
        d.line([P(f[0], f[1]), P(f[2], f[3])], fill=(0, 120, 0), width=lw)
    # junções
    pontos = {}
    for f in fios:
        for p in ((f[0], f[1]), (f[2], f[3])):
            pontos[p] = pontos.get(p, 0) + 1
    for (x, y), n in pontos.items():
        meio = sum(1 for f in fios if ponto_no_segmento((x, y), f) and (x, y) not in ((f[0], f[1]), (f[2], f[3])))
        if n + 2 * meio >= 3:
            c = P(x, y); r = 4 * escala
            d.ellipse([c[0] - r, c[1] - r, c[0] + r, c[1] + r], fill=(0, 120, 0))

    for x, y, nome in flags:
        c = P(x, y)
        if nome == "0":
            s_ = 12 * escala
            d.polygon([(c[0] - s_, c[1]), (c[0] + s_, c[1]), (c[0], c[1] + s_)], outline="black", width=lw)
        else:
            texto(x + 6, y - 6, nome, cor=(140, 0, 140), ancora="ls")

    for x, y, t, diretiva in textos:
        texto(x, y, t, cor=(0, 0, 0) if diretiva else (90, 90, 90), fnt=f_peq)

    img.save(saida)
    return checar(fios, flags, simbolos, textos_px)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("asc")
    ap.add_argument("-o", "--saida")
    ap.add_argument("--scale", type=float, default=1.5)
    a = ap.parse_args()
    saida = a.saida or os.path.splitext(a.asc)[0] + "_render.png"
    erros, avisos = renderizar(a.asc, saida, a.scale)
    print(f"PNG: {saida}")
    for e in erros:
        print("ERRO :", e)
    for w in avisos:
        print("AVISO:", w)
    print(f"{len(erros)} erro(s), {len(avisos)} aviso(s)")
    sys.exit(1 if erros else 0)


if __name__ == "__main__":
    main()
