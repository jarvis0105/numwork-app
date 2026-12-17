# Génère src/assets.c : icônes Lucide (ISC), Archimède (tools/archimede.py), et la police Geist (SIL OFL) en trois tailles :
# SemiBold 15 (en-têtes), SemiBold 13 (titres de carte, bouton EXE), Medium 11 (touches, libellés),
# SemiBold 22 réduite aux chiffres (grand résultat de « Les réponses »). Geist-Medium.ttf est
# pris dans le même dossier que Geist-SemiBold.ttf.
# Alpha sur 4 bits (16 niveaux) ; l'appli mélange couleur et fond au dessin.
# Pour la taille : Archimède = une image de base + seulement la zone qui change pour chaque expression ; seuls les caractères
# qui apparaissent dans un titre sont gardés dans la police (les autres s'affichent en police NumWorks).
# Usage : python3 tools/assets.py <dossier_png> <Geist-SemiBold.ttf>
import sys, os, re, glob, unicodedata
from PIL import Image, ImageFont, ImageDraw
icons_dir, ttf = sys.argv[1], sys.argv[2]
root = os.path.join(os.path.dirname(__file__), '..')
ICONS = ['house', 'search', 'calculator', 'sigma', 'book-open', 'settings', 'gamepad-2', 'code',
         'trending-up', 'file-text', 'graduation-cap', 'folder', 'lightbulb', 'history', 'star',
         'clock', 'hard-drive', 'info', 'rotate-ccw', 'moon', 'numr']
