#!/usr/bin/env python3
"""Fonds de Nova : onze œuvres du domaine public, en ASCII (grille de l'intro : 64 x 30 cases de 5 x 8 px).
Toutes viennent de Wikimedia Commons (art/) : La Nuit étoilée (Van Gogh, 1889), La Grande Vague de Kanagawa
(Hokusai, vers 1831), La Joconde (Léonard de Vinci), L'Ange déchu (Cabanel, 1847), Stańczyk (Matejko, 1862),
La Jeune Fille à la perle (Vermeer, vers 1665), Daniel dans la fosse aux lions (Rubens, vers 1615), Le Voyageur
contemplant une mer de nuages (Friedrich, vers 1818), L'Île des morts (Böcklin, 1883), La Neuvième Vague
(Aïvazovski, 1850), Diogène (Gérôme, 1860).
Chaque case : un caractère (lumière, ou trait suivant les contours) et une couleur parmi 16 tirées du tableau.
Chaque œuvre (cases + lavis, 11 520 octets) est compressée (LZSS) : l'appli ne décompresse que celle choisie.
Les couleurs de l'appli (fond, accent, clair) sont tirées de l'œuvre : art_ui.
Sortie : src/art.c. Usage : python3 tools/art.py"""
import os
from PIL import Image, ImageEnhance, ImageFilter
import numpy as np

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
COLS, ROWS = 64, 30            # tout l'écran : 320 x 240 px
W2, H2 = 160, 120              # le lavis : un point de couleur pour 2 x 2 pixels
CHARS = " .:;=+*xo%#@-/|\\"  # 0 : rien ; 1-11 : de plus en plus dense ; 12-15 : traits (contours)
PAINTINGS = [('nuit-etoilee.jpg', 0.5, 0.5), ('grande-vague.jpg', 0.5, 0.5), ('joconde.jpg', 0.5, 0.3), ('ange-dechu.jpg', 0.42, 0.5),
             ('stanczyk.jpg', 0.5, 0.5), ('jeune-fille-perle.jpg', 0.5, 0.36), ('daniel-lions.jpg', 0.5, 0.5),
             ('voyageur.jpg', 0.5, 0.47), ('ile-des-morts.jpg', 0.5, 0.5), ('neuvieme-vague.jpg', 0.5, 0.5), ('diogene.jpg', 0.45, 0.5)]
# (fichier, centre du cadrage en x, en y) ; les quatre premières gardent leur numéro (réglages déjà enregistrés)


def lzss(data):
    """8 éléments par octet de drapeaux (bit 1 : un octet tel quel ; bit 0 : une reprise de 2 octets,
    distance 1-4096 sur 12 bits, longueur 3-18 sur 4 bits). Décodé par art_unpack (main.c)."""
    out, i, n = bytearray(), 0, len(data)
    while i < n:
        flag_pos = len(out); out.append(0); flags = 0
        for b in range(8):
            if i >= n: break
            best, bd = 0, 0
            for j in range(i - 1, max(0, i - 4096) - 1, -1):
                if data[j] != data[i]: continue
                k = 1
                while k < 18 and i + k < n and data[j + k] == data[i + k]: k += 1
                if k > best: best, bd = k, i - j
                if best == 18: break
            if best >= 3:
                v = (bd - 1) << 4 | (best - 3)
                out += bytes([v >> 8, v & 255]); i += best
            else:
                flags |= 1 << b; out.append(data[i]); i += 1
        out[flag_pos] = flags
    return bytes(out)


def ui_colors(pal, counts):
    """Le fond de l'appli (sombre, le plus présent), un accent (le plus vif) et une couleur claire."""
    import colorsys
    cs = [(tuple(pal[3 * i:3 * i + 3]), counts[i]) for i in range(16)]
    lum = lambda c: (0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]) / 255
    darks = sorted([x for x in cs if lum(x[0]) < 0.4], key=lambda x: -x[1]) or sorted(cs, key=lambda x: lum(x[0]))
    bg = darks[0][0]
    def score(x):
        h, l, sat = colorsys.rgb_to_hls(*[v / 255 for v in x[0]])
        return sat * (0.2 + min(l, 1 - l)) * (x[1] + 50) ** 0.35 if 0.3 < l < 0.85 else -1
    acc = max(cs, key=score)[0]
    light = max(cs, key=lambda x: lum(x[0]) * (x[1] + 20) ** 0.2)[0]
    h, l, sat = colorsys.rgb_to_hls(*[v / 255 for v in acc])
    acc = tuple(int(v * 255) for v in colorsys.hls_to_rgb(h, max(0.5, min(l, 0.68)), min(1, sat * 1.25 + 0.1)))
    h, l, sat = colorsys.rgb_to_hls(*[v / 255 for v in bg])
    bg = tuple(int(v * 255) for v in colorsys.hls_to_rgb(h, min(l, 0.12), min(sat, 0.55)))
    return ['0x%02X%02X%02X' % c for c in (bg, acc, light)]


