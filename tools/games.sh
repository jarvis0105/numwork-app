#!/usr/bin/env bash
# Compile les jeux de NumPlay (Mason363/NumPlay, GPL-3.0) en objets à lier dans RyanNote.
# Chaque jeu devient un objet avec une seule .data et une seule .bss ; ses seuls symboles visibles sont
# rn_<jeu>_main et les bornes rn_<jeu>_data/_bss, que RyanNote remet à neuf avant chaque partie.
# Usage : bash tools/games.sh   (le dépôt doit être dans ../ext/NumPlay)
set -euo pipefail
cd "$(dirname "$0")/.."
TOOLS=../tools
NP=../ext/NumPlay
BIN=$TOOLS/xpack-arm-none-eabi-gcc-13.3.1-1.1/bin
if [ -x "$BIN/arm-none-eabi-gcc" ]; then ARM=$BIN/arm-none-eabi-; else ARM=arm-none-eabi-; fi # sinon chaîne du système
GCC=${ARM}gcc
LD=${ARM}ld
OBJCOPY=${ARM}objcopy
NM=${ARM}nm
L=$NP/launcher/src
mkdir -p output/games output/games-raw

CFLAGS="-Os -mthumb -mfloat-abi=hard -mcpu=cortex-m7 -mfpu=fpv5-sp-d16 -DPLATFORM_DEVICE=1 -I$TOOLS/node_modules/nwlink/dist/eadk
 -Wno-unused-parameter -fno-math-errno -fsingle-precision-constant -fno-tree-loop-distribute-patterns
 -flto -fno-fat-lto-objects -fwhole-program -fvisibility=internal -ffunction-sections -fdata-sections"
LDFLAGS="-Wl,--relocatable -nostartfiles --specs=nano.specs -Wl,-e,main -Wl,--gc-sections -flinker-output=nolto-rel"

