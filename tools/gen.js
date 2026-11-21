// 1) content/*.txt -> output/src/content.c
// 2) copie src/*.c|h et test/*.c dans output/src en les adaptant à la police NumWorks.
// Syntaxe des fiches : "# Matière", "## Niveau", "### Fiche" (profondeur = nombre de #).
// Titre "!id Nom" = calculateur (id défini dans src/solvers.c).
// Corps : "= Sous-titre", "! À retenir", "- puce", texte libre, "//" commentaire.
const fs = require('fs');
const path = require('path');
const root = path.join(__dirname, '..');
const dir = path.join(root, 'content');
const outDir = path.join(root, 'output', 'src');
fs.mkdirSync(outDir, { recursive: true });

// Police NumWorks (shared/kandinsky/fonts/code_points.h) : pas de lettres accentuées précomposées
// (on décompose en NFD), pas de ² ³ ≠ ∩ ∪ œ ... -> remplacements ci-dessous.
const MAP = { '²': '^2', '³': '^3', '⁴': '^4', '€': 'euros', '⊥': 'perpendiculaire à', '≡': '=', '⁻': '^-', '$': '$', 'ⁿ': '^n', '¹': '^1', '½': '1/2', '¼': '1/4', '≠': '!=', 'œ': 'oe', 'Œ': 'OE', '’': "'", '‘': "'", '«': '"', '»': '"',
  '…': '...', '–': '-', '—': '-', '‖': '||', '∧': '^', '∩': '\u0002', '∪': '\u0003', '⊂': '\u0004', // dessinés par l'appli (text_rich)
 
  '∈': 'dans', '↦': '->', '⇔': '<=>', '⇒': '=>', ' ': ' ', ' ': ' ' };
const OK = new Set([...'ª°±·ºÆÐ×ØÞßæð÷øþΓΔΣΩαβγδεζηθλμπρσᴇ→↗↘∑√∞∫≈≤≥⊦⋯',
  '̀', '́', '̂', '̃', '̅', '̈', '̊', '̧']);
function toFont(s, where) {
  s = s.replace(/⁻¹/g, '^-1');
  s = [...s].map(ch => MAP[ch] ?? ch).join('').normalize('NFD').replace(/̄/g, '̅'); // macron -> surlignement (x̄, Ā)
  for (const ch of s) {
    const c = ch.codePointAt(0);
    if (c === 10 || c === 9 || (c >= 2 && c <= 4) || (c >= 0x20 && c <= 0x7e) || OK.has(ch)) continue;
    throw new Error(`${where}: caractère non affichable sur NumWorks : "${ch}" (U+${c.toString(16)})`);
  }
  return s;
}

