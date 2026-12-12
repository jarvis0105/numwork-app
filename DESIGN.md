# NumR : identité visuelle

> **NumR. Quietly intelligent.**
> Scandinavian Luxury Soft UI : une calculatrice qui évoque un instrument scientifique haut de gamme,
> calme, précis, élégant et agréable à utiliser.

NumR est un logiciel éducatif pensé pour l'écran NumWorks (320 × 240), pas un site web en miniature.
Ces règles valent pour toutes les versions, sur **toutes** les rubriques, fiches, formulaires et résultats :
le style ne change jamais d'un écran à l'autre. Une modification qui les contredit doit être refusée ou discutée.

## 1. Les trois influences

| Influence | Part | Ce qu'elle apporte |
|---|---|---|
| Scandinave | 40 % | blanc cassé, gris très clair, espacements équilibrés, interface apaisante |
| Neumorphisme | 25 % | reliefs discrets, cartes et touches légèrement surélevées, sélection légèrement enfoncée |
| Luxe minimaliste | 35 % | peu d'éléments décoratifs, finitions soignées, typographie élégante, rien de superflu |

## 2. Palette

| Clair | | Sombre | |
|---|---|---|---|
| Glacier (fond **et** cartes) | `#EFF3F7` | Night (fond) | `#111C29` |
| Creux (champs, sélection) | `#DEE3EF` | Surface (cartes) | `#1B2A3A` |
| Ombre proche / lointaine | `#BDC7D6` / `#CED7E7` | Relief (lumière, bords) | `#293D52` |
| Anthracite (texte, logo) | `#29384A` | Blue | `#64A9E0` |
| Bleu ardoise (accent, interactions) | `#426994` | Cyan | `#76C9DC` |
| Cyan (accents pédagogiques, **jamais de texte**) | `#8DC9DC` | | |

Les couleurs du thème clair sont des valeurs exactes de la grille RGB565 de l'écran : une nuance « entre deux »
serait arrondie et pourrait changer de teinte. Toute nouvelle couleur doit être vérifiée sur cette grille.

Dans le code (`apply_theme` de `src/main.c`), tout le reste se déduit de ces couleurs :

- `CARD` : surface des cartes. En clair, c'est la couleur du fond : une seule surface, seul le relief détache les cartes.
- `ICE` : le fond des creux (champs de saisie, recherche, élément choisi).
- `HI`, `SH`, `SH2` : la lumière (blanc ou Relief) et deux ombres (fixées pour Glacier ; ailleurs, le texte mélangé
  au fond à 23 % et 11 %).
- `BLUE` : l'accent pour les surfaces et les icônes.
- `INK` : le bleu des **textes**, plus foncé en clair pour garder un contraste suffisant.
- `ON` : le texte posé sur du bleu (blanc en clair, Night en sombre).

Les autres thèmes (NumWorks, Menthe, Lavande, Sable, Contraste) changent les teintes, jamais la structure.

### Styles

Quatre thèmes sont des **styles** : ils changent aussi la forme des cartes et des touches. `soft_c()` les renvoie vers
`flat_c()`, qui garde les trois modes (carte, creux, élément choisi) :

| Style | Palette | Forme |
|---|---|---|
| Néo-brutal | crème, blanc, encre noire, jaune, bleu vif, rose | bordure noire 2 px (1 px pour les petites touches), ombre dure décalée de 3 px ; élément choisi : fond jaune, ombre bleue |
| Terminal | phosphore vert sur noir | angles droits, bordure 1 px, aucune ombre, tout en police de la calculatrice |
| Suisse | blanc, noir, un seul rouge | angles droits, filets 1 px, creux sans bordure, élément choisi : bordure rouge 2 px |
| Néon | nuit violette, rose, cyan | bordure vive 1 px entourée d'un halo pâle 1 px |

Ces styles suivent les mêmes règles : élément choisi visible au premier coup d'œil, maths en police native, cyan (ou
son équivalent) pour la pédagogie.

## 3. Le relief : `soft()`

Une seule fonction dessine tous les reliefs, toujours à l'intérieur du rectangle donné :

| Mode | Rendu | Usage |
|---|---|---|
| 0, surélevé | lumière 1 px en haut et à gauche, ombre 1 px à droite, tranche 3D de 3 px en bas | cartes, bulles, fenêtres, touches |
| 1, enfoncé | ombre 2 px en haut et à gauche, lumière 1 px en bas et à droite | champs de saisie, recherche, « En bref » |
| 2, enfoncé et choisi | comme 1, entouré d'un anneau bleu de 1 px | élément sélectionné, champ actif, touche activée |

- **Relief 3D** : sous chaque carte, une tranche nette de 3 px (deux tons sombres, un clair), sans flou ni grande ombre pré-rendue.
- Sur l'accueil et ses listes (verre), même idée avec `cv_slab()` : tranche de 3 à 4 px sous chaque plaque ; la tuile choisie se soulève de 3 px (tranche de 7 px, de la couleur d'accent), appuyée elle s'enfonce. Les pastilles d'icône sont de petits cubes (tranche de 3 px).
- Le bouton principal (`button()`, EXE) est bleu, avec 1 px de lumière et d'ombre, et un texte en Geist.
- Les touches de la barre du bas sont de petites touches en relief (`keycap()`).
- La sélection doit se voir **sans** le relief : anneau bleu, icône pleine en bleu, texte en `INK`.

