#!/usr/bin/env python3
"""Fonds de l'accueil de Nova : neuf œuvres du domaine public (Wikimedia Commons, art/) :
La Nuit étoilée (Van Gogh, 1889), La Grande Vague de Kanagawa (Hokusai, vers 1831), Les Hasards heureux de l'escarpolette (Fragonard, 1767),
L'Ange déchu (Cabanel, 1847), La Jeune Fille à la perle (Vermeer, vers 1665), Le Voyageur contemplant une mer de
nuages (Friedrich, vers 1818), La Neuvième Vague (Aïvazovski, 1850), Diogène (Gérôme, 1860), Hercule et Achéloüs (Guido Reni, vers 1620).
Chaque œuvre : 160 x 120 points de 32 couleurs (5 bits), que l'appli agrandit en lissant (pas de rendu ASCII : moins de
bruit sur un écran de 320 x 240). Compressée (LZSS) : l'appli ne décompresse que celle choisie.
Cadrage : un point focal (cx, cy) et un zoom par tableau, pour que le sujet tombe dans le haut de l'écran (les boutons
sont en bas) ; au-delà des bords du tableau, on prolonge par une couleur sombre.
Sortie : src/art.c, src/art.h. Usage : python3 tools/art.py [aperçu.png]"""
import os, sys
from PIL import Image, ImageEnhance, ImageFilter
import numpy as np

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
W2, H2 = 160, 120  # un point de couleur pour 2 x 2 pixels
# (fichier, point focal x, y (fraction de l'image), zoom : 1 = le plus grand cadre 4:3 dans l'image, > 1 = on recule,
#  et en option un éclaircissement)
# les quatre premières gardent leur numéro (réglages déjà enregistrés)
PAINTINGS = [('nuit-etoilee.jpg', 0.5, 0.5, 1), ('grande-vague.jpg', 0.5, 0.5, 1), ('escarpolette.jpg', 0.52, 0.72, 0.85, 1.12),
             ('ange-dechu.jpg', 0.42, 0.5, 1), ('jeune-fille-perle.jpg', 0.5, 0.46, 1), ('voyageur.jpg', 0.5, 0.55, 1),
             ('neuvieme-vague.jpg', 0.5, 0.5, 1), ('diogene.jpg', 0.38, 0.56, 0.86), ('hercule-reni.jpg', 0.55, 0.34, 1, 1.2)]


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
    cs = [(tuple(pal[3 * i:3 * i + 3]), counts[i]) for i in range(32)]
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


