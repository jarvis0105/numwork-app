// Vérifie tools/overlay.js : chaque relocation de l'objet modifié doit viser exactement la même adresse
// que dans l'original, la .bss d'origine étant remplacée par rn_arena (au même décalage).
// Usage : node tools/overlay-check.js avant.o apres.o
'use strict';
const fs = require('fs');
function load(p) {
  const b = fs.readFileSync(p);
  const shoff = b.readUInt32LE(32), es = b.readUInt16LE(46), n = b.readUInt16LE(48), si = b.readUInt16LE(50);
  const sec = [...Array(n)].map((_, i) => {
    const o = shoff + i * es;
    return { i, name: b.readUInt32LE(o), type: b.readUInt32LE(o + 4), off: b.readUInt32LE(o + 16), size: b.readUInt32LE(o + 20),
      link: b.readUInt32LE(o + 24), info: b.readUInt32LE(o + 28) };
  });
  const cstr = off => { let e = off; while (b[e]) e++; return b.toString('latin1', off, e); };
  sec.forEach(s => s.n = cstr(sec[si].off + s.name));
  const st = sec.find(s => s.type === 2), str = sec[st.link];
  const sym = k => ({ name: cstr(str.off + b.readUInt32LE(st.off + k * 16)), value: b.readUInt32LE(st.off + k * 16 + 4),
    shndx: b.readUInt16LE(st.off + k * 16 + 14) });
  const relocs = [];
  for (const r of sec.filter(s => s.type === 9))
    for (let o = r.off; o < r.off + r.size; o += 8) {
      const where = b.readUInt32LE(o), info = b.readUInt32LE(o + 4), s = sym(info >>> 8), type = info & 0xff;
      const addend = type === 2 ? b.readUInt32LE(sec[r.info].off + where) : 0;
      let target;
      if (s.name === 'rn_arena') target = 'bss+' + addend;
      else if (s.shndx && sec[s.shndx] && sec[s.shndx].type === 8) target = 'bss+' + ((s.value + addend) >>> 0);
      else target = `${s.shndx ? sec[s.shndx].n : s.name}:${s.shndx ? s.value : ''}+${addend}`;
      relocs.push(`${sec[r.info].n}@${where} t${type} -> ${target}`);
    }
  return relocs;
}
const a = load(process.argv[2]), b = load(process.argv[3]);
if (a.length !== b.length) { console.error('nombre de relocations différent'); process.exit(1); }
let bad = 0;
for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) { if (bad++ < 5) console.error(`diff : ${a[i]}  !=  ${b[i]}`); }
if (bad) { console.error(`${bad} relocation(s) différente(s)`); process.exit(1); }
console.log(`OK : ${a.length} relocations identiques (${a.filter(x => x.includes('bss+')).length} vers la RAM du jeu)`);
