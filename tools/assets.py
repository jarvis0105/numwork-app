# Génère src/assets.c : icônes Lucide (ISC), Archimède (tools/archimede.py), et la police Geist SemiBold (SIL OFL) des titres.
# Alpha sur 4 bits (16 niveaux) ; l'appli mélange couleur et fond au dessin.
# Pour la taille : Archimède = une image de base + seulement la zone qui change pour chaque expression ; seuls les caractères
# qui apparaissent dans un titre sont gardés dans la police (les autres s'affichent en police NumWorks).
# Usage : python3 tools/assets.py <dossier_png> <Geist-SemiBold.ttf>
import sys, os, re, glob, unicodedata
from PIL import Image, ImageFont, ImageDraw
icons_dir, ttf = sys.argv[1], sys.argv[2]
root = os.path.join(os.path.dirname(__file__), '..')
ICONS = ['house', 'search', 'calculator', 'sigma', 'book-open', 'settings', 'gamepad-2', 'flask-conical', 'code',
         'trending-up', 'file-text', 'graduation-cap', 'folder', 'lightbulb', 'history']
sys.path.insert(0, os.path.dirname(__file__))
import archimede
def a4(im): return [min(15, (v + 8) // 17) for v in im.split()[-1].tobytes()]
def pack(vals):
    if len(vals) % 2: vals = vals + [0]
    return bytes((vals[i] << 4) | vals[i + 1] for i in range(0, len(vals), 2))
blob, icons, layers = bytearray(), [], []
for n in ICONS:
    im = Image.open(os.path.join(icons_dir, n + '.png')).convert('RGBA')
    icons.append((len(blob), im.size[0]))
    blob += pack(a4(im))
gbase, gpatches = archimede.build()  # 1 octet par pixel : couleur de palette (4 bits) + transparence (4 bits)
guide_bytes = bytearray(gbase)
patch_info = []
for x, y, w, h, data in gpatches:
    patch_info.append((len(guide_bytes), x, y, w, h))
    guide_bytes += bytes(data)
# ---- caractères utilisés dans les titres ----
used = set('0123456789 .,:;!?()-+=/\'²³')
def add(s): used.update(unicodedata.normalize('NFC', s))
for f in glob.glob(os.path.join(root, 'content', '*.txt')) + glob.glob(os.path.join(root, 'cours', '*.txt')):
    for l in open(f, encoding='utf8'):
        m = re.match(r'^(#+|=|@@)\s+(?:!\w+\s+)?(.*)$', l.rstrip('\n'))
        if m: add(m.group(2))
for f in ('main.c', 'solvers.c'):  # titres de section des résultats ("= ...") et chaînes de l'interface
    src = open(os.path.join(root, 'src', f), encoding='utf8').read()
    for m in re.finditer(r'(?:"|\\n)= ([^"\\]*)', src): add(m.group(1))
    if f == 'main.c':
        for m in re.finditer(r'"([^"\\]{1,40})"', src): add(m.group(1))
    else:
        for m in re.finditer(r'\{"\w+", "([^"]*)"', src): add(m.group(1))  # titres des calculateurs
H, SIZE, BASE = 18, 15, 14
font = ImageFont.truetype(ttf, SIZE)
chars = [chr(c) for c in range(32, 127)] + list("àâäçéèêëîïôöùûüÿœæÀÂÄÇÉÈÊËÎÏÔÖÙÛÜŒÆ²³×→≈’«»·°–—…ΔπΣ√∞≤≥")
def mask(ch):
    im = Image.new('L', (40, H), 0)
    ImageDraw.Draw(im).text((4, BASE), ch, font=font, fill=255, anchor='ls')
    return im
missing = mask('').tobytes()
glyphs, gblob = [], bytearray()
for ch in chars:
    if ch not in used: continue
    m = mask(ch)
    if ch != ' ' and m.tobytes() == missing: continue
    adv = max(1, round(font.getlength(ch)))
    glyphs.append((ord(ch), adv, len(gblob)))
    gblob += pack([min(15, (v + 8) // 17) for v in m.crop((4, 0, 4 + adv, H)).tobytes()])
comp = []
for cp, _, _ in glyphs:
    d = unicodedata.normalize('NFD', chr(cp))
    if len(d) == 2: comp.append((ord(d[0]), ord(d[1]), cp))
def carr(b): return ',\n'.join(','.join(str(x) for x in b[i:i + 32]) for i in range(0, len(b), 32))
with open(os.path.join(root, 'src', 'assets.c'), 'w') as o:
    o.write('/* Généré par tools/assets.py : ne pas modifier à la main.\n')
    o.write('   Icônes : Lucide (lucide.dev, licence ISC). Archimède : tools/assets/archimede.js.\n')
    o.write('   Police des titres : Geist SemiBold 15 px (Vercel, SIL Open Font License 1.1), réduite aux caractères utilisés. */\n#include "assets.h"\n\n')
    o.write('const unsigned char icon_bits[] = {\n%s};\n' % carr(blob))
    o.write('const IconInfo icon_info[ICON_COUNT] = {%s};\n' % ', '.join('{%d, %d}' % t for t in icons))
    o.write('const unsigned char guide_bits[] = {\n%s};\n' % carr(guide_bytes))
    o.write('const PatchInfo guide_patches[2] = {%s};\n' % ', '.join('{%d, %d, %d, %d, %d}' % t for t in patch_info))
    o.write('const unsigned int guide_palette[%d] = {%s};\n' % (len(archimede.PAL), ', '.join('0x%02X%02X%02X' % c for c in archimede.PAL)))
    o.write('const unsigned char title_bits[] = {\n%s};\n' % carr(gblob))
    o.write('const TitleGlyph title_glyphs[] = {\n%s};\n' % ',\n'.join('{%d, %d, %d}' % g for g in glyphs))
    o.write('const int title_glyph_count = %d;\n' % len(glyphs))
    o.write('const unsigned short title_comp[][3] = {%s};\n' % ', '.join('{%d, %d, %d}' % c for c in comp))
    o.write('const int title_comp_count = %d;\n' % len(comp))
with open(os.path.join(root, 'src', 'assets.h'), 'w') as o:
    o.write('/* Généré par tools/assets.py */\n#ifndef ASSETS_H\n#define ASSETS_H\n')
    o.write('enum { %s, ICON_COUNT };\n' % ', '.join('ICON_' + n.upper().replace('-', '_') for n in ICONS))
    o.write('/* Archimède : image de base (il explique) et, pour les deux autres expressions, la zone qui change */\n')
    o.write('enum { GUIDE_EXPLIQUE = 0, GUIDE_ENCOURAGE = 1, GUIDE_ERREUR = 2, GUIDE_W = %d, GUIDE_H = %d };\n' % (archimede.W, archimede.H))
    o.write('typedef struct { unsigned short off; unsigned char size; } IconInfo;\n')
    o.write('typedef struct { unsigned short off; unsigned char x, y, w, h; } PatchInfo;\n')
    o.write('typedef struct { unsigned short cp; unsigned char adv; unsigned short off; } TitleGlyph;\n')
    o.write('#define TITLE_H %d\n' % H)
    o.write('extern const unsigned char icon_bits[], title_bits[];\nextern const IconInfo icon_info[ICON_COUNT];\nextern const unsigned char guide_bits[];\nextern const PatchInfo guide_patches[2];\nextern const unsigned int guide_palette[];\n')
    o.write('extern const TitleGlyph title_glyphs[];\nextern const int title_glyph_count, title_comp_count;\nextern const unsigned short title_comp[][3];\n#endif\n')
print(f'{len(icons)} icônes : {len(blob)} o ; Archimède (3 expressions) : {len(guide_bytes)} o ; police : {len(glyphs)} glyphes, {len(gblob)} o')
print('absents (police NumWorks) :', ''.join(sorted(c for c in used if c not in {chr(g[0]) for g in glyphs} and c.strip())))
