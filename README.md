# NumR (RyanNote) : révisions lycée pour NumWorks

App NumWorks hors-ligne : 150 fiches (Maths 2nde → Terminale spé, NSI, SES, Enseignement scientifique),
51 calculateurs qui expliquent chaque étape, des jeux, et Archimède comme guide.
Règles de design : voir [DESIGN.md](DESIGN.md).

## Version 11 : SES utile pour le bac, design Glacier

- **SES : des cours pour l'épreuve.** Chaque chapitre de Première et de Terminale est réécrit avec :
  - les **définitions à savoir** (les notions du programme, formulées comme en partie 1 de l'EC) ;
  - les **mécanismes** enchaînés étape par étape (A → B → C) ;
  - les **auteurs** à citer ;
  - une rubrique **« Pour la copie »** (exemple, piège, ce qu'il faut écrire).
- **Nouveaux chapitres** : « Raisonner en sciences sociales », « Marchés imparfaits », « Organisation des entreprises ».
- **Nouvelles fiches de méthode** : « Épreuves du bac : la méthode » (EC1, EC2, EC3, dissertation, verbes du sujet) et
  « Phrases de lecture » (comment lire chaque type de donnée).
- **5 nouveaux calculateurs SES**, qui donnent la phrase à recopier :
  - Points ou pourcentage ? ;
  - Part, proportion ;
  - Inégalités : D9/D1 ;
  - Table de mobilité : lire ;
  - Odds ratio (fluidité).
- **« Pour la copie »** ajouté aux calculateurs Taux d'évolution, Élasticité-prix, Taux de chômage et Volume, pouvoir d'achat.
  Les phrases à recopier écrivent les nombres à la française (7,59 et non 7.59).
- **Recherche par notion** : la recherche trouve aussi les sections des fiches (« discriminant »), les définitions
  (« externalité ») et les auteurs de SES (« Schumpeter ») : 682 notions. Archimède donne la définition, et la fiche
  s'ouvre directement sur la bonne section.
- **Design (DESIGN.md)** :
  - palette Glacier, une seule surface (fond = cartes), couleurs sur la grille RGB565 ;
  - sélection : anneau bleu de 1 px ;
  - Geist en 15 (en-têtes), 13 (titres de carte, EXE) et 11 (touches, libellés) ;
  - grand résultat en Geist 22 dans « Les réponses ».
- **Retirés** : les cartes flash, et les calculateurs Seuil de rentabilité et Intérêts simples/composés
  (gestion, hors du programme de SES).
- **Accueil** : Recherche, Favoris, Solveur, Jeux (la carte « Reprendre » est retirée). « Calculatrice » devient
  « Solveur » partout (barre latérale, menu, liens des fiches).
- **Thèmes : 4 thèmes x 4 palettes** (Paramètres → Thème, puis Palette). Sombre (par défaut) : Nuit, Graphite, Forêt,
  Prune ; Néo-brutal : Jaune, Rose, Menthe, Ciel ; Terminal : Vert, Ambre, Cyan, Papier ; Néon : Rose, Cyan, Lime,
  Crépuscule. Clair, NumWorks, Menthe, Lavande, Sable, Contraste et Suisse sont retirés ; un ancien ryannote.py garde
  Néo-brutal, Terminal et Néon, le reste passe en Sombre (le thème s'enregistre maintenant en lettre, a à d).
- **Accueil** : cartes avec une pastille d'icône centrée, teintée de l'accent, le titre centré dessous ; la carte
  Favoris montre le nombre de favoris.
- **Intro au lancement** (src/intro.c) : « Butterfly » d'Edward Jones (github.com/edwardjones7/ascii-art, licence MIT,
  texte de la licence en bas du fichier) porté de Python en C, même scénario et mêmes temps, mais c'est « NumR » qui se
  tape au début (au lieu de « metamorphose() ») : curseur, NumR tapé puis brouillé, chrysalide qui scintille, tourne,
  frissonne et se fend, éclats au vent, papillon qui se déplie, bat des ailes, vient vers nous et se défait en lettres
  (10 s ; une touche passe ; Paramètres → Intro : Oui/Non). Environ 5 300 points 3D par image sur une grille de
  64 x 30 caractères 5 x 8 ; images envoyées après le retour de balayage de l'écran (pas de déchirure) ; 45 Ko pris
  dans la zone des jeux (libre au lancement) ; 8,7 ms de calcul par image au rythme d'une N0110 (émulateur).
- **Moto X3M plus facile à prendre en main** (MX_EASY) : il démarre directement sur le premier niveau pas encore fini
  (avant, PLAY ouvrait la carte sur le niveau 50, puisque tout est débloqué) ; après une chute, on repart tout seul
  au point de reprise au bout d'une seconde. La carte reste accessible par Retour (pause), puis Carte.
  La TNT : un mur de TNT se passe en freinant (bas) pour la laisser exploser, puis en repartant (panneau STOP) ;
  un message « TNT  FREINE ET ATTENDS » s'affiche quand elle approche, et son souffle projette moins la moto.
- **Jetpack Joyride** dans les Jeux (prebuilt/jetpack.nwa, app fournie par l'utilisateur, 163 Ko) ; NumVisuals retiré.
- Accueil : les 4 boutons sans description (icône et titre).
- **Favoris** : touche **+** sur une fiche, un calculateur ou un jeu (dans une liste ou une fois ouvert) pour
  l'ajouter ou le retirer ; une étoile le signale. La carte « Favoris » de l'accueil (à la place de « Jeux », qui est
  dans la barre latérale) les liste ; + ou ⌫ y retire. 16 au maximum, gardés dans numrfav.py (des commentaires
  Python « #F rubrique|titre »), retrouvés par leur titre : ils survivent aux nouvelles versions. Icône Lucide « star ».
- **SES, méthodologie de l'épreuve** (Matières → SES → Méthodes et calculs) : 6 fiches au lieu d'une : l'épreuve en
  un coup d'œil (choix du sujet, gestion des 4 h), partie 1, partie 2 (lire, calculer, montrer, pièges), partie 3
  (paragraphes AEI), dissertation (analyse, problématique, plans, introduction, transitions, conclusion), boîte à
  phrases (connecteurs, phrases types).
- **Zombie Tsunami** rejoint les Jeux (prebuilt/zombie.nwa, app déjà compilée fournie par l'utilisateur, 29 Ko).
  Splash et Paper.io ont été retirés (le code de Splash reste dans games/splash, hors de la compilation). Subway Surfers (1,65 Mo) ne tient pas, même sans Moto X3M.
- **Home** : NumR quitte sur l'événement Home (ou On/Off) que renvoie Epsilon, comme le lanceur NumPlay, sans relire
  le clavier en parallèle.
- **Splash**, un jeu original (games/splash) : une course de bouées sur un toboggan géant tiré au hasard à chaque
  partie, contre 7 adversaires. Gauche/droite pour se pencher, OK pour le turbo (2 par course). Dans les spirales,
  se pencher vers l'extérieur fait sauter hors du tube : on peut retomber sur l'étage du dessous (raccourci)… ou dans
  l'eau. 25 Ko, 30 images/s.
- **Réglages enregistrés partout** : ryannote.py est écrit avec les fonctions de stockage de NumPlay (np_epsilon_*.h),
  qui trouvent le système de fichiers sur toutes les versions récentes ; avant, « Sauvegarde impossible (mémoire pleine) »
  pouvait s'afficher dans Paramètres alors que la mémoire était libre.
- **Home sans risque** : Epsilon retient Home pendant que NumR tourne ; NumR quitte proprement (RAM vidée) au lieu
  d'être coupé net, ce qui pouvait faire planter la calculatrice plus tard. Dans un jeu, Home ramène à NumR.
- **Barre latérale** : une rubrique Jeux (manette), entre Matières et Paramètres ; touches 1 à 6.
- **Animations** : la pastille de la barre latérale glisse d'une rubrique à l'autre, les cartes d'un menu arrivent
  en cascade, celles de l'accueil apparaissent l'une après l'autre, et une carte s'enfonce un instant quand on l'ouvre.
- **Jeux** : Snake, Puissance 4, Crossy Road et **Moto X3M** (Rider et Snow Rider 3D retirés pour lui faire de la place).
  Moto X3M est allégé de moitié (prebuilt/motox3m.nwa, 997 Ko au lieu de 1,87 Mo, ses 50 niveaux, ses 6 motos) :
  niveaux compressés (deflate) décompressés au chargement dans la fin de son arène, images en 16 couleurs, grands fonds
  en demi-résolution ; son arène passe de 70 000 à 66 500 octets (assez pour les 50 niveaux, mesuré sur ARM).
  Recette dans ../ext/NumPlay/games/motox3m : `python3 tools/lite.py` puis `make EXTRA="-DMX_ARENA=66500 -DMX_UNLOCK -DMX_EASY"`
  (MX_UNLOCK : les 50 niveaux ouverts et les 6 motos à soi dès le départ, les étoiles gagnées restent).
  NumR installé : 1,44 Mo sur 2,03 Mo ; RAM : 130 889 octets sur 133 652.
- **« Pour la copie » dans les 57 calculateurs** : juste après « Les réponses », la rédaction attendue en phrases
  (« Δ > 0, donc l'équation admet deux solutions… », « Or …, donc … », théorèmes cités, unités), avec les vrais nombres
  du calcul et des virgules décimales. Le détail des calculs suit plus bas.
- **Sens de variation d'une suite, rédigé** : nouveau calculateur « Sens de variation (suite) ». On donne u(n) ; il écrit
  la rédaction attendue : u(n+1) - u(n) = ... développé, signe justifié, conclusion (« croissante à partir du rang 2 »).
  Polynômes en n (calcul exact), A × q^n + B (factorisation par q^n), sinon fonction associée f. « Suite : je trouve
  le type » rédige aussi le cas arithmétique et géométrique. La fiche Suites gagne un modèle de rédaction.
- **Quatre styles** dans Paramètres > Thème, en plus des sept thèmes : **Néo-brutal** (bordures noires, ombres dures,
  jaune), **Terminal** (phosphore vert, police de la calculatrice), **Suisse** (blanc, noir, rouge, angles droits) et
  **Néon** (nuit violette, contours lumineux). Ils changent la forme des cartes et des touches, pas seulement les couleurs.
- **SES, production** : nouveau calculateur « Coûts, recette, profit » à partir d'un tableau (quantités et coûts totaux,
  saisis case par case) : CF, CV, coût moyen, coût marginal, recette totale et marginale, profit, quantité qui maximise
  le profit (règle Rm = Cm), valeur ajoutée si l'on donne les consommations intermédiaires. La fiche devient
  « Coûts, recettes et profit », avec le vocabulaire de SES (définitions, mécanismes, pièges).
- **NSI** :
  - nouvelle fiche « Recherche textuelle » (Terminale) : algorithme naïf, Boyer-Moore (version Horspool), table de
    décalages, exemple déroulé pas à pas et code Python (vérifié contre l'algorithme naïf) ;
  - nouveau calculateur « Adresse IP et masque » : masque en binaire, ET bit à bit, adresse réseau, diffusion, nombre
    de machines, et si une autre IP est sur le même réseau. Section « Adresse IP et masque » dans la fiche Réseaux.
- **Matières** : le bouton Σ de la barre latérale ouvre maintenant Mathématiques, Sciences, NSI et SES. L'ancienne
  rubrique « Révisions » est retirée (5 boutons au lieu de 6, touches 1 à 5). « Enseignement scientifique » s'appelle
  « Sciences ».
- **Sens de variation** :
  - « Dérivée pas à pas » donne maintenant le signe de f'(x), les variations de f et les extremums locaux, sur [-10 ; 10]
    ou sur l'intervalle choisi (champs « de » et « à »). Les valeurs interdites (dénominateur nul, tan) et les bords du
    domaine (ln, racine) coupent l'étude : « décroissante sur [-3 ; 0[, décroissante sur ]0 ; 10] » pour 1/x.
  - « Second degré » : les variations de f dans les réponses.
  - « Suite : je trouve le type » : croissante, décroissante, constante ou alternée, dans les réponses.
- **Calculatrice rangée par niveau** : Seconde (13 calculateurs), Première spé (par thème : algèbre et suites,
  analyse, géométrie, probabilités, Python), Terminale spé (6), puis SES et économie, Sciences, NSI au premier niveau.
  Un calculateur utile à deux niveaux est dans les deux. Même rangement dans Mathématiques > Calculateurs.
  Les liens des fiches (« Calculatrice > ... ») mènent à l'emplacement du même niveau ou de la même matière.
- **Paramètres** : plus de réglage « Couleur », l'accent suit le thème.
- **Aperçu Linux** : utilise les vraies polices NumWorks si `../tools/epsilon-fonts/` les contient.

## Version 10 : tous les calculateurs améliorés

- **« Les réponses » d'abord, partout.** Les 51 calculateurs commencent par la carte des réponses (avant : 9).
  Le détail étape par étape suit, comme sur une copie corrigée.
- **Nombres lisibles.**
  - Notation du lycée : 2,5×10^-6 au lieu de 2.5e-6, avec l'exposant dessiné en petit.
  - Réponses arrondies à 4 chiffres, ou au centime pour les montants.
  - « = » quand c'est exact, « ≈ » quand c'est arrondi.
- **Vérifications.** Systèmes (on remplace x et y), équations du 1er degré, droite par deux points,
  équilibre de marché, développement (test en x = 1), taux moyen, somme des angles (Al-Kashi).
- **« En clair »** ajouté là où il manquait : élasticité, taux réciproque, PGCD, rendement, Wien, compacité…
- **Trigonométrie.**
  - La touche π marche dans les champs (π/3, 3π/4, -π/6).
  - Les valeurs exactes couvrent aussi π/4 (√2/2).
  - Les solutions sont simplifiées (5π/6 au lieu de π - π/6), et une seule famille est donnée quand les deux
    coïncident (cos = ±1, sin = ±1).
- **Loi binomiale.** Le coefficient C(n ; k) et le calcul complet sont affichés : 45 × (1/6)^2 × (5/6)^8.
- **Seuils de suites.** Quand un seuil n'est jamais atteint, l'appli explique pourquoi (les termes se rapprochent
  de la limite L). L'exemple par défaut trouve maintenant un rang.
- **Saisies vérifiées.**
  - Salaire : les cotisations ne peuvent pas dépasser le brut.
  - Pythagore : c doit être le plus grand côté.
  - Al-Kashi : l'angle doit être entre 0° et 180°.
- **Libellés.** Les libellés trop longs pour l'écran sont raccourcis (« angle a », « fonction », « coût fixe »…).
- **Tests.** Nouveaux tests pour ces cas (π, réponses, vérifications). Toutes les saisies pièges (vide, 0, négatif,
  texte, 10^30) passent sous AddressSanitizer sans erreur.

## Version 9 : Scandinavian Luxury Soft UI, « Quietly intelligent. »

- Nouvelle direction artistique (détails dans [DESIGN.md](DESIGN.md)) : 40 % scandinave, 25 % neumorphisme,
  35 % luxe minimaliste.
- Nouvelles palettes :
  - clair : Cloud #F4F5F7, Silver #E7EBF0, Deep Navy #193451, Blue #4C91C9, Cyan #8DC9DC ;
  - sombre : Night #111C29, Surface #1B2A3A, Relief #293D52, Blue #64A9E0, Cyan #76C9DC.
- Relief doux de 1 à 2 px, sur tous les écrans :
  - cartes surélevées ;
  - champs de saisie creusés ;
  - élément choisi enfoncé (fond Silver, ombre bleutée) ;
  - touches de la barre du bas en relief ;
  - bouton EXE bleu en relief.
- Barre latérale claire, logo Deep Navy en relief, nouvelle icône.
- Textes bleus assombris pour rester lisibles ; en sombre, le texte posé sur le bleu devient foncé.
- Le thème sombre prend le bleu par défaut. Les couleurs d'accent sont adoucies.

## Version 8 : identité « Simple. Précis. Intelligent. »

- Style SaaS minimaliste, fixé dans [DESIGN.md](DESIGN.md) pour toutes les prochaines versions.
- Plus aucun dégradé : barre latérale, logo, bouton EXE et éléments sélectionnés en aplats (bleu = actif).
- Arrondis légers et homogènes : 6 px pour les cartes, 5 px pour les champs et boutons, 4 px pour les étiquettes.
- Plus d'animations : chaque écran s'affiche directement (le réglage « Animations » disparaît).
- Nouvelle icône : carré navy, « N » blanc et point cyan, sans dégradé.

## Version 7 : ergonomie, design et pédagogie

- **Ergonomie** : dans la barre latérale, l'aperçu attend 150 ms que l'élève s'arrête (un seul dessin quand on
  descend de plusieurs rubriques) ; dans les formulaires comme dans les tableaux, la 1re touche sur un champ
  remplace l'exemple au lieu de s'y ajouter.
- **Design** : la carte « Les réponses » se distingue (bord et titre bleus, fond teinté, ampoule) ; ∩ ∪ ⊂ et les
  indices (P_A(B)) sont dessinés.
- **Pédagogie** : « Les réponses » en tête des résultats longs (second degré, suite, dérivée, étude de fonction,
  arbre de probabilités, variable aléatoire, statistiques, coût marginal, bénéfice), puis le détail.

## Version 6 : on garde l'essentiel

- **Une seule version**, `./build.sh` → `output/NumR.nwa` : NumR + Snake, Puissance 4, Crossy Road et Rider (skins débloqués).
- **Retirés** : la page discrète et le démarrage caché (Paramètres : 7 lignes au lieu de 9), le Lexique,
  les versions légère et complète, les calculateurs de suites en double (arithmétique, géométrique, récurrence, limite).
- **Suites** : « Suite : je trouve le type » pour débuter, « Suite avancée (avec n) » pour les récurrences plus dures.
- **Première spé** : un menu par chapitre (L'essentiel, puis Cours et Méthode), au lieu de deux séries de fiches en double.
- **Nombres** : un seul format, 0.5 ou 1/3, au lieu de « 0.5 (1/2) ».
- **Calculatrice** rangée comme le programme : Algèbre, Analyse, Géométrie, Probabilités et stats, Python,
  Automatismes, Autres matières (SES et économie, Sciences, NSI), Mode d'emploi.
- **Listes en tableau** (suites, statistiques, variable aléatoire, Python) : OK ouvre un tableau, une valeur par case,
  deux colonnes côte à côte quand il y en a deux ; la 1re frappe dans une case la remplace.

## Version 5 : programme de Première et solveurs généraux

- **Mathématiques > Première spé > L'essentiel : le programme** : les 10 chapitres (second degré, suites, dérivation,
  variations, exponentielle, trigonométrie, produit scalaire, géométrie repérée, probabilités conditionnelles,
  variables aléatoires) + Python et automatismes, avec « En clair » et le calculateur à utiliser.
- **Suite : je trouve le type** : on tape les premiers termes, le solveur reconnaît tout seul « on ajoute r »,
  « on multiplie par q » ou « × a puis + b », puis donne formule, terme, somme, limite et seuil.
  Les solveurs séparés arithmétique / géométrique ne sont plus dans les menus.
- Nouveaux solveurs : Étude de fonction, Tangente, Produit scalaire, Droite ax + by + c = 0, Équation de cercle,
  Al-Kashi, Arbre de probabilités, Variable aléatoire, Python : listes (55 calculateurs).
- Calculatrice rangée par thème : Calcul et équations, Second degré et fonctions, Suites, Trigonométrie,
  Géométrie, Probabilités, Python, Bases (2nde), Économie, Sciences, NSI, SES.
- (Moto X3M ne tenait pas à l'époque : 1 862 Ko et 125 726 octets de RAM. Il a remplacé Rider depuis, allégé.)

## Version 4 (19/11/2026) : Archimède et une appli 2,5 fois plus légère

### Trois versions
| Version | Fichier .nwa | Installé sur la calculatrice | Jeux |
|---|---|---|---|
| `./build.sh` → `output/NumR-base.nwa` | **886 140 octets** | 692 148 octets | Snake, Puissance 4, Crossy Road, Rider |
| `./build.sh leger` → `output/NumR-leger.nwa` | **604 188 octets** | 433 390 octets | 7 (sans NumDash ni Rider) |
| `./build.sh complet` → `output/NumR-complet.nwa` | 1 524 656 octets | 1 260 438 octets | 9 |

NumDash (459 Ko) et Rider (368 Ko) pèsent à eux deux plus que tout le reste : ce sont des jeux NumPlay déjà compilés
(niveaux et images), qu'on ne peut pas alléger sans modifier leur code. Toutes les fonctions de NumR (fiches,
calculateurs, recherche, lexique, Archimède, paramètres) sont identiques dans les deux versions.
Le .nwa reste au format attendu (ELF relogeable lu par nwlink) : rien n'est « zippé ».

### Ce qui a été allégé
| Axe | Action | Gain |
|---|---|---|
| Données | Textes des fiches compressés (LZ77 + Huffman communs, dictionnaire de 2 Ko), décompressés à l'ouverture dans la zone commune des jeux (0 octet de RAM en plus) | 123 678 → 59 410 octets (-52 %) |
| Geist | Police réduite aux 110 caractères qui apparaissent dans un titre ; les autres passent en police NumWorks | 11 574 → 8 442 octets |
| Images | Icônes inutilisées retirées ; Archimède = une image + seulement la zone qui change pour chaque expression | icônes 2 592 octets, Archimède 4 394 octets pour 3 expressions |
| Code C | `run_recur_n` retiré ; `-Os`, LTO et `--gc-sections` déjà en place ; `RN_NO_GAMES` pour mesurer NumR seul (323 Ko) | — |
| Jeux | Version légère sans NumDash ni Rider | -920 Ko |

`tools/gen.js` décompresse chaque fiche après l'avoir compressée et s'arrête si le texte diffère ; les tests PC
décompressent et vérifient les 141 fiches.

Pistes non retenues : regrouper les sections du .nwa (-36 Ko seulement, binaire installé différent) ;
partager la police du lanceur NumPlay copiée dans 3 jeux (~15 Ko, demande de modifier la compilation des jeux).

### Archimède, le guide
D'après le personnage de référence d'AxiomScience : crâne chauve, cheveux gris sur les côtés, grands yeux,
grande barbe grise, toge blanche. Dessiné par `tools/archimede.py` (palette de 16 couleurs + transparence, bords lissés),
avec des accents cyan. Trois expressions :
- **il explique** (doigt levé) : Recherche, et le résumé « En bref » de la notion choisie ;
- **il encourage** (sourire, pouce levé) : Accueil ;
- **il est perplexe** (« ? ») : recherche sans résultat, et erreur de saisie dans un calculateur (fenêtre « Oups, on corrige ? »).

---

## Version 3 (19/11/2026) : interface moderne

### Organisation : une barre latérale à 7 rubriques
| | Rubrique | Contenu |
|---|---|---|
| 01 | Accueil | Archimède, et 4 accès rapides : Reprendre (dernière fiche lue), Recherche, Calculatrice, Jeux |
| 02 | Recherche | Archimède explique la notion choisie avec la phrase « En bref » de la fiche |
| 03 | Calculatrice | Les 41 calculateurs : Maths, Bases (2nde), Économie, Sciences, NSI, SES |
| 04 | Mathématiques | Seconde, Première spé, Terminale spé, calculateurs de maths |
| 05 | Révisions | Enseignement scientifique, NSI, SES (cours et méthodes) |
| 06 | Lexique | Mots des maths et de l'économie, avec exemples |
| 07 | Paramètres | Thème, couleur, niveau, chapitres... |

Haut/bas dans la barre : l'aperçu de la rubrique s'affiche à droite. Droite ou OK : entrer. Gauche ou Retour : revenir.
Touches 1 à 7 : accès direct. Les jeux sont dans Accueil > Jeux (et dans la recherche).

### Style
- Palette : Navy #10264A (barre latérale, texte), Blue #0878D1 (couleur principale, modifiable), Cyan #16B8E8,
  Ice #EAF4FF (sélection, pastilles), Background #F7F9FC. Thème sombre bleu nuit, et thème NumWorks (gris).
- Bordures fines (1 px, 2 px pour la sélection), coins arrondis lissés.
- **Icônes Lucide** (18 px) et hibou dessiné dans le même style (`tools/assets/owl.svg`), 48 px sur l'accueil et la recherche.
- **Titres en Geist SemiBold** 15 px. La NumWorks ne sait dessiner que ses deux polices : Geist est stockée dans l'appli
  sous forme d'images 4 bits (`src/assets.c`, 11,6 Ko ; icônes 4 Ko). Le texte courant garde la police de la calculatrice
  (lisible, et elle connaît √, π, ≤...). Un titre avec un caractère absent de Geist (Δ, Σ, ≠) passe automatiquement en police NumWorks.
- **Résultats en cartes** : chaque partie (« = Titre ») devient une carte blanche à titre en Geist ; formules à retenir sur fond glace
  avec un trait bleu, définitions en cyan, étiquettes « En clair », « En bref » et « Ex » en pastilles.
- **Boutons modernes** : touches en pastilles, bouton bleu « EXE Calculer », clavier de recherche en boutons arrondis,
  interrupteur pour les animations.

### Mémoire et vitesse
- RAM propre à l'appli : 3 582 octets (11 824 dans la version d'origine).
- Icônes et police : dessinées ligne par ligne avec un tampon de 48 pixels (ou un glyphe), aucun calcul flottant.
- Redessin partiel conservé : menu ~65 000 pixels par touche (180 000 à l'origine), saisie ~25 600 (119 000 à l'origine).
  Changer de rubrique dans la barre latérale redessine tout l'aperçu (135 000 à 209 000 pixels).

### Régénérer les icônes et la police (facultatif : `src/assets.c` est fourni)
    (cd ../assets-src && npm install lucide-static@0.460.0 geist@1.3.1 @resvg/resvg-js@2.6.2)
    node tools/icons.js ../assets-src/node_modules /tmp/icones   # icônes Lucide
    python3 tools/assets.py   # + Archimède (tools/archimede.py) et police /tmp/icones ../assets-src/node_modules/geist/dist/fonts/geist-sans/Geist-SemiBold.ttf

Crédits : icônes Lucide (licence ISC), police Geist de Vercel (SIL Open Font License 1.1).

Validation : **Tests OK : 141 fiches, 41 calculateurs, 287 rubriques** ; `output/RyanNote.nwa` compilé avec les 9 jeux.

---

## Version 2 (19/11/2026)

### Nouvelle interface « carnet ASCII »
- Papier crème et encre noire (thème **Papier**), ou écran de terminal sombre (thème **Terminal**), ou gris (NumWorks).
- Une mascotte en ASCII par matière sur l'accueil (hibou, chat, grenouille, manchot, cochon, lapin, poissons, tortue) ;
  elle sourit quand sa tuile est choisie. Une phrase sous le bandeau dit ce qu'il y a derrière la tuile.
- Cartes à bord net et ombre franche décalée, touches dessinées comme des cases, invite « > » dans la recherche,
  cases à cocher `[x]` dans les réglages.

### Plus rapide
L'écran n'est redessiné qu'à l'endroit qui change. Mesures avec l'aperçu (pixels envoyés à l'écran par touche) :

| Action | Avant | Après |
|---|---|---|
| Accueil : changer de tuile | 202 472 px, 2 364 envois | ~49 000 px, 27 envois |
| Menu : descendre d'une ligne | 180 558 px, 821 envois | ~80 000 px, 50 envois |
| Calculateur : taper un chiffre | ~119 000 px | ~24 500 px |

Les icônes vectorielles (calculées pixel par pixel avec racines carrées et arc-tangentes à chaque touche) sont remplacées
par les mascottes ASCII : plus aucun calcul flottant pour dessiner l'accueil.
Le nombre de pages des fiches n'est plus recalculé à chaque touche dans un menu (gardé tant que le menu est ouvert),
et la recherche ne reparcourt les fiches que quand le mot change.

### Moins de mémoire
RAM propre à RyanNote (hors zone commune des jeux) : **11 824 → 3 534 octets** (-70 %).
- Valeurs saisies : 6 emplacements partagés par les derniers calculateurs ouverts (1,5 Ko) au lieu d'un tableau
  fixe de 32 calculateurs (7,7 Ko). Bonus : l'ancien tableau débordait dès le 33e calculateur.
- Plus de tampon d'image pour les icônes (2 Ko).
- Code mort retiré (`run_recur_n`).

### Des textes pour tout le monde
- Écrans des calculateurs : chaque phrase d'intro et chaque aide tient sur une ligne, avec des mots simples
  (« Le nombre devant x² » plutôt que « coefficient de x² »). Un test vérifie la longueur.
- Les nouveaux calculateurs finissent chaque résultat par **« En clair : »**, une phrase sans jargon.
- Nouveau **Lexique** en Maths (3 fiches : nombres et calculs, fonctions, suites/probas/géométrie) et en SES :
  chaque mot difficile expliqué avec des mots de tous les jours.
- « En bref » réécrits là où il restait du jargon (Δ, dérivée, exponentielle, produit scalaire, ln, espérance...),
  et des lignes « En clair » ajoutées sous les formules qui bloquent le plus en Première.

### 9 nouveaux calculateurs
Dans **Calculs > Économie** (et SES > Calculateurs) :
- `!cmarg` **Coût marginal** : entre C(q) (avec la lettre q ou x), q et un prix facultatif. Donne le coût total,
  le coût moyen CM = C(q)/q, le coût marginal Cm = C'(q) (dérivée affichée) et sa vérification C(q+1) - C(q),
  compare Cm et CM, trouve le coût moyen minimal (où Cm = CM), et avec un prix : recette, bénéfice,
  quantité qui maximise le bénéfice (où Cm = p).
- `!benef` **Bénéfice maximal** : C(q) et R(q) (un prix ou une expression), intervalle [q min ; q max].
  B = R - C développé, B'(q), variations, maximum, zone rentable (B ≥ 0).
- `!rentab` **Seuil de rentabilité** : coûts fixes / marge par unité, chiffre d'affaires au seuil, résultat pour une quantité.
- `!equil` **Équilibre de marché** : Qd = a - bP, Qo = c + dP ; prix et quantité d'équilibre pas à pas,
  excédent ou pénurie pour un prix testé.
- `!interet` **Intérêts simples/composés** : comparaison, année par année, temps pour doubler, objectif.

Dans **Calculs > Bases (2nde)** (et Maths > Calculateurs) :
- `!regle3` **Proportionnalité** (règle de trois, produit en croix et coefficient).
- `!pourc` **Pourcentages simples** : remplir 2 cases sur 3 (t % de V, quel pourcentage, retrouver le total).
- `!pythag` **Pythagore** : côté manquant (racine simplifiée, ex. 5√2) ou vérification « rectangle ou pas ».
- `!stats` **Moyenne, médiane** : liste de valeurs (et effectifs), moyenne, médiane expliquée, quartiles, étendue, écart-type.

Saisie : la touche **virgule** (ou espace) sépare les valeurs ; les touches **<**, **>** et **=** marchent dans les champs
« signe » des suites ; **alpha + q** tape la lettre q.

### Compiler sous Linux
    sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi
    (cd ../tools && npm install nwlink@1.0.0)
    git clone https://github.com/Mason363/NumPlay ../ext/NumPlay
    ./build.sh test      # tests PC (GCC du système, -Werror)
    ./build.sh           # output/RyanNote.nwa
    ./build.sh apercu    # aperçu sans fenêtre : REVIA_KEYS="right,ok,shot" ./output/RyanNote-apercu -> output/captures/
`build.sh` et `tools/games.sh` utilisent la chaîne xPack de `../tools` si elle est là, sinon celle du système.
`REVIA_STATS=1` affiche le nombre de pixels envoyés à l'écran pour chaque touche (mesures ci-dessus).

Validation : **Tests OK : 141 fiches, 41 calculateurs, 285 rubriques** ; `output/RyanNote.nwa` compilé (1 558 236 octets,
limite 1 984 Ko) avec les 9 jeux.

---

## Notes de la version précédente

Le solveur `!secdeg` regroupe l’étude des polynômes de degré 0 à 2 : domaine, dérivée, variations, extrema, racines et signe. Il ne demande que a, b et c : il détaille le discriminant,
les racines, la factorisation, la forme canonique, un tableau de signes à deux lignes avec colonnes
alignées (intervalles, racines et signes), puis les solutions pour <, ≤, > et ≥. Le solveur d'inéquations demande seulement les deux expressions et présente les
quatre sens automatiquement. Les suites arithmétiques et géométriques acceptent un terme connu u(p) et son rang p ; le solveur peut retrouver des termes antérieurs ou postérieurs. Les seuils acceptent >, >=, <, <= et = et affichent le premier rang qui vérifie la condition.
Les probabilités, les vecteurs et plusieurs outils de sciences et de NSI.

Accueil : « Rechercher » trouve une fiche par mot-clé ; la touche Toolbox ouvre le clavier virtuel intégré. La saisie physique reste disponible.
Chaque fiche commence par une phrase « En bref » ; les calculateurs sont aussi rangés dans les niveaux.
Les cours de Première ont été enrichis avec des exemples guidés sur les inéquations et leurs intervalles,
la lecture des signes, les limites et variations des suites, les seuils, la dérivation, l'exponentielle,
la trigonométrie, le produit scalaire, les probabilités et les variables aléatoires.

Les solveurs de Première sont maintenant regroupés en quatre rubriques dans Calculs : **Second degré**, **Fonctions**, **Suites** et **Algorithmique**. Les autres outils restent dans Maths.\n\nLes solveurs de fonctions et de suites comprennent :
- `!secdeg` : étude complète de ax²+bx+c (y compris les cas a=0), dérivée, variations, discriminant,
  racines, factorisation, forme canonique, sommet, extremum, tableau de signes et quatre inéquations.
  L'ancien `!study` reste disponible comme raccourci de compatibilité, mais n'est plus affiché dans le menu.
- `!relative` : saisit f(x) et g(x), calcule f-g, les intersections et le tableau de signes.
  Les deux fonctions peuvent être des polynômes jusqu'au degré 8 si leur différence est de degré 0 à 3.
  Les cubiques sont traitées avec une, deux (dont une double) ou trois racines réelles.
- `!arith` et `!geo` : terme à partir de u(p), rang antérieur ou ultérieur, somme, variations, limite et seuil.
- `!recur` : récurrence affine u(n+1)=a*u(n)+b, premiers termes, reconnaissance, formule explicite,
  point fixe, variations, limite et seuil. L'ancien `!limits` reste disponible comme raccourci de compatibilité,
  mais n'est plus affiché dans le menu.
- `!suite` : traite u(n+1)=a*u(n)+c*n+d et donne une expression explicite, un terme demandé et la limite dans les cas pris en charge.
- `!algo_suite` : reste dédié à la méthode Python et au tableur ; explique l'initialisation, la condition,
  la mise à jour, le compteur, la borne de sécurité et le premier rang trouvé pour >, >=, <, <= ou =.

## Installer sur la calculatrice
1. Brancher la NumWorks en USB.
2. Ouvrir https://my.numworks.com/apps dans Chrome ou Edge.
3. Choisir `output/RyanNote.nwa` et installer.

## Modifier les fiches
Les fiches sont dans `content/*.txt` :
- `# Matière`, `## Niveau`, `### Titre de fiche`
- dans une fiche : `= Sous-titre`, `! À retenir` (encadré rouge), `- puce`, texte libre
- `## !id Nom` insère un calculateur (ids dans `src/solvers.c`)

La police NumWorks ne connaît pas `² ³ ≠ ∩ ∪ œ` : ils sont convertis automatiquement
(`^2`, `!=`, `inter`...). Un caractère vraiment non affichable bloque la compilation avec son numéro de ligne.

## Compiler (Git Bash)
    ./build.sh test   # tests sur PC (calculs + contenu)
    ./build.sh        # produit output/RyanNote.nwa

Outils attendus dans `../tools` : xPack arm-none-eabi-gcc 13.3, nwlink 1.0.0 (npm), w64devkit (tests).

## Aperçu sur PC
    ./build.sh apercu && ./output/RyanNote-apercu.exe
Entrée = OK, Maj+Entrée = EXE, Échap = Retour, flèches, chiffres, F12 = capture PNG (output/captures).

## Jeux (NumPlay)

La tuile Jeux contient 2048, Sudoku, Block Blast, UNO, Snake, Puissance 4, Crossy Road, NumDash et Rider, tirés de
[NumPlay](https://github.com/Mason363/NumPlay) par Mason363 (licence GPL-3.0).
2048 a été inventé par Gabriele Cirulli.

Le code des jeux n'est pas copié ici : `tools/games.sh` le compile depuis un clone du dépôt
placé dans `../ext/NumPlay` (`git clone https://github.com/Mason363/NumPlay ../ext/NumPlay`).
`build.sh` l'appelle tout seul si les jeux ne sont pas encore compilés.
Une fois les jeux dedans, le fichier `RyanNote.nwa` relève de la GPL-3.0 : si tu le partages,
partage aussi ce code source.

Crossy Road, NumDash et Undertale sont repris tels quels des `.nwa` déjà compilés de `prebuilt/` (`RN_PREBUILT` dans games.sh
choisit lesquels sont liés). Limites de la calculatrice : 1 984 Ko d'appli et 133 652 octets de RAM, partagés par tous les jeux.
Rider a été recompilé avec une arène physique Box2D de 92 000 octets au lieu de 102 400 (ses tests passent : niveaux, course sans fin, sauvegardes) pour laisser de la RAM à RyanNote. Undertale pèse 1,7 Mo : il oblige à retirer UNO et Snake, et ne tient pas avec
NumDash. Dans RyanNote, les tampons de la fiche et des calculateurs vivent dans la zone commune des jeux pour libérer de la RAM.


## Consolidation des solveurs et tests annales Première (16/11/2026)

- `!secdeg` : correction du texte de signe lorsque `a < 0` ; affichage explicite du tableau pour les cas constants.
- `!ineq` : tableau de signes correct également lorsque l'expression est identiquement nulle ; les quatre ensembles solutions `<`, `≤`, `>` et `≥` restent affichés.
- `!relative` : accepte des fonctions de degré jusqu'à 8 lorsque leur différence est de degré 3 au plus (ex. deux fonctions cubiques dont les termes en x³ s'annulent) ; tableau affiché aussi sans racine réelle ou lorsque les courbes sont confondues.
- Nouveau solveur `!suite` pour `u(n+1)=a*u(n)+c*n+d` : premiers termes, formule explicite, terme demandé et limite dans les cas usuels.
- Tests ajoutés pour les inéquations constantes, les coefficients négatifs, les fonctions cubiques à différence quadratique et la récurrence dépendant de n.

Validation locale : `node tools/gen.js`, puis compilation des tests PC avec GCC et exécution : **Tests OK : 136 fiches, 32 calculateurs, 261 rubriques**. Le ZIP fourni ne contient pas la chaîne de compilation ARM (`arm-none-eabi-gcc` / `nwlink`) : le projet source est testé, mais le binaire NumWorks `.nwa` n'a pas pu être recompilé ici.

## Clavier virtuel de recherche

Dans l'écran **Rechercher**, appuie sur la touche **Toolbox** pour afficher/masquer le clavier virtuel. Déplace la sélection avec les flèches, puis valide avec OK. Le clavier AZERTY/QWERTY visuel est disposé en QWERTY (QWERTY / ASDFGHJKL / ZXCVBNM) et comprend Effacer, Espace et OK. Quand le clavier est masqué, la saisie physique et la navigation habituelles restent disponibles.

## Audit annales Première (16/11/2026)

- `!arith` et `!geo` : le terme de référence peut être donné au rang `p` (pas seulement au rang 0) ; calcul du terme et de la somme sur l'intervalle des rangs, y compris en arrière lorsque c'est défini.
- Recherche de seuil : comparateurs `>`, `>=`, `<`, `<=` et `=` pour les suites et le modèle Python ; recherche séquentielle du premier rang qui vérifie réellement la condition.
- `!geo` : formule de somme séparée lorsque `q=1`, cas `u(p)=0`, contrôle des dépassements numériques.
- `!recur` : affiche aussi la limite dans les cas arithmétiques, géométriques et affines.
- `!suite` : traitement correct de `a=-1` selon que le terme linéaire domine ou non.
- `!relative` : différences cubiques prises en charge, avec une, deux (dont une double) ou trois racines réelles, tableau de signes et positions relatives.
- Tests inspirés de sujets de Première : voiture perdant 10 % par an (seuil `u_n < A`), suite arithmétique connue au rang 10, position relative de deux courbes cubiques, ainsi que les cas limites `q=1`, `q=0`, `q=-1` et racines multiples.

Validation : génération du contenu puis compilation GCC du banc de tests et exécution : **Tests OK : 136 fiches, 32 calculateurs, 261 rubriques**. La chaîne ARM `arm-none-eabi-gcc` / `nwlink` n'est pas fournie dans ce ZIP : aucun nouveau `.nwa` n'est produit ici.

### Périmètre des solveurs

Les solveurs ne remplacent pas la rédaction mathématique : ils calculent et détaillent les cas qu'ils savent reconnaître. `!relative` accepte des fonctions polynomiales et une différence de degré au plus 3 (racines cubiques numériques). `!suite` regroupe les suites arithmétiques, géométriques et les récurrences `u(n+1)=a*u(n)+c2*n²+c1*n+d`. Les récurrences non linéaires, les fonctions rationnelles et les scripts Python arbitraires ne sont pas résolus automatiquement.

- Fusion fonctionnelle de `!study` dans `!secdeg` : domaine, dérivée et variations sont maintenant intégrés au solveur principal. `!study` reste un alias historique non affiché dans le menu.
- Fusion fonctionnelle de `!limits` dans `!recur` : reconnaissance arithmétique/géométrique, point fixe, formule explicite, variations et limites sont regroupés. `!limits` reste un alias historique non affiché dans le menu.
- `!geo` distingue désormais les cas q=-1, q<-1 et -1<q<0, notamment l'oscillation amortie vers 0.
- Renforcement des tests de régression : variations quadratiques, cas affine et constant, seuils stricts et larges, égalité, suites géométriques négatives et récurrences dépendant de n.
- Le générateur de contenu a été relancé : 136 fiches, 32 solveurs et 261 rubriques.
- Validation locale : compilation GCC stricte (`-Wall -Wextra -Werror`) avec UBSan et exécution complète : **Tests OK : 136 fiches, 32 calculateurs, 261 rubriques**.

## Nouveau solveur unifié de suites (`!suite`)
Le solveur `!suite` utilise la forme générale :
`u(n+1) = a*u(n) + c2*n^2 + c1*n + d`.
Il regroupe les cas arithmétique (`a=1`, `c2=c1=0`), géométrique (`c2=c1=d=0`) et les récurrences avec un terme polynomial de degré 2. Les champs à remplir sont, dans l'ordre : `u0`, `a`, `c2`, `c1`, `d`, `n`.

Exemples :
- `u0=2`, `a=1`, `c2=-1`, `c1=5`, `d=-4` pour `u(n+1)=u(n)-n²+5n-4`.
- `u0=42`, `a=0.95`, `c2=0`, `c1=0`, `d=6` pour la médiathèque.

Le solveur détaille les remplacements pour calculer les termes, affiche les différences successives et explique leur signe. Pour `a=1`, il étudie aussi le signe du trinôme de différence lorsque ses racines sont entières. Pour `0<a<1` et une récurrence affine, il justifie les variations sur tout N et donne la formule explicite et la limite.

Limites actuelles : ce premier regroupement ne résout pas encore toute formule explicite arbitraire, les sommes de termes, ni tous les problèmes de seuil. Les variations affichées par comparaison numérique seules ne constituent pas une preuve sur tout N ; le solveur le précise.

## Python : générateur de suite avec boucle `for`
Le nouveau solveur `!python_for` crée une fonction Python pour une suite définie par `u(0)=u0` et `u(n+1)=a*u(n)+b`. Il affiche le code `def suite(n)`, explique `range(1, n + 1)`, détaille les calculs jusqu'au rang demandé (0 à 500) et donne le résultat final. Les dix premières itérations au maximum sont détaillées pour éviter une fiche trop longue ; le calcul numérique poursuit bien jusqu'au rang demandé. Le solveur produit et explique du code Python : il n'exécute pas un script Python arbitraire dans RyanNote.

Validation après ajout : génération du contenu puis compilation du banc de tests GCC avec UBSan : **Tests OK : 136 fiches, 31 calculateurs, 258 rubriques**.
