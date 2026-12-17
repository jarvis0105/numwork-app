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
[ -f src/icon.png ] || { echo "src/icon.png manque : python3 tools/icon.py src/icon.png"; exit 1; }

if [ "${1:-}" = test ]; then
  $HOSTCC -std=c99 -O1 -Wall -Wextra -Werror -Ioutput/src output/src/test.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/content.c output/src/unpack.c -lm -o output/test$EXE
  ./output/test$EXE
  if [ -z "$EXE" ]; then # (Linux) les mêmes tests sous AddressSanitizer et UBSan : lectures hors tableau, débordements d'entiers...
    $HOSTCC -std=c99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -Ioutput/src output/src/test.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/content.c output/src/unpack.c -lm -o output/test-asan
    ./output/test-asan > /dev/null 2> output/test-asan.log || { cat output/test-asan.log; echo "ECHEC : erreur mémoire ou calcul indéfini (voir ci-dessus)"; exit 1; }
    echo "Mémoire et calculs : 0 erreur (AddressSanitizer, UBSan)"
    # tampons tournants (tmpbuf) : avec 64 tampons au lieu de 12, le texte doit rester identique ; sinon un calcul
    # utilise trop de N(), G(), PF()... dans un même outf et une valeur en écrase une autre
    $HOSTCC -std=c99 -O1 -w -DTMP_N=64 -Ioutput/src output/src/test.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/content.c output/src/unpack.c -lm -o output/test-tmp64
    ./output/test$EXE v > output/tmp12.log 2>&1; ./output/test-tmp64 v > output/tmp64.log 2>&1
    if ! cmp -s output/tmp12.log output/tmp64.log; then diff output/tmp12.log output/tmp64.log | head -20; echo "ECHEC : valeurs écrasées dans les tampons tournants (voir ci-dessus)"; exit 1; fi
    echo "Tampons tournants : aucune valeur écrasée"
  fi
  for a in trig_audit trig_audit2; do # (contrôle numérique de la trigonométrie, sur des milliers de cas)
    $HOSTCC -std=c99 -O1 -w -Ioutput/src test/$a.c output/src/fmt.c -lm -o output/$a$EXE && { ./output/$a$EXE > output/$a.log || { cat output/$a.log; exit 1; }; tail -1 output/$a.log; }
  done
  exit
fi

if [ "${1:-}" = captures ]; then bash tools/captures.sh "${2:-}"; exit; fi # écrans comparés aux références (test/captures)

if [ "${1:-}" = apercu ] && [ -z "$EXE" ]; then # Linux : aperçu sans fenêtre, captures PNG (REVIA_KEYS=...)
  python3 tools/simfont.py output/simfont.h
  gcc -std=c99 -O1 -Wall -Wextra -DPLATFORM_DEVICE=1 -DREVIA_SIM -I$TOOLS/node_modules/nwlink/dist/eadk -Ioutput/src -Ioutput \
    output/src/main.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/save.c output/src/content.c output/src/unpack.c output/src/assets.c sim/sim_linux.c \
    -lm -o output/RyanNote-apercu
  echo "OK : output/RyanNote-apercu   (ex. : REVIA_KEYS=right,ok,shot ./output/RyanNote-apercu)"
  exit
fi

# Navigateur (aperçu sur téléphone) : WebAssembly + Asyncify, puis web/numr.html (page tout-en-un dans output/).
# Paquets Linux : clang, wasi-libc, libclang-rt-18-dev-wasm32, binaryen.
if [ "${1:-}" = web ]; then
  python3 tools/simfont.py output/simfont.h
  clang --target=wasm32-wasi --sysroot=/usr -std=c99 -O2 -Wall -mexec-model=reactor -DPLATFORM_DEVICE=1 -DREVIA_SIM -DREVIA_WEB -Dmain=numr_main \
    -I$TOOLS/node_modules/nwlink/dist/eadk -Ioutput/src -Ioutput \
    output/src/main.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/save.c output/src/content.c output/src/unpack.c output/src/assets.c sim/sim_web.c \
    -Wl,--allow-undefined -o output/numr-raw.wasm
  wasm-opt --asyncify --pass-arg=asyncify-imports@env.js_wait -O2 output/numr-raw.wasm -o output/numr.wasm
  python3 web/pack.py output/numr.wasm web/numr.html output/appli-web.html
  echo "OK : output/appli-web.html ($(wc -c < output/numr.wasm) octets de WebAssembly)"
  exit
fi

