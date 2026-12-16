# NumR : identité visuelle

> **NumR. Quietly intelligent.**
> Une calculatrice moderne : un fond uni, des touches en pilule, un seul accent. Calme, précis, lisible d'un coup d'œil.

NumR est un logiciel éducatif pensé pour l'écran NumWorks (320 × 240), pas un site web en miniature.
Ces règles valent pour toutes les versions, sur **toutes** les rubriques, fiches, formulaires et résultats :
le style ne change jamais d'un écran à l'autre. Une modification qui les contredit doit être refusée ou discutée.

## 1. L'idée

| Principe | Ce qu'il donne à l'écran |
|---|---|
| Touches | cartes, tuiles, listes, champs et boutons en formes très arrondies (pilules), sans filet ni ombre |
| Trois tons | le fond, la surface (les touches), la surface active (les touches de fonction) : l'état se lit au ton |
| Un accent | une seule couleur vive par style pour ce qui est actif ou principal |

## 2. Les cinq styles (Paramètres > Style)

Cinq palettes constantes en flash (`styles[]`, `src/main.c`), choisies dans Paramètres > Style et gardées dans
`ryannote.py` (lettre `p` à `t`). **Papier** est le style par défaut ; une ancienne sauvegarde en Noir devient Graphite.

| Rôle | Papier | Graphite | Minuit | Rétro | Forêt |
|---|---|---|---|---|---|
| Fond (`BG`) | `#F0ECE0` | `#101010` | `#081020` | `#282824` | `#081810` |
| Surface (`CARD`) | `#FFFFFF` | `#282828` | `#182440` | `#383430` | `#182C24` |
| Surface active (`ICE`) | `#E0DCD0` | `#484848` | `#283858` | `#504C48` | `#284838` |
| Accent (`BLUE`, `BTN`) | `#2058C8` | `#E8E8E8` | `#3864E0` | `#E0B040` | `#38BC78` |
| Texte sur l'accent (`ON`) | `#FFFFFF` | `#101010` | `#F8FCF8` | `#282824` | `#081810` |
| Texte (`TEXT`) | `#181818` | `#F8FCF8` | `#F8FCF8` | `#F0E8D8` | `#F8FCF8` |
| Texte secondaire (`MUTED`) | `#605C50` | `#B8B8C0` | `#A8B4D0` | `#D0C4B0` | `#A8C4B0` |
| Accent des textes (`INK`) | `#1848A8` | `#E8E8E8` | `#88ACF8` | `#E8B840` | `#58D490` |
| Erreur (`RED`) | `#C02020` | `#FF9890` | `#FF9890` | `#FF9890` | `#FF9890` |
| 2e courbe (`GR2`) | `#C85818` | `#F0A040` | `#F0B040` | `#78C0B0` | `#F0C060` |

Valeurs sur la grille RGB565 de l'écran (une nuance « entre deux » serait arrondie). Contrastes vérifiés : texte
≥ 7:1 sur toutes les surfaces, texte secondaire et `INK` ≥ 4,4:1, texte sur l'accent ≥ 4,6:1. Toute nouvelle
couleur se vérifie sur la grille et en contraste. Déduits dans `apply_theme` : `CYAN` (l'accent mêlé à la
surface, pour les traits pédagogiques, **jamais pour du texte**) et `LINE` (le filet discret sous les en-têtes).

**L'accent**, c'est la couleur de ce qui est actif ou principal : l'élément choisi (aplat de l'accent, texte `ON`),
le bouton EXE, l'anneau du champ actif, les titres « Les réponses », la courbe principale. Le texte à l'accent
utilise `INK` (plus foncé sur Papier, plus clair sur les fonds sombres). Le rouge reste réservé à « Faux. » et
aux erreurs, l'or à l'étoile des favoris.

## 3. Les surfaces : `soft()` et `rbox()`

| État | Rendu | Usage |
|---|---|---|
| surface | aplat `CARD` | cartes, tuiles, éléments de liste, champs au repos |
| surface active | aplat `ICE` | touches de la barre du bas, « En bref », graphiques, élément enfoncé |
| choisi | aplat de l'accent, texte et icône en `ON` | élément de liste, tuile, réglage, touche du clavier |
| champ actif | aplat `ICE` + anneau de 2 px de l'accent | champ où l'on tape, recherche |

- Aucun filet ni ombre autour des surfaces, sauf l'anneau du champ actif.
- `rbox_ring()` envoie chaque coin en un bloc r × r (couverture calculée par pixel, une racine pour le seul bord),
  le reste en trois aplats : 7 envois au plus, chaque pixel une fois, l'anneau composé dans les coins.
- Le bouton principal (`button()`, EXE) est une pilule de l'accent, texte `ON`.

## 4. Mesures

```c
#define R_CARD 12 /* cartes, tuiles, bulles, fenêtres, graphiques */
#define R_CTRL 99 /* pilule : champs, boutons, éléments de liste (rayon ramené à la demi-hauteur) */
#define R_PILL 99 /* pilule : petites étiquettes et touches */
#define R_MAX 24  /* rayon maximal */
```

