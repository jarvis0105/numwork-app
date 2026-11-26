#!/usr/bin/env python3
"""Fonds de l'accueil : deux tableaux du domaine public, en ASCII (grille de l'intro : 64 x 30 cases de 5 x 8 px).
  - La Nuit étoilée, Vincent van Gogh, 1889 (art/nuit-etoilee.jpg, Wikimedia Commons, Google Art Project)
  - L'Ange déchu, Alexandre Cabanel, 1847 (art/ange-dechu.jpg, Wikimedia Commons)
Chaque case : un caractère (lumière, ou trait suivant les contours) et une couleur parmi 16 tirées du tableau.
Sortie : src/art.c. Usage : python3 tools/art.py"""
import os
from PIL import Image, ImageEnhance, ImageFilter
import numpy as np

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
COLS, ROWS = 56, 28            # la zone de contenu, à droite de la barre : 280 x 224 px
W2, H2 = 140, 112              # le lavis : un point de couleur pour 2 x 2 pixels
CHARS = " .:;=+*xo%#@-/|\\"  # 0 : rien ; 1-11 : de plus en plus dense ; 12-15 : traits (contours)
PAINTINGS = [('nuit-etoilee.jpg', 0.5), ('ange-dechu.jpg', 0.42)]  # (fichier, centre horizontal du cadrage)


def convert(name, cx):
    im = Image.open(os.path.join(ROOT, 'art', name)).convert('RGB')
    w, h = im.size
    cw = min(w, int(h * 280 / 224))  # cadrage comme la zone de contenu
    x0 = max(0, min(w - cw, int(cx * w - cw / 2)))
    im = im.crop((x0, 0, x0 + cw, h))
    im = ImageEnhance.Color(im).enhance(1.25)
    big = im.resize((COLS * 5, ROWS * 8), Image.LANCZOS)
    a = np.asarray(big, dtype=float)
    lum = a @ np.array([0.299, 0.587, 0.114])
    gy, gx = np.gradient(np.asarray(Image.fromarray(lum.astype(np.uint8)).filter(ImageFilter.GaussianBlur(2)), dtype=float))
    small = big.resize((COLS, ROWS), Image.BOX)
    wash = im.resize((W2, H2), Image.LANCZOS)
    pq = wash.quantize(16, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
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
            elif mag > 9:  # un contour : un trait dans son sens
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
for name, cx in PAINTINGS:
    cells, cols, packed = convert(name, cx)
    pals.append('{' + ', '.join(cols) + '}')
    grids.append('{' + ','.join(str(v) for v in cells) + '}')
    washes.append('{' + ','.join(str(v) for v in packed) + '}')
out.append('const unsigned int art_pal[ART_N][16] = {%s};' % ',\n  '.join(pals))
out.append('const unsigned char art_cells[ART_N][ART_ROWS * ART_COLS] = {%s};' % ',\n  '.join(grids))
out.append('const unsigned char art_wash[ART_N][ART_H2 * ART_W2 / 2] = {%s};' % ',\n  '.join(washes))
open(os.path.join(ROOT, 'src', 'art.c'), 'w').write('\n'.join(out) + '\n')
open(os.path.join(ROOT, 'src', 'art.h'), 'w').write('''/* Fonds de l'accueil en ASCII : La Nuit étoilée (Van Gogh, 1889), L'Ange déchu (Cabanel, 1847). tools/art.py */
#ifndef ART_H
#define ART_H
#define ART_N 2
#define ART_COLS 56   /* cases de 5 x 8 px, à partir de x = 44 (à droite de la barre) */
#define ART_ROWS 28
#define ART_W2 140    /* le lavis : 2 x 2 px par point, 4 bits par point */
#define ART_H2 112
extern const char art_chars[16];                 /* 0 : rien ; puis de plus en plus dense ; puis 4 traits */
extern const unsigned int art_pal[ART_N][16];    /* 0xRRGGBB */
extern const unsigned char art_cells[ART_N][ART_ROWS * ART_COLS]; /* caractère << 4 | couleur */
extern const unsigned char art_wash[ART_N][ART_H2 * ART_W2 / 2];  /* deux points par octet (gauche en haut) */
#endif
''')
print('src/art.c : %d tableaux' % len(PAINTINGS))
