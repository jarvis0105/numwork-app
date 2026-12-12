# NumR (RyanNote) : révisions lycée pour NumWorks

Application hors ligne pour la calculatrice NumWorks, pensée pour réviser sans téléphone : plus de 130 fiches de cours
(Maths de la Seconde à la Terminale spé, NSI, SES, Enseignement scientifique), plus de 50 calculateurs qui détaillent
chaque étape et donnent la phrase à recopier, des jeux, et Archimède, un guide qui aide à chercher.

<p align="center">
  <img src="docs/img/accueil.png" width="320" alt="Accueil">
  <img src="docs/img/matieres.png" width="320" alt="Choix de la matière">
</p>
<p align="center">
  <img src="docs/img/fiche.png" width="320" alt="Une fiche de cours">
  <img src="docs/img/saisie.png" width="320" alt="Saisie d'un calculateur">
</p>
<p align="center">
  <img src="docs/img/reviser.png" width="320" alt="Réviser : une question flash et sa réponse">
</p>

Captures de l'aperçu PC (`./build.sh apercu`). Règles de design : [DESIGN.md](DESIGN.md).
Historique des versions : [CHANGELOG.md](CHANGELOG.md).

## Sommaire

- [Installer sur la calculatrice](#installer-sur-la-calculatrice)
- [Compiler](#compiler)
- [Modifier les fiches](#modifier-les-fiches)
- [Aperçu sur PC](#aperçu-sur-pc)
- [Jeux (NumPlay)](#jeux-numplay)
- [Structure du dépôt](#structure-du-dépôt)

## Installer sur la calculatrice
1. Brancher la NumWorks en USB.
2. Ouvrir https://my.numworks.com/apps dans Chrome ou Edge.
3. Choisir `output/appli.nwa` et installer.

## Modifier les fiches
Les fiches sont dans `content/*.txt` :
- `# Matière`, `## Niveau`, `### Titre de fiche`
- dans une fiche : `= Sous-titre`, `! À retenir` (encadré rouge), `- puce`, texte libre
- `## !id Nom` insère un calculateur (ids dans `src/solvers.c`)

La police NumWorks ne connaît pas `² ³ ≠ ∩ ∪ œ` : ils sont convertis automatiquement
(`^2`, `!=`, `inter`...). Un caractère vraiment non affichable bloque la compilation avec son numéro de ligne.

## Compiler

Prérequis : `node`, `python3`, `git`, et une chaîne ARM (`arm-none-eabi-gcc` 13.x).

Linux :

    sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi
    bash tools/setup.sh  # installe nwlink dans ../tools et clone NumPlay dans ../ext/NumPlay (idempotent)
    ./build.sh test      # tests PC (GCC du système, -Werror)
    ./build.sh           # produit output/appli.nwa

Windows (Git Bash) : mêmes commandes, avec xPack arm-none-eabi-gcc 13.3 et w64devkit (tests) dans `../tools`.

`build.sh` et `tools/games.sh` utilisent la chaîne xPack de `../tools` si elle est là, sinon celle du système.
Limites matérielles : 1 984 Ko d'application et 133 652 octets de RAM, partagés avec les jeux.

## Aperçu sur PC
    ./build.sh apercu && ./output/appli-apercu.exe
Entrée = OK, Maj+Entrée = EXE, Échap = Retour, flèches, chiffres, F12 = capture PNG (output/captures).

## Jeux (NumPlay)

La tuile Jeux contient 2048, Sudoku, Block Blast, UNO, Snake, Puissance 4, Crossy Road, NumDash et Rider, tirés de
[NumPlay](https://github.com/Mason363/NumPlay) par Mason363 (licence GPL-3.0).
2048 a été inventé par Gabriele Cirulli.

Le code des jeux n'est pas copié ici : `tools/games.sh` le compile depuis un clone du dépôt
placé dans `../ext/NumPlay` (`git clone https://github.com/Mason363/NumPlay ../ext/NumPlay`).
`build.sh` l'appelle tout seul si les jeux ne sont pas encore compilés.
Une fois les jeux dedans, le fichier `appli.nwa` relève de la GPL-3.0 : si tu le partages,
partage aussi ce code source.

Crossy Road, NumDash et Undertale sont repris tels quels des `.nwa` déjà compilés de `prebuilt/` (`RN_PREBUILT` dans games.sh
choisit lesquels sont liés). Limites de la calculatrice : 1 984 Ko d'appli et 133 652 octets de RAM, partagés par tous les jeux.
Rider a été recompilé avec une arène physique Box2D de 92 000 octets au lieu de 102 400 (ses tests passent : niveaux, course sans fin, sauvegardes) pour laisser de la RAM à RyanNote. Undertale pèse 1,7 Mo : il oblige à retirer UNO et Snake, et ne tient pas avec
NumDash. Dans RyanNote, les tampons de la fiche et des calculateurs vivent dans la zone commune des jeux pour libérer de la RAM.

## Structure du dépôt

- `content/*.txt` : fiches et menus par matière ; `cours/` : cours détaillés.
- `src/` : code C de l'app (`solvers.c` calculateurs, `main.c` interface, `fmt.c`, `wrap.c`, `save.c`, `assets.c`).
- `tools/` : génération du contenu (`gen.js`), icônes, polices, jeux, `setup.sh`.
- `sim/` et `web/` : simulateurs Linux, Windows et navigateur.
- `test/` : tests PC. `games/` et `prebuilt/` : jeux.