## 4. Mesures

```c
#define R_CARD 6  /* cartes, bulles, fenêtres */
#define R_CTRL 5  /* champs, boutons, éléments de liste */
#define R_PILL 4  /* petites étiquettes et touches */
```

N'utiliser que ces trois rayons.

## 5. Typographie et icônes

- **En-têtes d'écran** : Geist SemiBold 15 px (`title_text`, `F_TITLE`).
- **Titres de carte des fiches et des résultats** : Geist SemiBold 15 px (`F_TITLE`), espace de 7 px entre deux cartes (`CARD_GAP`).
- **Titres de carte des listes, d'Archimède, des paramètres** et **bouton EXE** : Geist SemiBold 13 px (`F_CARD`).
- **Touches, actions de la barre du bas et libellés des champs** : Geist Medium 11 px (`F_UI`).
- Les trois tailles se posent sur la même ligne de base (`geist_text`). Un texte qui contient un caractère absent de Geist
  passe entièrement en police NumWorks (grande pour 15 et 13, petite pour 11).
- Un titre doit rester **moins imposant** que la valeur ou le résultat qu'il annonce.
- **Contenu et maths** : la police native NumWorks, lisible et avec tous les symboles.
- **Icônes** : Lucide, 18 px, trait fin, une seule couleur.

## 6. Composants

- **Pas de barre latérale** : le contenu prend toute la largeur de l'écran ; on revient à l'accueil par Retour.
- **Calculateurs** : toujours dans cet ordre : « Les réponses », puis « Pour la copie » (la rédaction attendue, en
  phrases, virgules décimales, théorèmes cités), puis le détail. `copie_reorder()` garantit cette place.
- **Cartes** : surélevées, sans bordure. « Les réponses » se distingue par un fond teinté, un titre bleu et
  l'ampoule.
  Quand elle commence par **un seul résultat court** (« a ≈ 6.245 », « PIB = 1660 »), il passe en grand : un creux,
  un filet cyan, le nom en Geist 15, la valeur en Geist 22 (chiffres seulement), le calcul exact en petit à droite.
  Plusieurs résultats sur la ligne (« ; », « ou », « et ») : on garde l'affichage en lignes.
- **Champs** : des creux (fond `ICE`) où l'on écrit. Le champ actif est entouré de bleu et a un curseur.
- **En-tête et barre du bas** : posés sur le fond et séparés par un pli d'un pixel. Sur le verre (listes, recherche),
  la barre du bas garde les mêmes touches, en petites plaques de verre avec leur tranche (`glass_footer`), sans pli.
- **Accueil** : la barre (recherche, heure, réglages), puis une grille de tuiles 2 × 3 de même taille : « Reprendre »
  (la dernière fiche à sa page, le dernier calculateur avec ses valeurs, ou la série Réviser en cours) et « Réviser »,
  puis Matières, Solveur, Favoris, Jeux. Sans rien à reprendre, Réviser prend toute la largeur. Reprendre est choisie
  à l'ouverture : OK suffit pour continuer.
- **Réviser** : une carte « Question » en relief, puis la réponse dans un creux au filet cyan (comme « En bref »), sous
  la question qui ne bouge pas. Police de la calculatrice, en grand si tout tient. En bas : OK, puis OK « Je savais »
  ou Effacer « À revoir ». La fin de série est une liste : « Nouvelle série », puis un chapitre à revoir par carte.
- **Archimède** : il aide sans décorer. Il apparaît sur l'accueil, dans la recherche, dans « Comment faire ? »
  et dans les erreurs, jamais au milieu d'un résultat.
- **Interactions** : rapides et discrètes. Pas d'animation, et on ne redessine que ce qui change.

## 7. À éviter

- glassmorphism, flous, transparences, **sauf sur l'accueil et ses listes** : leur verre en relief 3D sur un dégradé fixe (`cv_glass`, `cv_slab`, `fond_rgb`), aux rayons `R_CARD`/`R_CTRL`/`R_PILL` comme partout, est la direction artistique de l'appli. Pas d'animation de fond. Ailleurs (pages, cours, solveurs), pas de verre ;
- grandes ombres floues, ou reliefs plus épais que la tranche 3D (4 px, 7 px pour la tuile soulevée) ;
- dégradés décoratifs (le relief n'est pas un dégradé) ;
- gros arrondis, formes en capsule ;
- esthétique gaming : néons, couleurs saturées, effets (à réserver aux jeux NumPlay) ;
- écrans surchargés : un écran = une idée, au plus 4 cartes ou 7 lignes ;
- un relief qui rend un élément difficile à identifier : le relief embellit, il ne remplace pas la lisibilité.

## 8. Avant de valider un écran

1. Il est lisible en thème clair **et** en thème sombre (dans l'aperçu : `REVIA_KEYS="6,right,back,…"` pour le
   sombre).
2. L'élément sélectionné se repère au premier coup d'œil.
3. Les maths restent dans la police native.
4. La touche à presser est indiquée en bas de l'écran.
5. Rien de ce qui est listé dans « À éviter ».
