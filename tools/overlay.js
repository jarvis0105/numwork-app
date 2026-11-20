// Fait partager la RAM des jeux : la .bss d'un objet jeu (ELF32 ARM relogeable, une seule .bss)
// est vidée et chaque référence vers elle pointe vers le symbole commun rn_arena (+ décalage).
// Un seul jeu tourne à la fois : RyanNote remet rn_arena à zéro avant chaque partie.
// Usage : node tools/overlay.js in.o out.o  -> écrit la taille de la .bss sur la sortie standard.
'use strict';
const fs = require('fs');
const [, , inPath, outPath] = process.argv;
const b = Buffer.from(fs.readFileSync(inPath));
const fail = m => { console.error('overlay: ' + m); process.exit(1); };
if (b.readUInt32BE(0) !== 0x7f454c46 || b[4] !== 1 || b[5] !== 1 || b.readUInt16LE(16) !== 1 || b.readUInt16LE(18) !== 40)
  fail('objet ARM relogeable 32 bits attendu');

const shoff = b.readUInt32LE(32), shentsize = b.readUInt16LE(46), shnum = b.readUInt16LE(48), shstrndx = b.readUInt16LE(50);
const SH = i => shoff + i * shentsize;
const sec = [...Array(shnum)].map((_, i) => ({
  i, name: b.readUInt32LE(SH(i)), type: b.readUInt32LE(SH(i) + 4), off: b.readUInt32LE(SH(i) + 16),
  size: b.readUInt32LE(SH(i) + 20), link: b.readUInt32LE(SH(i) + 24), info: b.readUInt32LE(SH(i) + 28),
  align: b.readUInt32LE(SH(i) + 32)
}));
const cstr = (off) => { let e = off; while (b[e]) e++; return b.toString('latin1', off, e); };
sec.forEach(s => s.n = cstr(sec[shstrndx].off + s.name));

const bss = sec.filter(s => s.type === 8 && s.size > 0); // SHT_NOBITS
if (bss.length !== 1) fail(`une seule .bss attendue, ${bss.length} trouvée(s)`);
const B = bss[0];
if (B.align > 8) fail('alignement de .bss > 8');
const symtab = sec.find(s => s.type === 2), strtab = sec[symtab.link];
const nsym = symtab.size / 16;
const symOff = k => symtab.off + k * 16;

// Nouveau symbole global non défini rn_arena, ajouté en fin de table (les globaux viennent après les locaux).
const name = Buffer.from('rn_arena\0', 'latin1');
const newStr = Buffer.concat([b.subarray(strtab.off, strtab.off + strtab.size), name]);
const arenaSym = Buffer.alloc(16);
arenaSym.writeUInt32LE(strtab.size, 0); // st_name
arenaSym[12] = (1 << 4) | 0;               // GLOBAL, NOTYPE
arenaSym.writeUInt16LE(0, 14);             // non défini
const arenaIdx = nsym;

let moved = 0;
for (const r of sec.filter(s => s.type === 9)) { // SHT_REL
  const target = sec[r.info];
  for (let o = r.off; o < r.off + r.size; o += 8) {
    const where = b.readUInt32LE(o), info = b.readUInt32LE(o + 4), k = info >>> 8, type = info & 0xff;
    if (b.readUInt16LE(symOff(k) + 14) !== B.i) continue;
    if (type !== 2) fail(`relocation de type ${type} vers la .bss (seul R_ARM_ABS32 est géré)`);
    const at = target.off + where;
    b.writeUInt32LE((b.readUInt32LE(at) + b.readUInt32LE(symOff(k) + 4)) >>> 0, at); // addend += position dans la .bss
    b.writeUInt32LE((arenaIdx << 8) | type, o + 4);
    moved++;
  }
}
// Les symboles de la .bss ne désignent plus rien : on les rend absolus (et locaux s'ils étaient globaux).
for (let k = 1; k < nsym; k++)
  if (b.readUInt16LE(symOff(k) + 14) === B.i) {
    b.writeUInt16LE(0xfff1, symOff(k) + 14);
    if (b[symOff(k) + 12] >> 4) fail('symbole global dans la .bss : il ne doit plus être exporté');
  }
const size = B.size;
b.writeUInt32LE(0, SH(B.i) + 20); // .bss vide : plus de RAM réservée pour ce jeu

// Nouvelles .strtab et .symtab ajoutées en fin de fichier ; on met à jour leurs en-têtes.
const newSym = Buffer.concat([b.subarray(symtab.off, symtab.off + symtab.size), arenaSym]);
const pad = n => Buffer.alloc((4 - (n % 4)) % 4);
let out = Buffer.concat([b, pad(b.length)]);
const strAt = out.length;
out = Buffer.concat([out, newStr, pad(newStr.length)]);
const symAt = out.length;
out = Buffer.concat([out, newSym]);
out.writeUInt32LE(strAt, SH(strtab.i) + 16); out.writeUInt32LE(newStr.length, SH(strtab.i) + 20);
out.writeUInt32LE(symAt, SH(symtab.i) + 16); out.writeUInt32LE(newSym.length, SH(symtab.i) + 20);
fs.writeFileSync(outPath, out);
console.error(`overlay: ${moved} référence(s) vers la .bss de ${size} octets redirigées vers rn_arena`);
console.log(size);
