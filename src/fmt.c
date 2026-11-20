/* Mini printf maison : %s %c %d %lld %llX %llo %% et %.Ng (double, N chiffres significatifs).
   Évite de dépendre du printf de newlib-nano (pas de float ni de long long). */
#include "solvers.h"
#include <math.h>
#include <stdarg.h>
#include <string.h>

static void put(char *b, size_t cap, size_t *n, char c) {
  if (*n + 1 < cap) b[*n] = c;
  (*n)++;
}

static void puts_(char *b, size_t cap, size_t *n, const char *s) {
  while (*s) put(b, cap, n, *s++);
}

static void fmt_u(char *out, unsigned long long u, int base, int upper) {
  char t[72];
  int i = 0;
  const char *dg = upper ? "0123456789ABCDEF" : "0123456789abcdef";
  do { t[i++] = dg[u % base]; u /= base; } while (u);
  int j = 0;
  while (i) out[j++] = t[--i];
  out[j] = 0;
}

void fmt_g(char *out, double x, int sig) {
  char *p = out;
  if (isnan(x)) { strcpy(out, "nan"); return; }
  if (x < 0) { *p++ = '-'; x = -x; }
  if (isinf(x)) { strcpy(p, "inf"); return; }
  if (x == 0) { strcpy(p, "0"); return; }
  if (sig < 1) sig = 1;
  if (sig > 15) sig = 15;
  unsigned long long p10[17];
  p10[0] = 1;
  for (int i = 1; i < 17; i++) p10[i] = p10[i - 1] * 10;
  int e = (int)floor(log10(x));
  unsigned long long M = (unsigned long long)(x / pow(10, e - sig + 1) + 0.5);
  if (M < p10[sig - 1]) { e--; M = (unsigned long long)(x / pow(10, e - sig + 1) + 0.5); }
  if (M >= p10[sig]) { M = (M + 5) / 10; e++; }
  char d[20];
  for (int i = sig - 1; i >= 0; i--) { d[i] = (char)('0' + M % 10); M /= 10; }
  int last = sig - 1; /* dernier chiffre non nul */
  while (last > 0 && d[last] == '0') last--;
  if (e < -5 || e >= sig) {
    *p++ = d[0];
    if (last > 0) { *p++ = '.'; for (int i = 1; i <= last; i++) *p++ = d[i]; }
    memcpy(p, "×10^", 5); /* notation du lycée (et de la NumWorks) : 2.5×10^-6, l'exposant est dessiné en petit */
    p += 5;
    if (e < 0) { *p++ = '-'; e = -e; }
    fmt_u(p, (unsigned long long)e, 10, 0);
    return;
  }
  if (e >= 0) {
    for (int i = 0; i <= e; i++) *p++ = d[i];
    if (last > e) { *p++ = '.'; for (int i = e + 1; i <= last; i++) *p++ = d[i]; }
  } else {
    *p++ = '0';
    *p++ = '.';
    for (int i = 0; i < -e - 1; i++) *p++ = '0';
    for (int i = 0; i <= last; i++) *p++ = d[i];
  }
  *p = 0;
}

size_t vfmt(char *b, size_t cap, const char *f, va_list ap) {
  size_t n = 0;
  char t[80];
  for (; *f; f++) {
    if (*f != '%') { put(b, cap, &n, *f); continue; }
    f++;
    int prec = -1, ll = 0;
    if (*f == '.') { prec = 0; f++; while (*f >= '0' && *f <= '9') prec = prec * 10 + (*f++ - '0'); }
    while (*f == 'l') { ll++; f++; }
    switch (*f) {
      case 's': puts_(b, cap, &n, va_arg(ap, const char *)); break;
      case 'c': put(b, cap, &n, (char)va_arg(ap, int)); break;
      case '%': put(b, cap, &n, '%'); break;
      case 'd': {
        long long v = ll >= 2 ? va_arg(ap, long long) : ll ? va_arg(ap, long) : va_arg(ap, int);
        if (v < 0) { put(b, cap, &n, '-'); fmt_u(t, 0ULL - (unsigned long long)v, 10, 0); }
        else fmt_u(t, (unsigned long long)v, 10, 0);
        puts_(b, cap, &n, t);
        break;
      }
      case 'X': case 'o': case 'x': {
        unsigned long long v = ll >= 2 ? va_arg(ap, unsigned long long) : ll ? va_arg(ap, unsigned long) : va_arg(ap, unsigned);
        fmt_u(t, v, *f == 'o' ? 8 : 16, *f == 'X');
        puts_(b, cap, &n, t);
        break;
      }
      case 'g': fmt_g(t, va_arg(ap, double), prec < 0 ? 6 : prec); puts_(b, cap, &n, t); break;
      default: put(b, cap, &n, '?'); break;
    }
  }
  if (cap) b[n < cap ? n : cap - 1] = 0;
  return n;
}

size_t fmt(char *b, size_t cap, const char *f, ...) {
  va_list ap;
  va_start(ap, f);
  size_t n = vfmt(b, cap, f, ap);
  va_end(ap);
  return n;
}

void outf(Out *o, const char *f, ...) {
  if (o->len + 1 >= o->cap) return;
  va_list ap;
  va_start(ap, f);
  o->len += vfmt(o->buf + o->len, o->cap - o->len, f, ap);
  va_end(ap);
  if (o->len >= o->cap) o->len = o->cap - 1;
}
