#!/usr/bin/env python3
"""Met le WebAssembly de Nova (gzip, base64) dans la page : un seul fichier HTML qui s'ouvre partout, même hors ligne.
Usage : python3 web/pack.py output/numr.wasm web/numr.html output/appli-web.html"""
import base64, gzip, sys

wasm, page, out = sys.argv[1:4]
data = base64.b64encode(gzip.compress(open(wasm, 'rb').read(), 9, mtime=0)).decode()
html = open(page, encoding='utf-8').read()
assert '"__WASM__"' in html
html = html.replace('"__WASM__"', '"' + data + '"', 1)
# page complète pour l'ouvrir telle quelle (l'en-tête n'est pas nécessaire pour la publication en Artifact)
full = ('<!doctype html>\n<html lang="fr">\n<head>\n<meta charset="utf-8">\n'
        '<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">\n</head>\n<body>\n'
        + html + '\n</body>\n</html>\n')
open(out, 'w', encoding='utf-8').write(full)
open(out.replace('.html', '-artifact.html'), 'w', encoding='utf-8').write(html)
print('%s : %d octets' % (out, len(full)))