sys.path.insert(0, os.path.dirname(__file__))
import archimede
def a4(im): return [min(15, (v + 8) // 17) for v in im.split()[-1].tobytes()]
def pack(vals):
    if len(vals) % 2: vals = vals + [0]
    return bytes((vals[i] << 4) | vals[i + 1] for i in range(0, len(vals), 2))
def rle(vals):  # police des titres : un 0 suivi de n = n + 1 zéros (1 à 16) ; les autres niveaux tels quels
    out, i = [], 0
    while i < len(vals):
        if vals[i]:
            out.append(vals[i]); i += 1
            continue
        j = i
        while j < len(vals) and not vals[j] and j - i < 16: j += 1
        out += [0, j - i - 1]; i = j
    return pack(out)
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
used = set('0123456789 .,:;!?()-+=/\'²³≈')  # ≈ : nom du grand résultat (« a ≈ »)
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
        for m in re.finditer(r'\{"\w+", "[^"]*", "[^"]*", \d+, \{([^}]*)\}', src):  # libellés des champs
            for lab in re.findall(r'"([^"]*)"', m.group(1)): add(lab + ' =')
chars = [chr(c) for c in range(32, 127)] + list("àâäçéèêëîïôöùûüÿœæÀÂÄÇÉÈÊËÎÏÔÖÙÛÜŒÆ²³×→≈’«»·°–—…ΔπΣ√∞≤≥−€≠∩∪⊂")
# texte courant (fiches, résultats) : tous les caractères des fiches et des calculateurs
body = set()
for f in glob.glob(os.path.join(root, 'content', '*.txt')) + glob.glob(os.path.join(root, 'cours', '*.txt')) + \
         [os.path.join(root, 'src', 'solvers.c'), os.path.join(root, 'src', 'main.c')]:
    body.update(c for c in unicodedata.normalize('NFC', open(f, encoding='utf8').read()) if ord(c) > 126 and unicodedata.category(c)[0] != 'M')
chars += sorted(body - set(chars))
# Caractères absents de Geist (grec, ∈, ⇔...) : pris dans Inter (même graisse), sinon DejaVu Sans, pour ne jamais
# basculer tout un texte dans la police NumWorks.
FALLBACK = {'SemiBold': ['/usr/share/fonts/opentype/inter/Inter-SemiBold.otf'], 'Medium': ['/usr/share/fonts/opentype/inter/Inter-Medium.otf'],
            'Regular': ['/usr/share/fonts/opentype/inter/Inter-Regular.otf']}
DEJAVU = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
# (nom, fichier, taille px, hauteur de la boîte, ligne de base). Toutes les boîtes se posent sur la même ligne de base
# que les en-têtes (14 px sous le haut d'une boîte de 18) : l'appli décale y de 14 - base.
# Texte des fiches et des résultats : IBM Plex Sans Regular 13 (SIL OFL), @fontsource/ibm-plex-sans@5.3.1 installé à côté de geist
PLEX = os.path.join(os.path.dirname(ttf), '..', '..', '..', '..', '@fontsource', 'ibm-plex-sans', 'files', 'ibm-plex-sans-')
HERO = set('0123456789.,-−+%€/°:_ ')  # grand résultat et horloge : chiffres et quelques signes seulement
FONTS = [('title', ttf, 15, 18, 14, None),
         ('card', ttf, 13, 16, 12, None),
         ('ui', os.path.join(os.path.dirname(ttf), 'Geist-Medium.ttf'), 11, 14, 11, None),
         ('hero', ttf, 22, 26, 21, HERO),
         ('row', os.path.join(os.path.dirname(ttf), 'Geist-Regular.ttf'), 13, 16, 12, set(chars)),  # lignes de liste, texte courant
         ('small', os.path.join(os.path.dirname(ttf), 'Geist-Regular.ttf'), 11, 14, 11, set(chars)),  # sous-titres, légendes
         ('body', PLEX + 'latin-400-normal.woff', 13, 16, 12, set(chars))]  # texte des fiches et des résultats : IBM Plex Sans
fonts_out, gblob, all_cps = [], bytearray(), set()
for name, path, size, H, BASE, only in FONTS:
    m = re.search(r'Geist-(\w+)\.ttf', path)
    weight = m.group(1) if m else 'Regular'
    extra = [PLEX + 'latin-ext-400-normal.woff', PLEX + 'greek-400-normal.woff'] if path.startswith(PLEX) else []
    fonts = [ImageFont.truetype(f, size) for f in [path] + extra + FALLBACK.get(weight, []) + [DEJAVU] if os.path.exists(f)]
    def mask(font, ch):
        im = Image.new('L', (40, H), 0)
        ImageDraw.Draw(im).text((4, BASE), ch, font=font, fill=255, anchor='ls')
        return im
    glyphs = []
    for ch in chars:
        if ch not in (only or used): continue
        for font in fonts:
            m = mask(font, ch)
            if ch == ' ' or m.tobytes() not in (mask(font, '').tobytes(), mask(font, '\uffff').tobytes(), mask(font, '\ue000').tobytes()): break
        else: continue
        adv = max(1, round(font.getlength(ch)))
        glyphs.append((ord(ch), adv, len(gblob)))
        gblob += rle([min(15, (v + 8) // 17) for v in m.crop((4, 0, 4 + adv, H)).tobytes()])
    fonts_out.append((name, H, BASE, glyphs))
    all_cps.update(g[0] for g in glyphs)
glyphs = [g for f in fonts_out for g in f[3]]
comp = []
for cp in sorted(all_cps):
    d = unicodedata.normalize('NFD', chr(cp))
    if len(d) == 2: comp.append((ord(d[0]), ord(d[1]), cp))
def carr(b): return ',\n'.join(','.join(str(x) for x in b[i:i + 32]) for i in range(0, len(b), 32))
with open(os.path.join(root, 'src', 'assets.c'), 'w') as o:
    o.write('/* Généré par tools/assets.py : ne pas modifier à la main.\n')
    o.write('   Icônes : Lucide (lucide.dev, licence ISC). Archimède : tools/assets/archimede.js.\n')
    o.write('   Police : Geist SemiBold 15 et 13 px, Medium 11 px, Regular 13 et 11 px (Vercel, SIL Open Font License 1.1), réduite aux caractères utilisés. */\n#include "assets.h"\n\n')
    o.write('const unsigned char icon_bits[] = {\n%s};\n' % carr(blob))
    o.write('const IconInfo icon_info[ICON_COUNT] = {%s};\n' % ', '.join('{%d, %d}' % t for t in icons))
    o.write('const unsigned char guide_bits[] = {\n%s};\n' % carr(guide_bytes))
    o.write('const PatchInfo guide_patches[2] = {%s};\n' % ', '.join('{%d, %d, %d, %d, %d}' % t for t in patch_info))
    o.write('const unsigned int guide_palette[%d] = {%s};\n' % (len(archimede.PAL), ', '.join('0x%02X%02X%02X' % c for c in archimede.PAL)))
    o.write('const unsigned char title_bits[] = {\n%s};\n' % carr(gblob))
    for name, H, BASE, gl in fonts_out:
        o.write('static const TitleGlyph %s_glyphs[] = {\n%s};\n' % (name, ',\n'.join('{%d, %d, %d}' % g for g in gl)))
        o.write('const GeistFont geist_%s = {%s_glyphs, %d, %d, %d};\n' % (name, name, len(gl), H, BASE))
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
    o.write('typedef struct { const TitleGlyph *glyphs; short count; unsigned char h, base; } GeistFont; /* base : ligne de base */\n')
    o.write('#define TITLE_H %d /* hauteur de boîte la plus grande */\n' % max(f[1] for f in fonts_out))
    o.write('extern const unsigned char icon_bits[], title_bits[];\nextern const IconInfo icon_info[ICON_COUNT];\nextern const unsigned char guide_bits[];\nextern const PatchInfo guide_patches[2];\nextern const unsigned int guide_palette[];\n')
    o.write('extern const GeistFont geist_title, geist_card, geist_ui, geist_hero, geist_row, geist_small, geist_body;\nextern const int title_comp_count;\nextern const unsigned short title_comp[][3];\n#endif\n')
print(f'{len(icons)} icônes : {len(blob)} o ; Archimède (3 expressions) : {len(guide_bytes)} o ; police : {len(glyphs)} glyphes, {len(gblob)} o')
for name, H, BASE, gl in fonts_out: print(f'  {name} : {len(gl)} glyphes')
print('absents (police NumWorks) :', ''.join(sorted(c for c in used if c not in {chr(g[0]) for g in glyphs} and c.strip())))