N'utiliser que ces rayons. Marges de 8 px au bord de l'écran ; le texte reste à 12 px au moins d'un bord arrondi.

## 5. Typographie et icônes

- **En-têtes d'écran** : Geist SemiBold 15 px (`title_text`, `F_TITLE`).
- **Titres de carte des fiches et des résultats** : Geist SemiBold 15 px (`F_TITLE`), espace de 7 px entre deux cartes (`CARD_GAP`).
- **Titres de carte des listes, d'Archimède, des paramètres** et **bouton EXE** : Geist SemiBold 13 px (`F_CARD`).
- **Touches, actions de la barre du bas et libellés des champs** : Geist Medium 11 px (`F_UI`).
- Les trois tailles se posent sur la même ligne de base (`geist_text`). Un texte qui contient un caractère absent de Geist
  passe entièrement en police NumWorks (grande pour 15 et 13, petite pour 11).
- Un titre doit rester **moins imposant** que la valeur ou le résultat qu'il annonce.
- **Contenu et maths** : la police native NumWorks, lisible et avec tous les symboles.
- **Icônes** : Lucide, 18 px, trait 2,25 (net à cette taille), une seule couleur. Dans les listes et les tuiles,
  l'icône est posée dans une touche ronde (`icon_key`, ton `ICE` ; choisie : l'accent éclairci, icône `ON`).

## 6. Composants

- **Pas de barre latérale** : le contenu prend toute la largeur de l'écran ; on revient à l'accueil par Retour.
- **Accueil** : la barre (recherche, heure, réglages) en pilule, puis 4 grandes tuiles en grille 2 × 2 qui remplissent
  l'écran : Matières, Solveur, Favoris, Jeux. Dans chaque tuile, l'icône en haut à gauche, le nom en Geist 15 et une
  ligne d'aide en bas.
- **Listes** : une pilule par ligne ; l'icône dans sa touche ronde, le titre en Geist 13,
  le sous-titre en petit, un chevron.
- **En-têtes** : le titre posé sur le fond, la description en petit, un filet sous l'en-tête. La position (« 3/12 »)
  dans une petite pilule `ICE` à droite.
- **Barre du bas** : sans filet ; les touches en petites pilules `ICE`, l'action à côté en texte secondaire ; EXE en pilule de l'accent.
- **Calculateurs** : toujours dans cet ordre : « Les réponses », puis « Pour la copie » (la rédaction attendue, en
  phrases, virgules décimales, théorèmes cités), puis le détail. `copie_reorder()` garantit cette place.
- **Cartes de résultats** : « Les réponses » se distingue par un fond teinté de l'accent, un titre à l'encre de
  l'accent et l'ampoule. Un seul résultat court passe en grand : une pilule `ICE`, le nom en Geist 15, la
  valeur en Geist 22 (chiffres seulement), le calcul exact en petit à droite.
- **Ta réponse** : le verdict en tête ; « Faux. » en rouge, « Juste. » comme une ligne à retenir (trait de l'accent).
- **Champs** : des pilules `CARD` où l'on écrit. Le champ actif passe en `ICE` avec l'anneau de 2 px de l'accent, le libellé en `INK` et un curseur.
- **Graphiques et cercle trigo** : sur `ICE`, la courbe principale à l'accent, la seconde en `GR2` ; les légendes disent « dans l'autre couleur », jamais un nom de couleur.
- **Signes ∩ ∪ ⊂** : dessinés au trait (absents de la police) ; ∪ plus large et plus arrondi qu'un U.
- **Archimède** : il aide sans décorer. Il apparaît dans la recherche, dans « Comment faire ? » et dans les erreurs,
  jamais au milieu d'un résultat.
- **Interactions** : rapides et discrètes. Pas d'animation, et on ne redessine que ce qui change.

## 7. À éviter

- relief, ombres, verre, flous, transparences, dégradés : tout est à plat ;
- une deuxième couleur d'accent sur un même écran (le rouge est réservé aux erreurs, l'or à l'étoile des favoris) ;
- des filets autour des surfaces (seul le champ actif a son anneau) ;
- esthétique gaming : néons, couleurs saturées, effets (à réserver aux jeux NumPlay) ;
- écrans surchargés : un écran = une idée, au plus 4 cartes ou 7 lignes ;
- du texte en `CYAN`, ou une sélection qui ne se repère qu'à la couleur.

## 8. Avant de valider un écran

1. Il est lisible dans les **cinq** styles (dans l'aperçu : `REVIA_KEYS="up,right,ok,right"` passe au style suivant ;
   l'aperçu garde le réglage dans `ryannote.py`, un second lancement montre l'écran dans ce style).
2. L'élément sélectionné se repère au premier coup d'œil.
3. Les maths restent dans la police native.
4. La touche à presser est indiquée en bas de l'écran.
5. Rien de ce qui est listé dans « À éviter ».
