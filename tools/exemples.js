// Ajoute (une seule fois) un bloc "Exemple corrigé" à la fin des fiches listées.
const fs = require('fs');
const path = require('path');
const dir = path.join(__dirname, '..', 'content');
const EX = {
  'Équations, inéquations': `= Exemple corrigé
Résoudre (x - 2)(3 - x) ≥ 0.
1) Racines : x = 2 et x = 3.
2) x - 2 : négatif avant 2, positif après.
   3 - x : positif avant 3, négatif après.
3) Produit ≥ 0 entre les racines.
! Solution : [2 ; 3]`,
  'Pourcentages et évolutions': `= Exemple corrigé
Un jean à 80 € est soldé à -30 %, puis -10 % en caisse.
CM total = 0,7 × 0,9 = 0,63.
Prix final = 80 × 0,63 = 50,40 €.
! Baisse totale : 37 %, pas 40 %.`,
  'Second degré': `= Exemple corrigé
Résoudre 2x² - 4x - 6 = 0.
Δ = (-4)² - 4×2×(-6) = 16 + 48 = 64.
√Δ = 8.
x1 = (4 - 8)/4 = -1 ; x2 = (4 + 8)/4 = 3.
Factorisation : 2(x + 1)(x - 3).
! Vérification : 2×9 - 12 - 6 = 0 pour x = 3.`,
  'Suites géométriques': `= Exemple corrigé
Une ville de 20 000 habitants gagne 3 % par an. Population dans 10 ans ?
u(n+1) = 1,03 u(n) : géométrique, q = 1,03.
u(10) = 20 000 × 1,03^10 ≈ 26 878.
Au bout de combien d'années dépasse-t-on 30 000 ?
1,03^n > 1,5 <=> n > ln 1,5/ln 1,03 ≈ 13,7.
! Réponse : n = 14 ans.`,
  'Dérivation': `= Exemple corrigé
f(x) = x³ - 3x + 1. Variations ?
f'(x) = 3x² - 3 = 3(x - 1)(x + 1).
f' > 0 si x < -1 ou x > 1 ; f' < 0 entre -1 et 1.
f croît, puis décroît sur [-1 ; 1], puis croît.
Maximum local f(-1) = 3 ; minimum local f(1) = -1.
Tangente en 0 : f'(0) = -3, f(0) = 1, donc y = -3x + 1.`,
  'Fonction exponentielle': `= Exemple corrigé
Résoudre e^(2x - 1) = e^x.
On compare les exposants : 2x - 1 = x, donc x = 1.
Dériver f(x) = x e^x :
f'(x) = 1×e^x + x e^x = (1 + x) e^x.
e^x > 0, donc f' a le signe de 1 + x : f décroît sur ]-∞ ; -1], croît après.`,
  'Probabilités conditionnelles': `= Exemple corrigé
1 % des gens sont malades. Le test est positif chez 95 % des malades et chez 2 % des non-malades. Proba d'être malade si le test est positif ?
P(T) = 0,01×0,95 + 0,99×0,02 = 0,0293.
P_T(M) = 0,0095/0,0293 ≈ 0,32.
! Seulement 32 % : la maladie est rare.`,
  'Limites de suites': `= Exemple corrigé
lim u(n) avec u(n) = (2n² + 1)/(n² + 3n).
On factorise par n² : (2 + 1/n²)/(1 + 3/n).
1/n² → 0 et 3/n → 0, donc u(n) → 2/1 = 2.`,
  'Logarithme népérien': `= Exemple corrigé
Résoudre ln(2x - 1) ≤ 0.
Domaine : 2x - 1 > 0, donc x > 1/2.
ln(2x - 1) ≤ ln 1 <=> 2x - 1 ≤ 1 <=> x ≤ 1.
! Solution : ]1/2 ; 1]`,
  'Intégration': `= Exemple corrigé
Aire sous f(x) = x² entre 0 et 3 :
F(x) = x³/3 est une primitive.
∫ de 0 à 3 x² dx = 27/3 - 0 = 9 unités d'aire.
Valeur moyenne sur [0 ; 3] : 9/3 = 3.`,
  'Loi binomiale': `= Exemple corrigé
QCM de 10 questions, 4 choix, on répond au hasard. X = nombre de bonnes réponses.
X ~ B(10 ; 0,25).
P(X = 3) = C(10,3) × 0,25³ × 0,75^7 ≈ 0,250.
P(X ≥ 1) = 1 - 0,75^10 ≈ 0,944.
E(X) = 10 × 0,25 = 2,5 bonnes réponses en moyenne.`,
  'Raisonnement par récurrence': `= Exemple corrigé
Montrer : pour tout n ≥ 0, 2^n ≥ n + 1.
Initialisation : 2^0 = 1 ≥ 1. Vrai.
Hérédité : on suppose 2^n ≥ n + 1.
Alors 2^(n+1) = 2 × 2^n ≥ 2(n + 1) = 2n + 2 ≥ n + 2.
Conclusion : vrai pour tout n ≥ 0.`,
};
let added = 0;
for (const f of fs.readdirSync(dir).filter(f => f.endsWith('.txt') && !f.startsWith('05'))) {
  const lines = fs.readFileSync(path.join(dir, f), 'utf8').split('\n');
  for (const [title, ex] of Object.entries(EX)) {
    const i = lines.findIndex(l => l.trim() === '### ' + title);
    if (i < 0) continue;
    let j = i + 1;
    while (j < lines.length && !/^#/.test(lines[j])) j++;
    if (lines.slice(i, j).some(l => l.startsWith('= Exemple corrigé'))) continue;
    while (j > i + 1 && lines[j - 1].trim() === '') j--;
    lines.splice(j, 0, ...ex.split('\n'));
    added++;
  }
  fs.writeFileSync(path.join(dir, f), lines.join('\n'));
}
console.log(`${added} exemples corrigés ajoutés`);
