# Archimède, le guide de NumR (d'après le personnage de référence d'AxiomScience) : dessiné ici en formes simples,
# rendu en 4x puis réduit (bords lissés), puis réduit à une palette de 16 couleurs + 16 niveaux de transparence.
# Usage direct : python3 tools/archimede.py <dossier> -> aperçus PNG.
from PIL import Image, ImageDraw
W, H, K = 40, 56, 4
PAL = [(0, 0, 0), (242, 163, 140), (222, 136, 115), (138, 140, 146), (108, 110, 117), (176, 178, 184), (255, 255, 255),
       (222, 228, 236), (25, 27, 32), (22, 184, 232), (8, 120, 209), (190, 90, 85), (16, 38, 74)]
SKIN, SKIN2, BEARD, BEARD2, HAIR, WHITE, TOGA2, INK, CYAN, BLUE, MOUTH, NAVY = range(1, 13)

def draw(pose):
    im = Image.new('RGBA', (W * K, H * K), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    c = lambda i: PAL[i] + (255,)
    s = lambda *v: [x * K for x in v]
    E = lambda box, col, **kw: d.ellipse(s(*box), fill=c(col), **kw)
    Rr = lambda box, r, col, **kw: d.rounded_rectangle(s(*box), radius=r * K, fill=c(col), **kw)
    P = lambda pts, col: d.polygon([(x * K, y * K) for x, y in pts], fill=c(col))
    L = lambda pts, col, w: d.line([(x * K, y * K) for x, y in pts], fill=c(col), width=round(w * K), joint='curve')
    # jambes et pieds
    Rr((13, 45, 16, 53), 1.2, SKIN); Rr((19.6, 45, 22.6, 53), 1.2, SKIN)
    E((11.6, 51.6, 16.6, 54.6), SKIN); E((19.4, 51.6, 24.4, 54.6), SKIN)
    # bras gauche (à l'écran), le long du corps
    Rr((7.2, 30, 10.6, 43), 1.7, SKIN)
    # bras droit : baissé, levé (il explique) ou pouce levé (il encourage)
    if pose == 'explique':
        L([(26.5, 32), (30.5, 25)], SKIN, 3.4); Rr((29, 18.6, 31.6, 26), 1.3, SKIN)    # doigt levé
    elif pose == 'encourage':
        L([(26.5, 32), (30.5, 27)], SKIN, 3.4); E((28.6, 24.4, 33.4, 29.4), SKIN); Rr((30, 20.6, 32.4, 26), 1.2, SKIN)  # pouce
    else:
        Rr((25.4, 30, 28.8, 43), 1.7, SKIN)
    # toge : blanche, passée sur une épaule, avec un fin contour gris clair pour rester visible sur fond blanc
    P([(9.6, 30.5), (12, 28.4), (21, 28), (27, 33.4), (27, 47.4), (9.6, 47.4)], TOGA2)
    P([(10.4, 31), (12.4, 29.2), (20.6, 28.8), (26.2, 33.8), (26.2, 46.6), (10.4, 46.6)], WHITE)
    P([(21, 28), (25.8, 28.4), (27, 30.5), (27, 33.4)], SKIN)                         # épaule nue
    L([(12.4, 29.4), (26, 46)], TOGA2, 0.9)                                            # pli
    # tête : grand crâne chauve et rond, oreilles, touffes grises sur les côtés
    E((6.4, 11.6, 9.8, 17), SKIN); E((26.2, 11.6, 29.6, 17), SKIN)
    E((7.4, 2, 28.6, 23.4), SKIN)
    E((6.8, 8.2, 10.2, 14.6), HAIR); E((25.8, 8.2, 29.2, 14.6), HAIR)
    # barbe grise : commence sous le nez, couvre le cou et le haut de la poitrine
    E((8.4, 13.2, 27.6, 35.6), BEARD); Rr((8.4, 16.2, 27.6, 25), 4, BEARD)
    E((11.2, 15.2, 24.8, 17.8), SKIN)                                                  # joues au-dessus de la barbe
    L([(13.6, 18.6), (18, 17.6), (22.4, 18.6)], BEARD2, 1.1)                            # moustache
    if pose == 'encourage': d.chord(s(15, 18.8, 21, 23.6), 0, 180, fill=c(MOUTH))     # grand sourire
    elif pose == 'erreur': L([(15.4, 21.6), (16.9, 20.8), (18.4, 21.6), (19.9, 20.8)], MOUTH, 0.9)
    else: L([(16.2, 20.8), (18, 21.6), (19.8, 20.8)], MOUTH, 0.9)
    E((16.4, 14.2, 19.6, 17.2), SKIN2)                                                 # nez
    # grands yeux ronds
    if pose == 'encourage':                                                           # yeux rieurs
        d.arc(s(11.8, 9.2, 17.2, 14.6), 200, 340, fill=c(INK), width=round(1.2 * K))
        d.arc(s(18.8, 9.2, 24.2, 14.6), 200, 340, fill=c(INK), width=round(1.2 * K))
    else:
        for x0 in (11.8, 18.4):
            E((x0, 8.4, x0 + 5.8, 14.2), WHITE, outline=c(INK), width=round(.5 * K))
        dy = -1 if pose == 'erreur' else 0                                             # perplexe : il regarde en l'air
        E((13.9, 10.6 + dy, 16.3, 13 + dy), INK); E((20.1, 10.6 + dy, 22.5, 13 + dy), INK)
        if pose == 'erreur':                                                           # sourcils inquiets
            L([(12, 7.4), (16.2, 6.2)], HAIR, 1.1); L([(20, 6.2), (24.2, 7.4)], HAIR, 1.1)
    # accents cyan
    if pose == 'explique':
        L([(30.3, 15), (30.3, 16.8)], CYAN, 1); L([(33.6, 16.4), (32.4, 17.6)], CYAN, 1); L([(27, 16.4), (28.2, 17.6)], CYAN, 1)
    elif pose == 'encourage':
        for cx, cy, r in ((35, 9, 2.6), (3.4, 26, 2)):
            L([(cx, cy - r), (cx, cy + r)], CYAN, 1.1); L([(cx - r, cy), (cx + r, cy)], CYAN, 1.1)
        E((34.4, 16.4, 36.4, 18.4), CYAN)
    else:
        d.arc(s(30.4, 2.4, 37.6, 9.6), 180, 60, fill=c(CYAN), width=round(1.6 * K))     # point d'interrogation
        L([(35.1, 8.8), (34, 10.2), (34, 12)], CYAN, 1.6); E((33.1, 13.6, 34.9, 15.4), CYAN)
    return im.resize((W, H), Image.LANCZOS)

def quantize(im):  # -> liste d'octets (couleur << 4 | alpha) ; couleur = la plus proche de la palette
    out = []
    px = im.tobytes()
    for i in range(0, len(px), 4):
        r, g, b, a = px[i:i + 4]
        a4 = min(15, (a + 8) // 17)
        if a4 == 0: out.append(0); continue
        R, G, B = (r * 255 // a, g * 255 // a, b * 255 // a) if a < 255 else (r, g, b)  # couleur sans le fond
        k = min(range(1, len(PAL)), key=lambda i: (PAL[i][0] - R) ** 2 + (PAL[i][1] - G) ** 2 + (PAL[i][2] - B) ** 2)
        out.append(k << 4 | a4)
    return out

POSES = ['explique', 'encourage', 'erreur']
def build():  # image de base (explique) + pour les autres poses, seulement le rectangle qui change
    imgs = {p: quantize(draw(p)) for p in POSES}
    base, patches = imgs['explique'], []
    for p in POSES[1:]:
        diff = [i for i in range(W * H) if imgs[p][i] != base[i]]
        xs, ys = [i % W for i in diff], [i // W for i in diff]
        x0, y0, x1, y1 = min(xs), min(ys), max(xs) + 1, max(ys) + 1
        patches.append((x0, y0, x1 - x0, y1 - y0, [imgs[p][y * W + x] for y in range(y0, y1) for x in range(x0, x1)]))
    return base, patches

if __name__ == '__main__':
    import sys
    out = sys.argv[1]
    sheet = Image.new('RGB', (3 * (W * 4 + 10) + 3 * (W + 10) + 20, H * 4 + 20), (247, 249, 252))
    for i, p in enumerate(POSES):
        q = quantize(draw(p))
        im = Image.new('RGBA', (W, H))
        im.putdata([PAL[v >> 4] + ((v & 15) * 17,) for v in q])
        bg = Image.new('RGBA', (W, H), (247, 249, 252, 255)); bg.alpha_composite(im)
        sheet.paste(bg.resize((W * 4, H * 4), Image.NEAREST), (10 + i * (W * 4 + 10), 10))
        sheet.paste(bg, (3 * (W * 4 + 10) + 10 + i * (W + 10), 10 + H))
    sheet.save(out)
