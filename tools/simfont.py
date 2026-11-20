# Génère output/simfont.h : police bitmap 7x14 et 10x18 pour l'aperçu Linux (sim/sim_linux.c).
# Si ../tools/epsilon-fonts/ contient LargeFont.ttf et SmallFont.ttf (dépôt numworks/epsilon,
# shared/kandinsky/fonts/epsilon/), l'aperçu utilise les vraies polices de la calculatrice, aux tailles du firmware
# (16 et 12 px) ; un caractère qui leur manque est pris dans DejaVu Sans Mono. Sinon : DejaVu Sans Mono partout.
import os, sys, unicodedata
from PIL import Image, ImageDraw, ImageFont
out = sys.argv[1]
reg = '/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf'
bold = '/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf'
chars = [chr(c) for c in range(32, 127)]
chars += list("àâäçéèêëîïôöùûüÿÀÂÄÇÉÈÊËÎÏÔÖÙÛÜœŒæÆ°±·×÷ΓΔΣΩαβγδεζηθλμπρσφω→↗↘∑√∞∫≈≤≥ᴇ⊦⋯ñõãÑ")
comp = []
for ch in chars:
    d = unicodedata.normalize('NFD', ch)
    if len(d) == 2: comp.append((ord(d[0]), ord(d[1]), ord(ch)))
def draw1(f, c):
    im = Image.new('L', (32, 32), 0)
    ImageDraw.Draw(im).text((4, 24), c, font=f, fill=255, anchor='ls')
    return im.tobytes()
def has(f, c):  # le caractère existe-t-il dans la police ? (sinon FreeType dessine le glyphe .notdef)
    return c == ' ' or draw1(f, c) != draw1(f, '\uffff')
def render(paths, cw, ch, dy):
    fonts = [ImageFont.truetype(p, s) for p, s in paths]
    rows = []
    for c in chars:
        f = next((f for f in fonts if has(f, c)), fonts[-1])
        im = Image.new('L', (cw, ch), 0)
        ImageDraw.Draw(im).text((cw / 2, dy), c, font=f, fill=255, anchor='ms')  # ligne de base à dy
        rows.append(im.tobytes())
    return rows
eps = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'epsilon-fonts')
if os.path.exists(os.path.join(eps, 'LargeFont.ttf')):
    small = render([(os.path.join(eps, 'SmallFont.ttf'), 12), (reg, 11)], 7, 14, 11)
    large = render([(os.path.join(eps, 'LargeFont.ttf'), 16), (bold, 15)], 10, 18, 14)
    print('polices Epsilon :', eps)
else:
    small = render([(reg, 11)], 7, 14, 11)
    large = render([(bold, 15)], 10, 18, 14)
with open(out, 'w') as o:
    o.write('/* Généré par tools/simfont.py */\n')
    o.write('static const unsigned int sf_cp[%d] = {%s};\n' % (len(chars), ','.join(str(ord(c)) for c in chars)))
    o.write('static const unsigned int sf_comp[%d][3] = {%s};\n' % (len(comp), ','.join('{%d,%d,%d}' % t for t in comp)))
    for name, rows in (('sf_small', small), ('sf_large', large)):
        o.write('static const unsigned char %s[%d][%d] = {\n' % (name, len(rows), len(rows[0])))
        for r in rows: o.write('{' + ','.join(str(b) for b in r) + '},\n')
        o.write('};\n')
print(len(chars), 'glyphes')
