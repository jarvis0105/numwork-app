# Logo Nova : un N tracé d'un seul trait, comme une courbe sur du papier quadrillé ; le point cyan, c'est le point
# qu'on place sur la courbe. Usage : python3 tools/icon.py [src/icon.png]
#   -> src/icon.png (55 x 56, écran d'accueil de la calculatrice) et rail.png (20 x 20 : l'icône « numr » des assets,
#      le logo dessiné dans la barre de gauche, voir tools/assets.py).
import sys
from PIL import Image, ImageDraw, ImageFilter
K = 8
NAVY_T, NAVY_B, GRID = (36, 70, 110), (16, 31, 52), (46, 82, 124)
CYAN, WHITE = (112, 212, 236), (247, 250, 255)

def bez(p0, p1, p2, p3, n=80):
    return [tuple((1 - t) ** 3 * a + 3 * (1 - t) ** 2 * t * b + 3 * (1 - t) * t * t * c + t ** 3 * e for a, b, c, e in zip(p0, p1, p2, p3))
            for t in (i / n for i in range(n + 1))]

def path(L, R, T, B):  # montée, courbe qui redescend, remontée
    return [(L, B), (L, T)] + bez((L, T), (L + (R - L) * 0.42, T), (R - (R - L) * 0.42, B), (R, B))[1:] + [(R, T)]

def thick(d, pts, w, col):  # trait épais lisse : des disques le long du chemin
    r = w * K / 2
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        n = max(1, int(((x1 - x0) ** 2 + (y1 - y0) ** 2) ** 0.5 * K / 2))
        for i in range(n + 1):
            x, y = (x0 + (x1 - x0) * i / n) * K, (y0 + (y1 - y0) * i / n) * K
            d.ellipse([x - r, y - r, x + r, y + r], fill=col)

def make(W, H, radius, L, R, T, B, w, dot, grid):
    im = Image.new('RGBA', (W * K, H * K), (0, 0, 0, 0))
    g = Image.new('RGB', (W * K, H * K))
    d = ImageDraw.Draw(g)
    for y in range(H * K):
        t = y / (H * K)
        d.line([(0, y), (W * K, y)], fill=tuple(int(NAVY_T[i] + (NAVY_B[i] - NAVY_T[i]) * t) for i in range(3)))
    for v in grid:
        d.line([(v * K, 0), (v * K, H * K)], fill=GRID, width=K // 2)
        d.line([(0, v * K), (W * K, v * K)], fill=GRID, width=K // 2)
    m = Image.new('L', (W * K, H * K), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, W * K - 1, H * K - 1], radius=radius * K, fill=255)
    im.paste(g, (0, 0), m)
    # halo du point, sous le trait
    x, y = R, T
    lay = Image.new('RGBA', im.size, (0, 0, 0, 0))
    ImageDraw.Draw(lay).ellipse([(x - dot * 2.4) * K, (y - dot * 2.4) * K, (x + dot * 2.4) * K, (y + dot * 2.4) * K], fill=CYAN + (90,))
    lay = lay.filter(ImageFilter.GaussianBlur(dot * K * 0.9))
    lay.putalpha(Image.composite(lay.split()[3], Image.new('L', lay.size, 0), m))
    im.alpha_composite(lay)
    dd = ImageDraw.Draw(im)
    thick(dd, path(L, R, T, B), w, WHITE + (255,))
    dd.ellipse([(x - dot) * K, (y - dot) * K, (x + dot) * K, (y + dot) * K], fill=CYAN + (255,))
    # liseré de lumière en haut
    hl = Image.new('L', im.size, 0)
    ImageDraw.Draw(hl).rounded_rectangle([0, 0, W * K - 1, H * K - 1], radius=radius * K, outline=255, width=K)
    fade = Image.linear_gradient('L').resize(im.size).point(lambda v: max(0, 70 - v))
    hl = Image.composite(fade, Image.new('L', im.size, 0), hl)
    im.paste(Image.new('RGBA', im.size, (255, 255, 255, 255)), (0, 0), hl)
    return im.resize((W, H), Image.LANCZOS)

icon = make(55, 56, 12, 15.5, 39.5, 15.5, 41, 6.0, 4.6, (14, 28, 42))
icon.save(sys.argv[1] if len(sys.argv) > 1 else 'icon.png')
# dans l'appli : juste le tracé, en blanc sur transparent (la pastille est dessinée par Nova)
K2 = 8
mark = Image.new('L', (20 * K2, 20 * K2), 0)
d = ImageDraw.Draw(mark)
thick(d, path(4.5, 15.5, 4.5, 16), 3.0, 255)
r = 1.6
pass
mark.resize((20, 20), Image.LANCZOS).save('rail.png')
big = Image.new('RGB', (480, 260), (236, 238, 242))
big.paste(icon.resize((220, 224), Image.NEAREST), (10, 10), icon.resize((220, 224), Image.NEAREST))
big.paste(icon, (260, 20), icon)
dark = Image.new('RGB', (100, 100), (30, 32, 36)); dark.paste(icon, (22, 22), icon); big.paste(dark, (360, 10))
big.paste(Image.open('rail.png').resize((100, 100), Image.NEAREST).convert('RGB'), (260, 140))
big.save('final-planche.png')
