#!/usr/bin/env bash
# Captures de référence : l'aperçu Linux rejoue des touches, chaque écran est comparé pixel par pixel à test/captures/.
# Usage : bash tools/captures.sh        (compare)
#         bash tools/captures.sh maj    (après un changement voulu de l'affichage : remplace les références)
set -euo pipefail
cd "$(dirname "$0")/.."
# aperçu recompilé s'il manque ou si une source ou une fiche est plus récente (sinon on compare un ancien binaire)
[ -x output/RyanNote-apercu ] && [ -z "$(find src content -newer output/RyanNote-apercu -print -quit)" ] || ./build.sh apercu > /dev/null
S="down,ok,down,ok,down,ok" # Solveur > Mathématiques > Première
declare -A K=(
  [liste-premiere]="$S,shot"
  [second-degre]="$S,ok,exe,shot"
  [suites]="$S,down,down,ok,exe,shot"
  [derivee]="$S,down,down,down,down,ok,exe,shot"
  [probabilites]="$S,$(printf 'down,%.0s' {1..12})ok,exe,shot"
  [probabilites-copie]="$S,$(printf 'down,%.0s' {1..12})ok,exe,pgdn,shot"
  [taux-evolution]="down,ok,down,down,ok,ok,ok,exe,shot"
)
fails=0
for name in $(printf '%s\n' "${!K[@]}" | sort); do
  rm -rf output/captures
  REVIA_KEYS="${K[$name]}" timeout 30 ./output/RyanNote-apercu > /dev/null
  ref=test/captures/$name.png
  if [ "${1:-}" = maj ] || [ ! -f "$ref" ]; then cp output/captures/ecran01.png "$ref"; echo "référence : $ref"; continue; fi
  if ! python3 -c "
import sys
from PIL import Image, ImageChops
a, b = Image.open(sys.argv[1]).convert('RGB'), Image.open(sys.argv[2]).convert('RGB')
sys.exit(0 if a.size == b.size and ImageChops.difference(a, b).getbbox() is None else 1)" output/captures/ecran01.png "$ref"; then
    mkdir -p output/captures-diff && cp output/captures/ecran01.png "output/captures-diff/$name.png"
    echo "DIFFÉRENT : $name (nouvelle capture dans output/captures-diff/$name.png)"; fails=$((fails + 1))
  fi
done
[ $fails = 0 ] && echo "Captures : ${#K[@]} écrans identiques aux références" || { echo "ECHEC : $fails écran(s) changé(s). Si c'est voulu : bash tools/captures.sh maj"; exit 1; }
