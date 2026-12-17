# Identité visuelle

> Une interface sobre et précise, dans l'esprit des Réglages d'iOS : des groupes blancs sur un fond gris clair,
> des filets fins, un seul accent discret.

L'appli est un logiciel éducatif pensé pour l'écran NumWorks (320 × 240) lu de près, pas un site web en miniature.
Ces règles valent pour toutes les versions, sur **tous** les écrans : rubriques, fiches, formulaires, résultats,
recherche, paramètres. Une modification qui les contredit doit être refusée ou discutée.

## 1. L'idée (direction « Groupée »)

| Principe | Ce qu'il donne à l'écran |
|---|---|
| Groupes | les lignes d'une liste, les champs d'un calculateur, les parties d'un résultat : des groupes blancs aux coins de 6 px, posés sur le fond |
| Filets | entre deux lignes d'un groupe, un filet de 1 px qui part du texte (pas de l'icône) ; aucune ombre, aucun relief |
| Un accent | une seule couleur pour ce qui est choisi ou principal ; tout le reste en deux gris |
| Densité | 5 lignes par liste, titre et sous-titre sur chaque ligne |

## 2. Les deux thèmes (Paramètres > Thème)

Deux palettes constantes en flash (`styles[]`, `src/main.c`), gardées dans `ryannote.py` (lettre `p` Clair,
`q` Sombre ; les anciens styles `r` à `t` deviennent Sombre).

| Rôle | Clair | Sombre |
|---|---|---|
| Fond (`BG`) | `#F0F4F0` (affiché F7F7F7) | `#000000` |
| Groupe (`CARD`) | `#FFFFFF` | `#202420` |
| Creux, élément enfoncé (`ICE`) | `#E8ECE8` | `#303430` |
| Filet (`LINE`) | `#D8DCD8` | `#383C38` |
| Accent (`BLUE`, `BTN`) | `#2860D8` | `#3070E0` |
| Texte sur l'accent (`ON`) | `#FFFFFF` | `#FFFFFF` |
| Texte (`TEXT`) | `#181C18` | `#F0F4F0` |
| Texte secondaire (`MUTED`) | `#585C58` | `#B0B4B0` |
| Traits discrets, chevrons (`FAINT`) | `#A8ACA8` | `#686C68` |
| Accent des textes (`INK`) | `#2050C0` | `#78A0F8` |
| Fond de l'élément choisi (`SEL`) | `#E8F0F8` | `#182848` |
| Erreur (`RED`) | `#C82020` | `#F88880` |
| 2e courbe (`GR2`) | `#D06018` | `#F0A040` |

Valeurs sur la grille RGB565 de l'écran (R et B par 8, G par 4). **Gris neutres** : un gris s'écrit avec G = R + 4
en hexadécimal (`#F0F4F0` s'affiche F7F7F7) ; avec G = R, l'écran le montre légèrement violet. Contrastes : texte
≥ 12:1, texte secondaire ≈ 6,9:1 (Clair) et `INK` ≥ 6:1 sur le groupe et sur `SEL`. À contrôler aussi sur la calculatrice,
pas seulement sur une capture agrandie. `FAINT` ne porte jamais de texte. `CYAN` (l'accent mêlé au groupe) sert aux
traits pédagogiques, **jamais au texte**. Le rouge est réservé aux erreurs et à « Réinitialiser », l'or à l'étoile des favoris.

## 3. États

| État | Rendu |
|---|---|
| repos | ligne du groupe (`CARD`) |
| choisi | fond `SEL` + trait de l'accent de 3 px à gauche (rayon 1) ; icône et chevron à l'accent |
| enfoncé (OK, 35 ms) | fond `ICE` |
| champ actif | fond `SEL`, trait de l'accent, libellé en `INK`, curseur `_` |
| champ de recherche actif, touche du clavier choisie | fond `SEL` + anneau de 1 px de l'accent |

L'élément choisi se repère par le trait **et** le fond, jamais par la couleur seule.

## 4. Mesures

```c
#define HEADER_H 40 /* fil d'Ariane (ligne de base 15), puis le titre (ligne de base 32) */
#define FOOTER_H 20
#define ROW_H 34    /* une ligne de liste */
#define LIST_TOP 44
#define R_CARD 6    /* groupes, fenêtres, graphiques */
#define R_CTRL 4    /* champs, boutons, touches */
```

Marges de 8 px au bord de l'écran ; texte à 16 px du bord (8 px dans le groupe) ; icône à 12 px dans le groupe,
texte à 34 px. Espacements en multiples de 4 (sauf le filet, 1 px). Rien d'autre que ces rayons.

## 5. Typographie et icônes

| Rôle | Police |
|---|---|
| Titre d'écran | Geist SemiBold 15 (`F_TITLE`) |
| Titre de partie (résultats, fiches), bulle d'aide | Geist SemiBold 13 (`F_CARD`) |
| Ligne de liste, libellé de champ, valeur d'un réglage, aide | Geist Regular 13 (`F_ROW`) |
| Texte des fiches, des résultats et des bulles | IBM Plex Sans Regular 13 (`F_BODY`, `prose()`) |
| Sous-titre, légende, aide, action de la barre du bas | Geist Regular 11 (`F_SMALL`) |
| Fil d'Ariane, touches, position « 3/14 », heure | Geist Medium 11 (`F_UI`) |
| Grand résultat (chiffres) | Geist SemiBold 22 (`F_HERO`) |

- Toutes les tailles se posent sur la même ligne de base (`geist_text` : y + 14). Un texte qui contient un caractère
  absent de Geist passe entièrement en police NumWorks.
- Pas de majuscules d'affichage, pas de gras hors des titres.
- **Texte courant** (fiches, résultats, bulles) : proportionnel, en IBM Plex Sans 13, découpé au pixel (`wrap_adv`).
  Exposants et indices dessinés en petit ; les signes absents de Plex (grec, ∈, ⇔...) viennent d'Inter puis de DejaVu
  Sans, à la génération : jamais tout un texte qui bascule en monospace.
- **Monospace (police NumWorks)** : seulement ce qui doit s'aligner ou se taper : code Python en retrait (`is_code`),
  valeurs saisies, cases du tableau, graduations des graphiques.
- **Icônes** : Lucide, 16 px, trait 2 d'origine, une seule couleur (`INK`, l'accent quand la ligne est choisie,
  `MUTED` pour la loupe et la roue). Jamais de pastille ni de fond derrière une icône.
- Régénérer : `node tools/icons.js <node_modules> <dossier>` puis `python3 tools/assets.py <dossier> <Geist-SemiBold.ttf>`
  (Geist-Medium et Geist-Regular pris dans le même dossier ; `@fontsource/ibm-plex-sans@5.3.1` installé à côté de `geist`).

## 6. Composants

- **En-tête** (`header`) : sur le fond, le fil d'Ariane en `F_UI` gris (rubriques séparées par un petit chevron, trop
  long : il perd ses premiers éléments), puis le titre. À droite du titre : la position (« 3/14 ») en gris, l'étoile
  si la fiche est un favori. Pas de rubrique : le fil d'Ariane dit « Accueil » (ou « Paramètres » dans ses sous-écrans).
