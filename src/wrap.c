#include <ctype.h>
/* Découpe un texte en lignes d'écran (UTF-8). Code pur, testé dans test/test.c. */
#include "wrap.h"
#include <stddef.h>

/* Accents combinants U+0300-U+036F (UTF-8 0xCC/0xCD) : ne prennent pas de place. */
static int comb(const char *p) { return (unsigned char)*p == 0xCC || (unsigned char)*p == 0xCD; }
static int clen(unsigned char c) { return c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2; }

int (*wrap_head_fits)(const char *s, int len);
int (*wrap_adv)(const char *q, const char *end);
int (*wrap_mono)(const char *line);

int wrap_text(const char *text, int width, Line *lines, int max) {
  int n = 0;
  const char *s = text;
  while (*s && n < max) {
    const char *e = s;
    while (*e && *e != '\n') e++;
    int px = wrap_adv && !(wrap_mono && wrap_mono(s)); /* largeur en pixels (police variable) */
    int chars = wrap_adv && !px ? width / 7 : width;  /* (code : la police NumWorks, 7 px par caractère) */
    unsigned char style = WRAP_TEXT;
    if (e - s >= 2 && s[1] == ' ') {
      if (s[0] == '=') { style = WRAP_HEAD; s += 2; }
      else if (s[0] == '!') { style = WRAP_IMPORTANT; s += 2; }
      else if (s[0] == '*') { style = WRAP_DEF; s += 2; }
      else if (s[0] == '-') style = WRAP_BULLET;
    }
    if (e - s >= 5 && s[0] == 'E' && s[1] == 'x' && s[2] == ' ' && s[3] == ':' && s[4] == ' ') style = WRAP_EX;
    const char *cur = s;
    int first = 1;
    if (cur == e) lines[n++] = (Line){cur, 0, style, 0};
    while (cur < e && n < max) {
      int indent = !first && style == WRAP_BULLET;
      int avail = style == WRAP_HEAD ? chars * 7 / 10 : chars - (indent ? (px ? 14 : 2) : 0); /* titres en grande police */
      const char *q = cur, *brk = NULL;
      int cnt = 0;
      while (q < e) {
        if (*q == ' ' && !(q + 1 < e && (q[1] == ';' || q[1] == ':' || q[1] == '!' || q[1] == '?' || q[1] == '=' ||
                                          (q + 2 < e && (unsigned char)q[1] == 0xC2 && (unsigned char)q[2] == 0xBB))) &&
            !(q - 2 >= cur && (unsigned char)q[-2] == 0xC2 && (unsigned char)q[-1] == 0xAB) &&
            !(q - 2 >= cur && q[-1] == ';' && q[-2] == ' ' && q + 1 < e &&
              (isdigit((unsigned char)q[1]) || q[1] == '-' || q[1] == '+' || (unsigned char)q[1] == 0xE2))) /* ]2 ; +∞[, (2 ; 4) */
          brk = q; /* pas de ligne qui commence par « ; », « : », « = » ou « », ni qui finit par « */
        if (style == WRAP_HEAD && wrap_head_fits && q > cur && !comb(q)) { /* titre : on mesure sa vraie largeur */
          const char *nx = q + clen((unsigned char)*q);
          while (nx < e && comb(nx)) nx += clen((unsigned char)*nx);
          if (!wrap_head_fits(cur, (int)(nx - cur))) break;
        } else if (px && style != WRAP_HEAD) {
          int a = comb(q) ? 0 : wrap_adv(q, e);
          if (cnt + a > avail && q > cur) break;
          cnt += a;
          q += clen((unsigned char)*q);
          continue;
        } else if (cnt == avail && !comb(q)) break;
        cnt += !comb(q);
        q += clen((unsigned char)*q);
      }
      const char *end;
      if (q >= e) end = e;
      else if (brk && brk > cur) end = brk;
      else end = q; /* mot plus long que la ligne : coupe dure */
      lines[n++] = (Line){cur, (unsigned short)(end - cur), style, (unsigned char)indent};
      cur = end;
      while (cur < e && *cur == ' ') cur++;
      first = 0;
    }
    s = *e ? e + 1 : e;
  }
  return n;
}
