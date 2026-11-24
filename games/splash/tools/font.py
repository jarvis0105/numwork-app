#!/usr/bin/env python3
"""Polices de Splash (Geist, SIL OFL) en glyphes lissés de 4 bits -> font_data.h.
python3 tools/font.py <dossier des .ttf de Geist> > font_data.h"""
import sys, os
from PIL import Image, ImageDraw, ImageFont

D = sys.argv[1]
ASCII = ''.join(chr(c) for c in range(32, 127)) + 'éèàçêÉù'
BIG = ' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZer!/'
FONTS = [('S', 'Geist-SemiBold.ttf', 12, ASCII), ('M', 'Geist-Bold.ttf', 17, ASCII), ('L', 'Geist-Black.ttf', 40, BIG)]

out = ['/* Écrit par tools/font.py : Geist (Vercel, SIL Open Font License 1.1), lissée sur 16 niveaux. */',
       '#include <stdint.h>',
       'typedef struct { uint16_t code; uint8_t w, h, adv; int8_t x, y; uint32_t off; } SGlyph;',
       'typedef struct { const SGlyph *g; const uint8_t *bits; uint8_t n, height, ascent; } SFont;']
for name, ttf, size, chars in FONTS:
    f = ImageFont.truetype(os.path.join(D, ttf), size)
    asc, desc = f.getmetrics()
    glyphs, bits = [], bytearray()
    for ch in chars:
        adv = round(f.getlength(ch))
        box = f.getbbox(ch)
        if ch == ' ' or box[2] <= box[0]:
            glyphs.append((ord(ch), 0, 0, adv, 0, 0, len(bits)))
            continue
        x0, y0, x1, y1 = box
        im = Image.new('L', (x1 - x0, y1 - y0), 0)
        ImageDraw.Draw(im).text((-x0, -y0), ch, font=f, fill=255)
        w, h = im.size
        px = [round(v / 17) for v in im.tobytes()]
        if len(px) & 1: px.append(0)
        off = len(bits)
        for i in range(0, len(px), 2): bits.append(px[i] << 4 | px[i + 1])
        glyphs.append((ord(ch), w, h, adv, x0, y0, off))
    out.append('static const SGlyph glyphs_%s[] = {' % name)
    out.append(',\n'.join('  {%d, %d, %d, %d, %d, %d, %d}' % g for g in glyphs) + '};')
    out.append('static const uint8_t bits_%s[] = {' % name)
    for i in range(0, len(bits), 24): out.append('  ' + ', '.join(str(b) for b in bits[i:i + 24]) + ',')
    out.append('};')
    out.append('static const SFont FONT_%s = {glyphs_%s, bits_%s, %d, %d, %d};' % (name, name, name, len(glyphs), asc + desc, asc))
    print('%s : %d glyphes, %d octets' % (name, len(glyphs), len(bits)), file=sys.stderr)
print('\n'.join(out))
