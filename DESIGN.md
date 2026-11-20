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
| Cloud (fond) | `#F4F5F7` | Night (fond) | `#111C29` |
| Silver (creux, sélection) | `#E7EBF0` | Surface (cartes) | `#1B2A3A` |
| Deep Navy (texte, logo) | `#193451` | Relief (lumière, bords) | `#293D52` |
| Blue (accent) | `#4C91C9` | Blue | `#64A9E0` |
| Cyan (touches légères) | `#8DC9DC` | Cyan | `#76C9DC` |

Dans le code (`apply_theme` de `src/main.c`), tout le reste se déduit de ces couleurs :

- `CARD` : surface des cartes, à peine plus claire que le fond (`#F9FAFB`).
- `HI`, `SH`, `SH2` : la lumière (blanc ou Relief) et deux ombres (le texte mélangé au fond à 23 % et 11 %).
- `BLUE` : l'accent pour les surfaces et les icônes.
- `INK` : le bleu des **textes**, plus foncé en clair pour garder un contraste suffisant.
- `ON` : le texte posé sur du bleu (blanc en clair, Night en sombre).

Les autres thèmes (NumWorks, Menthe, Lavande, Sable, Contraste) changent les teintes, jamais la structure.

## 3. Le relief : `soft()`

Une seule fonction dessine tous les reliefs, toujours à l'intérieur du rectangle donné :

| Mode | Rendu | Usage |
|---|---|---|
| 0, surélevé | lumière 1 px en haut et à gauche, ombre 2 px dégradée en bas et à droite | cartes, bulles, fenêtres, touches |
| 1, enfoncé | ombre 2 px en haut et à gauche, lumière 1 px en bas et à droite | champs de saisie, recherche, « En bref » |
| 2, enfoncé et choisi | comme 1, mais l'ombre est bleutée et le fond est Silver | élément sélectionné, champ actif, touche activée |

- Ombres de **1 à 2 px au maximum**, sans flou ni grande ombre pré-rendue.
- Le bouton principal (`button()`, EXE) est bleu, avec 1 px de lumière et d'ombre, et un texte en Geist.
- Les touches de la barre du bas sont de petites touches en relief (`keycap()`).
- La sélection doit se voir **sans** le relief : fond Silver, ombre bleue, icône pleine en bleu, texte en `INK`.

## 4. Mesures

```c
#define R_CARD 6  /* cartes, bulles, fenêtres */
#define R_CTRL 5  /* champs, boutons, éléments de liste */
#define R_PILL 4  /* petites étiquettes et touches */
```

N'utiliser que ces trois rayons.

## 5. Typographie et icônes

- **Titres** : Geist SemiBold 15 px (`title_text`).
- **Contenu et maths** : la police native NumWorks, lisible et avec tous les symboles.
- **Icônes** : Lucide, 18 px, trait fin, une seule couleur.

## 6. Composants

- **Barre latérale** : compacte (44 px), d'un gris à peine plus foncé que le fond et séparée par un pli (ombre puis
  lumière). Le logo est une pastille Deep Navy en relief, avec un N blanc et un point cyan. La rubrique choisie
  est une touche enfoncée, dont l'icône est bleue quand la barre a le focus.
- **Cartes** : surélevées, sans bordure. « Les réponses » se distingue par un fond teinté, un titre bleu et
  l'ampoule.
- **Champs** : des creux où l'on écrit. Le champ actif a une ombre bleutée et un curseur.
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
