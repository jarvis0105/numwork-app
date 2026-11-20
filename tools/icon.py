# Génère src/icon.png (55x56) : l'icône de NumR sur l'écran d'accueil de la calculatrice.
# Pastille Deep Navy légèrement arrondie, en relief doux (lumière 1 px en haut, ombre en bas),
# « N » blanc en Geist Bold, point cyan (voir DESIGN.md).
# Usage : python3 tools/icon.py <Geist-Bold.ttf>
import sys, os
from PIL import Image, ImageDraw, ImageFont
W, H, K = 55, 56, 8
NAVY, LIGHT, SHADOW, CYAN = (25, 52, 81), (58, 86, 116), (14, 32, 52), (141, 201, 220)
mask = Image.new('L', (W * K, H * K), 0)
ImageDraw.Draw(mask).rounded_rectangle([0, 0, W * K - 1, H * K - 1], radius=10 * K, fill=255)
im = Image.new('RGB', (W * K, H * K), (255, 255, 255))
im.paste(Image.new('RGB', (W * K, H * K), SHADOW), (0, 0), mask)  # ombre (visible en bas)
top = Image.new('L', (W * K, H * K), 0)
ImageDraw.Draw(top).rounded_rectangle([0, 0, W * K - 1, H * K - 1 - 2 * K], radius=10 * K, fill=255)
im.paste(Image.new('RGB', (W * K, H * K), LIGHT), (0, 0), top)  # lumière (visible en haut)
face = Image.new('L', (W * K, H * K), 0)
ImageDraw.Draw(face).rounded_rectangle([K, K, W * K - 1 - K, H * K - 1 - 2 * K], radius=9 * K, fill=255)
im.paste(Image.new('RGB', (W * K, H * K), NAVY), (0, 0), face)
d = ImageDraw.Draw(im)
f = ImageFont.truetype(sys.argv[1], 38 * K)
d.text((W * K / 2 - 1 * K, H * K / 2 + 1 * K), 'N', font=f, fill=(255, 255, 255), anchor='mm')
d.ellipse([41 * K, 9 * K, 47 * K, 15 * K], fill=CYAN)
im = im.resize((W, H), Image.LANCZOS).convert('RGBA')
im.save(os.path.join(os.path.dirname(__file__), '..', 'src', 'icon.png'))
print('src/icon.png')
