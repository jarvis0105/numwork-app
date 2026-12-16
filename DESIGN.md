# NumR : identité visuelle

> **NumR. Quietly intelligent.**
> Papier : une feuille claire, une encre nette, un seul accent. Calme, précis, lisible d'un coup d'œil.

NumR est un logiciel éducatif pensé pour l'écran NumWorks (320 × 240), pas un site web en miniature.
Ces règles valent pour toutes les versions, sur **toutes** les rubriques, fiches, formulaires et résultats :
le style ne change jamais d'un écran à l'autre. Une modification qui les contredit doit être refusée ou discutée.

## 1. L'idée

| Principe | Ce qu'il donne à l'écran |
|---|---|
| Papier | un fond blanc cassé, des cartes blanches posées dessus, un filet fin d'un pixel autour |
| Encre | du texte presque noir ; une seule couleur d'accent, profonde, pour ce qui se choisit ou se retient |
| Calme | pas de relief, pas d'ombre, pas de verre ni de dégradé : l'élément choisi se voit à sa teinte et à son filet |

## 2. Palette

| Rôle | Papier | Blanc | Noir (papier de nuit) |
|---|---|---|---|
| Fond (`BG`) | `#F7F7EF` | `#FFFFFF` | `#101418` |
| Cartes (`CARD`) | `#FFFFFF` | `#FFFFFF` | `#181C21` |
| Filet des cartes (`EDGE`, `LINE`) | `#DEDBCE` | `#D6D7D6` | `#313439` |
| Filet des creux (`EDGE_IN`) | `#CECFC6` | `#C6C7C6` | `#393C42` |
| Encre (`TEXT`) | `#212021` | `#212021` | `#EFF3F7` |
| Texte secondaire (`MUTED`) | `#6B6D63` | `#6B6D63` | `#9CA2AD` |
| Erreur (`RED`) | `#C62828` | `#C62828` | `#FF8A80` |

L'accent vient du réglage Couleur (Ciel, Rose, Corail, Pervenche, Lavande, Menthe ; Blanc : bleu ; Noir : argent),
assombri sur le papier par `deepen()` pour rester lisible. Tout le reste s'en déduit dans `apply_theme` (`src/main.c`) :

- `BLUE` : l'accent des filets choisis, des puces, des icônes et du bouton.
- `INK` : l'accent des **textes** (titres de « Les réponses », valeurs choisies), mêlé d'encre pour le contraste.
- `ICE` : la teinte très légère de l'accent (9 %) : creux où l'on écrit, élément choisi.
- `CYAN` : l'accent éclairci, pour les traits pédagogiques (« En bref », définitions), **jamais pour du texte**.
- `ON` : le texte posé sur l'accent (blanc ; fond de nuit en Noir).

Les couleurs fixes sont des valeurs exactes de la grille RGB565 de l'écran : une nuance « entre deux » serait
arrondie et pourrait changer de teinte. Toute nouvelle couleur doit être vérifiée sur cette grille.

## 3. Les surfaces : `soft()`

Une seule fonction dessine toutes les surfaces, à plat, à l'intérieur du rectangle donné (`flat_box`) :

| Mode | Rendu | Usage |
|---|---|---|
| 0, carte | face blanche (`CARD`), filet de 1 px `EDGE` | cartes, tuiles, bulles, touches de la barre du bas |
| 1, creux | face `ICE`, filet de 1 px `EDGE_IN` | champs de saisie, recherche, « En bref », graphiques |
| 2, choisi | face `ICE`, filet de 2 px de l'accent | élément sélectionné, champ actif |

- Chaque pixel part une seule fois à l'écran : coins composés ligne par ligne (le dehors des coins reçoit le fond),
  le milieu en deux ou trois rectangles. On ne repeint pas le fond sous une carte : elle couvre tout son rectangle.
- Le bouton principal (`button()`, EXE) est un aplat de l'accent, texte en Geist, sans relief.
- La sélection doit se voir **sans couleur** : le filet de 2 px suffit.

## 4. Mesures

```c
#define R_CARD 6  /* cartes, tuiles, bulles, fenêtres */
#define R_CTRL 5  /* champs, boutons, éléments de liste */
#define R_PILL 4  /* petites étiquettes et touches */
```

N'utiliser que ces trois rayons. Marges de 8 px au bord de l'écran.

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
- **Accueil** : la barre (recherche, heure, réglages) en creux, puis 4 grandes tuiles en grille 2 × 2 qui remplissent
  l'écran : Matières, Solveur, Favoris, Jeux. Dans chaque tuile, l'icône en haut à gauche, le nom en Geist 15 et une
  ligne d'aide en bas.
- **Listes** : une carte par ligne ; l'icône seule à l'encre de l'accent (sans pastille), le titre en Geist 13,
  le sous-titre en petit, un chevron.
- **En-têtes** : le titre posé sur le fond, la description en petit, un filet sous l'en-tête. La position (« 3/12 »)
  dans une petite étiquette `ICE` à droite.
- **Barre du bas** : un filet au-dessus ; les touches en petites cartes à filet, l'action à côté en texte secondaire.
- **Calculateurs** : toujours dans cet ordre : « Les réponses », puis « Pour la copie » (la rédaction attendue, en
  phrases, virgules décimales, théorèmes cités), puis le détail. `copie_reorder()` garantit cette place.
- **Cartes de résultats** : « Les réponses » se distingue par un fond teinté de l'accent, un titre à l'encre de
  l'accent et l'ampoule. Un seul résultat court passe en grand : un creux, un trait `CYAN`, le nom en Geist 15, la
  valeur en Geist 22 (chiffres seulement), le calcul exact en petit à droite.
- **Ta réponse** : le verdict en tête ; « Faux. » en rouge, « Juste. » comme une ligne à retenir (trait de l'accent).
- **Champs** : des creux où l'on écrit. Le champ actif a le filet de 2 px de l'accent et un curseur.
- **Signes ∩ ∪ ⊂** : dessinés au trait (absents de la police) ; ∪ plus large et plus arrondi qu'un U.
- **Archimède** : il aide sans décorer. Il apparaît dans la recherche, dans « Comment faire ? » et dans les erreurs,
  jamais au milieu d'un résultat.
- **Interactions** : rapides et discrètes. Pas d'animation, et on ne redessine que ce qui change.

## 7. À éviter

- relief, ombres, verre, flous, transparences, dégradés : la feuille est plate ;
- une deuxième couleur d'accent sur un même écran (le rouge est réservé aux erreurs, l'or à l'étoile des favoris) ;
- gros arrondis, formes en capsule ;
- esthétique gaming : néons, couleurs saturées, effets (à réserver aux jeux NumPlay) ;
- écrans surchargés : un écran = une idée, au plus 4 cartes ou 7 lignes ;
- du texte en `CYAN`, ou une sélection qui ne se repère qu'à la couleur.

## 8. Avant de valider un écran

1. Il est lisible en Papier, en Blanc **et** en Noir (dans l'aperçu : `REVIA_KEYS="up,right,ok,left,back,…"` passe
   en Noir ; l'aperçu garde le réglage dans `ryannote.py`).
2. L'élément sélectionné se repère au premier coup d'œil.
3. Les maths restent dans la police native.
4. La touche à presser est indiquée en bas de l'écran.
5. Rien de ce qui est listé dans « À éviter ».
