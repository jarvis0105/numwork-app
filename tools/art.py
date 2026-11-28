#!/usr/bin/env python3
"""Fonds de Nova : une œuvre du domaine public par thème, en ASCII (grille de l'intro : 64 x 30 cases de 5 x 8 px).
  - Sombre : La Nuit étoilée, Vincent van Gogh, 1889 (art/nuit-etoilee.jpg, Wikimedia Commons)
  - Néo-brutal : La Grande Vague de Kanagawa, Hokusai, vers 1831 (art/grande-vague.jpg, Wikimedia Commons)
  - Terminal : La Joconde, Léonard de Vinci, vers 1503-1519 (art/joconde.jpg, Wikimedia Commons), teintée en phosphore par l'appli
  - Néon : L'Ange déchu, Alexandre Cabanel, 1847 (art/ange-dechu.jpg, Wikimedia Commons)
Chaque case : un caractère (lumière, ou trait suivant les contours) et une couleur parmi 16 tirées du tableau.
Sortie : src/art.c. Usage : python3 tools/art.py"""
import os
from PIL import Image, ImageEnhance, ImageFilter
import numpy as np

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
COLS, ROWS = 64, 30            # tout l'écran : 320 x 240 px
W2, H2 = 160, 120              # le lavis : un point de couleur pour 2 x 2 pixels
CHARS = " .:;=+*xo%#@-/|\\"  # 0 : rien ; 1-11 : de plus en plus dense ; 12-15 : traits (contours)
PAINTINGS = [('nuit-etoilee.jpg', 0.5, 0.5), ('grande-vague.jpg', 0.5, 0.5), ('joconde.jpg', 0.5, 0.3), ('ange-dechu.jpg', 0.42, 0.5)]
# (fichier, centre du cadrage en x, en y) ; dans l'ordre des thèmes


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
    return cells, cols, packed


out = ['/* Écrit par tools/art.py : les fonds de l\'accueil en ASCII (domaine public, voir tools/art.py). */',
       '#include "art.h"', 'const char art_chars[16] = "%s";' % CHARS.replace('\\', '\\\\')]
pals, grids, washes = [], [], []
for name, cx, cy in PAINTINGS:
    cells, cols, packed = convert(name, cx, cy)
    pals.append('{' + ', '.join(cols) + '}')
    grids.append('{' + ','.join(str(v) for v in cells) + '}')
    washes.append('{' + ','.join(str(v) for v in packed) + '}')
out.append('const unsigned int art_pal[ART_N][16] = {%s};' % ',\n  '.join(pals))
out.append('const unsigned char art_cells[ART_N][ART_ROWS * ART_COLS] = {%s};' % ',\n  '.join(grids))
out.append('const unsigned char art_wash[ART_N][ART_H2 * ART_W2 / 2] = {%s};' % ',\n  '.join(washes))
open(os.path.join(ROOT, 'src', 'art.c'), 'w').write('\n'.join(out) + '\n')
open(os.path.join(ROOT, 'src', 'art.h'), 'w').write('''/* Fonds en ASCII, une œuvre du domaine public par thème (tools/art.py). */
#ifndef ART_H
#define ART_H
#define ART_N 4       /* une par thème : Sombre, Néo-brutal, Terminal, Néon */
#define ART_COLS 64   /* cases de 5 x 8 px, tout l'écran */
#define ART_ROWS 30
#define ART_W2 160    /* le lavis : 2 x 2 px par point, 4 bits par point */
#define ART_H2 120
extern const char art_chars[16];                 /* 0 : rien ; puis de plus en plus dense ; puis 4 traits */
extern const unsigned int art_pal[ART_N][16];    /* 0xRRGGBB */
extern const unsigned char art_cells[ART_N][ART_ROWS * ART_COLS]; /* caractère << 4 | couleur */
extern const unsigned char art_wash[ART_N][ART_H2 * ART_W2 / 2];  /* deux points par octet (gauche en haut) */
#endif
''')
print('src/art.c : %d tableaux' % len(PAINTINGS))