- **Accueil** : « Accueil » en titre (pas de nom d'appli à l'écran), l'heure et la roue des réglages à droite ; le champ « Rechercher une notion » ; un
  groupe de quatre lignes sans sous-titre : Matières, Solveur, Favoris, Jeux. Taper une lettre ouvre la recherche.
- **Listes** (`row_at`, `list_card`) : icône, titre en `F_ROW`, sous-titre en `F_SMALL` gris, chevron `FAINT` pour une
  rubrique, étoile pour un favori. Un titre trop long passe sur deux lignes.
- **Barre du bas** : les touches en petites touches blanches cerclées d'un filet (rayon 3), l'action à côté en gris ;
  l'action principale (« EXE Calculer ») dans un bouton plein de l'accent à droite.
- **Calculateurs** : la description en `F_SMALL` sous l'en-tête, puis les champs en un groupe (libellé « a = » à gauche,
  valeurs alignées en colonne ; un champ « ta réponse » vide affiche « (facultatif) »), l'aide en bas derrière
  l'étiquette « Tips ». Ordre des résultats : « Les réponses », « Pour la copie »,
  puis le détail (`copie_reorder()`).
- **Résultats et fiches** : une carte blanche par partie, titre en `F_CARD` et filet dessous ; « Les réponses » se
  distingue par son titre en `INK` (pas d'icône). Formule à retenir : fond `ICE` et trait de l'accent de 2 px ;
  définition : trait `CYAN`. « En bref » en tête de fiche dans un encadré `ICE`. Un seul résultat court passe en grand
  (`F_HERO`).
- **Paramètres** : deux groupes (Thème ; Horloge, Mémoire, À propos, Réinitialiser en rouge), la valeur à droite en gris,
  l'aide de la ligne choisie dessous.
- **Fenêtre d'erreur** : groupe cerclé d'un filet, trait rouge, « Saisie à corriger », bouton « OK Corriger ».
- **Graphiques** : sur `ICE`, la courbe principale à l'accent, la seconde en `GR2` ; les légendes disent « dans l'autre
  couleur », jamais un nom de couleur.
- **Interactions** : pas d'animation ; on ne redessine que ce qui change (les deux lignes concernées, la valeur tapée),
  et chaque pixel une fois (le fond seulement autour des groupes).

## 7. À éviter

- ombres, relief, dégradés, transparences, pilules et grandes tuiles ;
- une deuxième couleur d'accent sur un même écran ;
- des pastilles colorées derrière les icônes, du texte en `CYAN` ou en `FAINT` ;
- du texte coupé : raccourcir le texte ou le passer sur deux lignes ;
- plus de 5 lignes de liste ou de 4 cartes visibles.

## 8. Avant de valider un écran

1. Capture dans les **deux** thèmes (`./build.sh apercu`, puis `REVIA_KEYS="...,shot" ./output/RyanNote-apercu` ;
   Paramètres > Thème, flèche droite, passe en Sombre et reste gardé dans `ryannote.py`).
2. L'élément choisi se repère au premier coup d'œil (fond et trait).
3. Aucun texte coupé ; les maths restent dans la police native.
4. La touche à presser est indiquée en bas de l'écran.
5. `REVIA_STATS=1` : pas plus de pixels envoyés qu'avant pour une même touche.