for (const [from, files] of [['src', fs.readdirSync(path.join(root, 'src'))], ['test', fs.readdirSync(path.join(root, 'test'))]])
  for (const f of files.filter(f => /\.[ch]$/.test(f)))
    fs.writeFileSync(path.join(outDir, f), toFont(fs.readFileSync(path.join(root, from, f), 'utf8'), `${from}/${f}`).replace(/[\u0002-\u0004]/g, ch => '\\00' + ch.charCodeAt(0))
      .replace(/"\.\.\/src\//g, '"'));

const tree = { title: 'RyanNote', body: [], children: [] };
const stack = [tree];
for (const f of fs.readdirSync(dir).filter(f => f.endsWith('.txt')).sort()) {
  const lines = fs.readFileSync(path.join(dir, f), 'utf8').replace(/\r/g, '').split('\n');
  stack.length = 1;
  lines.forEach((raw, i) => {
    const line = toFont(raw, `${f}:${i + 1}`);
    const m = /^(#+)\s+(.*)$/.exec(line);
    if (!m) {
      if (line.startsWith('//')) return;
      if (stack.length === 1) { if (line.trim()) throw new Error(`${f}:${i + 1}: texte hors d'une rubrique`); return; }
      stack[stack.length - 1].body.push(line.replace(/\s+$/, ''));
      return;
    }
    const depth = m[1].length;
    if (depth > stack.length) throw new Error(`${f}:${i + 1}: niveau de titre sauté`);
    const node = { title: m[2].trim(), body: [], children: [] };
    const s = /^!(\w+)\s+(.+)$/.exec(node.title);
    if (s) { node.solver = s[1]; node.title = s[2]; }
    stack.length = depth;
    const parent = stack[depth - 1];
    // Un même titre de menu dans plusieurs fichiers = la même rubrique (ex. "# Maths").
    const same = !node.solver && parent.children.find(c => c.title === node.title && !c.solver && !c.body.length);
    if (same) { stack.push(same); return; }
    parent.children.push(node);
    stack.push(node);
  });
}

// cours/<niveau>*.txt : "@@ Titre de fiche" puis le cours. La fiche devient un menu "Cours" + "Méthode".
const coursDir = path.join(root, 'cours');
const LEVELS = { premiere: 'Première spé', terminale: 'Terminale spé', seconde: 'Seconde', nsi: 'NSI', ses: 'SES' };
const findFiche = (n, t) => n.children.reduce((r, c) => r || (c.title === t && !c.solver && !c.children.length ? c : c.children.length ? findFiche(c, t) : null), null);
const find = (n, t) => n.title === t ? n : n.children.reduce((r, c) => r || find(c, t), null);
for (const f of fs.existsSync(coursDir) ? fs.readdirSync(coursDir).filter(f => f.endsWith('.txt')).sort() : []) {
  const level = find(tree, toFont(LEVELS[f.split(/[-.]/)[0]] || '', f));
  if (!level) throw new Error(`cours/${f}: niveau inconnu`);
  let cur = null;
  fs.readFileSync(path.join(coursDir, f), 'utf8').replace(/\r/g, '').split('\n').forEach((raw, i) => {
    const line = toFont(raw, `cours/${f}:${i + 1}`).replace(/\s+$/, '');
    const m = /^@@\s+(.*)$/.exec(line);
    if (!m) { if (cur) cur.push(line); else if (line) throw new Error(`cours/${f}:${i + 1}: texte avant "@@"`); return; }
    const fiche = findFiche(level, m[1].trim()); // directement dans le niveau, ou dans un chapitre
    if (!fiche || fiche.children.length) throw new Error(`cours/${f}:${i + 1}: fiche "${m[1]}" introuvable`);
    cur = [];
    fiche.children = [{ title: 'Cours', body: cur, children: [] }, { title: 'Méthode', body: fiche.body, children: [] }];
    fiche.body = [];
  });
}

// Chapitre = « L'essentiel » + une seule fiche qui a un cours : on remonte Cours et Méthode d'un cran.
(function flatten(n) {
  n.children.forEach(flatten);
  if (n.children.length === 2 && n.children[0].title === "L'essentiel" && n.children[1].children.length === 2 &&
      n.children[1].children[0].title === 'Cours') n.children = [n.children[0], ...n.children[1].children];
})(tree);

// Liens vers les calculateurs : {{id}} -> « Calculatrice > Première spé > Algèbre et suites > Second degré », `!id` -> « Second degré ».
// Le chemin suit les menus actuels ; un calculateur inconnu arrête la génération.
const calcPaths = {}, calcTitle = {};
(function walk(n, path) {
  for (const c of n.children) {
    const p = path.concat(c.title);
    if (c.solver && p[0] === 'Calculatrice') { (calcPaths[c.solver] = calcPaths[c.solver] || []).push(p); calcTitle[c.solver] = calcTitle[c.solver] || c.title; }
    walk(c, p);
  }
})(tree, []);
// Un calculateur rangé à plusieurs endroits (Seconde et Première, ou maths et SES) : le lien choisit celui qui partage
// le plus de mots avec le chemin de la fiche (« Révisions > SES > ... » -> « Calculatrice > SES et économie > ... »).
const words = t => t.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '').split(/[^a-z0-9]+/).filter(w => w.length > 2);
const bestPath = (id, where) => {
  const W = new Set(where.flatMap(words));
  let best = calcPaths[id][0], score = -1;
  for (const p of calcPaths[id]) {
    const sc = p.slice(1, -1).flatMap(words).filter(w => W.has(w)).reduce((t, w) => t + (/^(seconde|premiere|terminale)$/.test(w) ? 10 : 1), 0); // le niveau compte le plus
    if (sc > score) { best = p; score = sc; }
  }
  return best.join(' > ');
};
(function link(n, path) {
  n.body = n.body.map(l => l.replace(/\{\{(\w+)\}\}/g, (m, id) => {
    if (!calcPaths[id]) throw new Error(`lien vers un calculateur inconnu : {{${id}}} dans « ${n.title} »`);
    return bestPath(id, path);
  }).replace(/`!(\w+)`/g, (m, id) => {
    if (!calcTitle[id]) throw new Error(`calculateur inconnu : !${id} dans « ${n.title} »`);
    return `"${calcTitle[id]}"`;
  }));
  n.children.forEach(c => link(c, path.concat(c.title)));
})(tree, []);

// Cartes flash : une rubrique « !flash » reçoit les définitions (lignes « * Notion : définition ») des fiches
// de son menu, groupées par chapitre (« = Chapitre »). Elle reste à jour quand on modifie les fiches.
(function flash(n) {
  for (const c of n.children) {
    if (c.solver === 'flash' && !c.body.length) {
      const formulas = /formules/i.test(c.title); // « Formules » : titre de section -> formule à retenir (« ! »)
      const GENERIC = /^(Définitions?|Exemples?|Exemple corrigé|Méthodes?|Propriétés?|Remarques?|Vocabulaire|À retenir|Principe|Rappel|Application|Pièges?)$/;
      const seen = new Set();
      const collect = (f, chap) => {
        let cards = [];
        if (!formulas) cards = f.body.filter(l => l.startsWith('* ') && l.indexOf(' : ') > 2).map(l => l.slice(2));
        else {
          let sec = null;
          for (const l of f.body) {
            if (l.startsWith('= ')) sec = l.slice(2).trim().replace(/ : /g, ' - ');
            else if (l.startsWith('! ') && sec && !GENERIC.test(sec.normalize('NFC'))) {
              const card = sec + ' : ' + l.slice(2);
              if (!seen.has(card)) { seen.add(card); cards.push(card); }
              sec = null; // une carte par section : la première formule
            }
          }
        }
        if (cards.length) c.body.push('= ' + chap, ...cards);
        f.children.forEach(g => collect(g, chap));
      };
      n.children.filter(f => f !== c && !f.solver).forEach(f => collect(f, f.title));
      if (!c.body.length) throw new Error(`cartes flash vides : « ${c.title} »`);
      console.log(`cartes flash : ${n.title} > ${c.title} : ${c.body.filter(l => !l.startsWith('= ')).length} cartes`);
    }
    flash(c);
  }
})(tree);

// Parcours en largeur : les enfants de chaque nœud sont contigus.
const flat = [tree];
for (let i = 0; i < flat.length; i++) {
  flat[i].first = flat.length;
  flat.push(...flat[i].children);
}

const c = s => '"' + s.replace(/\\/g, '\\\\').replace(/"/g, '\\"').replace(/\?/g, '\\?').replace(/\n/g, '\\n').replace(/[\u0002-\u0004]/g, ch => '\\00' + ch.charCodeAt(0)) + '"';
// Textes des fiches compressés (tools/lz.js) ; chaque fiche est décompressée ici et comparée à l'original.
const lz = require('./lz.js');
const texts = flat.map(n => n.body.join('\n').replace(/^\n+|\n+$/g, ''));
const withText = texts.map((t, i) => [t, i]).filter(([t]) => t);
const bufs = withText.map(([t]) => Buffer.from(t, 'utf8'));
const dict = lz.buildDict(bufs.map(b => b.toString('latin1')), 2048);
const tab = lz.build(bufs, dict);
const zoff = new Array(flat.length).fill(0), rawlen = new Array(flat.length).fill(0), zdata = [];
withText.forEach(([, i], k) => {
  if (!lz.decode(tab.streams[k], bufs[k].length, dict, tab).equals(bufs[k])) throw new Error(`compression : fiche ${flat[i].title} mal décodée`);
  if (bufs[k].length > 65535) throw new Error(`fiche trop longue : ${flat[i].title}`);
  zoff[i] = zdata.length; rawlen[i] = bufs[k].length;
  zdata.push(...tab.streams[k]);
});
const bytes = a => { let o = ''; for (let i = 0; i < a.length; i += 40) o += Array.from(a.slice(i, i + 40)).join(',') + ',\n'; return o; };
let out = '/* Généré par tools/gen.js depuis les fichiers content : ne pas modifier à la main. */\n#include "content.h"\n\n';
out += `const unsigned char zdata[] = {\n${bytes(zdata)}0};\n`;
out += `const unsigned char zdict[] = {\n${bytes([...dict])}0};\nconst int zdict_len = ${dict.length};\n`;
out += `const unsigned char lit_count[16] = {${lz.count(tab.ll).join(',')}};\n`;
out += `const unsigned char dist_count[16] = {${lz.count(tab.dl).join(',')}};\n`;
out += `const unsigned short lit_order[] = {${tab.lorder.join(',')}};\n`;
out += `const unsigned char dist_order[] = {${tab.dorder.join(',')}};\n\n`;
out += 'const Node nodes[] = {\n';
flat.forEach((n, i) => {
  out += `  {${c(n.title)}, ${zoff[i]}, ${rawlen[i]}, ${n.first}, ${n.children.length}, ${n.solver ? c(n.solver) : 'NULL'}},\n`;
});
out += `};\nconst int node_count = ${flat.length};\n`;

// Index des notions pour la recherche : sections (« = Titre »), définitions (« * Notion : ... ») et auteurs
// (« - Nom : ... » sous « = Auteurs »). Les titres de section trop généraux (Méthode, Exemple...) sont ignorés.
const STOP = new Set(['Définition', 'Définitions', 'Exemple', 'Exemples', 'Exemple corrigé', 'Méthode', 'Méthodes', 'Propriétés',
  'Propriété', 'Remarque', 'Remarques', 'Vocabulaire', 'À retenir', 'Principe', 'Pour la copie', 'Mécanismes', 'Auteurs',
  'Définitions à savoir', 'Piège', 'Limites', 'Effets', 'Mesure', 'Mesurer', 'Exemples', 'Régulation', 'Politiques', 'Rappel',
  'Formules', 'Résumé', 'Conclusion', 'Introduction', 'Cours', 'Ex', 'Facteurs', 'Analyses', 'Débat', 'Formes', 'Sources', 'Instruments',
  'Opérations', 'Variations', 'Application', 'Applications', 'Les erreurs qui coûtent cher'].map(t => t.normalize('NFD')));
const notions = [], seen = new Set();
flat.forEach((n, i) => {
  if (n.solver || !n.body.length) return;
  let sec = '';
  for (const l of n.body) {
    let m, name, kind;
    if ((m = /^= (.+)$/.exec(l))) { sec = m[1].trim(); if (STOP.has(sec) || STOP.has(sec.split(' : ')[0])) continue; name = sec; kind = 0; }
    else if ((m = /^\* (.+?) : /.exec(l))) { name = m[1]; kind = 1; }
    else if (sec === 'Auteurs'.normalize('NFD') && (m = /^- (.+?) : /.exec(l))) { name = m[1]; kind = 2; }
    else continue;
    if (name.length > 60 || seen.has(name + '|' + i)) continue;
    seen.add(name + '|' + i);
    notions.push([name, i, kind]);
  }
});
out += 'const Notion notions[] = {\n' + notions.map(([t, i, k]) => `  {${c(t)}, ${i}, ${k}},\n`).join('') + '};\n';
out += `const int notion_count = ${notions.length};\n`;
console.log(`recherche : ${notions.length} notions indexées (${notions.filter(x => x[2] === 1).length} définitions, ${notions.filter(x => x[2] === 2).length} auteurs)`);
fs.writeFileSync(path.join(outDir, 'content.c'), out);
const maxBody = Math.max(...rawlen);
fs.writeFileSync(path.join(outDir, 'content_size.h'),
  `/* Généré par tools/gen.js */\n#define BODY_MAX ${maxBody}\n#define ZMIN_MATCH ${lz.MINM}\n#define BODY_ARENA_OFFSET (CAS_ARENA_OFFSET + CAS_ARENA_BYTES)\n`);
const rawTotal = rawlen.reduce((a, b) => a + b, 0);
console.log(`textes : ${rawTotal} -> ${zdata.length + dict.length} octets (${Math.round(100 * (zdata.length + dict.length) / rawTotal)} %)`);
const fiches = flat.filter(n => !n.children.length && !n.solver).length;
const calcs = flat.filter(n => n.solver).length;
console.log(`content.c : ${flat.length} rubriques, ${fiches} fiches, ${calcs} calculateurs`);