link_game() { # nom : $raw.o existe déjà (compilé ici, ou .nwa déjà compilé fourni dans prebuilt/)
  local n=$1 raw=output/games-raw/$1
  sed "s/@G@/$n/g" tools/game.ld > $raw.ld
  $LD -r -T $raw.ld $raw.o -o $raw.merged.o
  $OBJCOPY --redefine-sym main=rn_${n}_main \
    --rename-section .text=.text.rn_$n --rename-section .data=.data.rn_$n --rename-section .bss=.bss.rn_$n \
    --keep-global-symbol=rn_${n}_main --keep-global-symbol=rn_${n}_data --keep-global-symbol=rn_${n}_data_end \
    $raw.merged.o $raw.named.o
  local bss; bss=$(node tools/overlay.js $raw.named.o output/games/$n.o) # RAM partagée entre les jeux
  node tools/overlay-check.js $raw.named.o output/games/$n.o > /dev/null # mêmes adresses qu'avant, sinon arrêt
  local d0 d1 data # taille de la .data de départ, que RyanNote garde avant la première partie
  d0=$($NM output/games/$n.o | awk -v s=rn_${n}_data '$3==s{print $1}')
  d1=$($NM output/games/$n.o | awk -v s=rn_${n}_data_end '$3==s{print $1}')
  data=$(( (0x$d1 - 0x$d0 + 3) / 4 * 4 ))
  echo "#define RN_BSS_$n $bss" >> output/games/arena.h
  echo "#define RN_DATA_$n $data" >> output/games/arena.h
  DATA=$((DATA + data))
  if [ "$bss" -gt "$ARENA" ]; then ARENA=$bss; fi
  echo "$n : $(wc -c < output/games/$n.o) octets, $bss octets de RAM, $data de .data"
}
game() { # nom, options en plus, fichiers... (ignoré si absent de RN_SOURCE)
  local n=$1 extra=$2 raw=output/games-raw/$1; shift 2
  case " ${RN_SOURCE:-snake connectfour} " in *" $n "*) ;; *) return 0 ;; esac
  # shellcheck disable=SC2086
  $GCC $CFLAGS $extra $LDFLAGS "$@" -o $raw.o
  link_game $n
}
unlocked() { # nom : recompilé depuis les sources NumPlay, avec tous les skins débloqués (tools/unlock.py)
  local n=$1 M=output/np g=$1
  [ $n = stickman ] && g=stickmanhook # (le dossier NumPlay ne porte pas le nom du jeu)
  mkdir -p $M/games output/games-raw
  for d in launcher platform sdk tools assets customize; do [ -e $NP/$d ] && ln -sfn "$(realpath $NP/$d)" $M/$d; done
  ln -sfn "$(realpath $NP/games/common)" $M/games/common
  rm -rf $M/games/$g && cp -r $NP/games/$g $M/games/$g && rm -rf $M/games/$g/output
  python3 tools/unlock.py $n $M/games/$g
  # Stickman : grosse tête personnelle si ../perso/stickman-tete.png existe (jamais dans le dépôt)
  [ $n = stickman ] && [ -f ../perso/stickman-tete.png ] && python3 tools/face.py ../perso/stickman-tete.png $M/games/$g/src/face.h && echo "stickman : grosse tête ajoutée"
  local arena=""
  [ $n = rider ] && arena="DEVICE_ARENA=-DPH_ARENA=92000" # comme la version déjà compilée : de la RAM pour Nova
  PATH="$(realpath "$(dirname "$(command -v ${ARM}gcc)")"):$PATH" make -s -C $M/games/$g NWLINK="$(realpath $TOOLS/node_modules/.bin/nwlink)" $arena output/$g.nwa
  cp $M/games/$g/output/$g.nwa output/games-raw/$n.o
  link_game $n
}
prebuilt() { # nom : prebuilt/<nom>.nwa, une appli NumPlay déjà compilée (objet ELF relogeable), reprise telle quelle
  cp "prebuilt/$1.nwa" output/games-raw/$1.o
  link_game $1
}
rm -rf output/games && mkdir -p output/games
echo "/* Écrit par tools/games.sh : RAM de chaque jeu ; la zone commune fait la plus grande. */" > output/games/arena.h
ARENA=118304 # au moins SCR_END (src/solvers.h) : le verre de NumR (0-110 000) puis graphique, valeurs retenues et tampons de calcul
DATA=0

game g2048 "-std=c11" $NP/games/g2048/src/main.c
game sudoku "-std=c11 -fno-schedule-insns2 -fno-reorder-blocks -fno-tree-loop-optimize" \
  $NP/games/sudoku/src/main.c $L/gfx.c $L/font_data.c $L/xfont.c
game blockblast "-std=c11" $NP/games/blockblast/src/main.c $L/gfx.c $L/font_data.c $L/xfont.c
U=$NP/games/uno/src
game uno "-std=gnu11 -DEPSILON_XL=1 -I$L" $U/main.c $U/game.c $U/bot.c $U/draw.c $U/save.c $U/plat_eadk.c $L/gfx.c $L/font_data.c $L/xfont.c
game snake "-std=c11" $NP/games/snake/src/main.c
game connectfour "-std=c11" $NP/games/connectfour/src/main.c
# Splash : jeu original de Nova (games/splash), à -O2 pour la 3D
game splash "-std=gnu11 -O2" games/splash/splash.c games/splash/plat_eadk.c
# Jeux déjà compilés (NumPlay 1.24) : ceux de prebuilt/ qui sont présents sont ajoutés (voir README)
for n in ${RN_PREBUILT:-jetpack stickman}; do
  case " ${RN_UNLOCK-crossyroad stickman} " in *" $n "*) unlocked $n ;; *) prebuilt $n ;; esac
done
echo "#define RN_ARENA $ARENA" >> output/games/arena.h
echo "#define RN_DATA_TOTAL $DATA" >> output/games/arena.h
