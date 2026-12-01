#!/usr/bin/env bash
# Prépare les dépendances externes attendues par build.sh (à lancer une fois) :
#   ../tools/node_modules/.bin/nwlink   (npm, nwlink 1.0.0)
#   ../ext/NumPlay                      (clone de Mason363/NumPlay, GPL-3.0, pour les jeux)
# La chaîne ARM n'est pas installée ici : paquet système (voir le message) ou xPack dans ../tools.
# Usage : bash tools/setup.sh
set -euo pipefail
cd "$(dirname "$0")/.."

command -v node >/dev/null || { echo "node manque (https://nodejs.org)"; exit 1; }
command -v python3 >/dev/null || { echo "python3 manque"; exit 1; }
command -v git >/dev/null || { echo "git manque"; exit 1; }

mkdir -p ../tools ../ext
if [ ! -x ../tools/node_modules/.bin/nwlink ]; then
  (cd ../tools && npm install nwlink@1.0.0)
else
  echo "nwlink : déjà installé"
fi

if [ ! -d ../ext/NumPlay/.git ]; then
  git clone https://github.com/Mason363/NumPlay ../ext/NumPlay
else
  echo "NumPlay : déjà cloné"
fi

if [ -x ../tools/xpack-arm-none-eabi-gcc-13.3.1-1.1/bin/arm-none-eabi-gcc ] || command -v arm-none-eabi-gcc >/dev/null; then
  echo "Chaîne ARM : OK"
else
  echo "Chaîne ARM absente : installation de xPack arm-none-eabi-gcc 13.3.1 (xpm, téléchargement depuis GitHub)"
  if npx --yes xpm@latest install @xpack-dev-tools/arm-none-eabi-gcc@13.3.1-1.1.1 --global; then
    ln -sfn "$HOME/.local/xPacks/@xpack-dev-tools/arm-none-eabi-gcc/13.3.1-1.1.1/.content" ../tools/xpack-arm-none-eabi-gcc-13.3.1-1.1
  else
    echo "Échec. Linux : sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi ; sinon xPack 13.3 à extraire dans ../tools"
    exit 1
  fi
fi
echo "OK : ./build.sh test puis ./build.sh"
