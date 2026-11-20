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

## 3. Le relief : `soft()`

Une seule fonction dessine tous les reliefs, toujours à l'intérieur du rectangle donné :

| Mode | Rendu | Usage |
|---|---|---|
| 0, surélevé | lumière 1 px en haut et à gauche, ombre 1 px à droite, 2 px dégradée en bas | cartes, bulles, fenêtres, touches |
| 1, enfoncé | ombre 2 px en haut et à gauche, lumière 1 px en bas et à droite | champs de saisie, recherche, « En bref » |
| 2, enfoncé et choisi | comme 1, entouré d'un anneau bleu de 1 px | élément sélectionné, champ actif, touche activée |

- Ombres de **1 à 2 px au maximum**, sans flou ni grande ombre pré-rendue.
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
- **Titres de carte** (fiches, résultats, listes, Archimède, paramètres) et **bouton EXE** : Geist SemiBold 13 px (`F_CARD`).
- **Touches, actions de la barre du bas et libellés des champs** : Geist Medium 11 px (`F_UI`).
- Les trois tailles se posent sur la même ligne de base (`geist_text`). Un texte qui contient un caractère absent de Geist
  passe entièrement en police NumWorks (grande pour 15 et 13, petite pour 11).
- Un titre doit rester **moins imposant** que la valeur ou le résultat qu'il annonce.
- **Contenu et maths** : la police native NumWorks, lisible et avec tous les symboles.
- **Icônes** : Lucide, 18 px, trait fin, une seule couleur.

## 6. Composants

- **Barre latérale** : compacte (44 px), d'un gris à peine plus foncé que le fond et séparée par un pli (ombre puis
  lumière). Le logo est une pastille Deep Navy en relief, avec un N blanc et un point cyan. La rubrique choisie
  est une touche enfoncée, dont l'icône est bleue quand la barre a le focus.
- **Cartes** : surélevées, sans bordure. « Les réponses » se distingue par un fond teinté, un titre bleu et
  l'ampoule.
  Quand elle commence par **un seul résultat court** (« a ≈ 6.245 », « PIB = 1660 »), il passe en grand : un creux,
  un filet cyan, le nom en Geist 15, la valeur en Geist 22 (chiffres seulement), le calcul exact en petit à droite.
  Plusieurs résultats sur la ligne (« ; », « ou », « et ») : on garde l'affichage en lignes.
- **Cartes flash** : le chapitre en Geist 11 gris, une seule carte en relief, la notion en Geist 15 (13 si elle est
  longue), un filet, puis la définition en police NumWorks. Avant la réponse : ampoule cyan et consigne en gris.
- **Champs** : des creux (fond `ICE`) où l'on écrit. Le champ actif est entouré de bleu et a un curseur.
- **En-tête et barre du bas** : posés sur le fond et séparés par un pli d'un pixel.
- **Archimède** : il aide sans décorer. Il apparaît sur l'accueil, dans la recherche, dans « Comment faire ? »
  et dans les erreurs, jamais au milieu d'un résultat.
- **Interactions** : rapides et discrètes. Pas d'animation, et on ne redessine que ce qui change.

## 7. À éviter

- glassmorphism, flous, transparences ;
- grandes ombres floues ou reliefs de plus de 2 px ;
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
