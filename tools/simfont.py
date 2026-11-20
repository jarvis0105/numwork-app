# Génère output/simfont.h : police bitmap 7x14 et 10x18 (DejaVu Sans Mono) pour l'aperçu Linux (sim/sim_linux.c).
# Les vraies polices NumWorks sont dans le firmware ; celle-ci a la même grille, pour des captures fidèles en placement.
import sys, unicodedata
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
def render(path, size, cw, ch, dy):
    f = ImageFont.truetype(path, size)
    rows = []
    for c in chars:
        im = Image.new('L', (cw, ch), 0)
        ImageDraw.Draw(im).text((cw / 2, dy), c, font=f, fill=255, anchor='ms')  # ligne de base à dy
        rows.append(im.tobytes())
    return rows
small = render(reg, 11, 7, 14, 11)
large = render(bold, 15, 10, 18, 14)
with open(out, 'w') as o:
    o.write('/* Généré par tools/simfont.py */\n')
    o.write('static const unsigned int sf_cp[%d] = {%s};\n' % (len(chars), ','.join(str(ord(c)) for c in chars)))
    o.write('static const unsigned int sf_comp[%d][3] = {%s};\n' % (len(comp), ','.join('{%d,%d,%d}' % t for t in comp)))
    for name, rows in (('sf_small', small), ('sf_large', large)):
        o.write('static const unsigned char %s[%d][%d] = {\n' % (name, len(rows), len(rows[0])))
        for r in rows: o.write('{' + ','.join(str(b) for b in r) + '},\n')
        o.write('};\n')
print(len(chars), 'glyphes')
