/* Décompression des fiches (format décrit dans tools/lz.js : LZ77 + codes de Huffman communs).
   Le texte est rendu dans un tampon unique ; sur la calculatrice, il vit dans la zone commune des jeux
   (après le lecteur et le calcul formel) : 0 octet de RAM en plus. */
#include "content.h"
#include "content_size.h"
#include "solvers.h"

extern const unsigned char zdata[], zdict[], lit_count[16], dist_count[16], dist_order[];
extern const unsigned short lit_order[];
extern const int zdict_len;

#if defined(PLATFORM_DEVICE) && !defined(REVIA_SIM) && !defined(RN_NO_GAMES)
extern char rn_arena[];
#define body_buf (rn_arena + BODY_ARENA_OFFSET)
#else
static char body_buf[BODY_MAX + 1];
#endif

typedef struct { const unsigned char *z; unsigned bit; } Bits;
static unsigned get_bit(Bits *b) { unsigned v = (b->z[b->bit >> 3] >> (7 - (b->bit & 7))) & 1; b->bit++; return v; }
/* Code de Huffman canonique : on lit bit à bit en comparant au premier code de chaque longueur. */
static int get_sym(Bits *b, const unsigned char *count, const unsigned short *order16, const unsigned char *order8) {
  int code = 0, first = 0, idx = 0;
  for (int len = 1; len < 16; len++) {
    code |= (int)get_bit(b);
    int n = count[len];
    if (code - first < n) return order16 ? order16[idx + code - first] : order8[idx + code - first];
    idx += n;
    first = (first + n) << 1;
    code <<= 1;
  }
  return -1;
}

const char *node_body(const Node *n) {
  if (!n->rawlen) return NULL;
  Bits b = {zdata + n->zoff, 0};
  int len = 0;
  while (len < n->rawlen) {
    int s = get_sym(&b, lit_count, lit_order, 0);
    if (s < 0) break; /* ne devrait pas arriver : chaque fiche est vérifiée à la génération */
    if (s < 256) { body_buf[len++] = (char)s; continue; }
    int l = s - 256 + ZMIN_MATCH, c = get_sym(&b, dist_count, 0, dist_order), d = 1;
    for (int k = 0; k < c; k++) d = d << 1 | (int)get_bit(&b);
    for (int k = 0; k < l && len < n->rawlen; k++, len++) {
      int src = len - d;
      body_buf[len] = src >= 0 ? body_buf[src] : (char)zdict[zdict_len + src];
    }
  }
  body_buf[len] = 0;
  return body_buf;
}
