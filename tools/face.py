# Une « grosse tête » pour Stickman Hook, à partir d'une photo personnelle (jamais dans le dépôt) :
# python3 tools/face.py <photo.png> <face.h>. Image recadrée sur la tête, découpée en ovale, en RGB565 (0 = transparent).
import sys
from PIL import Image, ImageDraw
W, H = 26, 34
im = Image.open(sys.argv[1]).convert('RGB').resize((W, H), Image.LANCZOS)
m = Image.new('L', (W, H), 0)
ImageDraw.Draw(m).ellipse((0, 0, W - 1, H - 1), fill=255)
px = []
for y in range(H):
    for x in range(W):
        if not m.getpixel((x, y)): px.append(0); continue
        r, g, b = im.getpixel((x, y))
        v = (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)
        px.append(v or 1)  # (0 est réservé à la transparence)
with open(sys.argv[2], 'w') as o:
    o.write('#define FACE_W %d\n#define FACE_H %d\nstatic const uint16_t face_px[%d] = {%s};\n' % (W, H, W * H, ','.join(map(str, px))))
