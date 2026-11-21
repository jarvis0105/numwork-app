// Ajoute (une seule fois) une ligne "En bref : ..." sous chaque titre de fiche listé ici.
const fs = require('fs');
const path = require('path');
const dir = path.join(__dirname, '..', 'content');
const B = {
  // Seconde
  'Ensembles de nombres': "on range les nombres en familles, des entiers jusqu'aux réels.",
  'Calcul littéral': 'les règles pour développer, factoriser et simplifier sans erreur.',
  'Équations, inéquations': "trouver les valeurs de x qui marchent, et ne pas oublier d'inverser le sens quand on multiplie par un négatif.",
  'Fonctions : généralités': "une fonction transforme un nombre x en un nombre f(x) ; on lit images, antécédents et variations.",
  'Fonctions de référence': 'les courbes à connaître par cœur : affine, carré, inverse, racine, cube.',
  'Vecteurs': 'un vecteur, c\'est un déplacement ; on les additionne avec Chasles.',
  'Géométrie repérée': 'tout calculer avec les coordonnées : milieu, distance, équation de droite.',
  'Statistiques': 'résumer une série de valeurs : moyenne, médiane, quartiles, écart-type.',
  'Probabilités': 'mesurer les chances qu\'un événement arrive, entre 0 et 1.',
  'Pourcentages et évolutions': 'une hausse de t % revient à multiplier par 1 + t/100.',
  'Arithmétique (2nde)': 'multiples, diviseurs et nombres premiers.',
  'Algorithmique (Python)': 'les bases de Python pour les exercices du bac : if, for, while, fonctions.',
  // Première
  'Second degré': 'résoudre ax² + bx + c = 0 grâce au discriminant Δ.',
  'Suites : généralités': 'une suite est une liste de nombres u(0), u(1), u(2)... qui suit une règle.',
  'Suites arithmétiques': 'on ajoute toujours le même nombre r pour passer au terme suivant.',
  'Suites géométriques': 'on multiplie toujours par le même nombre q pour passer au terme suivant.',
  'Dérivation': 'la dérivée donne la pente de la courbe ; son signe donne les variations.',
  'Fonction exponentielle': 'la fonction égale à sa propre dérivée ; elle transforme les sommes en produits.',
  'Trigonométrie': 'cosinus et sinus sur le cercle de rayon 1, en radians.',
  'Produit scalaire': 'un nombre qui mesure si deux vecteurs vont dans la même direction ; nul si perpendiculaires.',
  'Géométrie repérée (1re)': 'équations de cercles et vecteurs normaux.',
  'Probabilités conditionnelles': 'la probabilité de B quand on sait déjà que A est arrivé ; on s\'aide d\'un arbre.',
  'Variables aléatoires': 'associer un gain à chaque issue, puis calculer le gain moyen (espérance).',
  'Algorithmes de 1re': 'seuils, sommes et listes en Python.',
  // Terminale
  'Raisonnement par récurrence': 'prouver une propriété pour tous les n, comme une file de dominos qui tombent.',
  'Limites de suites': 'vers quoi tendent les termes quand n devient très grand.',
  'Limites de fonctions': 'le comportement de f aux bornes, et les asymptotes.',
  'Continuité, TVI': 'une courbe tracée sans lever le crayon passe par toutes les valeurs intermédiaires.',
  'Dérivation, convexité': 'dériver des fonctions composées, et voir si la courbe est tournée vers le haut ou le bas.',
  'Logarithme népérien': 'ln défait exp : ln(e^x) = x. Il transforme les produits en sommes.',
  'Fonctions trigonométriques': 'étudier cos et sin comme des fonctions : dérivées, périodicité.',
  'Primitives': "l'opération inverse de la dérivée.",
  'Équations différentielles': 'trouver une fonction à partir d\'une relation entre elle et sa dérivée.',
  'Intégration': 'calculer une aire sous une courbe avec une primitive.',
  'Dénombrement': 'compter le nombre de possibilités sans les écrire toutes.',
  "Géométrie dans l'espace": 'droites et plans en 3D avec des coordonnées.',
  'Loi binomiale': 'compter les succès quand on répète la même expérience plusieurs fois.',
  'Sommes de variables aléatoires': 'pourquoi la moyenne d\'un grand échantillon se rapproche de l\'espérance.',
  'Méthodologie bac': 'les pièges classiques et les bons réflexes le jour J.',
  // NSI
  'Entiers en binaire': 'comment un ordinateur écrit les nombres avec des 0 et des 1.',
  'Flottants, texte, booléens': 'comment sont codés les nombres à virgule, le texte et le vrai/faux.',
  'Python : bases': 'variables, conditions, boucles et fonctions.',
  'Types construits': 'tuples, listes et dictionnaires pour ranger plusieurs valeurs.',
  'Algorithmes de base': 'chercher et trier efficacement dans une liste.',
  'Glouton et k plus proches voisins': 'deux idées simples : prendre le meilleur choix tout de suite, ou imiter ses voisins.',
  'Données en table': 'lire un fichier CSV et le filtrer, le trier.',
  'Web': 'ce qui se passe entre ton navigateur et un serveur.',
  'Architecture et OS': "comment fonctionne un ordinateur, de l'intérieur jusqu'au réseau.",
  'Structures linéaires': 'piles, files et listes : ranger des données dans un ordre.',
  'Arbres': 'des données organisées comme un arbre généalogique.',
  'Graphes (NSI)': 'des points reliés par des liens : réseaux, cartes, labyrinthes.',
  'Récursivité': "une fonction qui s'appelle elle-même, avec un cas d'arrêt.",
  'Programmation objet': "regrouper données et fonctions dans des objets.",
  'Bases de données': 'stocker les données en tables et les interroger en SQL.',
  'Diviser pour régner, prog. dynamique': 'découper un gros problème en petits, et ne jamais recalculer deux fois.',
  'Réseaux et routage': 'comment un paquet trouve son chemin sur Internet.',
  'Sécurité': 'chiffrer pour que seul le destinataire puisse lire.',
  'Processus et OS': "comment l'ordinateur fait tourner plusieurs programmes à la fois.",
  'Calculabilité, mise au point': 'ce qu\'un programme peut ou ne peut pas faire, et comment le tester.',
  // SES (titres de content/30-ses.txt, version 11)
  'Épreuves du bac : la méthode': "au bac de SES (4 h), tu choisis entre l'épreuve composée et la dissertation. Les deux notent la même chose : définir, expliquer un mécanisme, utiliser des données.",
  'Phrases de lecture': "en SES, une donnée se lit toujours avec une phrase complète : source, date, lieu, unité, puis ce que dit le chiffre.",
  'Les formules de calcul': "les calculs qui tombent à l'épreuve. Il suffit de diviser et de multiplier, et d'écrire la formule.",
  'Coûts, recettes et profit': "le producteur compare ce que coûte et ce que rapporte une unité de plus ; il produit tant qu'elle rapporte au moins ce qu'elle coûte.",
  'Comptabilité nationale': "les égalités qui servent en croissance, en commerce international et en politique économique.",
  'Raisonner en sciences sociales': "comment économistes, sociologues et politistes construisent leurs connaissances.",
  'Marché concurrentiel': "comment se forment les prix sur un marché concurrentiel.",
  'Marchés imparfaits': "quand une entreprise a un pouvoir de marché, et que fait l'État ?",
  'Défaillances du marché': "les cas où le marché seul aboutit à un mauvais résultat pour la société.",
  "Financement de l'économie": "comment les agents économiques se financent.",
  'Monnaie et création monétaire': "qu'est-ce que la monnaie et qui la crée ?",
  'Socialisation': "comment devient-on un individu social ?",
  'Liens sociaux': "comment se construisent et évoluent les liens sociaux ?",
  'Déviance et contrôle social': "comment le contrôle social s'exerce-t-il ?",
  'Opinion publique et vote': "comment se forme l'opinion publique ? Le vote est-il un choix individuel ?",
  'Assurance et protection sociale': "comment l'assurance et la protection sociale aident à gérer les risques ?",
  'Organisation des entreprises': "comment les entreprises sont-elles organisées et gouvernées ?",
  'Croissance économique': "quelles sont les sources de la croissance et ses limites écologiques ?",
  'Commerce international': "quels sont les fondements du commerce international et de l'internationalisation de la production ?",
  'Chômage': "comment lutter contre le chômage ?",
  'Crises financières': "comment expliquer les crises financières et réguler le système financier ?",
  'Politiques en zone euro': "quelles politiques conjoncturelles dans l'Union européenne ?",
  'Structure sociale': "comment est structurée la société française actuelle ?",
  'Mobilité sociale': "quelle est l'action de l'école et de la famille sur la mobilité sociale ?",
  'Travail et emploi': "quelles mutations du travail et de l'emploi ?",
  'Engagement politique': "comment expliquer l'engagement politique ?",
  'Inégalités et justice sociale': "quelles inégalités sont compatibles avec les conceptions de la justice sociale ?",
  'Environnement': "quelle action publique pour l'environnement ?",
};
let added = 0;
const used = new Set();
for (const f of fs.readdirSync(dir).filter(f => f.endsWith('.txt'))) {
  const lines = fs.readFileSync(path.join(dir, f), 'utf8').split('\n');
  const out = [];
  for (let i = 0; i < lines.length; i++) {
    out.push(lines[i]);
    const m = /^###\s+(.*)$/.exec(lines[i]);
    if (m && B[m[1].trim()] !== undefined) {
      used.add(m[1].trim());
      if (!(lines[i + 1] || '').startsWith('En bref')) { out.push('En bref : ' + B[m[1].trim()], ''); added++; }
    }
  }
  fs.writeFileSync(path.join(dir, f), out.join('\n'));
}
const missing = Object.keys(B).filter(k => !used.has(k));
console.log(`${added} lignes « En bref » ajoutées${missing.length ? ' ; titres introuvables : ' + missing.join(' | ') : ''}`);