# Fenêtre Windows qui fait tourner la même interface. Sous Windows : ./build.sh apercu (w64devkit dans ../tools).
# Depuis Linux : ./build.sh apercu-win (paquet mingw-w64). Polices NumWorks si python3 et ../tools/epsilon-fonts/ sont là.
if [ "${1:-}" = apercu ] || [ "${1:-}" = apercu-win ]; then
  if [ "$1" = apercu-win ]; then WINCC=x86_64-w64-mingw32-gcc; else WINCC=$TOOLS/w64devkit/bin/gcc; fi
  python3 tools/simfont.py output/simfont.h 2>/dev/null || rm -f output/simfont.h # sans python : police Consolas
  $WINCC -std=c99 -O2 -Wall -DPLATFORM_DEVICE=1 -DREVIA_SIM -D_WIN32_WINNT=0x0601 -I$TOOLS/node_modules/nwlink/dist/eadk -Ioutput/src -Ioutput \
    output/src/main.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/save.c output/src/content.c output/src/unpack.c output/src/assets.c sim/sim_win32.c \
    -static -mwindows -lgdi32 -luser32 -lm -o output/appli-apercu.exe
  echo "OK : output/appli-apercu.exe"
  exit
fi

# Dépendances externes : message clair plutôt qu'une erreur obscure plus loin
command -v "${GCC}" >/dev/null 2>&1 || [ -x "${GCC}" ] || { echo "Chaîne ARM introuvable (${GCC}). Voir : bash tools/setup.sh"; exit 1; }
[ -x "$NWLINK" ] || { echo "nwlink introuvable ($NWLINK). Voir : bash tools/setup.sh"; exit 1; }
[ -f output/games/arena.h ] || [ -d ../ext/NumPlay ] || { echo "../ext/NumPlay introuvable (jeux). Voir : bash tools/setup.sh"; exit 1; }
CFLAGS="-std=c99 -Os -Wall -mthumb -mfloat-abi=hard -mcpu=cortex-m7 -mfpu=fpv5-sp-d16 -DPLATFORM_DEVICE=1 -I$TOOLS/node_modules/nwlink/dist/eadk -fdata-sections -ffunction-sections -flto -fno-fat-lto-objects -fwhole-program -fvisibility=internal"
LDFLAGS="$($NWLINK eadk-ldflags-device) --specs=nano.specs -Wl,-e,main -Wl,-u,eadk_app_name -Wl,-u,eadk_app_icon -Wl,-u,eadk_api_level -Wl,--gc-sections -flinker-output=nolto-rel"
# ./build.sh discret : une icône toute blanche et sans nom (la dernière de l'écran d'accueil), qui ouvre l'appli comme d'habitude
OUT=appli ICON=src/icon.png
GAMES_O="output/games/*.o"
if [ "${1:-}" = leger ]; then # ./build.sh leger : la version discrète sans les jeux (bien plus petite, s'installe vite)
  OUT=appli-discret-sans-jeux ICON=output/icon-blanc.png CFLAGS="$CFLAGS -DRN_DISCRET -DRN_NO_GAMES" GAMES_O=""
  python3 -c "from PIL import Image; Image.new('RGBA', Image.open('src/icon.png').size, (255, 255, 255, 255)).save('$ICON')"
fi
if [ "${1:-}" = discret ]; then
  OUT=appli-discret ICON=output/icon-blanc.png CFLAGS="$CFLAGS -DRN_DISCRET"
  python3 -c "from PIL import Image; Image.new('RGBA', Image.open('src/icon.png').size, (255, 255, 255, 255)).save('$ICON')"
fi
$NWLINK png-icon-o $ICON output/icon.o
# jeux NumPlay : recompilés si absents ou si l'on change de version
[ -f output/games/arena.h ] || bash tools/games.sh
# shellcheck disable=SC2086
$GCC $CFLAGS $LDFLAGS output/src/main.c output/src/solvers.c output/src/fmt.c output/src/wrap.c output/src/save.c output/src/content.c output/src/unpack.c output/src/assets.c output/icon.o $GAMES_O -lm -o output/$OUT.nwa
# La calculatrice donne 133 652 octets de RAM à l'appli et aux jeux (data + bss) : au-delà, elle plante au lancement.
read -r _ RAM_D RAM_B _ < <(${ARM}size output/$OUT.nwa | tail -1)
RAM=$((RAM_D + RAM_B))
[ $RAM -le 133652 ] || { echo "ERREUR : RAM $RAM octets, au-dessus de 133 652 (data + bss)."; exit 1; }
# Allège le fichier : retire debug et symboles inutiles ; le binaire installé (nwlink nwa-bin) reste identique octet pour octet.
[ -n "${KEEP_SYMS:-}" ] && cp output/$OUT.nwa output/$OUT.elf
${ARM}objcopy --strip-debug --strip-unneeded -R .comment   --keep-symbol=main --keep-symbol=eadk_app_name --keep-symbol=eadk_app_icon --keep-symbol=eadk_api_level output/$OUT.nwa
# Taille de l'appli installée : 1 984 Ko au plus (au-delà, elle ne s'installe pas).
$NWLINK nwa-bin output/$OUT.nwa output/$OUT.bin
BIN=$(wc -c < output/$OUT.bin)
[ "$BIN" -le 2031616 ] || { echo "ERREUR : appli installée de $BIN octets, au-dessus de 2 031 616 (1 984 Ko)."; exit 1; }
echo "OK : output/$OUT.nwa ($(wc -c < output/$OUT.nwa) octets ; installée $BIN octets ; RAM $RAM sur 133 652)"
