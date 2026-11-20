#!/usr/bin/env bash
# Construit output/RyanNote.nwa. Usage : ./build.sh   (ou ./build.sh test pour les tests PC)
set -euo pipefail
cd "$(dirname "$0")"
TOOLS=../tools
XPACK=$TOOLS/xpack-arm-none-eabi-gcc-13.3.1-1.1/bin
# Chaîne ARM : xPack dans ../tools, sinon celle du système (paquet gcc-arm-none-eabi sous Linux)
if [ -x "$XPACK/arm-none-eabi-gcc" ]; then ARM=$XPACK/arm-none-eabi-; else ARM=arm-none-eabi-; fi
GCC=${ARM}gcc
# GCC pour les tests PC : w64devkit sous Windows, sinon gcc du système
if [ -x "$TOOLS/w64devkit/bin/gcc" ]; then HOSTCC=$TOOLS/w64devkit/bin/gcc; EXE=.exe; else HOSTCC=gcc; EXE=; fi
NWLINK=$TOOLS/node_modules/.bin/nwlink
mkdir -p output

# Jeux de NumPlay inclus : Snake, Puissance 4 (compilés depuis leurs sources), Crossy Road et Rider (tous les skins débloqués)
node tools/gen.js
[ -f src/icon.png ] || { echo "src/icon.png manque : python3 tools/icon.py <Geist-Bold.ttf>"; exit 1; }

if [ "${1:-}" = test ]; then
  $HOSTCC -std=c99 -O1 -Wall -Wextra -Werror -Ioutput/src output/src/test.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/content.c output/src/unpack.c -lm -o output/test$EXE
  ./output/test$EXE
  exit
fi

if [ "${1:-}" = apercu ] && [ -z "$EXE" ]; then # Linux : aperçu sans fenêtre, captures PNG (REVIA_KEYS=...)
  python3 tools/simfont.py output/simfont.h
  gcc -std=c99 -O1 -Wall -Wextra -DPLATFORM_DEVICE=1 -DREVIA_SIM -I$TOOLS/node_modules/nwlink/dist/eadk -Ioutput/src -Ioutput \
    output/src/main.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/save.c output/src/content.c output/src/unpack.c output/src/assets.c sim/sim_linux.c \
    -lm -o output/RyanNote-apercu
  echo "OK : output/RyanNote-apercu   (ex. : REVIA_KEYS=right,ok,shot ./output/RyanNote-apercu)"
  exit
fi

if [ "${1:-}" = apercu ]; then # fenêtre PC qui fait tourner la même interface
  $TOOLS/w64devkit/bin/gcc -std=c99 -O1 -Wall -DPLATFORM_DEVICE=1 -DREVIA_SIM -D_WIN32_WINNT=0x0601 -I$TOOLS/node_modules/nwlink/dist/eadk -Ioutput/src \
    output/src/main.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/save.c output/src/content.c output/src/unpack.c output/src/assets.c sim/sim_win32.c \
    -lgdi32 -luser32 -lm -o output/RyanNote-apercu.exe
  echo "OK : output/RyanNote-apercu.exe"
  exit
fi

CFLAGS="-std=c99 -Os -Wall -mthumb -mfloat-abi=hard -mcpu=cortex-m7 -mfpu=fpv5-sp-d16 -DPLATFORM_DEVICE=1 -I$TOOLS/node_modules/nwlink/dist/eadk -fdata-sections -ffunction-sections -flto -fno-fat-lto-objects -fwhole-program -fvisibility=internal"
LDFLAGS="$($NWLINK eadk-ldflags-device) --specs=nano.specs -Wl,-e,main -Wl,-u,eadk_app_name -Wl,-u,eadk_app_icon -Wl,-u,eadk_api_level -Wl,--gc-sections -flinker-output=nolto-rel"
$NWLINK png-icon-o src/icon.png output/icon.o
# jeux NumPlay : recompilés si absents ou si l'on change de version
[ -f output/games/rider.o ] || bash tools/games.sh
# shellcheck disable=SC2086
$GCC $CFLAGS $LDFLAGS output/src/main.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/save.c output/src/content.c output/src/unpack.c output/src/assets.c output/icon.o output/games/*.o -lm -o output/NumR.nwa
# Allège le fichier : retire debug et symboles inutiles ; le binaire installé (nwlink nwa-bin) reste identique octet pour octet.
${ARM}objcopy --strip-debug --strip-unneeded -R .comment   --keep-symbol=main --keep-symbol=eadk_app_name --keep-symbol=eadk_app_icon --keep-symbol=eadk_api_level output/NumR.nwa
echo "OK : output/NumR.nwa ($(wc -c < output/NumR.nwa) octets)"