def convert(name, cx, cy, zoom, bright=1.0):
    im = Image.open(os.path.join(ROOT, 'art', name)).convert('RGB')
    w, h = im.size
    cw, ch = min(w, h * 4 / 3) * zoom, min(h, w * 3 / 4) * zoom  # cadre 4:3, comme l'écran
    x0, y0 = cx * w - cw / 2, cy * h - ch / 2
    if zoom <= 1:  # dans l'image : on reste dedans
        x0, y0 = max(0, min(w - cw, x0)), max(0, min(h - ch, y0))
    edge = np.asarray(im, dtype=float)
    pad = tuple(int(v * 0.45) for v in np.concatenate([edge[:, :8].reshape(-1, 3), edge[:, -8:].reshape(-1, 3)]).mean(0))
    canvas = Image.new('RGB', (int(cw), int(ch)), pad)  # au-delà du tableau : sa couleur de bord, assombrie
    canvas.paste(im, (int(-x0), int(-y0)))
    im = ImageEnhance.Contrast(ImageEnhance.Color(ImageEnhance.Brightness(canvas).enhance(bright)).enhance(1.25)).enhance(1.1)
    wash = im.resize((W2, H2), Image.LANCZOS)
    # 32 couleurs, sans tramage (pas de grain) : assez pour que la peau des visages n'ait pas d'aplats ; l'appli lisse
    pq = wash.quantize(32, method=Image.Quantize.MEDIANCUT, kmeans=4, dither=Image.Dither.NONE)  # (affiné par k-moyennes)
    pal = (pq.getpalette() + [0] * 96)[:96]
    widx = np.asarray(pq)
    cols = ['0x%02X%02X%02X' % tuple(pal[3 * i:3 * i + 3]) for i in range(32)]
    bits = 0; nb = 0; packed = []  # 5 bits par point, le premier dans les bits de poids fort
    for v in widx.ravel():
        bits = bits << 5 | int(v); nb += 5
        while nb >= 8: nb -= 8; packed.append(bits >> nb & 255)
    if nb: packed.append(bits << (8 - nb) & 255)
    counts = np.bincount(widx.ravel(), minlength=32)
    # clarté du bas de l'écran (là où sont les boutons) : l'appli assombrit davantage les boutons sur un tableau clair
    lum = np.array([0.299 * pal[3 * i] + 0.587 * pal[3 * i + 1] + 0.114 * pal[3 * i + 2] for i in range(32)])
    light = int(lum[widx[H2 // 2:]].mean())
    return cols, packed, ui_colors(pal, counts), light, wash


out = ['/* Écrit par tools/art.py : les fonds de l\'accueil (domaine public, voir tools/art.py). */', '#include "art.h"']
pals, uis, lights, blobs, offs, raw, previews = [], [], [], bytearray(), [], 0, []
for name, cx, cy, zoom, *br in PAINTINGS:
    cols, packed, ui, light, wash = convert(name, cx, cy, zoom, *br)
    pals.append('{' + ', '.join(cols) + '}')
    uis.append('{' + ', '.join(ui) + '}')
    lights.append(str(light))
    data = bytes(packed)
    raw += len(data)
    offs.append(len(blobs)); blobs += lzss(data)
    previews.append(wash)
offs.append(len(blobs))
out.append('const unsigned int art_pal[ART_N][32] = {%s};' % ',\n  '.join(pals))
out.append('const unsigned int art_ui[ART_N][3] = {%s};' % ',\n  '.join(uis))
out.append('const unsigned char art_light[ART_N] = {%s};' % ', '.join(lights))
out.append('const unsigned int art_off[ART_N + 1] = {%s};' % ', '.join(map(str, offs)))
out.append('const unsigned char art_z[%d] = {%s};' % (len(blobs), ','.join(map(str, blobs))))
open(os.path.join(ROOT, 'src', 'art.c'), 'w').write('\n'.join(out) + '\n')
H = """/* Fonds de l'accueil : neuf œuvres du domaine public (tools/art.py), compressées. */
#ifndef ART_H
#define ART_H
#define ART_N %d
#define ART_W2 160    /* 2 x 2 px par point, 5 bits par point (32 couleurs), agrandi en lissant */
#define ART_H2 120
#define ART_RAW (ART_H2 * ART_W2 * 5 / 8) /* une œuvre décompressée */
extern const unsigned int art_pal[ART_N][32];    /* 0xRRGGBB */
extern const unsigned int art_ui[ART_N][3];      /* fond sombre, (accent), clair : tirés de l'œuvre */
extern const unsigned char art_light[ART_N];     /* clarté moyenne du bas de l'écran (0-255) */
extern const unsigned int art_off[ART_N + 1];    /* où commence chaque œuvre dans art_z */
extern const unsigned char art_z[];              /* LZSS (tools/art.py) */
#endif
"""
open(os.path.join(ROOT, 'src', 'art.h'), 'w').write(H % len(PAINTINGS))
print('src/art.c : %d tableaux, %d octets -> %d compressés' % (len(PAINTINGS), raw, len(blobs)))
if len(sys.argv) > 1:  # aperçu : chaque tableau en 320 x 240 lissé, avec la place des boutons
    from PIL import ImageDraw
    sheet = Image.new('RGB', (320 * 3, 240 * 3))
    for k, wsh in enumerate(previews):
        im = wsh.resize((320, 240), Image.BILINEAR)
        d = ImageDraw.Draw(im, 'RGBA')
        for (x, y, ww, hh) in [(8, 8, 264, 30), (280, 8, 32, 30), (8, 120, 148, 52), (164, 120, 148, 52), (8, 180, 148, 52), (164, 180, 148, 52)]:
            d.rounded_rectangle((x, y, x + ww, y + hh), 12, fill=(10, 12, 18, 150), outline=(255, 255, 255, 120))
        sheet.paste(im, ((k % 3) * 320, (k // 3) * 240))
    sheet.save(sys.argv[1])