def convert(name, cx, cy):
    im = Image.open(os.path.join(ROOT, 'art', name)).convert('RGB')
    w, h = im.size
    cw, ch = min(w, int(h * 4 / 3)), min(h, int(w * 3 / 4))  # cadrage comme l'écran
    x0 = max(0, min(w - cw, int(cx * w - cw / 2)))
    y0 = max(0, min(h - ch, int(cy * h - ch / 2)))
    im = im.crop((x0, y0, x0 + cw, y0 + ch))
    im = ImageEnhance.Contrast(ImageEnhance.Color(im).enhance(1.3)).enhance(1.15)
    big = im.resize((COLS * 5, ROWS * 8), Image.LANCZOS)
    a = np.asarray(big, dtype=float)
    lum = a @ np.array([0.299, 0.587, 0.114])
    gy, gx = np.gradient(np.asarray(Image.fromarray(lum.astype(np.uint8)).filter(ImageFilter.GaussianBlur(2)), dtype=float))
    small = big.resize((COLS, ROWS), Image.BOX)
    wash = im.resize((W2, H2), Image.LANCZOS)
    pq = wash.quantize(16, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)  # (sans tramage : plus lisible)
    pal = pq.getpalette()[:48]
    widx = np.asarray(pq)
    q = small.quantize(palette=pq, dither=Image.Dither.NONE)
    idx = np.asarray(q)
    L = np.asarray(small.convert('L'), dtype=float)
    lo, hi = np.percentile(L, 3), np.percentile(L, 99)
    cells = []
    for r in range(ROWS):
        for c in range(COLS):
            l = (L[r, c] - lo) / max(1, hi - lo)
            sx, sy = gx[r * 8:(r + 1) * 8, c * 5:(c + 1) * 5].mean(), gy[r * 8:(r + 1) * 8, c * 5:(c + 1) * 5].mean()
            mag = (sx * sx + sy * sy) ** 0.5
            if l < 0.06: ch = 0
            elif mag > 14:  # un contour net : un trait dans son sens
                ang = (np.degrees(np.arctan2(-sy, sx)) + 90) % 180
                ch = 12 if ang < 22.5 or ang >= 157.5 else 13 if ang < 67.5 else 14 if ang < 112.5 else 15
            else: ch = 1 + min(10, int(l * 11))
            cells.append(ch << 4 | int(idx[r, c]))
    cols = ['0x%02X%02X%02X' % tuple(pal[3 * i:3 * i + 3]) for i in range(16)]
    packed = [int(widx[r, c]) << 4 | int(widx[r, c + 1]) for r in range(H2) for c in range(0, W2, 2)]
    counts = np.bincount(widx.ravel(), minlength=16)
    return cells, cols, packed, ui_colors(pal, counts)


out = ['/* Écrit par tools/art.py : les fonds de l\'accueil en ASCII (domaine public, voir tools/art.py). */',
       '#include "art.h"', 'const char art_chars[16] = "%s";' % CHARS.replace('\\', '\\\\')]
pals, uis, blobs, offs, raw = [], [], bytearray(), [], 0
for name, cx, cy in PAINTINGS:
    cells, cols, packed, ui = convert(name, cx, cy)
    pals.append('{' + ', '.join(cols) + '}')
    uis.append('{' + ', '.join(ui) + '}')
    data = bytes(cells) + bytes(packed)
    raw += len(data)
    offs.append(len(blobs)); blobs += lzss(data)
offs.append(len(blobs))
out.append('const unsigned int art_pal[ART_N][16] = {%s};' % ',\n  '.join(pals))
out.append('const unsigned int art_ui[ART_N][3] = {%s};' % ',\n  '.join(uis))
out.append('const unsigned int art_off[ART_N + 1] = {%s};' % ', '.join(map(str, offs)))
out.append('const unsigned char art_z[%d] = {%s};' % (len(blobs), ','.join(map(str, blobs))))
open(os.path.join(ROOT, 'src', 'art.c'), 'w').write('\n'.join(out) + '\n')
H = """/* Fonds en ASCII : onze œuvres du domaine public (tools/art.py), compressées. */
#ifndef ART_H
#define ART_H
#define ART_N %d
#define ART_COLS 64   /* cases de 5 x 8 px, tout l'écran */
#define ART_ROWS 30
#define ART_W2 160    /* le lavis : 2 x 2 px par point, 4 bits par point */
#define ART_H2 120
#define ART_RAW (ART_ROWS * ART_COLS + ART_H2 * ART_W2 / 2) /* une œuvre décompressée : cases, puis lavis */
extern const char art_chars[16];                 /* 0 : rien ; puis de plus en plus dense ; puis 4 traits */
extern const unsigned int art_pal[ART_N][16];    /* 0xRRGGBB */
extern const unsigned int art_ui[ART_N][3];      /* fond, accent, clair : les couleurs de l'appli pour cette œuvre */
extern const unsigned int art_off[ART_N + 1];    /* où commence chaque œuvre dans art_z */
extern const unsigned char art_z[];              /* LZSS (tools/art.py) */
#endif
"""
open(os.path.join(ROOT, 'src', 'art.h'), 'w').write(H % len(PAINTINGS))
print('src/art.c : %d tableaux, %d octets -> %d compressés' % (len(PAINTINGS), raw, len(blobs)))
