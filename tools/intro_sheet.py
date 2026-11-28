import subprocess, sys
from PIL import Image
# planches : 6 instants par scène ; et un GIF par scène
names = ['papillon','meduse','galaxie','coeur','planete','adn','koi']
times = [1300, 2500, 3800, 5200, 6800, 8400]
out = sys.argv[1]
for s in range(7):
    raw = subprocess.run(['output/intro_preview', str(s)] + [str(t) for t in times], capture_output=True).stdout
    sheet = Image.new('RGB', (320*3, 240*2))
    for k in range(len(times)):
        im = Image.frombytes('RGB', (320, 240), raw[k*230400:(k+1)*230400])
        sheet.paste(im, ((k % 3)*320, (k//3)*240))
    sheet.save('%s/%d-%s.png' % (out, s, names[s]))
    if len(sys.argv) > 2:
        ts = list(range(0, 8951, 66))
        raw = subprocess.run(['output/intro_preview', str(s)] + [str(t) for t in ts], capture_output=True).stdout
        fr = [Image.frombytes('RGB', (320,240), raw[k*230400:(k+1)*230400]) for k in range(len(ts))]
        fr[0].save('%s/%s.gif' % (out, names[s]), save_all=True, append_images=fr[1:], duration=66, loop=0)
