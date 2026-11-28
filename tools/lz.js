// Compression des fiches pour Nova (décodeur : src/unpack.c). Même principe que « deflate » (ZIP), en plus simple :
// 1) LZ77 : chaque morceau déjà vu (dans la fiche ou dans un dictionnaire commun de phrases fréquentes) devient une copie ;
// 2) Huffman : lettres et longueurs de copie partagent un code (les plus fréquentes = codes les plus courts),
//    les distances un second code (classe = nombre de bits) suivi des bits restants.
// Les deux codes sont calculés une fois pour toutes les fiches et rangés dans content.c.
const MINM = 3, MAXM = 34, NLEN = MAXM - MINM + 1, NSYM = 256 + NLEN, MAXBITS = 15;
const MAXD = 65535;

function parse(buf, dict) { // -> liste de [littéral] ou [longueur, distance]
  const all = Buffer.concat([dict, buf]), base = dict.length, out = [];
  const head = new Map(), prev = new Int32Array(all.length).fill(-1);
  const key = i => all[i] | all[i + 1] << 8 | all[i + 2] << 16;
  const insert = i => { if (i + 2 < all.length) { const k = key(i); prev[i] = head.has(k) ? head.get(k) : -1; head.set(k, i); } };
  for (let i = 0; i < base; i++) insert(i);
  const best = i => {
    let bl = 0, bd = 0, j = i + 2 < all.length && head.has(key(i)) ? head.get(key(i)) : -1, tries = 0;
    while (j >= 0 && tries++ < 512) {
      const d = i - j;
      if (d > MAXD) break;
      let l = 0;
      while (l < MAXM && i + l < all.length && all[j + l] === all[i + l]) l++;
      if (l > bl || (l === bl && d < bd)) { bl = l; bd = d; }
      j = prev[j];
    }
    return [bl, bd];
  };
  for (let i = base; i < all.length;) {
    const [l, d] = best(i);
    if (l >= MINM && (l > 3 || d < 2048)) {
      const [l2] = i + 1 < all.length ? best(i + 1) : [0];
      if (l2 > l) { out.push([all[i]]); insert(i); i++; continue; }
      out.push([l, d]);
      for (let k = 0; k < l; k++) insert(i + k);
      i += l;
    } else { out.push([all[i]]); insert(i); i++; }
  }
  return out;
}
const dclass = d => 31 - Math.clz32(d); // d >= 1 : nombre de bits après le 1 de tête

function huffLengths(freq) { // longueurs de code, limitées à MAXBITS
  for (let shift = 0; ; shift++) {
    const f = freq.map(x => x ? Math.max(1, x >> shift) : 0);
    const nodes = f.map((w, s) => ({ w, s })).filter(n => n.w > 0);
    const len = new Array(freq.length).fill(0);
    if (nodes.length === 1) { len[nodes[0].s] = 1; return len; }
    let q = nodes.map(n => ({ w: n.w, leaves: [n.s] }));
    while (q.length > 1) {
      q.sort((a, b) => a.w - b.w);
      const a = q.shift(), b = q.shift();
      for (const s of a.leaves.concat(b.leaves)) len[s]++;
      q.push({ w: a.w + b.w, leaves: a.leaves.concat(b.leaves) });
    }
    if (Math.max(...len) <= MAXBITS) return len;
  }
}
function canonical(len) { // codes canoniques : même ordre que le décodeur (longueur, puis symbole)
  const code = new Array(len.length).fill(0), order = [];
  for (let L = 1; L <= MAXBITS; L++) for (let s = 0; s < len.length; s++) if (len[s] === L) order.push(s);
  let c = 0, prevL = 0;
  for (const s of order) { c <<= len[s] - prevL; prevL = len[s]; code[s] = c++; }
  return { code, order };
}
function build(bodies, dict) {
  const parsed = bodies.map(b => parse(b, dict));
  const fl = new Array(NSYM).fill(0), fd = new Array(16).fill(0);
  for (const p of parsed) for (const t of p) { if (t.length === 1) fl[t[0]]++; else { fl[256 + t[0] - MINM]++; fd[dclass(t[1])]++; } }
  const ll = huffLengths(fl), dl = huffLengths(fd), lc = canonical(ll), dc = canonical(dl);
  const streams = parsed.map(p => {
    const bytes = []; let acc = 0, nb = 0;
    const put = (v, n) => { for (let k = n - 1; k >= 0; k--) { acc = acc << 1 | (v >> k & 1); if (++nb === 8) { bytes.push(acc); acc = nb = 0; } } };
    for (const t of p) {
      if (t.length === 1) put(lc.code[t[0]], ll[t[0]]);
      else {
        const s = 256 + t[0] - MINM, c = dclass(t[1]);
        put(lc.code[s], ll[s]); put(dc.code[c], dl[c]); put(t[1] - (1 << c), c);
      }
    }
    if (nb) bytes.push(acc << (8 - nb));
    return Buffer.from(bytes);
  });
  return { streams, ll, dl, lorder: lc.order, dorder: dc.order };
}
function count(len) { const c = new Array(MAXBITS + 1).fill(0); for (const l of len) if (l) c[l]++; return c; }
function decode(z, rawLen, dict, t) { // copie fidèle de unpack.c, pour vérifier chaque fiche à la génération
  const lc = count(t.ll), dc = count(t.dl), out = [];
  let bit = 0;
  const get = () => (z[bit >> 3] >> (7 - (bit++ & 7))) & 1;
  const sym = (cnt, order) => { let code = 0, first = 0, idx = 0; for (let L = 1; L <= MAXBITS; L++) { code |= get(); const n = cnt[L]; if (code - first < n) return order[idx + code - first]; idx += n; first = (first + n) << 1; code <<= 1; } return -1; };
  while (out.length < rawLen) {
    const s = sym(lc, t.lorder);
    if (s < 256) { out.push(s); continue; }
    const l = s - 256 + MINM, c = sym(dc, t.dorder);
    let d = 1; for (let k = 0; k < c; k++) d = d << 1 | get();
    for (let k = 0; k < l; k++) { const src = out.length - d; out.push(src >= 0 ? out[src] : dict[dict.length + src]); }
  }
  return Buffer.from(out);
}
function buildDict(texts, size) { // morceaux fréquents dans plusieurs fiches, les plus rentables d'abord
  const count = new Map();
  for (const t of texts) {
    const seen = new Set();
    for (let i = 0; i < t.length; i++)
      for (const L of [8, 12, 16, 24, 32]) {
        if (i + L > t.length) break;
        const s = t.slice(i, i + L);
        if (!seen.has(s)) { seen.add(s); count.set(s, (count.get(s) || 0) + 1); }
      }
  }
  const cand = [...count].filter(([, c]) => c >= 3).map(([s, c]) => [s, (c - 1) * s.length]).sort((a, b) => b[1] - a[1]);
  let dict = '';
  for (const [s] of cand) {
    if (dict.length + s.length > size || dict.includes(s)) continue;
    dict += s;
    if (dict.length >= size - 8) break;
  }
  return Buffer.from(dict, 'latin1');
}
module.exports = { build, decode, buildDict, MINM, NSYM, MAXBITS, count };
