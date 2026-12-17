# NumR (numwork-app)

App hors-ligne pour calculatrice NumWorks (écran 320x240) : fiches de cours lycée, calculateurs pas à pas, jeux.
C en C99 pour l'ARM de la calculatrice, contenu en `.txt` transformé en C par `tools/gen.js`.

## Règles de travail (économie de tokens)

- Modifie par éditions ciblées. Ne réécris jamais un fichier entier.
- Réponses courtes : une ou deux lignes sur ce qui a changé, pas de récapitulatif ni de réexplication du code.
- Pas de refactoring, de nouvelle fonctionnalité ni de variante non demandés.
- **Ne lis jamais `README.md` en entier** : c'est un journal de versions très long. Fais un `grep` ou lis les
  50 premières lignes seulement si c'est utile.
- `src/solvers.c` (~6 800 lignes) et `src/main.c` (~2 900 lignes) : cherche avec `grep -n` puis lis la plage utile
  (`offset`/`limit`). Ne les ouvre jamais en entier.
- Ne lis ni n'ouvre : `prebuilt/*.nwa`, `art/*.jpg`, `src/icon.png`, `tools/__pycache__/`, `output/`.
- Ne lance pas `./build.sh` complet pour vérifier une petite modif de C : utilise `./build.sh test` (rapide, sur PC).

## Structure

- `src/` : code de l'app. `solvers.c` = calculateurs (maths, SES, NSI), `main.c` = interface et navigation,
  `fmt.c` = formatage des nombres, `wrap.c` = retour à la ligne, `save.c` = sauvegarde (favoris, réglages),
  `assets.c` = icônes et police des titres, `unpack.c` = décompression.
- `content/*.txt` : fiches et menus par matière (10 seconde, 11 première, 12 terminale, 20 NSI, 30 SES,
  90 calculateurs, 95 jeux, 99 réglages). `cours/*.txt` : cours détaillés.
- `tools/gen.js` : génère `output/src/content.c` et les assets depuis `content/`, `cours/`, `art/`. Les autres
  scripts de `tools/` (python et js) servent aux icônes, polices, jeux et vérifications.
- `sim/` : simulateurs (Linux, Windows, web) pour tester sans calculatrice. `web/` : page tout-en-un.
- `games/` + `prebuilt/` : jeux (Splash en source, les autres déjà compilés, fournis par l'utilisateur).
- `test/` : tests PC (`test.c`, audits de trigonométrie).

## Commandes

- `./build.sh` : build complet, produit l'app `.nwa` dans `output/`
  (demande `arm-none-eabi-gcc`, node, et `nwlink` dans `../tools`).
- `./build.sh test` : compile et lance les tests sur PC (gcc), à lancer après toute modif de `solvers.c`,
  `fmt.c`, `wrap.c` ou du contenu.
- `./build.sh apercu` (Linux : sans fenêtre, captures PNG avec `REVIA_KEYS=...`) et `./build.sh web` (WebAssembly).
- `./build.sh captures` : rejoue quelques écrans (réponses, listes) et les compare pixel par pixel à `test/captures/`.
  À lancer après une modif de `main.c`, `wrap.c` ou des polices ; si le changement est voulu : `./build.sh captures maj`.
- `./build.sh test` vérifie aussi les tampons tournants (`tmpbuf`, 12 chaînes) : trop de `N()`, `G()`, `PF()`... dans
  un même `outf` écrase une valeur. En cas d'échec, couper l'appel en deux `outf` ou copier dans un tampon local.

## Contraintes à respecter

- **Mémoire très limitée** : appli installée ~1,82 Mo sur 2,03 Mo (taille donnée par `./build.sh`, pas celle du `.nwa`), RAM ~124 700 / 133 652 octets. Pas d'allocation
  dynamique inutile, pas de grosse table statique sans vérifier la taille.
- C99, compilation avec `-Wall -Wextra -Werror` pour les tests : zéro warning.
- Design : suivre `DESIGN.md` (lire seulement la section concernée). Palette sur la grille RGB565, pas de dégradé,
  pas de décoration superflue. Une modif qui contredit DESIGN.md se discute avant.
- Texte à l'écran en français, nombres à la française (virgule décimale : 7,59 et non 7.59).
- Contenu pédagogique : niveau lycée, programme officiel (Maths 2nde à Terminale spé, NSI, SES).
  Les calculateurs gardent le schéma : « Les réponses », puis « Pour la copie », puis le détail.
  « Les réponses » : la ligne « ! » qui répond à la question en premier ; `copie_reorder` ne garde que 4 lignes, une seule
  mise en avant, et range le reste dans « Autres résultats ». Citations à recopier entre « » (pas de \" dans les chaînes).
- Saisies pièges (vide, 0, négatif, texte, 10^30) : tout nouveau calculateur doit les gérer sans planter.

## Git

- Messages de commit courts, en français ou en anglais, au présent.
- `output/` et `ryannote.py` sont ignorés ; ne les committe pas.
