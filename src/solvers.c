#include <ctype.h>
/* Calculateurs de RyanNote. Code pur (pas d'appel EADK) : testable sur PC, voir test/test.c */
#include "solvers.h"
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

typedef long long ll;
#define PI 3.14159265358979323846

/* « π », « 2π », « -π/6 », « 3π/4 » (touche π de la calculatrice, ou « pi ») : k×π/d */
static double parse_pi(const char *s) {
  const char *pi = strstr(s, "π");
  int w = 2;
  if (!pi) { pi = strstr(s, "pi"); w = 2; }
  if (!pi) return NAN;
  double k = 1;
  if (pi > s) {
    char pre[24];
    size_t n = (size_t)(pi - s);
    if (n >= sizeof pre) return NAN;
    memcpy(pre, s, n);
    pre[n] = 0;
    while (n && (pre[n - 1] == ' ' || pre[n - 1] == '*')) pre[--n] = 0;
    if (!strcmp(pre, "-")) k = -1;
    else if (strcmp(pre, "+")) {
      char *e;
      k = strtod(pre, &e);
      if (e == pre || *e) return NAN;
    }
  }
  const char *t = pi + w;
  double d = 1;
  if (*t == '/') {
    char *e;
    d = strtod(t + 1, &e);
    if (e == t + 1 || d == 0) return NAN;
    t = e;
  }
  while (*t == ' ') t++;
  return *t ? NAN : k * PI / d;
}

double parse_number(const char *s) {
  char *end;
  while (*s == ' ') s++;
  if (!*s) return NAN;
  if (strstr(s, "π") || strstr(s, "pi")) return parse_pi(s);
  double a = strtod(s, &end);
  if (end == s) return NAN;
  if (*end == '/') {
    const char *t = end + 1;
    double b = strtod(t, &end);
    if (end == t || b == 0) return NAN;
    a /= b;
  }
  while (*end == ' ') end++;
  return *end ? NAN : a;
}

static ll gcdll(ll a, ll b) {
  if (a < 0) a = -a;
  if (b < 0) b = -b;
  while (b) { ll t = a % b; a = b; b = t; }
  return a;
}

static int is_int(double x) { return isfinite(x) && fabs(x) < 1e9 && x == floor(x); }

/* Petite rotation de tampons : permet plusieurs N(...) dans un même outf. */
#if defined(PLATFORM_DEVICE) && !defined(REVIA_SIM) && !defined(RN_NO_GAMES)
#include "../games/arena.h"
extern char rn_arena[];
#if RN_ARENA >= SCRATCH_OFFSET + SCRATCH_BYTES
#define SCRATCH_ON 1
#endif
#endif
static char *tmpbuf(void) {
#ifdef SCRATCH_ON
  char(*bufs)[64] = (char(*)[64])(void *)(rn_arena + SCRATCH_OFFSET);
#else
  static char bufs[12][64];
#endif
  static int k;
  return bufs[k++ % 12];
}

static int to_frac(double x, ll *p, ll *q) {
  for (ll d = 2; d <= 2000; d++) {
    double n = round(x * (double)d);
    if (fabs(x - n / (double)d) < 1e-12 * fmax(1.0, fabs(x))) { *p = (ll)n; *q = d; return 1; }
  }
  return 0;
}

/* Nombre lisible : entier, sinon décimal + fraction si elle existe. */
static const char *N(double x) {
  char *b = tmpbuf();
  if (isnan(x)) return "indéfini";
  if (isinf(x)) return x > 0 ? "+∞" : "-∞";
  if (fabs(x) < 1e-12) x = 0;
  double r = round(x);
  if (fabs(x - r) < 1e-9 * fmax(1.0, fabs(x)) && fabs(x) < 1e15) {
    if (r == 0) r = 0; /* évite "-0" */
    fmt(b, 64, "%lld", (ll)r);
    return b;
  }
  ll p, q;
  if (fabs(x) < 1e6 && to_frac(x, &p, &q)) { /* un seul format : le décimal s'il est court et exact, sinon la fraction */
    ll g = gcdll(p, q), r = 0;
    if (g) { p /= g; q /= g; }
    for (r = q; r % 2 == 0; r /= 2) ;
    while (r % 5 == 0) r /= 5;
    if (r == 1 && q <= 10000) { fmt_g(b, x, 9); return b; } /* 1/2 -> 0.5, 9/4 -> 2.25 */
    if (q <= 100) { fmt(b, 64, "%lld/%lld", p, q); return b; } /* 1/3, 2/7 */
  }
  fmt_g(b, x, 10);
  return b;
}

static void sq_extract(ll D, ll *k, ll *m);
/* √n simplifiée quand n est entier : √50 = 5√2 */
static const char *root_str(double n) {
  char *b = tmpbuf();
  if (is_int(n) && n >= 0) {
    ll k, m;
    sq_extract((ll)n, &k, &m);
    if (m == 1) fmt(b, 64, "%lld", k);
    else if (k == 1) fmt(b, 64, "√%lld", m);
    else fmt(b, 64, "%lld√%lld", k, m);
    return b;
  }
  fmt(b, 64, "√%s", N(n));
  return b;
}

static const char *NP(double x) { /* comme N, entre parenthèses si négatif : 3 × (-4) */
  const char *n = N(x);
  if (n[0] != '-') return n;
  char *b = tmpbuf();
  fmt(b, 64, "(%s)", n);
  return b;
}
/* "a×u + b" lisible : 0.5×u + 3, 3×u - 5, u + 2 (var = "u", sep = "×" ou "*") */
static const char *affine(double a, double b, const char *var, const char *sep) {
  char *t = tmpbuf();
  size_t n = 0;
  if (a == 1) n = fmt(t, 64, "%s", var);
  else if (a == -1) n = fmt(t, 64, "-%s", var);
  else n = fmt(t, 64, "%s%s%s", N(a), sep, var);
  if (b > 0) fmt(t + n, 64 - n, " + %s", N(b));
  else if (b < 0) fmt(t + n, 64 - n, " - %s", N(-b));
  return t;
}

static const char *FR(ll p, ll q) {
  char *b = tmpbuf();
  if (q < 0) { p = -p; q = -q; }
  ll g = gcdll(p, q);
  if (g) { p /= g; q /= g; }
  if (q == 1) fmt(b, 64, "%lld", p);
  else fmt(b, 64, "%lld/%lld", p, q);
  return b;
}

/* D = k² * m avec m sans facteur carré */
static void sq_extract(ll D, ll *k, ll *m) {
  *k = 1;
  for (ll f = 2; f * f <= D; f++)
    while (D % (f * f) == 0) { D /= f * f; *k *= f; }
  *m = D;
}

/* "(B ± K√m)/Den" simplifié ; imag=1 -> racine imaginaire "i√m" */
static const char *sqrt_expr(ll B, ll K, ll m, ll Den, int imag) {
  char *b = tmpbuf();
  ll g = gcdll(gcdll(B, K), Den);
  if (g > 1) { B /= g; K /= g; Den /= g; }
  if (Den < 0) { Den = -Den; B = -B; }
  char root[32];
  char kk[24] = "";
  if (K != 1) fmt(kk, sizeof kk, "%lld", K);
  if (m == 1) fmt(root, sizeof root, "%s%s", kk, imag ? "i" : "1");
  else fmt(root, sizeof root, "%s%s√%lld", kk, imag ? "i" : "", m);
  if (B == 0) {
    if (Den == 1) fmt(b, 64, "±%s", root);
    else fmt(b, 64, "±%s/%lld", root, Den);
  } else {
    if (Den == 1) fmt(b, 64, "%lld ± %s", B, root);
    else fmt(b, 64, "(%lld ± %s)/%lld", B, root, Den);
  }
  return b;
}

/* "a(x - r)" lisible : x - 3 / x + 3 / x */
static const char *xminus(double r) {
  char *b = tmpbuf();
  if (fabs(r) < 1e-12) fmt(b, 64, "x");
  else if (r > 0) fmt(b, 64, "(x - %s)", N(r));
  else fmt(b, 64, "(x + %s)", N(-r));
  return b;
}

#define AP(a) ((a) == 1 ? "" : (a) == -1 ? "-" : N(a)) /* préfixe a devant (x - r) */

/* Combinaison lisible : lin3(2,-1,0,"x","y","") -> "2x - y" (var "" = constante, NULL = absent) */
static const char *lin3(double c1, double c2, double c3, const char *v1, const char *v2, const char *v3) {
  char *b = tmpbuf();
  double c[3] = {c1, c2, c3};
  const char *v[3] = {v1, v2, v3};
  size_t n = 0;
  b[0] = 0;
  for (int i = 0; i < 3; i++) {
    if (!v[i] || c[i] == 0) continue;
    double a = fabs(c[i]);
    const char *num = N(a);
    int paren = strchr(num, '/') && *v[i];
    n += fmt(b + n, 64 - n, "%s%s%s%s%s%s", n ? (c[i] < 0 ? " - " : " + ") : (c[i] < 0 ? "-" : ""),
             paren ? "(" : "", (a == 1 && *v[i]) ? "" : num, paren ? ")" : "", v[i], "");
    if (n >= 63) break;
  }
  if (!n) strcpy(b, "0");
  return b;
}

#define NEED(cond, msg) do { if (!(cond)) { outf(o, "! %s\n", msg); return; } } while (0)

size_t vfmt(char *b, size_t cap, const char *f, va_list ap); /* fmt.c */
/* « Les réponses » en tête de la sortie : on l'écrit à la fin du calcul (les résultats sont alors connus),
   et on la place avant le détail, comme sur une copie corrigée. */
static void answers(Out *o, const char *f, ...) {
  char t[700];
  size_t n = fmt(t, sizeof t, "= Les réponses\n");
  va_list ap;
  va_start(ap, f);
  n += vfmt(t + n, sizeof t - n, f, ap);
  va_end(ap);
  if (n >= sizeof t) n = sizeof t - 1;
  if (n + 1 >= o->cap) return;
  if (o->len + n + 1 > o->cap) o->len = o->cap - 1 - n; /* trop long : on sacrifie la fin du détail */
  o->buf[o->len] = 0;
  memmove(o->buf + n, o->buf, o->len + 1);
  memcpy(o->buf, t, n);
  o->len += n;
}
/* Nombre écrit à la française pour les phrases à recopier : 7.59 -> 7,59. */
static const char *VIRG(const char *x) {
  char *b = tmpbuf();
  size_t i = 0;
  for (; x[i] && i < 63; i++) b[i] = x[i] == '.' ? ',' : x[i];
  b[i] = 0;
  return b;
}
/* « Pour la copie » : la rédaction attendue, en phrases, avec virgules décimales. Elle s'écrit dans un tampon W
   (COPIE_BEGIN ... COPIE_END) puis se place en tête de la sortie ; answers(), appelé ensuite, passe au-dessus :
   on obtient Les réponses, Pour la copie, puis le détail. */
#define CP(x) VIRG(N(x))
#define CPP(x) VIRG(NP(x))
static const char *VS(const char *t) { /* une expression entière, virgules décimales (tampon tournant) */
#ifdef SCRATCH_ON
  char(*b)[220] = (char(*)[220])(void *)(rn_arena + SCRATCH_OFFSET + SCRATCH_NUM_BYTES);
#else
  static char b[4][220];
#endif
  static int k;
  char *r = b[k++ % 4];
  size_t i = 0;
  for (; t[i] && i < sizeof b[0] - 1; i++) r[i] = t[i] == '.' ? ',' : t[i];
  r[i] = 0;
  return r;
}
/* La section « Pour la copie » se place juste après « Les réponses », dans tous les calculateurs
   (certains l'écrivent plus bas, dans le détail) : on la déplace sur place, sans tampon de plus. */
static void rot3(char *lo, char *mid, char *hi) { /* [lo, mid)[mid, hi) -> [mid, hi)[lo, mid) */
  for (char *x = lo, *y = mid - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
  for (char *x = mid, *y = hi - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
  for (char *x = lo, *y = hi - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
}
static void rot_front(char *lo, char *mid, char *hi) { /* [mid, hi) passe devant [lo, mid) */
  for (char *x = lo, *y = mid - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
  for (char *x = mid, *y = hi - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
  for (char *x = lo, *y = hi - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
}
static void graph_after_copie(Out *o) { /* « Le graphique » juste après « Pour la copie » (avant le détail, qui est replié) */
  char *b = o->buf, *cp = strstr(b, "= Pour la copie\n"), *gr = strstr(b, "\n= Le graphique\n");
  if (!cp || !gr || gr < cp) return;
  char *cp_end = strstr(cp + 1, "\n= ");
  if (!cp_end || cp_end == gr) return;
  gr++;
  char *gr_end = strstr(gr + 1, "\n= ");
  char *hi = gr_end ? gr_end + 1 : b + strlen(b);
  if (!gr_end && hi[-1] != '\n') return;
  rot_front(cp_end + 1, gr, hi);
}
void copie_reorder(Out *o) {
  /* d'abord « Les réponses » tout en haut (certains calculateurs écrivent une présentation avant) */
  if (strncmp(o->buf, "= Les réponses\n", 15)) {
    char *a0 = strstr(o->buf, "\n= Les réponses\n");
    if (a0) {
      char *a1 = strstr(a0 + 1, "\n= ");
      char *end = a1 ? a1 + 1 : o->buf + strlen(o->buf);
      if (a1 || end[-1] == '\n') rot3(o->buf, a0 + 1, end);
    }
  }
  char *b = o->buf, *ans = strncmp(b, "= Les réponses\n", 15) ? strstr(b, "\n= Les réponses\n") : b;
  char *cp = strstr(b, "\n= Pour la copie\n");
  if (!ans || !cp) return;
  if (ans != b) ans++;
  char *ans_end = strstr(ans + 1, "\n= "); /* fin de la section des réponses */
  if (!ans_end || ans_end >= cp) { graph_after_copie(o); return; } /* déjà juste après les réponses */
  cp++; /* début de la section « Pour la copie » */
  char *cp_end = strstr(cp + 1, "\n= ");
  size_t len = cp_end ? (size_t)(cp_end + 1 - cp) : strlen(cp), dst = (size_t)(ans_end + 1 - b);
  if (!cp_end && cp[len - 1] != '\n') return; /* dernière section : elle doit finir par un retour à la ligne */
  /* rotation de [dst, cp + len) : la section passe devant ce qui la précède */
  char *lo = b + dst, *mid = cp, *hi = cp + len;
  for (char *x = lo, *y = mid - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
  for (char *x = mid, *y = hi - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
  for (char *x = lo, *y = hi - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
  graph_after_copie(o);
}
static void copie_flush(Out *o, Out *w) {
  size_t n = w->len;
  if (!n || n + 1 >= o->cap) return;
  if (o->len + n + 1 > o->cap) o->len = o->cap - 1 - n; /* trop long : on sacrifie la fin du détail */
  o->buf[o->len] = 0;
  memmove(o->buf + n, o->buf, o->len + 1);
  memcpy(o->buf, w->buf, n);
  o->len += n;
}
#define COPIE_BEGIN { char cb_[1600]; Out w_ = {cb_, sizeof cb_, 0}; cb_[0] = 0; Out *W = &w_; outf(W, "= Pour la copie\n");
#define COPIE_END copie_flush(o, W); }
/* Valeur arrondie à 4 chiffres significatifs, pour les réponses (6366.2 -> 6366 ; 0.012345 -> 0.01235). */
static const char *G(double x) {
  char *b = tmpbuf();
  if (!isfinite(x)) return N(x);
  if (fabs(x) < 1e-12) x = 0;
  if (fabs(x) >= 1000 && fabs(x) < 1e15) return N(round(x)); /* 11400, pas 1.14×10^4 */
  fmt_g(b, x, 4);
  return b;
}
/* Nombre prêt à être élevé à une puissance : (1/6), (-2), 0.5 */
static const char *PW(double x) {
  const char *n = N(x);
  if (n[0] != '-' && !strchr(n, '/')) return n;
  char *b = tmpbuf();
  fmt(b, 64, "(%s)", n);
  return b;
}
/* Montant arrondi au centime : 1234.5 -> "1234.5", 2/3 -> "0.67" */
static const char *M(double x) {
  char *b = tmpbuf();
  if (!isfinite(x)) return N(x);
  double r = round(x * 100) / 100;
  if (fabs(r) < 0.005) r = 0;
  fmt_g(b, r, 12);
  return b;
}
/* Égal à sa valeur arrondie ? (pour écrire « = » ou « ≈ ») */
static const char *EQ(double x) { return fabs(x - parse_number(G(x))) < 1e-9 * fmax(1, fabs(x)) ? "=" : "≈"; }

/* ---------- Maths ---------- */

/* Tableaux de signes compacts : deux lignes alignées, lisibles sur l'écran NumWorks.
   Les racines sont nommées x0, x1, x2 dans le tableau et précisées juste au-dessus. */
static void sign_table_two_roots(Out *o, const char *name, double a, double r1, double r2) {
  const char *outside = a > 0 ? "+" : "-";
  const char *inside = a > 0 ? "-" : "+";
  outf(o, "= Tableau de signes de %s\n", name);
  outf(o, "x1 = %s ; x2 = %s\n", N(r1), N(r2));
  outf(o, "x       -∞ | x1 | x2 | +∞\n");
  outf(o, "%s    %s | 0 | %s | 0 | %s\n", name, outside, inside, outside);
  outf(o, "Lecture : le signe est %s à l'extérieur et %s entre les racines.\n",
       a > 0 ? "positif" : "négatif", a > 0 ? "négatif" : "positif");
}

static void sign_table_double_root(Out *o, const char *name, double a, double root) {
  const char *side = a > 0 ? "+" : "-";
  outf(o, "= Tableau de signes de %s\nx0 = %s\n", name, N(root));
  outf(o, "x       -∞ | x0 | +∞\n");
  outf(o, "%s    %s  |  0 | %s\n", name, side, side);
  outf(o, "Le signe ne change pas au passage de la racine double.\n");
}

static void sign_table_linear(Out *o, const char *name, double coefficient, double root) {
  const char *left = coefficient > 0 ? "-" : "+";
  const char *right = coefficient > 0 ? "+" : "-";
  outf(o, "= Tableau de signes de %s\nx0 = %s\n", name, N(root));
  outf(o, "x       -∞ | x0 | +∞\n");
  outf(o, "%s    %s  |  0 | %s\n", name, left, right);
}

static void sign_table_no_roots(Out *o, const char *name, int sign) {
  outf(o, "= Tableau de signes de %s\n", name);
  outf(o, "x       ]-∞ ; +∞[\n");
  outf(o, "%s    %s\n", name, sign > 0 ? "+" : "-");
  outf(o, "Aucune racine réelle : le signe est constant sur R.\n");
}

static void quadratic_sign_table(Out *o, double a, double r1, double r2) {
  sign_table_two_roots(o, "f(x)", a, r1, r2);
}

static void show_one_inequality_solution(Out *o, const char *op, int positive,
                                         int strict, double a, double b, double c) {
  const char *empty = "ensemble vide";
  outf(o, "f(x) %s 0 : S = ", op);
  if (a == 0 && b == 0) {
    int ok = positive ? (strict ? c > 0 : c >= 0) : (strict ? c < 0 : c <= 0);
    outf(o, ok ? "R\n" : "%s\n", ok ? "" : empty);
    return;
  }
  if (a == 0) {
    double r = -c / b;
    int left_sign = b > 0 ? -1 : 1;
    int left_ok = positive ? left_sign > 0 : left_sign < 0;
    if (left_ok) outf(o, strict ? "]-∞ ; %s[\n" : "]-∞ ; %s]\n", N(r));
    else outf(o, strict ? "]%s ; +∞[\n" : "[%s ; +∞[\n", N(r));
    return;
  }
  double D = b*b - 4*a*c;
  if (D < 0) {
    int ok = positive ? a > 0 : a < 0;
    outf(o, ok ? "R\n" : "%s\n", ok ? "" : empty);
    return;
  }
  if (D == 0) {
    double r = -b/(2*a);
    int sides_ok = positive ? a > 0 : a < 0;
    if (sides_ok) outf(o, strict ? "]-∞ ; %s[ U ]%s ; +∞[\n" : "R\n", N(r), N(r));
    else if (strict) outf(o, "%s\n", empty);
    else outf(o, "{%s}\n", N(r));
    return;
  }
  double sd = sqrt(D), r1 = (-b-sd)/(2*a), r2 = (-b+sd)/(2*a);
  if (r1 > r2) { double t=r1; r1=r2; r2=t; }
  int outer_ok = positive ? a > 0 : a < 0;
  if (outer_ok) outf(o, strict ? "]-∞ ; %s[ U ]%s ; +∞[\n" : "]-∞ ; %s] U [%s ; +∞[\n", N(r1), N(r2));
  else outf(o, strict ? "]%s ; %s[\n" : "[%s ; %s]\n", N(r1), N(r2));
}

static void show_sign_solutions(Out *o, double a, double b, double c) {
  outf(o, "= Inéquations résolues automatiquement\n");
  outf(o, "Les signes <, ≤, > et ≥ sont étudiés sans te demander de choisir un mode.\n");
  show_one_inequality_solution(o, "<", 0, 1, a, b, c);
  show_one_inequality_solution(o, "≤", 0, 0, a, b, c);
  show_one_inequality_solution(o, ">", 1, 1, a, b, c);
  show_one_inequality_solution(o, "≥", 1, 0, a, b, c);
}

static void linear_sign_table(Out *o, double b, double root) {
  sign_table_linear(o, "P(x)", b, root);
}

static void run_secdeg(const double *v, const char *const *s, Out *o) {
  (void)s;
  double a = v[0], b = v[1], c = v[2];
  /* Le solveur choisit lui-même les étapes : équation, signes et quatre inéquations. */
  NEED(isfinite(a) && isfinite(b) && isfinite(c), "Entre trois nombres a, b, c.");
  outf(o, "= Ta fonction\nf(x) = %s\na = %s (devant x²) ; b = %s (devant x) ; c = %s (seul)\nDf = R : on peut calculer f(x) pour tout réel x.\n", lin3(a,b,c,"x²","x",""), N(a), N(b), N(c));
  if (a == 0) {
    outf(o, "= Dérivée\nf'(x) = %s\n", N(b));
    outf(o, "a = 0 : ce n'est pas un polynôme du second degré.\n");
    {
      if (b == 0) {
        outf(o, c == 0 ? "0 = 0 : tous les réels sont solutions.\nS = R\n" : "Équation impossible : aucune solution.\nS = ensemble vide\n");
        if (c == 0) outf(o, "= Tableau de signes\nx       ]-∞ ; +∞[\nf(x)    0\n");
        else sign_table_no_roots(o, "f(x)", c > 0 ? 1 : -1);
      } else {
        outf(o, "= Équation du premier degré\n bx + c = 0\n bx = -c\n x = -c/b = -(%s)/(%s) = %s\nS = {%s}\n", N(c), N(b), N(-c/b), N(-c/b));
      }
    }
    if (b != 0) {
      linear_sign_table(o, b, -c/b);
      outf(o, "= Variations\n");
      outf(o, b > 0 ? "f'(x)>0 sur R : f est strictement croissante sur R.\n" : "f'(x)<0 sur R : f est strictement décroissante sur R.\n");
    } else {
      outf(o, "= Variations\nf est constante égale à %s sur R.\n", N(c));
    }
    show_sign_solutions(o, a, b, c);
    return;
  }
  double D = b*b - 4*a*c;
  NEED(isfinite(D), "Le discriminant dépasse la capacité numérique.");
  double alpha = -b/(2*a), beta = a*alpha*alpha+b*alpha+c;
  NEED(isfinite(alpha) && isfinite(beta), "Le sommet dépasse la capacité numérique.");
  /* Les réponses d'abord ; le détail de chaque étape suit, dans l'ordre d'une copie. */
  outf(o, "= Les réponses\nΔ = %s : %s\n", N(D), D > 0 ? "deux solutions" : D == 0 ? "une solution (double)" : "aucune solution réelle");
  if (D > 0) {
    double r1 = (-b - sqrt(D)) / (2*a), r2 = (-b + sqrt(D)) / (2*a);
    if (r1 > r2) { double t = r1; r1 = r2; r2 = t; }
    outf(o, "! f(x) = 0 pour x = %s ou x = %s\n", N(r1), N(r2));
    outf(o, "Forme factorisée : f(x) = %s%s%s\n", AP(a), xminus(r1), xminus(r2));
  } else if (D == 0) outf(o, "! f(x) = 0 pour x = %s\n", N(alpha));
  else outf(o, "! Aucune solution réelle (Δ < 0) : S est vide.\n");
  outf(o, "Sommet S(%s ; %s) : %s de f.\n", N(alpha), N(beta), a > 0 ? "minimum" : "maximum");
  outf(o, "f %s sur ]-∞ ; %s], puis %s sur [%s ; +∞[\n", a > 0 ? "décroissante" : "croissante", N(alpha), a > 0 ? "croissante" : "décroissante", N(alpha));
  { /* la rédaction attendue, dans l'ordre d'une copie */
    char x1s[64], x2s[64];
    double sr1 = (-b - sqrt(fabs(D))) / (2 * a), sr2 = (-b + sqrt(fabs(D))) / (2 * a);
    if (sr1 > sr2) { double t = sr1; sr1 = sr2; sr2 = t; }
    fmt(x1s, sizeof x1s, "%s", CP(sr1));
    fmt(x2s, sizeof x2s, "%s", CP(sr2));
    if (D > 0 && is_int(a) && is_int(b) && is_int(c) && fabs(a) <= 1e6 && fabs(b) <= 1e6 && fabs(c) <= 1e6) {
      ll AA = (ll)a, BB = (ll)b, CC = (ll)c, DD = BB * BB - 4 * AA * CC, k, m;
      sq_extract(DD, &k, &m);
      ll den = 2 * AA, num = -BB;
      if (den < 0) { den = -den; num = -num; } /* dénominateur positif : x1 = (num - k√m)/den < x2 = (num + k√m)/den */
      if (m == 1) { fmt(x1s, sizeof x1s, "%s", FR(num - k, den)); fmt(x2s, sizeof x2s, "%s", FR(num + k, den)); }
      else {
        ll g = gcdll(gcdll(num < 0 ? -num : num, k), den); /* on simplifie (num ± k√m)/den */
        if (g > 1) { num /= g; k /= g; den /= g; }
        char rt[32];
        if (k == 1) fmt(rt, sizeof rt, "√%lld", m); else fmt(rt, sizeof rt, "%lld√%lld", k, m);
        if (den == 1) {
          if (num) { fmt(x1s, sizeof x1s, "%lld - %s", num, rt); fmt(x2s, sizeof x2s, "%lld + %s", num, rt); }
          else { fmt(x1s, sizeof x1s, "-%s", rt); fmt(x2s, sizeof x2s, "%s", rt); }
        } else if (num) { fmt(x1s, sizeof x1s, "(%lld - %s)/%lld", num, rt, den); fmt(x2s, sizeof x2s, "(%lld + %s)/%lld", num, rt, den); }
        else { fmt(x1s, sizeof x1s, "-%s/%lld", rt, den); fmt(x2s, sizeof x2s, "%s/%lld", rt, den); }
      }
    }
    outf(o, "= Pour la copie\nf(x) = %s est un trinôme du second degré, avec a = %s, b = %s et c = %s.\n", VS(lin3(a, b, c, "x²", "x", "")), CP(a), CP(b), CP(c));
    outf(o, "Δ = b² - 4ac = %s² - 4 × %s × %s = %s.\n", CPP(b), CPP(a), CPP(c), CP(D));
    if (D > 0) {
      outf(o, "Δ > 0, donc l'équation f(x) = 0 admet deux solutions réelles, (-b - √Δ) / (2a) et (-b + √Δ) / (2a).\nRangées dans l'ordre croissant : x1 = %s et x2 = %s.\n", x1s, x2s);
      outf(o, "Donc S = { %s ; %s } et f(x) = %s(x - x1)(x - x2).\n", x1s, x2s, a == 1 ? "" : a == -1 ? "-" : CP(a));
      outf(o, "Comme a %s 0, f(x) est du signe de a à l'extérieur des racines : f(x) %s 0 pour x ≤ %s ou x ≥ %s, et f(x) %s 0 entre les racines.\n",
           a > 0 ? ">" : "<", a > 0 ? "≥" : "≤", x1s, x2s, a > 0 ? "≤" : "≥");
    } else if (D == 0) {
      outf(o, "Δ = 0, donc l'équation f(x) = 0 admet une unique solution : x0 = -b / (2a) = %s.\nDonc S = { %s } et f(x) = %s(x - x0)².\n", CP(alpha), CP(alpha), a == 1 ? "" : a == -1 ? "-" : CP(a));
      outf(o, "f(x) est du signe de a pour tout x, et s'annule seulement en %s.\n", CP(alpha));
    } else {
      outf(o, "Δ < 0, donc l'équation f(x) = 0 n'a pas de solution réelle : S est vide.\nf(x) garde le signe de a, donc f(x) %s 0 pour tout réel x.\n", a > 0 ? ">" : "<");
    }
    outf(o, "Le sommet a pour abscisse α = -b / (2a) = %s et f(α) = %s.\n", CP(alpha), CP(beta));
    outf(o, "Comme a %s 0, f est %s sur ]-∞ ; %s] et %s sur [%s ; +∞[ : elle admet un %s égal à %s, atteint en x = %s.\n",
         a > 0 ? ">" : "<", a > 0 ? "décroissante" : "croissante", CP(alpha), a > 0 ? "croissante" : "décroissante", CP(alpha), a > 0 ? "minimum" : "maximum", CP(beta), CP(alpha));
  }
  outf(o, "Le détail de chaque étape suit.\n");
  outf(o, "= Discriminant\nLe discriminant permet de connaître le nombre de racines réelles.\nFormule : Δ = b² - 4ac\nRemplacement : Δ = (%s)² - 4 × (%s) × (%s)\nCalcul : Δ = %s\n", N(b), N(a), N(c), N(D));
  if (D > 0) {
    double sd = sqrt(D), xm = (-b-sd)/(2*a), xp = (-b+sd)/(2*a);
    double r1=xm, r2=xp; if (r1>r2) { double t=r1; r1=r2; r2=t; }
    outf(o, "Δ > 0 : deux racines réelles distinctes. On calcule les deux solutions de f(x)=0 avec les formules (-b-√Δ)/(2a) et (-b+√Δ)/(2a).\n");
    outf(o, "x1 = (-b - √Δ)/(2a)\n   = (%s - √%s)/(%s)\n   = (%s - %s)/(%s)\n   = %s\n", N(-b), N(D), N(2*a), N(-b), N(sd), N(2*a), N(xm));
    outf(o, "x2 = (-b + √Δ)/(2a)\n   = (%s + √%s)/(%s)\n   = (%s + %s)/(%s)\n   = %s\n", N(-b), N(D), N(2*a), N(-b), N(sd), N(2*a), N(xp));
    outf(o, "= Factorisation\nf(x) = a(x - x1)(x - x2)\n");
    outf(o, "f(x) = %s%s%s\n", AP(a), xminus(xm), xminus(xp));
    if (is_int(a) && is_int(b) && is_int(c) && fabs(a)<=1e6 && fabs(b)<=1e6 && fabs(c)<=1e6) {
      ll AA=(ll)a, BB=(ll)b, CC=(ll)c, DD=BB*BB-4*AA*CC, k,m;
      sq_extract(DD,&k,&m);
      if (m==1) outf(o, "Racines exactes : x = %s ou x = %s\n", FR(-BB-k,2*AA), FR(-BB+k,2*AA));
      else outf(o, "Forme exacte des racines : x = %s\n", sqrt_expr(-BB,k,m,2*AA,0));
    }
    outf(o, "Vérification : en développant, on retrouve %s.\n", lin3(a,b,c,"x²","x",""));
    outf(o, "= Signe\nComme a %s 0, f(x) est %s à l'extérieur des racines et %s entre elles.\n", a>0?">":"<", a>0?"positif":"négatif", a>0?"négatif":"positif");
  } else if (D == 0) {
    outf(o, "Δ = 0 : une racine réelle double. Les deux solutions se confondent : x0 = -b/(2a).\nx0 = -b/(2a) = %s\n   = -(%s)/(2 × %s)\n   = %s\n", N(alpha), N(b), N(a), N(alpha));
    outf(o, "= Factorisation\nf(x) = a(x - x0)² = %s%s²\n", AP(a), xminus(alpha));
    outf(o, "f(x) = %s%s²\n", AP(a), xminus(alpha));
  } else {
    outf(o, "Δ < 0 : aucune racine réelle. La parabole ne coupe pas l'axe des abscisses : f(x)=0 n'a donc pas de solution réelle.\n");
    outf(o, "S = ensemble vide dans R.\n");
    if (is_int(a) && is_int(b) && is_int(c) && fabs(a)<=1e6 && fabs(b)<=1e6 && fabs(c)<=1e6) {
      ll AA=(ll)a, BB=(ll)b, CC=(ll)c, DD=BB*BB-4*AA*CC, k,m;
      sq_extract(-DD,&k,&m);
      outf(o, "Racines complexes (hors programme de Première) : z = %s\n", sqrt_expr(-BB,k,m,2*AA,1));
    }
  }
  outf(o, "= Forme canonique\nLa forme canonique est f(x)=a(x-α)²+β. Elle permet de lire directement le sommet et l'extremum de la parabole.\nα = -b/(2a) = -(%s)/(2 × %s) = %s\n", N(b), N(a), N(alpha));
  outf(o, "β = f(α) = aα² + bα + c\n  = (%s)×(%s)² + (%s)×(%s) + (%s)\n  = %s\n", N(a), N(alpha), N(b), N(alpha), N(c), N(beta));
  outf(o, "f(x) = a(x - α)² + β\n     = %s%s²", AP(a), xminus(alpha));
  if (beta < 0) outf(o, " - %s\n", N(fabs(beta)));
  else if (beta > 0) outf(o, " + %s\n", N(beta));
  else outf(o, "\n");
  outf(o, "Sommet S(%s ; %s) : %s de f.\n", N(alpha), N(beta), a>0?"minimum":"maximum");
  outf(o, "= Variations\nOn dérive : f'(x) = 2ax + b = %s. f' s'annule en x = α = %s et change de signe.\n", lin3(2*a,b,0,"x","",""), N(alpha));
  if (a > 0)
    outf(o, "f décroît sur ]-∞ ; %s], atteint son minimum %s, puis croît sur [%s ; +∞[.\n", N(alpha), N(beta), N(alpha));
  else
    outf(o, "f croît sur ]-∞ ; %s], atteint son maximum %s, puis décroît sur [%s ; +∞[.\n", N(alpha), N(beta), N(alpha));

  if (D > 0) { double rr1=(-b-sqrt(D))/(2*a), rr2=(-b+sqrt(D))/(2*a); if(rr1>rr2){double t=rr1;rr1=rr2;rr2=t;} quadratic_sign_table(o,a,rr1,rr2); }
  else if (D == 0) sign_table_double_root(o, "f(x)", a, alpha);
  else sign_table_no_roots(o, "f(x)", a > 0 ? 1 : -1);
  outf(o, "Comment le lire : placer les racines dans l'ordre croissant. À l'extérieur de deux racines distinctes, le signe est celui de a ; entre elles, il est opposé. Avec une racine double, le signe ne change pas. Sans racine réelle, le trinôme garde partout le signe de a.\n");
  if (D >= 0) outf(o, "= Somme et produit des racines\nx1 + x2 = -b/a = %s\nx1 × x2 = c/a = %s\n", N(-b/a), N(c/a));
  {
    outf(o, "= Ensemble solution de l'équation\n");
    if (D > 0) { double r1=(-b-sqrt(D))/(2*a), r2=(-b+sqrt(D))/(2*a); if (r1 > r2) { double t = r1; r1 = r2; r2 = t; }
      int exact = is_int(sqrt(D)) && is_int(a) && is_int(b);
      outf(o, exact ? "S = {%s ; %s}\n" : "S = {%s ; %s} (valeurs approchées ; formes exactes plus haut)\n", N(r1), N(r2)); }
    else if (D == 0) outf(o, "S = {%s}\n", N(alpha));
    else outf(o, "S = ensemble vide\n");
  }
  show_sign_solutions(o, a, b, c);
}

static void run_sys2(const double *v, const char *const *s, Out *o) {
  (void)s;
  for (int i = 0; i < 6; i++) NEED(isfinite(v[i]), "Entre les six coefficients.");
  double a = v[0], b = v[1], c = v[2], d = v[3], e = v[4], f = v[5];
  outf(o, "= Système\n%s = %s\n", lin3(a, b, 0, "x", "y", NULL), N(c));
  outf(o, "%s = %s\n", lin3(d, e, 0, "x", "y", NULL), N(f));
  double det = a * e - b * d;
  outf(o, "= Déterminant\ndet = a×e - b×d = %s\n", N(det));
  if (det != 0) {
    double x = (c * e - b * f) / det, y = (a * f - c * d) / det;
    outf(o, "det ≠ 0 : une solution unique (formules de Cramer)\n");
    outf(o, "x = (c×e - b×f)/det = (%s)/(%s) = %s\n", N(c * e - b * f), N(det), N(x));
    outf(o, "y = (a×f - c×d)/det = (%s)/(%s) = %s\n", N(a * f - c * d), N(det), N(y));
    outf(o, "= Vérification\nOn remplace x par %s et y par %s :\n", N(x), N(y));
    outf(o, "%s × %s + %s × %s = %s  (on attendait %s)\n", NP(a), NP(x), NP(b), NP(y), N(a * x + b * y), N(c));
    outf(o, "%s × %s + %s × %s = %s  (on attendait %s)\n", NP(d), NP(x), NP(e), NP(y), N(d * x + e * y), N(f));
    outf(o, "En clair : les deux droites se coupent au point (%s ; %s).\n", N(x), N(y));
    COPIE_BEGIN
    outf(W, "On note (L1) : %s = %s et (L2) : %s = %s.\n", VS(lin3(a, b, 0, "x", "y", NULL)), CP(c), VS(lin3(d, e, 0, "x", "y", NULL)), CP(f));
    outf(W, "a × e - b × d = %s × %s - %s × %s = %s ≠ 0, donc le système admet une unique solution.\n", CPP(a), CPP(e), CPP(b), CPP(d), CP(det));
    if (a != 0) {
      outf(W, "On calcule a × (L2) - d × (L1) pour éliminer x : (%s) y = %s, donc y = %s.\n", CP(det), CP(a * f - c * d), CP(y));
      outf(W, "On remplace dans (L1) : %s × x + %s × %s = %s, donc x = %s.\n", CPP(a), CPP(b), CPP(y), CP(c), CP(x));
    } else {
      outf(W, "(L1) donne directement %s y = %s, donc y = %s.\n", CP(b), CP(c), CP(y));
      outf(W, "On remplace dans (L2) : %s × x + %s × %s = %s, donc x = %s.\n", CPP(d), CPP(e), CPP(y), CP(f), CP(x));
    }
    outf(W, "Vérification : (L1) donne %s et (L2) donne %s.\nLe système a pour unique solution le couple (%s ; %s).\n", CP(a * x + b * y), CP(d * x + e * y), CP(x), CP(y));
    COPIE_END
    answers(o, "! x = %s ; y = %s\nS = {(%s ; %s)} : les deux équations sont vraies en même temps.\n", N(x), N(y), N(x), N(y));
  } else if (c * e - b * f == 0 && a * f - c * d == 0) {
    outf(o, "det = 0 et équations proportionnelles :\ninfinité de solutions (même droite).\n");
    COPIE_BEGIN
    outf(W, "a × e - b × d = 0 et les deux équations sont proportionnelles : elles décrivent la même droite.\nLe système admet donc une infinité de solutions (tous les points de cette droite).\n");
    COPIE_END
    answers(o, "! Une infinité de solutions : les deux équations décrivent la même droite.\n");
  } else {
    outf(o, "det = 0 : droites parallèles distinctes,\naucune solution.\n");
    COPIE_BEGIN
    outf(W, "a × e - b × d = 0 : les vecteurs directeurs des deux droites sont colinéaires, donc les droites sont parallèles.\nLes équations ne sont pas proportionnelles : les droites sont distinctes. Le système n'a donc aucune solution.\n");
    COPIE_END
    answers(o, "! Aucune solution : les deux droites sont parallèles et distinctes.\n");
  }
}

static void run_droite(const double *v, const char *const *s, Out *o) {
  (void)s;
  for (int i = 0; i < 4; i++) NEED(isfinite(v[i]), "Entre les coordonnées de A et B.");
  double xa = v[0], ya = v[1], xb = v[2], yb = v[3];
  NEED(!(xa == xb && ya == yb), "A et B sont confondus.");
  outf(o, "= Points\nA(%s ; %s)  B(%s ; %s)\n", N(xa), N(ya), N(xb), N(yb));
  outf(o, "Milieu I(%s ; %s)\n", N((xa + xb) / 2), N((ya + yb) / 2));
  double dx = xb - xa, dy = yb - ya;
  {
    double d2 = dx * dx + dy * dy;
    outf(o, "AB = √((xB-xA)² + (yB-yA)²) = √%s", N(d2));
    if (is_int(d2) && !is_int(sqrt(d2))) outf(o, " = %s", root_str(d2));
    outf(o, is_int(sqrt(d2)) ? " = %s\n" : " ≈ %s\n", N(is_int(sqrt(d2)) ? sqrt(d2) : round(sqrt(d2) * 1000) / 1000));
  }
  outf(o, "Vecteur AB(%s ; %s)\n", N(dx), N(dy));
  if (dx == 0) {
    outf(o, "= Droite (AB)\nDroite verticale : x = %s\n", N(xa));
    COPIE_BEGIN
    outf(W, "xA = xB = %s, donc la droite (AB) est parallèle à l'axe des ordonnées : elle a pour équation x = %s.\n", CP(xa), CP(xa));
    outf(W, "I milieu de [AB] : I((xA + xB)/2 ; (yA + yB)/2) = I(%s ; %s).\n", CP((xa + xb) / 2), CP((ya + yb) / 2));
    outf(W, "AB = √((xB - xA)² + (yB - yA)²) = √%s = %s.\n", CP(dx * dx + dy * dy), VS(root_str(dx * dx + dy * dy)));
    COPIE_END
    answers(o, "! (AB) : x = %s (droite verticale)\nMilieu I(%s ; %s) ; AB = %s\n", N(xa), N((xa + xb) / 2), N((ya + yb) / 2), root_str(dx * dx + dy * dy));
  } else {
    double m = dy / dx, p = ya - m * xa;
    outf(o, "= Droite (AB)\nm = (yB - yA)/(xB - xA) = %s/%s = %s\np = yA - m×xA = %s\n", N(dy), N(dx), N(m), N(p));
    outf(o, "y = %s\n", lin3(m, p, 0, "x", "", NULL));
    outf(o, "Vérification avec B : %s × %s + %s = %s = yB.\n", NP(m), NP(xb), NP(p), N(m * xb + p));
    outf(o, "En clair : %s\n", m > 0 ? "m > 0, la droite monte." : m < 0 ? "m < 0, la droite descend." : "m = 0, la droite est horizontale.");
    COPIE_BEGIN
    outf(W, "xA ≠ xB, donc (AB) a une équation réduite de la forme y = mx + p.\n");
    outf(W, "m = (yB - yA) / (xB - xA) = %s / %s = %s.\n", CP(dy), CPP(dx), CP(m));
    outf(W, "A appartient à (AB), donc yA = m × xA + p, soit %s = %s × %s + p, d'où p = %s.\n", CP(ya), CPP(m), CPP(xa), CP(p));
    outf(W, "Donc (AB) : y = %s.\n", VS(lin3(m, p, 0, "x", "", NULL)));
    outf(W, "I milieu de [AB] : I((xA + xB)/2 ; (yA + yB)/2) = I(%s ; %s).\n", CP((xa + xb) / 2), CP((ya + yb) / 2));
    outf(W, "AB = √((xB - xA)² + (yB - yA)²) = √%s = %s.\n", CP(dx * dx + dy * dy), VS(root_str(dx * dx + dy * dy)));
    COPIE_END
    answers(o, "! (AB) : y = %s\nMilieu I(%s ; %s) ; AB = %s%s%s\n", lin3(m, p, 0, "x", "", NULL), N((xa + xb) / 2), N((ya + yb) / 2),
            root_str(dx * dx + dy * dy), is_int(sqrt(dx * dx + dy * dy)) ? "" : " ≈ ", is_int(sqrt(dx * dx + dy * dy)) ? "" : G(sqrt(dx * dx + dy * dy)));
  }
  /* -dy x + dx y + c = 0 */
  {
    double A = -dy, B = dx, Cc = dy * xa - dx * ya;
    if (is_int(A) && is_int(B) && is_int(Cc)) { /* on divise par le PGCD et on rend le 1er coefficient positif */
      ll g = gcdll(gcdll((ll)A, (ll)B), (ll)Cc);
      if (g > 1) { A /= g; B /= g; Cc /= g; }
    }
    if (A < 0 || (A == 0 && B < 0)) { A = -A; B = -B; Cc = -Cc; }
    outf(o, "Cartésienne : %s = 0\n", lin3(A, B, Cc, "x", "y", ""));
  }
}

/* Recherche du premier rang tel que u(n) dépasse strictement un seuil. */
static int threshold_matches(double u, double t, const char *op) { /* (eps : 1 + 0,4 × 20 vaut 8,999... en machine) */
  double eps = 1e-9 * fmax(1.0, fabs(t));
  if (!strcmp(op, ">")) return u > t + eps;
  if (!strcmp(op, ">=") || !strcmp(op, "≥")) return u >= t - eps;
  if (!strcmp(op, "<")) return u < t - eps;
  if (!strcmp(op, "<=") || !strcmp(op, "≤")) return u <= t + eps;
  if (!strcmp(op, "=") || !strcmp(op, "==")) return fabs(u-t) <= 1e-9*fmax(1.0,fabs(t));
  return 0;
}

/* le premier rang, sans rien écrire (pour « Les réponses ») ; -1 si aucun */
static int threshold_rank(double threshold, const char *op_raw, double u0, int start_n, int kind, double p, double q, int max_steps) {
  const char *op = op_raw && op_raw[0] ? op_raw : ">";
  double u = u0;
  if (!isfinite(threshold)) return -1;
  for (int step = 0; step <= max_steps; step++) {
    if (step) u = kind == 0 ? u0 + step * p : kind == 1 ? u * p : p * u + q;
    if (!isfinite(u)) return -1;
    if (threshold_matches(u, threshold, op)) return start_n + step;
  }
  return -1;
}
static int show_threshold(Out *o, const char *raw, double threshold,
                           const char *op_raw, double u0, int start_n,
                           int kind, double p, double q, int max_steps) {
  if (!raw || !raw[0]) {
    outf(o, "= Recherche d'un seuil\nAucun seuil saisi. Remplis le champ seuil pour lancer la recherche.\n");
    return -2;
  }
  if (!isfinite(threshold)) { outf(o, "! Seuil invalide.\n"); return -3; }
  const char *op = op_raw && op_raw[0] ? op_raw : ">";
  if (!(!strcmp(op, ">") || !strcmp(op, ">=") || !strcmp(op, "≥") ||
       !strcmp(op, "<") || !strcmp(op, "<=") || !strcmp(op, "≤") ||
       !strcmp(op, "=") || !strcmp(op, "=="))) { outf(o, "! Comparateur attendu : >, >=, <, <= ou =.\n"); return -3; }
  outf(o, "= Recherche d'un seuil\nOn cherche le premier entier n ≥ %d tel que u(n) %s %s.\n", start_n, op, N(threshold));
  outf(o, "Méthode : partir de u(%d), calculer les termes dans l'ordre et tester la condition à chaque rang.\n", start_n);
  double u=u0, previous=u0; int found=0, found_n=-1, previous_matches=0;
  if (threshold_matches(u, threshold, op)) { found=1; found_n=start_n; }
  for (int step=1; !found && step<=max_steps; step++) {
    int n = start_n + step;
    previous=u;
    previous_matches=threshold_matches(previous, threshold, op);
    if (kind==0) u=u0+step*p;
    else if (kind==1) u=u*p;
    else u=p*u+q;
    if (!isfinite(u)) break;
    if (threshold_matches(u, threshold, op)) { found=1; found_n=n; }
  }
  if (found) {
    outf(o, "! Premier rang : n = %d\n", found_n);
    if (found_n==start_n) outf(o, "u(%d) = %s vérifie déjà la condition.\nPremier rang : n = %d.\n", start_n, N(u0), start_n);
    else outf(o, "= Vérification autour du seuil\nAu rang précédent : u(%d) = %s (%s la condition).\nPremier terme qui vérifie : u(%d) = %s.\nConclusion : le premier rang recherché est n = %d.\n",
              found_n-1, N(previous), previous_matches ? "vérifie" : "ne vérifie pas", found_n, N(u), found_n);
    return found_n;
  }
  outf(o, "! Aucun rang trouvé entre n = %d et n = %d.\n", start_n, start_n + max_steps);
  if (kind == 2 && fabs(p) < 1 && p != 1) outf(o, "Pourquoi : les termes se rapprochent de L = b/(1-a) = %s sans jamais le franchir. Si le seuil est au-delà de L, il n'est jamais atteint.\n", N(q / (1 - p)));
  else if (kind == 1 && fabs(p) < 1) outf(o, "Pourquoi : |q| < 1, les termes se rapprochent de 0. Un seuil au-delà n'est jamais atteint.\n");
  else if (kind == 0 && p == 0) outf(o, "Pourquoi : la raison est 0, les termes ne bougent pas.\n");
  return -1;
}




/* Solveur unifié : u(n+1)=a*u(n)+c2*n²+c1*n+d.
   Les suites arithmétiques et géométriques sont des cas particuliers. */
/* Second membre de u(k+1) = a×u(k) + c2×k² + c1×k + d, sans les termes nuls ; k = NULL : écriture littérale,
   sinon on remplace u(k) et k par leurs valeurs (uval, kval). */
static const char *rec_expr(double a, double c2, double c1, double d, const char *u, const char *k) {
  char *b = tmpbuf();
  size_t n = 0;
  double c[4] = {a, c2, c1, d};
  char term[3][24];
  fmt(term[0], 24, "%s", u);
  fmt(term[1], 24, "%s²", k);
  fmt(term[2], 24, "%s", k);
  b[0] = 0;
  for (int i = 0; i < 4; i++) {
    if (c[i] == 0) continue;
    double m = fabs(c[i]);
    const char *sg = n ? (c[i] < 0 ? " - " : " + ") : (c[i] < 0 ? "-" : "");
    if (i == 3) n += fmt(b + n, 64 - n, "%s%s", sg, N(m));
    else if (m == 1) n += fmt(b + n, 64 - n, "%s%s", sg, term[i]);
    else n += fmt(b + n, 64 - n, "%s%s×%s", sg, N(m), term[i]);
  }
  if (!n) fmt(b, 64, "0");
  return b;
}
static void run_suite(const double *v, const char *const *s, Out *o) {
  (void)s;
  double u0=v[0], a=v[1], c2=v[2], c1=v[3], d0=v[4], n=v[5];
  NEED(isfinite(u0)&&isfinite(a)&&isfinite(c2)&&isfinite(c1)&&isfinite(d0), "Renseigne u0, a, c2, c1 et d.");
  NEED(is_int(n)&&n>=0&&n<=500, "Le rang n doit être un entier entre 0 et 500.");
  outf(o,"= Comprendre la définition\nOn part de u(0) = %s. À chaque rang k, on calcule le terme suivant avec :\nu(k+1) = %s\n",N(u0),rec_expr(a,c2,c1,d0,"u(k)","k"));
  if (a==1 && c2==0 && c1==0) outf(o,"Cas particulier : suite arithmétique de raison r = %s, car on ajoute toujours le même nombre.\n",N(d0));
  else if (a!=0 && c2==0 && c1==0 && d0==0) outf(o,"Cas particulier : suite géométrique de raison q = %s, car on multiplie toujours par le même nombre.\n",N(a));
  else outf(o,"Il n'est pas nécessaire de classer la suite : on applique directement sa relation de récurrence.\n");
  outf(o,"= Calcul des termes, étape par étape\nu(0) = %s\n",N(u0));
  double u=u0, prev=u0, first_diff=0, last_diff=0; int increasing=1,decreasing=1, constant=1;
  for(int k=0;k<(int)n;k++) {
    double add=c2*k*k+c1*k+d0, next=a*u+add, diff=next-u;
    if(!isfinite(next)) { outf(o,"Calcul arrêté au rang %d : dépassement numérique.\n",k+1); return; }
    if(k<12 || k==(int)n-1) { char kk[12]; fmt(kk, sizeof kk, "%d", k); outf(o,"u(%d) = %s = %s\n",k+1,rec_expr(a,c2,c1,d0,NP(u),kk),N(next)); }
    else if(k==12) outf(o,"...\n");
    if(k==0) first_diff=diff;
    last_diff=diff;
    if(diff < -1e-10) increasing=0;
    if(diff > 1e-10) decreasing=0;
    if(fabs(diff)>1e-10) constant=0;
    prev=u; u=next;
  }
  outf(o,"= Résultat\nAprès %d étape%s, u(%s) = %s.\n",(int)n,n>1?"s":"",N(n),N(u));
  if(n>0) {
    outf(o,"= Comparaison des termes consécutifs\nOn calcule chaque différence u(k+1)-u(k). Si elle est positive, on monte ; si elle est négative, on descend ; si elle vaut zéro, les deux termes sont égaux.\n");
    double t=u0;
    for(int k=0;k<(int)n && k<20;k++){ double tnext=a*t+c2*k*k+c1*k+d0; double delta=tnext-t; outf(o,"k=%d : u(%d)-u(%d) = %s  →  %s\n",k,k+1,k,N(delta),delta>1e-10?"positif : ça augmente":delta< -1e-10?"négatif : ça diminue":"nul : les termes sont égaux"); t=tnext; }
  }
  if(n>0) {
    outf(o,"= Sens de variation sur les rangs calculés\n");
    if(constant) outf(o,"Toutes les différences calculées sont nulles : les termes calculés sont égaux.\n");
    else if(increasing) outf(o,"Toutes les différences calculées sont positives ou nulles : la suite est croissante sur les rangs examinés.\n");
    else if(decreasing) outf(o,"Toutes les différences calculées sont négatives ou nulles : la suite est décroissante sur les rangs examinés.\n");
    else outf(o,"Les différences changent de signe sur les rangs examinés : la suite change de sens de variation. Elle n'est pas monotone sur cet intervalle.\n");
    outf(o,"Première différence calculée : u(1)-u(0) = %s. Dernière : u(%d)-u(%d) = %s.\n",N(first_diff),(int)n,(int)n-1,N(last_diff));
    outf(o,"Attention : cette conclusion porte sur les rangs calculés. Pour démontrer le sens de variation sur tout N, il faut étudier algébriquement le signe de u(k+1)-u(k).\n");
  }
  if(a!=1 && c2==0 && c1==0) {
    double L=d0/(1-a), C=u0-L;
    outf(o,"= Formule explicite (cas affine)\nOn cherche d'abord la valeur fixe L : L = aL + d, donc L = d/(1-a) = %s.\nEn posant v(n)=u(n)-L, on obtient v(n+1)=a×v(n). La suite v est géométrique, donc v(n)=(u(0)-L)×a^n.\n",N(L));
    {
      char ex[64];
      if (C == 0) fmt(ex, sizeof ex, "%s", N(L));
      else if (L == 0) fmt(ex, sizeof ex, "%s%s×%s^n", C < 0 ? "-" : "", N(fabs(C)), PW(a));
      else fmt(ex, sizeof ex, "%s %s %s×%s^n", N(L), C < 0 ? "-" : "+", N(fabs(C)), PW(a));
      outf(o,"Ainsi u(n) = L + (u(0)-L)×a^n = %s.\n", ex);
    }
    if(fabs(a)<1) outf(o,"Comme |%s|<1, %s^n tend vers 0 ; donc u(n) tend vers L = %s.\n",N(a),N(a),N(L));
  }
  if(a==1 && c2==0 && c1==0) outf(o,"= Formule explicite\nComme on ajoute d à chaque étape, u(n)=u(0)+n×d = %s+n×(%s).\n",N(u0),N(d0));
  int glob = 0, grk = 0, gstrict = 1; /* a = 1 : sens sur tout N (glob 1 croissante, -1 décroissante), à partir du rang grk */
  if (a == 1 && (c2 != 0 || c1 != 0)) {
    glob = (c2 != 0 ? c2 : c1) > 0 ? 1 : -1;
    for (int k = 0; k <= 100000; k++) { double t = c2 * k * k + c1 * k + d0; if (t * glob < -1e-12) grk = k + 1; }
    for (int k = grk; k <= grk + 100000; k++) if (fabs(c2 * k * k + c1 * k + d0) < 1e-12) gstrict = 0;
  }
  if(a==1 && (c2!=0 || c1!=0)) {
    outf(o,"= Étude algébrique du sens de variation\nIci a=1, donc u(n+1)-u(n) = c2×n²+c1×n+d.\n");
    if(c2!=0) {
      double disc=c1*c1-4*c2*d0;
      if(disc>=0) {
        double r1=(-c1-sqrt(disc))/(2*c2), r2=(-c1+sqrt(disc))/(2*c2);
        if(r1>r2){double z=r1;r1=r2;r2=z;}
        if(fabs(r1-round(r1))<1e-9 && fabs(r2-round(r2))<1e-9 && r1>=0 && r2<=100000) {
          int x1=(int)round(r1), x2=(int)round(r2);
          outf(o,"On factorise : u(n+1)-u(n) = (%s)×(n-%d)×(n-%d).\n",N(c2),x1,x2);
          outf(o,"Les zéros sont n=%d et n=%d. Comme le coefficient de n² est %s, la différence est %s entre les deux racines et %s à l'extérieur.\n",x1,x2,c2<0?"négatif":"positif",c2<0?"positive":"négative",c2<0?"négative":"positive");
          if(c2<0) outf(o,"Pour n entier naturel : négatif avant %d ; nul en %d ; positif entre %d et %d ; nul en %d ; négatif après %d.\n",x1,x1,x1+1,x2-1,x2,x2);
          else outf(o,"Pour n entier naturel : positif avant %d ; nul en %d ; négatif entre %d et %d ; nul en %d ; positif après %d.\n",x1,x1,x1+1,x2-1,x2,x2);
        } else outf(o,"Le trinôme a pour racines approximatives %s et %s ; son signe se lit avec le signe du coefficient de n².\n",N(r1),N(r2));
      } else outf(o,"Le discriminant est négatif et le trinôme garde le signe de son coefficient de n².\n");
    } else outf(o,"C'est une expression affine : étudier le signe de c1×n+d.\n");
    if (grk == 0) outf(o, "Conclusion : u(n+1)-u(n) %s 0 pour tout n, la suite est %s%s.\n", glob > 0 ? (gstrict ? ">" : "≥") : (gstrict ? "<" : "≤"), gstrict ? "strictement " : "", glob > 0 ? "croissante" : "décroissante");
    else outf(o, "Conclusion : la suite n'est ni croissante ni décroissante sur N (u(n+1)-u(n) change de signe), mais pour n ≥ %d, u(n+1)-u(n) %s 0 : elle est %s à partir du rang %d.\n", grk, glob > 0 ? "≥" : "≤", glob > 0 ? "croissante" : "décroissante", grk);
    outf(o, "Astuce : si l'énoncé a défini avant f(x) = %s, alors u(n+1)-u(n) = f(n) : réutilise directement le signe de f.\n", lin3(c2, c1, d0, "x²", "x", ""));
  }
  if(a>0 && a<1 && c2==0 && c1==0) {
    double L=d0/(1-a);
    if(u0<L) outf(o,"Pour les variations sur tout N : u(n+1)-u(n)=(a-1)×(u(n)-L). Comme 0<a<1, a-1<0. Comme u(n)-L garde le signe de u(0)-L (car u(n)-L=(u(0)-L)×a^n), chaque terme reste sous L ; la différence est donc positive : la suite est strictement croissante.\n");
    else if(u0>L) outf(o,"Pour les variations sur tout N : u(n+1)-u(n)=(a-1)×(u(n)-L). Comme 0<a<1, a-1<0. Comme u(n)-L garde le signe de u(0)-L (car u(n)-L=(u(0)-L)×a^n), chaque terme reste au-dessus de L ; la différence est donc négative : la suite est strictement décroissante.\n");
    else outf(o,"u(0)=L : la suite est constante égale à L.\n");
  }
  (void)prev;
  {
    char var[80] = "", lim[64] = "";
    if (n > 0) fmt(var, sizeof var, "%s", constant ? "Les termes calculés sont égaux." : increasing ? "Croissante sur les rangs calculés." : decreasing ? "Décroissante sur les rangs calculés." : "Ni croissante ni décroissante sur ces rangs.");
    if (glob) {
      if (grk == 0) fmt(var, sizeof var, "%s%s sur N (démontré plus bas).", gstrict ? "Strictement " : "", glob > 0 ? (gstrict ? "croissante" : "Croissante") : (gstrict ? "décroissante" : "Décroissante"));
      else fmt(var, sizeof var, "Pas monotone : %s à partir du rang %d.", glob > 0 ? "croissante" : "décroissante", grk);
    }
    if (a > 0 && a < 1 && c2 == 0 && c1 == 0 && u0 != d0 / (1 - a)) fmt(var, sizeof var, "Strictement %s (démontré plus bas).", u0 < d0 / (1 - a) ? "croissante" : "décroissante");
    if (a != 1 && c2 == 0 && c1 == 0 && fabs(a) < 1) fmt(lim, sizeof lim, "\nLimite : u(n) tend vers %s.", N(d0 / (1 - a)));
    COPIE_BEGIN
    if (a == 1 && c2 == 0 && c1 == 0) {
      outf(W, "Pour tout entier n, u(n+1) - u(n) = %s : la suite est arithmétique de raison r = %s.\n", CP(d0), CP(d0));
      outf(W, "Donc u(n) = u(0) + n × r = %s + %s n, et u(%s) = %s.\n", CP(u0), CPP(d0), CP(n), CP(u));
      outf(W, d0 > 0 ? "r > 0, donc la suite est strictement croissante.\n" : d0 < 0 ? "r < 0, donc la suite est strictement décroissante.\n" : "r = 0 : la suite est constante.\n");
    } else if (c2 == 0 && c1 == 0 && d0 == 0) {
      outf(W, "Pour tout entier n, u(n+1) = %s × u(n) : la suite est géométrique de raison q = %s.\n", CP(a), CP(a));
      outf(W, "Donc u(n) = u(0) × q^n = %s × %s^n, et u(%s) = %s.\n", CP(u0), VIRG(PW(a)), CP(n), CP(u));
    } else if (a != 1 && c2 == 0 && c1 == 0) {
      double L = d0 / (1 - a);
      outf(W, "On pose v(n) = u(n) - %s. Pour tout n :\nv(n+1) = u(n+1) - %s = %s u(n) + %s - %s", CP(L), CP(L), CP(a), CP(d0), CP(L));
      outf(W, " = %s (u(n) - %s) = %s v(n).\n", CP(a), CP(L), CP(a));
      outf(W, "Donc (v(n)) est géométrique de raison %s et de premier terme v(0) = %s - %s = %s.\n", CP(a), CP(u0), CP(L), CP(u0 - L));
      outf(W, "Ainsi v(n) = %s × %s^n ", CP(u0 - L), VIRG(PW(a)));
      outf(W, "et u(n) = v(n) + %s = %s + %s × %s^n.\n", CP(L), CP(L), CPP(u0 - L), VIRG(PW(a)));
      if (a > 0 && a < 1 && u0 != L) {
        outf(W, "u(n+1) - u(n) = %s × %s^n × (%s - 1) = %s × %s^n", CPP(u0 - L), VIRG(PW(a)), CP(a), CPP((u0 - L) * (a - 1)), VIRG(PW(a)));
        outf(W, " %s 0, donc la suite est strictement %s.\n", (u0 - L) * (a - 1) > 0 ? ">" : "<", (u0 - L) * (a - 1) > 0 ? "croissante" : "décroissante");
        outf(W, "Comme 0 < %s < 1, %s^n tend vers 0 : u(n) tend vers %s.\n", CP(a), VIRG(PW(a)), CP(L));
      }
      outf(W, "Enfin u(%s) = %s.\n", CP(n), CP(u));
    } else {
      outf(W, "On calcule les termes de proche en proche avec u(k+1) = %s : on obtient u(%s) = %s.\n", VS(rec_expr(a, c2, c1, d0, "u(k)", "k")), CP(n), CP(u));
      if (a == 1) outf(W, "Ici u(n+1) - u(n) = %s : son signe donne le sens de variation (voir l'étude plus bas).\n", VS(lin3(c2, c1, d0, "n²", "n", "")));
      if (glob && grk == 0) outf(W, "Ce signe est %s pour tout n : la suite est %s%s.\n", glob > 0 ? "positif" : "négatif", gstrict ? "strictement " : "", glob > 0 ? "croissante" : "décroissante");
      else if (glob) outf(W, "Ce signe change : la suite n'est pas monotone sur N ; pour n ≥ %d, u(n+1) - u(n) %s 0, elle est %s à partir du rang %d.\n", grk, glob > 0 ? "≥" : "≤", glob > 0 ? "croissante" : "décroissante", grk);
    }
    COPIE_END
    { /* la somme u(0) + ... + u(n), quand la suite est arithmétique ou géométrique */
      char sum[96] = "";
      if (c2 == 0 && c1 == 0 && a == 1) fmt(sum, sizeof sum, "\nS = u(0) + ... + u(%s) = %s × (%s + %s) / 2 = %s", N(n), N(n + 1), N(u0), N(u), N((n + 1) * (u0 + u) / 2));
      else if (c2 == 0 && c1 == 0 && d0 == 0 && a != 1) fmt(sum, sizeof sum, "\nS = u(0) + ... + u(%s) = %s × (1 - %s^%s) / (1 - %s) %s %s", N(n), N(u0), N(a), N(n + 1), N(a), EQ(u0 * (1 - pow(a, n + 1)) / (1 - a)), N(u0 * (1 - pow(a, n + 1)) / (1 - a)));
      answers(o, "! u(%s) = %s\n%s%s%s\n", N(n), N(u), var, lim, sum);
    }
  }
}

static void run_binom(const double *v, const char *const *s, Out *o) {
  (void)s;
  double n = v[0], p = v[1], k = v[2];
  NEED(is_int(n) && n >= 0 && n <= 100000, "n : entier entre 0 et 100000.");
  NEED(isfinite(p) && p >= 0 && p <= 1, "p doit être entre 0 et 1.");
  NEED(is_int(k), "k doit être un entier.");
  int N_ = (int)n, K = (int)k;
  /* P(X=i) en log pour éviter les dépassements */
  double le = 0, below = 0, at = 0;
  for (int i = 0; i <= N_; i++) {
    double pi;
    if (p == 0) pi = i == 0;
    else if (p == 1) pi = i == N_;
    else {
      le = lgamma(N_ + 1.0) - lgamma(i + 1.0) - lgamma(N_ - i + 1.0) + i * log(p) + (N_ - i) * log1p(-p);
      pi = exp(le);
    }
    if (i < K) below += pi;
    if (i == K) at = pi;
  }
  if (below > 1) below = 1;
  double le_k = fmin(1, below + at);
  outf(o, "= X ~ B(%d ; %s)\n", N_, N(p));
  outf(o, "X compte les succès sur %d essais identiques et indépendants ; chaque essai réussit avec la probabilité %s.\n", N_, N(p));
  outf(o, "= P(X = %d)\n! P(X = k) = C(n ; k) × p^k × (1-p)^(n-k)\n", K);
  if (K >= 0 && K <= N_ && N_ <= 60) { /* coefficient binomial exact : le nombre de chemins de l'arbre */
    double cb = 1;
    for (int i = 1; i <= K; i++) cb = cb * (N_ - K + i) / i;
    outf(o, "C(%d ; %d) = %s : le nombre de façons de placer %d succès parmi %d essais.\n", N_, K, N(round(cb)), K, N_);
    outf(o, "P(X = %d) = %s × %s^%d × %s^%d\n", K, N(round(cb)), PW(p), K, PW(1 - p), N_ - K);
  }
  outf(o, "  ≈ %.6g\n", at);
  outf(o, "= Les autres probabilités\nP(X ≤ %d) ≈ %.6g  (on additionne P(X = 0) à P(X = %d))\n", K, le_k, K);
  outf(o, "P(X < %d) = P(X ≤ %d) ≈ %.6g\n", K, K - 1, below);
  outf(o, "P(X ≥ %d) = 1 - P(X ≤ %d) ≈ %.6g\n", K, K - 1, fmax(0, 1 - below));
  outf(o, "P(X > %d) = 1 - P(X ≤ %d) ≈ %.6g\n", K, K, fmax(0, 1 - le_k));
  outf(o, "= Indicateurs\nE(X) = np = %s\nV(X) = np(1-p) = %s\nσ(X) = √V ≈ %s\n", N(n * p),
       N(n * p * (1 - p)), G(sqrt(n * p * (1 - p))));
  outf(o, "En clair : sur un grand nombre de séries de %d essais, on obtient en moyenne %s succès.\n", N_, G(n * p));
  COPIE_BEGIN
  outf(W, "On répète %d fois, de façon identique et indépendante, une épreuve de Bernoulli dont le succès a la probabilité %s.\n", N_, CP(p));
  outf(W, "X compte le nombre de succès, donc X suit la loi binomiale B(%d ; %s).\n", N_, CP(p));
  outf(W, "P(X = %d) = C(%d ; %d) × %s^%d × %s^%d ≈ %s.\n", K, N_, K, VIRG(PW(p)), K, VIRG(PW(1 - p)), N_ - K, VIRG(G(at)));
  outf(W, "À la calculatrice : P(X ≤ %d) ≈ %s et P(X ≥ %d) = 1 - P(X ≤ %d) ≈ %s.\n", K, VIRG(G(le_k)), K, K - 1, VIRG(G(fmax(0, 1 - below))));
  outf(W, "E(X) = np = %d × %s = %s : en moyenne, on obtient %s succès sur %d essais.\n", N_, CP(p), CP(n * p), VIRG(G(n * p)), N_);
  COPIE_END
  answers(o, "! P(X = %d) ≈ %s ; P(X ≤ %d) ≈ %s\nP(X ≥ %d) ≈ %s ; E(X) = %s\n", K, G(at), K, G(le_k), K, G(fmax(0, 1 - below)), N(n * p));
}

static void factor_str(Out *o, ll a) {
  if (a < 0) a = -a;
  if (a < 2) { outf(o, "%lld", a); return; }
  int first = 1;
  for (ll f = 2; f * f <= a; f++) {
    int e = 0;
    while (a % f == 0) { a /= f; e++; }
    if (e) {
      outf(o, first ? "%lld" : " × %lld", f);
      if (e > 1) outf(o, "^%d", e);
      first = 0;
    }
  }
  if (a > 1) outf(o, first ? "%lld" : " × %lld", a);
}

static void run_pgcd(const double *v, const char *const *s, Out *o) {
  (void)s;
  NEED(is_int(v[0]) && is_int(v[1]), "a et b doivent être des entiers.");
  ll a = (ll)v[0], b = (ll)v[1];
  NEED(a != 0 || b != 0, "a et b ne peuvent pas être tous deux nuls.");
  outf(o, "= Algorithme d'Euclide\n");
  ll x = a < 0 ? -a : a, y = b < 0 ? -b : b;
  /* Bézout étendu sur |a|, |b| */
  ll r0 = x, r1 = y, s0 = 1, s1 = 0, t0 = 0, t1 = 1;
  int steps = 0;
  while (r1 != 0) {
    ll q = r0 / r1, r2 = r0 - q * r1;
    if (steps < 14) outf(o, "%lld = %lld × %lld + %lld\n", r0, r1, q, r2);
    steps++;
    ll s2 = s0 - q * s1, t2 = t0 - q * t1;
    r0 = r1; r1 = r2; s0 = s1; s1 = s2; t0 = t1; t1 = t2;
  }
  if (steps >= 14) outf(o, "... (%d étapes)\n", steps);
  ll d = r0;
  if (a < 0) s0 = -s0;
  if (b < 0) t0 = -t0;
  outf(o, "= Résultats\nPGCD(%lld ; %lld) = %lld\n", a, b, d);
  if (a && b) outf(o, "PPCM = |a×b|/PGCD = %lld\n", (x / d) * y);
  outf(o, d == 1 ? "a et b sont premiers entre eux.\n" : "a et b ne sont pas premiers entre eux.\n");
  outf(o, "En clair : %lld est le plus grand nombre qui divise à la fois %lld et %lld.\n", d, x, y);
  outf(o, "= Égalité de Bézout\n%s × %s + %s × %s = %lld\n", NP((double)a), NP((double)s0), NP((double)b), NP((double)t0), d);
  outf(o, "= Décompositions en facteurs premiers\n%lld = ", x);
  factor_str(o, x);
  outf(o, "\n%lld = ", y);
  factor_str(o, y);
  outf(o, "\n");
  COPIE_BEGIN
  outf(W, "On applique l'algorithme d'Euclide (divisions euclidiennes successives) : le PGCD est le dernier reste non nul.\n");
  outf(W, "Donc PGCD(%lld ; %lld) = %lld.\n", a, b, d);
  if (a && b) outf(W, "PPCM(%lld ; %lld) = |a × b| / PGCD = %lld.\n", a, b, (x / d) * y);
  outf(W, d == 1 ? "Le PGCD vaut 1, donc %lld et %lld sont premiers entre eux.\n" : "Le PGCD vaut %lld ≠ 1, donc les deux nombres ne sont pas premiers entre eux.\n", d == 1 ? a : d, b);
  COPIE_END
  if (a && b) answers(o, "! PGCD(%lld ; %lld) = %lld ; PPCM = %lld\n%s\n", a, b, d, (x / d) * y,
                      d == 1 ? "a et b sont premiers entre eux." : "a et b ne sont pas premiers entre eux.");
  else answers(o, "! PGCD(%lld ; %lld) = %lld\n", a, b, d);
}

static void run_vect(const double *v, const char *const *s, Out *o) {
  (void)s;
  for (int i = 0; i < 6; i++) NEED(isfinite(v[i]), "Entre les 6 coordonnées.");
  double ux = v[0], uy = v[1], uz = v[2], vx = v[3], vy = v[4], vz = v[5];
  double dot = ux * vx + uy * vy + uz * vz;
  double nu = sqrt(ux * ux + uy * uy + uz * uz), nv = sqrt(vx * vx + vy * vy + vz * vz);
  double cx = uy * vz - uz * vy, cy = uz * vx - ux * vz, cz = ux * vy - uy * vx;
  outf(o, "= u(%s ; %s ; %s)  v(%s ; %s ; %s)\n", N(ux), N(uy), N(uz), N(vx), N(vy), N(vz));
  outf(o, "u·v = xx' + yy' + zz' = %s\n", N(dot));
  double n2u = ux * ux + uy * uy + uz * uz, n2v = vx * vx + vy * vy + vz * vz;
  outf(o, "‖u‖ = √(x² + y² + z²) = √%s", N(n2u));
  {
    char t1[40];
    fmt(t1, sizeof t1, "√%s", N(n2u));
    if (strcmp(t1, root_str(n2u))) outf(o, " = %s", root_str(n2u));
    if (!is_int(sqrt(n2u))) outf(o, " ≈ %s", G(sqrt(n2u)));
    fmt(t1, sizeof t1, "√%s", N(n2v));
    outf(o, "\n‖v‖ = √%s", N(n2v));
    if (strcmp(t1, root_str(n2v))) outf(o, " = %s", root_str(n2v));
    if (!is_int(sqrt(n2v))) outf(o, " ≈ %s", G(sqrt(n2v)));
    outf(o, "\n");
  }
  double ang = NAN;
  if (nu > 0 && nv > 0) {
    double cs = fmax(-1, fmin(1, dot / (nu * nv)));
    ang = acos(cs) * 180 / PI;
    outf(o, "cos(u,v) = u·v/(‖u‖ × ‖v‖) %s %s\n", EQ(cs), G(cs));
    outf(o, "angle %s %s°\n", EQ(ang), G(ang));
  }
  outf(o, "= Position\n%s\n", fabs(dot) < 1e-12 ? "u·v = 0 : u et v sont orthogonaux." : "u·v ≠ 0 : non orthogonaux.");
  outf(o, "%s\n", fabs(cx) + fabs(cy) + fabs(cz) < 1e-12 ? "u et v sont colinéaires." : "u et v ne sont pas colinéaires.");
  outf(o, "Produit vectoriel (hors programme) :\nu×v(%s ; %s ; %s)\n", N(cx), N(cy), N(cz));
  char an[32] = "";
  if (isfinite(ang)) fmt(an, sizeof an, " ; angle %s %s°", EQ(ang), G(ang));
  COPIE_BEGIN
  outf(W, "Dans un repère orthonormé, u·v = xx' + yy' + zz' = %s × %s + %s × %s", CPP(ux), CPP(vx), CPP(uy), CPP(vy));
  outf(W, " + %s × %s = %s.\n", CPP(uz), CPP(vz), CP(dot));
  outf(W, fabs(dot) < 1e-12 ? "u·v = 0, donc les vecteurs u et v sont orthogonaux.\n" : "u·v ≠ 0, donc les vecteurs u et v ne sont pas orthogonaux.\n");
  if (fabs(cx) + fabs(cy) + fabs(cz) < 1e-12) outf(W, "Les coordonnées de u et v sont proportionnelles : u et v sont colinéaires.\n");
  else outf(W, "Les coordonnées de u et v ne sont pas proportionnelles : u et v ne sont pas colinéaires.\n");
  outf(W, "‖u‖ = √(x² + y² + z²) = %s et ‖v‖ = %s.\n", VS(root_str(n2u)), VS(root_str(n2v)));
  COPIE_END
  answers(o, "! u·v = %s : %s\n‖u‖ = %s ; ‖v‖ = %s%s\n", N(dot),
          fabs(dot) < 1e-12 ? "u et v sont orthogonaux" : fabs(cx) + fabs(cy) + fabs(cz) < 1e-12 ? "u et v sont colinéaires" : "ni orthogonaux, ni colinéaires",
          root_str(n2u), root_str(n2v), an);
}

/* ---------- Fractions exactes ---------- */

/* "-3", "1.25", "3/4", "0.5/3" -> p/q exact (sans passer par un double) */
static int parse_q(const char *s, ll *p, ll *q) {
  ll n[2] = {0, 0}, d[2] = {1, 1};
  int part = 0, digits = 0, neg = 0;
  while (*s == ' ') s++;
  if (*s == '-') { neg = 1; s++; }
  for (int dot = 0; *s && *s != ' '; s++) {
    if (*s >= '0' && *s <= '9') {
      if (++digits > 9) return 0; /* reste loin du débordement */
      n[part] = n[part] * 10 + (*s - '0');
      if (dot) d[part] *= 10;
    } else if (*s == '.' && !dot) dot = 1;
    else if (*s == '/' && !part && digits) { part = 1; dot = 0; digits = 0; }
    else return 0;
  }
  while (*s == ' ') s++;
  if (*s || !digits || (part && n[1] == 0)) return 0;
  *p = n[0] * (part ? d[1] : 1) * (neg ? -1 : 1);
  *q = d[0] * (part ? n[1] : 1);
  ll g = gcdll(*p, *q);
  if (g > 1) { *p /= g; *q /= g; }
  return 1;
}

static void frac_show(Out *o, const char *name, ll p, ll q) {
  outf(o, *name ? "%s = %s" : "%s%s", name, FR(p, q));
  if (q != 1) {
    outf(o, " ≈ %.10g", (double)p / (double)q);
    ll a = p < 0 ? -p : p;
    if (a > q) outf(o, p < 0 ? "\nForme mixte : -(%lld + %lld/%lld)" : "\nForme mixte : %lld + %lld/%lld", a / q, a % q, q);
  }
  outf(o, "\n");
}

static void run_frac(const double *v, const char *const *s, Out *o) {
  (void)v;
  ll a, b, c, d;
  NEED(parse_q(s[0], &a, &b), "1er nombre : entier, décimal ou fraction (ex : 3/4).");
  char op = 0;
  for (const char *t = s[1]; *t; t++) if (*t != ' ') { op = *t; break; }
  if (!op) {
    outf(o, "= Simplification\n");
    frac_show(o, s[0], a, b);
    if (b != 1) outf(o, "Irréductible : PGCD(%lld ; %lld) = 1\n", a < 0 ? -a : a, b);
    COPIE_BEGIN
    { ll g0 = gcdll(a < 0 ? -a : a, b);
      if (g0 > 1) outf(W, "On divise le numérateur et le dénominateur par leur PGCD, %lld : %s = %s.\n", g0, s[0], FR(a, b));
      else outf(W, "Le numérateur et le dénominateur n'ont pas de diviseur commun autre que 1 : %s est irréductible.\n", FR(a, b)); }
    COPIE_END
    answers(o, "! %s = %s\n", s[0], FR(a, b));
    return;
  }
  NEED(op == '+' || op == '-' || op == '*' || op == '/', "Opération : + - × ou ÷");
  NEED(parse_q(s[2], &c, &d), "2e nombre : entier, décimal ou fraction (ex : 5/6).");
  outf(o, "= Calcul\n(%s) %s (%s)\n", FR(a, b), op == '*' ? "×" : op == '/' ? "÷" : op == '+' ? "+" : "-", FR(c, d));
  ll p, q;
  if (op == '+' || op == '-') {
    ll L = b / gcdll(b, d) * d, k = op == '+' ? 1 : -1;
    outf(o, "Même dénominateur %lld :\n%s %s %s\n", L, FR(a * (L / b), L), op == '+' ? "+" : "-", FR(c * (L / d), L));
    p = a * (L / b) + k * c * (L / d);
    q = L;
    outf(o, "  = %lld/%lld\n", p, q);
  } else {
    if (op == '/') {
      NEED(c != 0, "Division par 0 impossible.");
      outf(o, "Diviser = multiplier par l'inverse %s\n", FR(d, c));
      ll t = c; c = d; d = t;
    }
    p = a * c;
    q = b * d;
    outf(o, "On multiplie : (%lld × %lld)/(%lld × %lld)\n", a, c, b, d);
  }
  if (q < 0) { p = -p; q = -q; }
  ll g = gcdll(p, q);
  if (g > 1) outf(o, "On simplifie par %lld.\n", g);
  outf(o, "= Résultat\n");
  frac_show(o, "", p, q);
  COPIE_BEGIN
  if (op == '+' || op == '-') {
    ll Lc = b / gcdll(b, op == '/' ? c : d) * (op == '/' ? c : d);
    outf(W, "On met les fractions au même dénominateur, %lld, puis on %s les numérateurs :\n", Lc, op == '+' ? "ajoute" : "soustrait");
    outf(W, "%s %s %s = %s.\n", FR(a, b), op == '+' ? "+" : "-", FR(c, d), FR(p, q));
  } else if (op == '*') outf(W, "On multiplie les numérateurs entre eux et les dénominateurs entre eux, puis on simplifie :\n%s × %s = %s.\n", FR(a, b), FR(c, d), FR(p, q));
  else outf(W, "Diviser par une fraction revient à multiplier par son inverse :\n%s ÷ %s = %s × %s = %s.\n", FR(a, b), FR(d, c), FR(a, b), FR(c, d), FR(p, q));
  COPIE_END
  answers(o, "! %s %s %s = %s%s%s\n", FR(a, b), op == '*' ? "×" : op == '/' ? "÷" : op == '+' ? "+" : "-", FR(op == '/' ? d : c, op == '/' ? c : d),
          FR(p, q), q != 1 ? " ≈ " : "", q != 1 ? G((double)p / (double)q) : "");
}

/* ---------- NSI ---------- */

static void bits(Out *o, unsigned long long x, int width) {
  for (int i = width - 1; i >= 0; i--) {
    outf(o, "%c", (x >> i) & 1 ? '1' : '0');
    if (i && i % 4 == 0) outf(o, " ");
  }
}

static void run_bases(const double *v, const char *const *s, Out *o) {
  (void)s;
  NEED(is_int(v[0]) && fabs(v[0]) < 2147483648.0, "Entier entre -2^31 et 2^31 - 1.");
  ll n = (ll)v[0];
  ll a = n < 0 ? -n : n;
  int w = 1;
  while (w < 63 && (a >> w)) w++;
  outf(o, "= %lld en base 10\n", n);
  outf(o, "Binaire : %s", n < 0 ? "-" : "");
  bits(o, (unsigned long long)a, w);
  outf(o, " (%d bits)\nHexa    : %s%llX\nOctal   : %s%llo\n", w, n < 0 ? "-" : "", a, n < 0 ? "-" : "", a);
  {
    char bb[80];
    size_t k = 0;
    for (int i = w - 1; i >= 0 && k < sizeof bb - 3; i--) { bb[k++] = (char)('0' + ((a >> i) & 1)); if (i && i % 4 == 0) bb[k++] = ' '; }
    bb[k] = 0;
    COPIE_BEGIN
    outf(W, "On effectue des divisions euclidiennes successives par 2 et on lit les restes du dernier au premier :\n%lld = (%s%s) en base 2.\n", n, n < 0 ? "-" : "", bb);
    outf(W, "En regroupant les bits par paquets de 4 à partir de la droite (un paquet = un chiffre hexadécimal) :\n%lld = (%s%llX) en base 16.\n", n, n < 0 ? "-" : "", a);
    COPIE_END
    answers(o, "! %lld = %s%s en binaire\n! %lld = %s%llX en hexadécimal\n", n, n < 0 ? "-" : "", bb, n, n < 0 ? "-" : "", a);
  }
  if (a <= 1023) {
    outf(o, "= Divisions successives par 2\n");
    ll x = a;
    do { outf(o, "%lld = 2 × %lld + %lld\n", x, x / 2, x % 2); x /= 2; } while (x);
    outf(o, "On lit les restes de bas en haut.\n");
  }
  if (n < 0) {
    int W = n >= -128 ? 8 : n >= -32768 ? 16 : 32;
    outf(o, "= Complément à 2 sur %d bits\n", W);
    outf(o, "1) |n| en binaire\n2) inverser les bits\n3) ajouter 1\n");
    bits(o, (unsigned long long)(n & ((1LL << W) - 1)), W);
    outf(o, "\n");
  } else if (n <= 255) {
    outf(o, "= Sur un octet\n");
    bits(o, (unsigned long long)n, 8);
    outf(o, "\n");
  }
}

/* Complément à 2 : décimal -> binaire (champ 1) ou binaire -> décimal (champ 2), sur n bits. */
/* ---------- NSI : adresse IPv4 et masque ---------- */
/* "192.168.1.37" -> 32 bits ; 0 si l'écriture n'est pas 4 nombres de 0 à 255 séparés par des points. */
static int ip_parse(const char *s, unsigned long *out) {
  unsigned long v = 0;
  for (int k = 0; k < 4; k++) {
    if (*s < '0' || *s > '9') return 0;
    unsigned long b = 0;
    int nd = 0;
    while (*s >= '0' && *s <= '9') { b = b * 10 + (unsigned long)(*s++ - '0'); if (++nd > 3) return 0; }
    if (b > 255) return 0;
    v = v << 8 | b;
    if (k < 3) { if (*s != '.') return 0; s++; }
  }
  while (*s == ' ') s++;
  if (*s) return 0;
  *out = v;
  return 1;
}
static const char *ip_str(unsigned long v) {
  char *b = tmpbuf();
  fmt(b, 64, "%d.%d.%d.%d", (int)(v >> 24 & 255), (int)(v >> 16 & 255), (int)(v >> 8 & 255), (int)(v & 255));
  return b;
}
static const char *ip_bin(unsigned long v) { /* 11000000.10101000.00000001.00100101 */
  char *b = tmpbuf();
  int n = 0;
  for (int i = 31; i >= 0; i--) { b[n++] = (char)('0' + (v >> i & 1)); if (i && i % 8 == 0) b[n++] = '.'; }
  b[n] = 0;
  return b;
}
static void run_ip(const double *v, const char *const *s, Out *o) {
  (void)v;
  unsigned long ip, other = 0, mask;
  int n = -1;
  NEED(ip_parse(s[0], &ip), "Adresse IP : 4 nombres de 0 à 255 séparés par des points (ex : 192.168.1.37).");
  const char *m = s[1];
  while (*m == ' ' || *m == '/') m++;
  if (strchr(m, '.')) { /* masque écrit 255.255.255.0 : les 1 doivent être à gauche */
    NEED(ip_parse(m, &mask), "Masque : /24, 24 ou 255.255.255.0.");
    n = 0;
    while (n < 32 && (mask >> (31 - n) & 1)) n++;
    NEED(mask == (n ? (0xFFFFFFFFUL << (32 - n)) & 0xFFFFFFFFUL : 0), "Ce masque n'est pas valable : ses bits à 1 doivent être tous à gauche (ex : 255.255.255.0).");
  } else {
    char *end;
    long k = strtol(m, &end, 10);
    NEED(end != m && !*end && k >= 0 && k <= 32, "Masque : /24, 24 ou 255.255.255.0 (de 0 à 32 bits).");
    n = (int)k;
    mask = n ? (0xFFFFFFFFUL << (32 - n)) & 0xFFFFFFFFUL : 0;
  }
  int has_other = s[2][0] != 0;
  NEED(!has_other || ip_parse(s[2], &other), "Autre IP : 4 nombres de 0 à 255 séparés par des points (ou laisse vide).");
  unsigned long net = ip & mask, bc = net | (~mask & 0xFFFFFFFFUL);
  double hosts = n >= 31 ? 0 : pow(2, 32 - n) - 2;
  /* les réponses d'abord */
  char ans[300];
  size_t L = fmt(ans, sizeof ans, "! Réseau : %s/%d\n", ip_str(net), n);
  if (n <= 30) L += fmt(ans + L, sizeof ans - L, "%s machines possibles : de %s à %s\n", N(hosts), ip_str(net + 1), ip_str(bc - 1));
  if (has_other) L += fmt(ans + L, sizeof ans - L, (other & mask) == net ? "%s est sur le même réseau : communication directe.\n"
                                                                         : "%s est sur un autre réseau : il faut passer par un routeur.\n", ip_str(other));
  outf(o, "= Le masque\n/%d = %s\nEn binaire : %s\n", n, ip_str(mask), ip_bin(mask));
  outf(o, "En clair : les %d premiers bits donnent le réseau, les %d derniers la machine.\n", n, 32 - n);
  outf(o, "= Adresse réseau\nOn fait un ET bit à bit entre l'adresse et le masque :\n");
  outf(o, "   %s\nET %s\n = %s\n", ip_bin(ip), ip_bin(mask), ip_bin(net));
  outf(o, "! Adresse réseau = %s\n", ip_str(net));
  outf(o, "= Adresse de diffusion\nLa partie machine mise à 1 : %s\n", ip_str(bc));
  outf(o, "En clair : un message envoyé à cette adresse arrive à toutes les machines du réseau.\n");
  outf(o, "= Nombre de machines\n");
  if (n <= 30) outf(o, "! 2^(32 - %d) - 2 = %s\nOn enlève l'adresse du réseau et celle de diffusion.\n", n, N(hosts));
  else outf(o, "Masque /%d : cas particulier (lien entre deux routeurs, ou une seule machine).\n", n);
  if (has_other) {
    outf(o, "= Même réseau ?\n%s ET masque = %s\n", ip_str(other), ip_str(other & mask));
    outf(o, (other & mask) == net ? "Même adresse réseau que %s : les deux machines communiquent directement.\n"
                                  : "Adresse réseau différente de %s : il faut passer par un routeur.\n", ip_str(net));
  }
  COPIE_BEGIN
  outf(W, "Le masque /%d contient %d bits à 1 (partie réseau) et %d bits à 0 (partie machine).\n", n, n, 32 - n);
  outf(W, "L'adresse du réseau s'obtient par un ET logique bit à bit entre l'adresse et le masque : %s.\n", ip_str(net));
  outf(W, "L'adresse de diffusion s'obtient en mettant à 1 tous les bits de la partie machine : %s.\n", ip_str(bc));
  if (n <= 30) outf(W, "Nombre de machines : 2^(32 - %d) - 2 = %s (on retire l'adresse du réseau et celle de diffusion).\n", n, N(hosts));
  if (has_other) outf(W, (other & mask) == net ? "%s ET masque = %s : même adresse réseau, les deux machines communiquent directement.\n"
                                               : "%s ET masque = %s : adresse réseau différente, il faut passer par un routeur.\n", ip_str(other), ip_str(other & mask));
  COPIE_END
  answers(o, "%s", ans);
}

static void run_comp2(const double *v, const char *const *s, Out *o) {
  NEED(is_int(v[2]) && v[2] >= 2 && v[2] <= 32, "Nombre de bits n : entier de 2 à 32.");
  int w = (int)v[2];
  ll lo = -(1LL << (w - 1)), hi = (1LL << (w - 1)) - 1, mask = (1LL << w) - 1;
  if (s[0][0]) {
    NEED(is_int(v[0]), "Décimal : un entier (négatif possible).");
    ll n = (ll)v[0];
    if (n < lo || n > hi) { outf(o, "! Sur %d bits : de %lld à %lld seulement (dépassement).\n", w, lo, hi); return; }
    outf(o, "= %lld sur %d bits\n", n, w);
    if (n >= 0) {
      outf(o, "Positif : on l'écrit en binaire\net on complète avec des 0.\n");
      bits(o, (unsigned long long)n, w);
      outf(o, "\n");
    } else {
      outf(o, "1) |%lld| = %lld en binaire :\n", n, -n);
      bits(o, (unsigned long long)-n, w);
      outf(o, "\n2) Inverser tous les bits :\n");
      bits(o, (unsigned long long)(~(-n) & mask), w);
      outf(o, "\n3) Ajouter 1 :\n");
      bits(o, (unsigned long long)(n & mask), w);
      outf(o, "\n");
    }
    outf(o, "Hexa : ");
    for (int i = (w + 3) / 4 - 1; i >= 0; i--) outf(o, "%c", "0123456789ABCDEF"[((n & mask) >> (4 * i)) & 15]);
    outf(o, "\n");
    outf(o, "= Astuce rapide\n%s", n < 0 ? "Pour -x : 2^n - x, écrit en binaire.\n" : "Bit de poids fort = 0 : positif.\n");
    if (n < 0) outf(o, "2^%d - %lld = %lld\n", w, -n, (1LL << w) + n);
    {
      char bb[48];
      size_t k = 0;
      for (int i = w - 1; i >= 0; i--) { bb[k++] = (char)('0' + (((n & mask) >> i) & 1)); if (i && i % 4 == 0) bb[k++] = ' '; }
      bb[k] = 0;
      COPIE_BEGIN
      if (n >= 0) outf(W, "%lld ≥ 0 : on l'écrit en binaire et on complète à gauche par des 0 jusqu'à %d bits : %s.\n", n, w, bb);
      else outf(W, "%lld < 0 : on écrit |%lld| = %lld en binaire sur %d bits, on inverse tous les bits, puis on ajoute 1.\nOn obtient %s (on peut vérifier : 2^%d - %lld = %lld).\n", n, n, -n, w, bb, w, -n, (1LL << w) + n);
      outf(W, "Le bit de poids fort vaut %d : le nombre est %s.\n", n < 0, n < 0 ? "négatif" : "positif");
      COPIE_END
      answers(o, "! %lld sur %d bits : %s\nBit de gauche = %d : %s.\n", n, w, bb, n < 0, n < 0 ? "c'est un nombre négatif" : "c'est un nombre positif");
    }
    return;
  }
  const char *p = s[1];
  NEED(*p, "Remplis le décimal OU le binaire (laisse l'autre vide).");
  int len = 0;
  ll x = 0;
  for (; *p; p++) {
    if (*p == ' ') continue;
    NEED(*p == '0' || *p == '1', "Binaire : uniquement des 0 et des 1.");
    x = x * 2 + (*p - '0');
    len++;
  }
  NEED(len <= w, "Trop de bits pour n : augmente n.");
  int neg = (x >> (w - 1)) & 1;
  outf(o, "= ");
  bits(o, (unsigned long long)x, w);
  outf(o, " (%d bits)\n", w);
  outf(o, "Bit de poids fort = %d : %s.\n", neg, neg ? "négatif" : "positif");
  if (neg) {
    outf(o, "Valeur = -2^%d + reste\n  = %lld + %lld\n", w - 1, lo, x & (hi));
    outf(o, "= Vérification\nInverser les bits et ajouter 1 donne |n| = %lld.\n", -(x - (1LL << w)));
  }
  outf(o, "= Résultat\nDécimal : %lld\n", neg ? x - (1LL << w) : x);
  COPIE_BEGIN
  if (neg) outf(W, "Le bit de poids fort vaut 1 : le nombre est négatif. Sa valeur est x - 2^%d = %lld - %lld = %lld.\n", w, x, 1LL << w, x - (1LL << w));
  else outf(W, "Le bit de poids fort vaut 0 : le nombre est positif, on le convertit directement : %lld.\n", x);
  COPIE_END
  answers(o, "! %s sur %d bits = %lld en décimal\n", s[1], w, neg ? x - (1LL << w) : x);
}

static void run_todec(const double *v, const char *const *s, Out *o) {
  NEED(is_int(v[1]) && v[1] >= 2 && v[1] <= 16, "La base doit être un entier de 2 à 16.");
  int base = (int)v[1];
  const char *p = s[0];
  NEED(*p, "Entre un nombre (chiffres 0-9, lettres A-F).");
  ll acc = 0;
  int len = (int)strlen(p);
  NEED(len <= 40, "Nombre trop long.");
  for (int i = 0; i < len; i++) {
    char c = p[i];
    int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : 99;
    NEED(d < base, "Chiffre invalide pour cette base.");
    acc = acc * base + d;
    NEED(acc < (1LL << 52), "Nombre trop grand.");
  }
  outf(o, "= (%s) en base %d\n", p, base);
  outf(o, "= ");
  for (int i = 0; i < len && len <= 10; i++) {
    char c = p[i];
    int d = c <= '9' ? c - '0' : (c | 32) - 'a' + 10;
    outf(o, "%s%d×%d^%d", i ? " + " : "", d, base, len - 1 - i);
    if (i % 3 == 2 && i != len - 1) outf(o, "\n ");
  }
  if (len <= 10) outf(o, "\n");
  outf(o, "Décimal : %lld\nHexa    : %llX\nBinaire : ", acc, acc);
  int w = 1;
  while (w < 52 && (acc >> w)) w++;
  bits(o, (unsigned long long)acc, w);
  outf(o, "\n");
  COPIE_BEGIN
  outf(W, "Chaque chiffre est multiplié par la puissance de %d correspondant à son rang (rang 0 à droite), puis on additionne :\n(%s) en base %d = ", base, p, base);
  for (int i = 0; i < len && i < 12; i++) {
    char ch = p[i];
    int dv = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : 0;
    outf(W, "%s%d × %d^%d", i ? " + " : "", dv, base, len - 1 - i);
  }
  outf(W, len > 12 ? " + ... = %lld.\n" : " = %lld.\n", acc);
  COPIE_END
  answers(o, "! (%s) en base %d = %lld en décimal\n", p, base, acc);
}

/* ---------- SES ---------- */

static void run_evol(const double *v, const char *const *s, Out *o) {
  (void)s;
  double vd = v[0], va = v[1], n = v[2];
  NEED(isfinite(vd) && isfinite(va) && vd != 0, "Valeur de départ non nulle requise.");
  NEED(is_int(n) && n >= 1, "Nombre de périodes : entier ≥ 1.");
  double cm = va / vd, t = cm - 1;
  outf(o, "= Évolution de %s à %s\n", N(vd), N(va));
  outf(o, "Variation absolue = VA - VD = %s\n", N(va - vd));
  outf(o, "Taux de variation = (VA-VD)/VD = %s/%s\n  %s %s %%\n", N(va - vd), N(vd), EQ(t * 100), M(t * 100));
  outf(o, "Coef. multiplicateur CM = VA/VD %s %s\n", EQ(cm), G(cm));
  outf(o, "Indice (base 100 au départ) %s %s\n", EQ(cm * 100), M(cm * 100));
  outf(o, "En clair : la valeur %s de %s %%.\n", t >= 0 ? "augmente" : "baisse", M(fabs(t) * 100));
  double tm = NAN;
  if (vd * va > 0) {
    outf(o, "Taux réciproque (retour) = 1/CM - 1\n  ≈ %s %%\n", M((1 / cm - 1) * 100));
    outf(o, "En clair : pour revenir à %s, il faudrait %s de %s %% : ce n'est pas le même pourcentage.\n", N(vd), cm > 1 ? "une baisse" : "une hausse", M(fabs(1 / cm - 1) * 100));
    if (n > 1) {
      tm = (pow(cm, 1 / n) - 1) * 100;
      outf(o, "= Sur %s périodes\nTaux moyen = CM^(1/n) - 1 = %s^(1/%s) - 1\n  ≈ %s %% par période\n", N(n), G(cm), N(n), M(tm));
      outf(o, "Vérification : %s %% répété %s fois redonne × %s.\n", M(tm), N(n), G(pow(1 + tm / 100, n)));
    }
  }
  outf(o, "= Pour la copie\n\"Entre [date 1] et [date 2], [la grandeur] a %s de %s %% : elle a été multipliée par %s.\"\n", t >= 0 ? "augmenté" : "baissé", VIRG(M(fabs(t) * 100)), VIRG(G(cm)));
  outf(o, "\"Base 100 en [date 1], l'indice vaut %s en [date 2].\"\n", VIRG(M(cm * 100)));
  if (cm >= 2) outf(o, "Multipliée par %s = hausse de %s %% (et non de %s %%).\n", G(cm), M(t * 100), M(cm * 100));
  if (isfinite(tm)) outf(o, "\"En moyenne, elle a %s de %s %% par an.\"\n", tm >= 0 ? "augmenté" : "baissé", VIRG(M(fabs(tm))));
  outf(o, "= Rappel\nDes taux successifs se multiplient\n(via les CM), ils ne s'additionnent pas.\n");
  if (isfinite(tm)) answers(o, "! %s%s %% (CM = %s)\nTaux moyen ≈ %s %% par période, sur %s périodes\n", t >= 0 ? "+" : "", M(t * 100), G(cm), M(tm), N(n));
  else answers(o, "! %s%s %% (CM = %s)\n", t >= 0 ? "+" : "", M(t * 100), G(cm));
}

static void run_elast(const double *v, const char *const *s, Out *o) {
  (void)s;
  double dp = v[0], dq = v[1];
  NEED(isfinite(dp) && isfinite(dq) && dp != 0, "Variation du prix non nulle requise.");
  double e = dq / dp;
  outf(o, "= Élasticité-prix\ne = (variation %% de Q)/(variation %% de P)\n  = %s / %s %s %s\n", N(dq), N(dp), EQ(e), G(e));
  outf(o, "En clair : quand le prix %s de 1 %%, la quantité demandée %s d'environ %s %%.\n", dp > 0 ? "augmente" : "baisse",
       (e < 0) == (dp > 0) ? "baisse" : "augmente", G(fabs(e)));
  answers(o, "! e %s %s : %s\n", EQ(e), G(e), e < 0 ? (fabs(e) > 1 ? "demande élastique (|e| > 1)" : fabs(e) < 1 ? "demande peu élastique (|e| < 1)" : "élasticité unitaire")
                                                     : e > 0 ? "cas atypique (e > 0)" : "demande parfaitement inélastique");
  if (e < 0) {
    if (fabs(e) > 1) outf(o, "|e| > 1 : demande élastique.\nLa quantité réagit plus que le prix.\n");
    else if (fabs(e) < 1) outf(o, "|e| < 1 : demande peu élastique\n(ex : biens de première nécessité).\n");
    else outf(o, "|e| = 1 : élasticité unitaire.\n");
  } else if (e > 0) outf(o, "e > 0 : cas atypique (bien de luxe,\neffet Veblen ou Giffen).\n");
  else outf(o, "e = 0 : demande parfaitement inélastique.\n");
  outf(o, "= Pour la copie\n\"Quand le prix %s de %s %%, la quantité demandée %s de %s %% : l'élasticité-prix de la demande vaut %s.\"\n",
       dp > 0 ? "augmente" : "baisse", VIRG(N(fabs(dp))), dq < 0 ? "baisse" : "augmente", VIRG(N(fabs(dq))), VIRG(G(e)));
  if (e < 0) outf(o, "Conséquence : une hausse du prix %s la recette du vendeur (|e| %s 1).\n", fabs(e) > 1 ? "fait baisser" : fabs(e) < 1 ? "fait monter" : "ne change pas", fabs(e) > 1 ? ">" : fabs(e) < 1 ? "<" : "=");
}

/* ---------- Calcul formel pas à pas : dérivée, équation, développement ---------- */
/* Expression = arbre dans un tableau fixe (pas de malloc). op : n nombre, x, p π, e (constante), + - * / ^,
   m moins unaire, E exp, L ln, S sin, C cos, T tan, R racine. */
typedef struct { char op; double v; short a, b; } E;
#define EMAX 700
#if defined(PLATFORM_DEVICE) && !defined(REVIA_SIM) && !defined(RN_NO_GAMES)
/* Calculatrice : l'arbre vit dans la zone commune des jeux, après les tampons du lecteur (voir main.c) : 0 octet de RAM en plus. */
extern char rn_arena[];
#define ex ((E *)(rn_arena + CAS_ARENA_OFFSET))
_Static_assert(sizeof(E) * EMAX <= CAS_ARENA_BYTES, "CAS_ARENA_BYTES trop petit");
#else
static E ex[EMAX];
#endif
static int nex, perr;
static const char *pp;
static char VAR = 'x'; /* nom de la variable : x, ou q pour les coûts (C(q), R(q)...) */

static int node(char op, double v, int a, int b) {
  if (nex >= EMAX) { perr = 1; return 0; }
  ex[nex] = (E){op, v, (short)a, (short)b};
  return nex++;
}
static int num(double v) { return node('n', v, -1, -1); }
static int isn(int i, double v) { return ex[i].op == 'n' && ex[i].v == v; }
static int same(int a, int b) {
  if (ex[a].op != ex[b].op) return 0;
  if (ex[a].op == 'n') return ex[a].v == ex[b].v;
  return (ex[a].a < 0 || same(ex[a].a, ex[b].a)) && (ex[a].b < 0 || same(ex[a].b, ex[b].b));
}
static int cst(int i) { /* sans x */
  if (ex[i].op == 'x') return 0;
  return (ex[i].a < 0 || cst(ex[i].a)) && (ex[i].b < 0 || cst(ex[i].b));
}

/* Construit a op b en simplifiant les cas évidents (0, 1, constantes, x·x = x²...). */
static int mk(char op, int a, int b) {
  E A = ex[a], B = b >= 0 ? ex[b] : ex[a];
  switch (op) {
    case '+':
      if (A.op == 'n' && B.op == 'n') return num(A.v + B.v);
      if (isn(a, 0)) return b;
      if (isn(b, 0)) return a;
      if (B.op == 'm') return mk('-', a, B.a);
      if (B.op == 'n' && B.v < 0) return mk('-', a, num(-B.v));
      if (A.op == 'm') return mk('-', b, A.a);
      if (same(a, b)) return mk('*', num(2), a);
      break;
    case '-':
      if (A.op == 'n' && B.op == 'n') return num(A.v - B.v);
      if (isn(b, 0)) return a;
      if (isn(a, 0)) return mk('m', b, -1);
      if (B.op == 'm') return mk('+', a, B.a);
      if (B.op == 'n' && B.v < 0) return mk('+', a, num(-B.v));
      if (same(a, b)) return num(0);
      break;
    case 'm':
      if (A.op == 'n') return num(-A.v);
      if (A.op == 'm') return A.a;
      if (A.op == '*' && ex[A.a].op == 'n') return mk('*', num(-ex[A.a].v), A.b);
      break;
    case '*':
      if (A.op == 'n' && B.op == 'n') return num(A.v * B.v);
      if (isn(a, 0) || isn(b, 0)) return num(0);
      if (isn(a, 1)) return b;
      if (isn(b, 1)) return a;
      if (isn(a, -1)) return mk('m', b, -1);
      if (isn(b, -1)) return mk('m', a, -1);
      if (B.op == 'n') return mk('*', b, a); /* la constante devant */
      if (A.op == 'm') return mk('m', mk('*', A.a, b), -1);
      if (B.op == 'm') return mk('m', mk('*', a, B.a), -1);
      if (A.op == 'n' && B.op == '*' && ex[B.a].op == 'n') return mk('*', num(A.v * ex[B.a].v), B.b);
      if (A.op != 'n' && B.op == '*' && ex[B.a].op == 'n') return mk('*', B.a, mk('*', a, B.b));
      if (A.op == '*' && ex[A.a].op == 'n') return mk('*', A.a, mk('*', A.b, b));
      if (A.op == 'E' && B.op == 'E') return mk('E', mk('+', A.a, B.a), -1);
      {
        int ba = A.op == '^' ? A.a : a, bb = B.op == '^' ? B.a : b;
        if (same(ba, bb)) return mk('^', ba, mk('+', A.op == '^' ? A.b : num(1), B.op == '^' ? B.b : num(1)));
      }
      break;
    case '/':
      if (A.op == 'n' && B.op == 'n' && B.v != 0) return num(A.v / B.v);
      if (isn(a, 0)) return num(0);
      if (isn(b, 1)) return a;
      if (same(a, b)) return num(1);
      if (A.op == 'm') return mk('m', mk('/', A.a, b), -1);
      break;
    case '^':
      if (B.op == 'n' && B.v == floor(B.v) && fabs(B.v) <= 12 && A.op == 'n' && A.v != 0) return num(pow(A.v, B.v));
      if (isn(b, 0)) return num(1);
      if (isn(b, 1)) return a;
      if (A.op == 'e') return mk('E', b, -1);
      if (A.op == '^' && ex[A.b].op == 'n' && B.op == 'n' && B.v == floor(B.v)) return mk('^', A.a, num(ex[A.b].v * B.v));
      break;
    case 'E':
      if (isn(a, 0)) return num(1);
      if (A.op == 'L') return A.a;
      break;
    case 'L':
      if (isn(a, 1)) return num(0);
      if (A.op == 'e') return num(1);
      if (A.op == 'E') return A.a;
      break;
  }
  return node(op, 0, a, b);
}

/* ----- Lecture : "3x^2 - 2x + 1", "x*e^(2x)", "ln(x)/x", "√(x+1)" ----- */
static int p_expr(void);
static int p_unary(void);
static void skip(void) { while (*pp == ' ') pp++; }
static int eat(const char *s) {
  size_t n = strlen(s);
  if (strncmp(pp, s, n)) return 0;
  pp += n;
  return 1;
}
static int p_atom(void) {
  static const struct { const char *s; char op; } fn[] = {{"ln", 'L'}, {"sin", 'S'}, {"cos", 'C'}, {"tan", 'T'}, {"√", 'R'}, {"exp", 'E'}};
  skip();
  if ((*pp >= '0' && *pp <= '9') || *pp == '.') {
    char t[24];
    int n = 0;
    while (((*pp >= '0' && *pp <= '9') || *pp == '.') && n < 23) t[n++] = *pp++;
    t[n] = 0;
    return num(strtod(t, NULL));
  }
  if (*pp == 'x' || *pp == VAR) { pp++; return node('x', 0, -1, -1); }
  if (eat("π")) return node('p', 0, -1, -1);
  if (*pp == '(') {
    pp++;
    int r = p_expr();
    skip();
    if (*pp == ')') pp++; /* parenthèse oubliée en fin de saisie : tolérée */
    return r;
  }
  for (unsigned k = 0; k < sizeof fn / sizeof fn[0]; k++)
    if (eat(fn[k].s)) {
      skip();
      int u = p_atom();
      skip();
      if (*pp == '^' && fn[k].op != 'E') { pp++; u = mk('^', u, p_unary()); } /* ln x^2 = ln(x^2) */
      return mk(fn[k].op, u, -1);
    }
  if (*pp == 'e') { pp++; return node('e', 0, -1, -1); }
  perr = 1;
  return num(0);
}
static int p_power(void) {
  int a = p_atom();
  skip();
  if (*pp == '^') { pp++; return mk('^', a, p_unary()); }
  return a;
}
static int p_unary(void) {
  skip();
  if (*pp == '-') { pp++; return mk('m', p_unary(), -1); }
  if (*pp == '+') { pp++; return p_unary(); }
  return p_power();
}
static int p_term(void) {
  int a = p_unary();
  for (;;) {
    skip();
    unsigned char c = (unsigned char)*pp;
    if (c == '*' || c == '/') { pp++; a = mk((char)c, a, p_unary()); }
    else if (eat("×")) a = mk('*', a, p_unary());
    else if (eat("÷")) a = mk('/', a, p_unary());
    else if ((c >= '0' && c <= '9') || c == '.' || c == '(' || (c >= 'a' && c <= 'z') || c == 0xE2 || c == 0xCF) a = mk('*', a, p_power()); /* 2x, x(x+1) */
    else return a;
    if (perr) return a;
  }
}
static int p_expr(void) {
  int a = p_term();
  for (;;) {
    skip();
    if (*pp == '+') { pp++; a = mk('+', a, p_term()); }
    else if (*pp == '-') { pp++; a = mk('-', a, p_term()); }
    else return a;
    if (perr) return a;
  }
}
/* Renvoie l'arbre, ou -1 si la saisie n'est pas comprise. Ne remet pas le tableau à zéro (cas_reset). */
static int cas_parse(const char *s) {
  pp = s;
  skip();
  if (!*pp) return -1;
  int r = p_expr();
  skip();
  return perr || *pp ? -1 : r;
}
static void cas_reset(void) { nex = perr = 0; }

/* ----- Affichage ----- */
static int prec(int i) {
  switch (ex[i].op) {
    case 'n': return ex[i].v < 0 ? 1 : strchr(N(ex[i].v), '/') ? 2 : 4;
    case '+': case '-': case 'm': return 1;
    case '*': case '/': return 2;
    case '^': case 'E': return 3;
  }
  return 4;
}
static void pr(Out *o, int i);
static void prp(Out *o, int i, int minp) {
  if (prec(i) < minp) { outf(o, "("); pr(o, i); outf(o, ")"); }
  else pr(o, i);
}
static void pr_exp(Out *o, int i) { /* exposant : x², x^-1, e^x ; sinon entre parenthèses */
  if (ex[i].op == 'x' || (ex[i].op == 'n' && ex[i].v == floor(ex[i].v))) pr(o, i);
  else { outf(o, "("); pr(o, i); outf(o, ")"); }
}
static void pr(Out *o, int i) {
  E e = ex[i];
  static const char *const fname[] = {"ln", "sin", "cos", "tan"};
  switch (e.op) {
    case 'n': outf(o, "%s", N(e.v)); return;
    case 'x': outf(o, "%c", VAR); return;
    case 'p': outf(o, "π"); return;
    case 'e': outf(o, "e"); return;
    case '+': pr(o, e.a); outf(o, " + "); prp(o, e.b, 1); return;
    case '-': pr(o, e.a); outf(o, " - "); prp(o, e.b, 2); return;
    case 'm': outf(o, "-"); prp(o, e.a, 2); return;
    case '*':
      prp(o, e.a, ex[e.a].op == 'n' ? 3 : 2);
      if (ex[e.a].op != 'n' && prec(e.b) >= 3) outf(o, "×");
      prp(o, e.b, ex[e.b].op == '*' ? 2 : 3); /* 2x×e^x : produit dans un produit, sans parenthèses */
      return;
    case '/': prp(o, e.a, 2); outf(o, "/"); prp(o, e.b, 3); return;
    case '^': prp(o, e.a, 4); outf(o, "^"); pr_exp(o, e.b); return;
    case 'E': outf(o, "e^"); pr_exp(o, e.a); return;
    case 'R':
      outf(o, "√");
      prp(o, e.a, 4);
      return;
  }
  outf(o, "%s(", fname[e.op == 'L' ? 0 : e.op == 'S' ? 1 : e.op == 'C' ? 2 : 3]);
  pr(o, e.a);
  outf(o, ")");
}
static void prv(Out *o, int i) { /* une expression, écrite avec des virgules décimales */
  char t[220];
  Out w = {t, sizeof t, 0};
  t[0] = 0;
  pr(&w, i);
  outf(o, "%s", VS(t));
}
static void prl(Out *o, const char *before, int i, const char *after) {
  outf(o, "%s", before);
  pr(o, i);
  outf(o, "%s", after);
}

/* ----- Dérivée (sans texte) ----- */
static int d(int i) {
  E e = ex[i];
  int a = e.a, b = e.b;
  switch (e.op) {
    case 'x': return num(1);
    case '+': return mk('+', d(a), d(b));
    case '-': return mk('-', d(a), d(b));
    case 'm': return mk('m', d(a), -1);
    case '*':
      if (cst(a)) return mk('*', a, d(b));
      if (cst(b)) return mk('*', b, d(a));
      return mk('+', mk('*', d(a), b), mk('*', a, d(b)));
    case '/':
      if (cst(b)) return mk('/', d(a), b);
      if (cst(a)) return mk('m', mk('/', mk('*', a, d(b)), mk('^', b, num(2))), -1);
      return mk('/', mk('-', mk('*', d(a), b), mk('*', a, d(b))), mk('^', b, num(2)));
    case '^':
      if (cst(b)) return mk('*', mk('*', b, mk('^', a, mk('-', b, num(1)))), d(a));
      if (cst(a)) return mk('*', mk('*', mk('L', a, -1), d(b)), i);
      return mk('*', mk('+', mk('*', d(b), mk('L', a, -1)), mk('/', mk('*', b, d(a)), a)), i); /* u^v = e^(v ln u) */
    case 'E': return mk('*', d(a), i);
    case 'L': return mk('/', d(a), a);
    case 'S': return mk('*', d(a), mk('C', a, -1));
    case 'C': return mk('m', mk('*', d(a), mk('S', a, -1)), -1);
    case 'T': return mk('/', d(a), mk('^', mk('C', a, -1), num(2)));
    case 'R': return mk('/', d(a), mk('*', num(2), i));
  }
  return num(0); /* constante */
}

/* ----- Polynômes : coefficients c[0..PD-1] ----- */
#define PD 9
static int pdeg(const double *c) {
  int k = PD - 1;
  while (k > 0 && fabs(c[k]) < 1e-12) k--;
  return k;
}
static int poly(int i, double *c) { /* degré, ou -1 si ce n'est pas un polynôme */
  double p[PD], q[PD];
  E e = ex[i];
  memset(c, 0, sizeof(double) * PD);
  switch (e.op) {
    case 'n': c[0] = e.v; return 0;
    case 'p': c[0] = PI; return 0;
    case 'e': c[0] = exp(1.0); return 0;
    case 'x': c[1] = 1; return 1;
    case 'm':
      if (poly(e.a, p) < 0) return -1;
      for (int k = 0; k < PD; k++) c[k] = -p[k];
      return pdeg(c);
    case '+': case '-':
      if (poly(e.a, p) < 0 || poly(e.b, q) < 0) return -1;
      for (int k = 0; k < PD; k++) c[k] = e.op == '+' ? p[k] + q[k] : p[k] - q[k];
      return pdeg(c);
    case '*': {
      int da = poly(e.a, p), db = poly(e.b, q);
      if (da < 0 || db < 0 || da + db >= PD) return -1;
      for (int x = 0; x <= da; x++)
        for (int y = 0; y <= db; y++) c[x + y] += p[x] * q[y];
      return pdeg(c);
    }
    case '/':
      if (poly(e.b, q) != 0 || q[0] == 0 || poly(e.a, p) < 0) return -1;
      for (int k = 0; k < PD; k++) c[k] = p[k] / q[0];
      return pdeg(c);
    case '^': {
      double n = ex[e.b].v;
      int da = poly(e.a, p);
      if (ex[e.b].op != 'n' || n != floor(n) || n < 0 || da < 0 || da * n >= PD) return -1;
      c[0] = 1;
      for (int r = 0; r < (int)n; r++) {
        double t[PD] = {0};
        for (int x = 0; x < PD; x++)
          for (int y = 0; y <= da && x + y < PD; y++) t[x + y] += c[x] * p[y];
        memcpy(c, t, sizeof t);
      }
      return pdeg(c);
    }
  }
  return -1;
}
/* "3x^2 - x + 1/2" */
static const char *pstr(const double *c) {
  static char b[200];
  size_t n = 0;
  int dg = pdeg(c);
  b[0] = 0;
  for (int k = dg; k >= 0; k--) {
    double a = c[k];
    if (fabs(a) < 1e-12 && !(k == 0 && n == 0)) continue;
    const char *v = N(fabs(a));
    int one = fabs(fabs(a) - 1) < 1e-12 && k > 0, par = strchr(v, '/') && k > 0;
    char var[2] = {VAR, 0};
    n += fmt(b + n, sizeof b - n, "%s%s%s%s%s", n ? (a < 0 ? " - " : " + ") : (a < 0 ? "-" : ""), par ? "(" : "", one ? "" : v,
             par ? ")" : "", k == 1 ? var : "");
    if (k > 1) n += fmt(b + n, sizeof b - n, "%c^%d", VAR, k);
    if (n >= sizeof b - 1) break;
  }
  return b;
}

static double ev(int i, double x) {
  E e = ex[i];
  switch (e.op) {
    case 'n': return e.v;
    case 'x': return x;
    case 'p': return PI;
    case 'e': return exp(1.0);
    case '+': return ev(e.a, x) + ev(e.b, x);
    case '-': return ev(e.a, x) - ev(e.b, x);
    case 'm': return -ev(e.a, x);
    case '*': return ev(e.a, x) * ev(e.b, x);
    case '/': return ev(e.a, x) / ev(e.b, x);
    case '^': return pow(ev(e.a, x), ev(e.b, x));
    case 'E': return exp(ev(e.a, x));
    case 'L': return log(ev(e.a, x));
    case 'S': return sin(ev(e.a, x));
    case 'C': return cos(ev(e.a, x));
    case 'T': return tan(ev(e.a, x));
    case 'R': return sqrt(ev(e.a, x));
  }
  return NAN;
}

#define CAS_NEED(i) NEED((i) >= 0, "Saisie non comprise : vérifie les parenthèses et les signes (ex : 3x^2 + 2x - 1).")

/* u et u' d'une règle */
static void uline(Out *o, const char *u, int i) {
  outf(o, "- %s = ", u);
  pr(o, i);
  outf(o, "  donc  %s' = ", u);
  pr(o, d(i));
  outf(o, "\n");
}
static void sum_terms(Out *o, int i, int neg) { /* une ligne par terme d'une somme */
  E e = ex[i];
  if (e.op == '+' || e.op == '-') {
    sum_terms(o, e.a, neg);
    sum_terms(o, e.b, e.op == '-' ? !neg : neg);
    return;
  }
  outf(o, "- (%s", neg ? "-" : "");
  pr(o, i);
  if (cst(i)) { outf(o, ")' = 0 (constante)\n"); return; }
  outf(o, ")' = %s", neg ? "-" : "");
  prp(o, d(i), neg ? 2 : 1);
  outf(o, "\n");
}

/* Produit de polynômes, 0 si le degré déborde */
static int pmul(const double *p, const double *q, double *c) {
  double t[PD] = {0};
  for (int x = 0; x < PD; x++)
    for (int y = 0; y < PD; y++)
      if (p[x] != 0 && q[y] != 0) { if (x + y >= PD) return 0; t[x + y] += p[x] * q[y]; }
  memcpy(c, t, sizeof t);
  return 1;
}
/* t = (polynôme c) × reste ; renvoie le reste, -2 s'il n'y en a pas, -1 si impossible */
static int split(int t, double *c) {
  if (poly(t, c) >= 0) return -2;
  E e = ex[t];
  if (e.op == 'm') {
    int r = split(e.a, c);
    for (int k = 0; k < PD; k++) c[k] = -c[k];
    return r;
  }
  if (e.op == '*') {
    double q[PD];
    int ra = split(e.a, c), rb = split(e.b, q);
    if (ra == -1 || rb == -1 || (ra >= 0 && rb >= 0) || !pmul(c, q, c)) return -1;
    return ra >= 0 ? ra : rb;
  }
  memset(c, 0, sizeof(double) * PD);
  c[0] = 1;
  return t;
}
static int terms(int i, int neg, int *t, int *sg, int n) {
  if (n < 0) return n;
  if (ex[i].op == '+' || ex[i].op == '-') return terms(ex[i].b, ex[i].op == '-' ? !neg : neg, t, sg, terms(ex[i].a, neg, t, sg, n));
  if (n >= 8) return -1;
  t[n] = i;
  sg[n] = neg;
  return n + 1;
}
/* 2x×e^x + x²×e^x -> (x² + 2x)e^x : factorise par le facteur commun non polynomial */
static void factor_out(Out *o, int f) {
  int t[8], sg[8], n = terms(f, 0, t, sg, 0), rest = -1;
  double sum[PD] = {0}, c[PD];
  if (n < 2) return;
  for (int k = 0; k < n; k++) {
    int r = split(t[k], c);
    if (r < 0 || (rest >= 0 && !same(r, rest))) return;
    rest = r;
    for (int j = 0; j < PD; j++) sum[j] += sg[k] ? -c[j] : c[j];
  }
  const char *ps = pstr(sum);
  outf(o, strchr(ps, ' ') ? "Factorisé : f'(x) = (%s)" : "Factorisé : f'(x) = %s×", ps);
  prp(o, rest, 3);
  outf(o, "\n");
}

static int roots_on(int f, double a, double b, double *r, int max);
/* Sens de variation de f sur [a ; b] : on coupe aux zéros de f', aux valeurs interdites (dénominateur nul,
   puissance négative de 0) et aux bords du domaine (ln, racine), puis on lit le signe de f' au milieu de chaque morceau.
   s : 1 croissante, -1 décroissante, 2 constante, 0 f non définie. lo / hi : borne exclue (« ]0 » ou « 0[ »). */
typedef struct { double x0, x1; int s, lo, hi; } VarSeg;
static int var_def(int f, int df, double x) { return isfinite(ev(f, x)) && isfinite(ev(df, x)); }
static void var_poles(int e, double a, double b, double *pts, char *hole, int *np) {
  if (e < 0 || cst(e) || *np >= 24) return;
  E x = ex[e];
  int den = x.op == '/' ? x.b : x.op == '^' && cst(x.b) && ev(x.b, 0) < 0 ? x.a : x.op == 'T' ? mk('C', x.a, -1) : -1; /* tan u : interdit où cos u = 0 */
  if (den >= 0 && !cst(den)) {
    double z[6];
    int n = roots_on(den, a, b, z, 6);
    for (int i = 0; i < n && *np < 24; i++) { pts[*np] = z[i]; hole[(*np)++] = 2; } /* 2 : valeur interdite, toujours exclue */
  }
  var_poles(x.a, a, b, pts, hole, np);
  var_poles(x.b, a, b, pts, hole, np);
}
static int var_segments(int f, int df, double a, double b, VarSeg *sg, int max) {
  double pts[24], z[8];
  char hole[24] = {0};
  int np = 0;
  pts[np++] = a;
  pts[np++] = b;
  int nz = roots_on(df, a, b, z, 8);
  for (int i = 0; i < nz && np < 24; i++) pts[np++] = z[i];
  var_poles(f, a, b, pts, hole, &np);
  const int steps = 2000; /* bords du domaine : là où f (ou f') cesse d'être définie */
  int d0 = var_def(f, df, a);
  double x0 = a;
  for (int k = 1; k <= steps && np < 24; k++) {
    double x1 = a + (b - a) * k / steps;
    int d1 = var_def(f, df, x1);
    if (d1 != d0) {
      double lo = x0, hi = x1;
      for (int it = 0; it < 60; it++) { double m = (lo + hi) / 2; if (var_def(f, df, m) == d0) lo = m; else hi = m; }
      double x = (lo + hi) / 2;
      if (fabs(x - round(x)) < 1e-6) x = round(x);
      pts[np] = x;
      hole[np++] = 1; /* 1 : bord du domaine, vérifié plus bas */
    }
    d0 = d1;
    x0 = x1;
  }
  for (int i = 1; i < np; i++)
    for (int j = i; j > 0 && pts[j] < pts[j - 1]; j--) { double t = pts[j]; pts[j] = pts[j - 1]; pts[j - 1] = t; char h = hole[j]; hole[j] = hole[j - 1]; hole[j - 1] = h; }
  int m = 0; /* points confondus : un seul, « interdit » si l'un l'est */
  for (int i = 0; i < np; i++) {
    if (m && pts[i] - pts[m - 1] < 1e-9) { if (hole[i] > hole[m - 1]) hole[m - 1] = hole[i]; continue; }
    pts[m] = pts[i];
    hole[m++] = hole[i];
  }
  for (int i = 0; i < m; i++) hole[i] = hole[i] == 2 || !isfinite(ev(f, pts[i])); /* exclue si interdite ou si f n'y existe pas (ln en 0) ; √x en 0 : incluse */
  int n = 0;
  for (int i = 0; i + 1 < m; i++) {
    double mid = (pts[i] + pts[i + 1]) / 2, v = ev(df, mid);
    int sgn = !var_def(f, df, mid) ? 0 : v > 1e-12 ? 1 : v < -1e-12 ? -1 : 2;
    if (n && sg[n - 1].s == sgn && !hole[i]) { sg[n - 1].x1 = pts[i + 1]; sg[n - 1].hi = hole[i + 1]; continue; } /* f' s'annule sans changer de signe */
    if (n < max) sg[n++] = (VarSeg){pts[i], pts[i + 1], sgn, hole[i], hole[i + 1]};
  }
  return n;
}
static const char *var_word(int s) { return s == 1 ? "croissante" : s == -1 ? "décroissante" : s == 2 ? "constante" : "non définie"; }
/* « [-2 ; 0] », « ]0 ; 10] » : intervalle d'un morceau, bornes interdites exclues */
static const char *var_int(const VarSeg *g) {
  char *b = tmpbuf();
  fmt(b, 64, "%s%s ; %s%s", g->lo ? "]" : "[", M(g->x0), M(g->x1), g->hi ? "[" : "]");
  return b;
}

/* ---------- f'(x) factorisée, comme dans les sujets ----------
   « Montrer que f'(x) = (-2x + 6)e^(-0,5x) », « f'(x) = (2x - 3)(2x + 3)/x² » : on cherche f'(x) = Q(x)·e^(ax+b),
   Q(x)/e^(ax+b) ou Q(x)/D(x)², avec Q un polynôme ; Q se trouve en calculant f' en quelques points puis en vérifiant
   ailleurs (coefficients rationnels). Le signe de f' est alors celui de Q, et ses zéros sont exacts. */
static const char *kstr(double k);
typedef struct { int kind; double q[PD], la, lb; int den; char m[60]; } DFact; /* kind 1 ×e^L, 2 /e^L, 3 /D², 4 polynôme */
static int df_find_exp(int i) { /* l'exposant d'un e^(...) de l'expression, ou -1 */
  if (i < 0) return -1;
  E e = ex[i];
  if (e.op == 'E') return e.a;
  if (e.op == '^' && ex[e.a].op == 'e') return e.b;
  if (strchr("+-*/^", e.op)) { int r = df_find_exp(e.a); return r >= 0 ? r : df_find_exp(e.b); }
  if (e.op == 'm') return df_find_exp(e.a);
  return -1;
}
static int df_find_den(int i) { /* un dénominateur polynôme (non constant), ou -1 */
  if (i < 0) return -1;
  E e = ex[i];
  double c[PD];
  if (e.op == '/' && poly(e.b, c) >= 1) return e.b;
  if (e.op == '+' || e.op == '-') { int r = df_find_den(e.a); return r >= 0 ? r : df_find_den(e.b); }
  if (e.op == 'm') return df_find_den(e.a);
  return -1;
}
static double df_mult(const DFact *F, double x) {
  if (F->kind == 1) return exp(-(F->la * x + F->lb));
  if (F->kind == 2) return exp(F->la * x + F->lb);
  if (F->kind == 3) { double d = ev(F->den, x); return d * d; }
  return 1;
}
static int df_fit(int df, DFact *F) { /* Q(x) = f'(x) × multiplicateur : un polynôme de degré ≤ 4 à coefficients simples ? */
  static const double xs[5] = {-2.5, -1.5, -0.5, 0.5, 1.5};
  double A[5][6];
  for (int i = 0; i < 5; i++) {
    double y = ev(df, xs[i]) * df_mult(F, xs[i]);
    if (!isfinite(y)) return 0;
    for (int j = 0, p = 1; j < 5; j++) A[i][j] = (p == 1 && j == 0) ? 1 : pow(xs[i], j);
    A[i][5] = y;
  }
  for (int c = 0; c < 5; c++) { /* Gauss */
    int p = c;
    for (int r = c + 1; r < 5; r++) if (fabs(A[r][c]) > fabs(A[p][c])) p = r;
    for (int k = 0; k < 6; k++) { double t = A[c][k]; A[c][k] = A[p][k]; A[p][k] = t; }
    if (fabs(A[c][c]) < 1e-12) return 0;
    for (int r = 0; r < 5; r++) if (r != c) { double k = A[r][c] / A[c][c]; for (int j = c; j < 6; j++) A[r][j] -= k * A[c][j]; }
  }
  memset(F->q, 0, sizeof F->q);
  for (int i = 0; i < 5; i++) {
    double v = A[i][5] / A[i][i];
    ll p, q;
    if (fabs(v) < 1e-9) v = 0;
    else if (to_frac(v, &p, &q) && q <= 100) v = (double)p / (double)q;
    else if (fabs(v - round(v)) < 1e-7) v = round(v);
    else return 0;
    F->q[i] = v;
  }
  static const double ck[4] = {0.37, 1.73, -2.61, 2.9};
  for (int i = 0; i < 4; i++) {
    double y = ev(df, ck[i]) * df_mult(F, ck[i]), p = 0;
    for (int k = 4; k >= 0; k--) p = p * ck[i] + F->q[k];
    if (!isfinite(y) || fabs(y - p) > 1e-6 * fmax(1, fabs(y))) return 0;
  }
  return pdeg(F->q) >= 0 && (F->q[0] || pdeg(F->q) > 0);
}
static int dfact(int f, int df, DFact *F) {
  memset(F, 0, sizeof *F);
  int L = df_find_exp(f);
  if (L >= 0) { /* exposant affine ax + b */
    double l0 = ev(L, 0), l1 = ev(L, 1), l2 = ev(L, 2);
    if (isfinite(l0) && fabs((l2 - l1) - (l1 - l0)) < 1e-9 && l1 != l0) {
      F->la = l1 - l0, F->lb = l0;
      double lc[PD] = {0};
      lc[0] = F->lb, lc[1] = F->la;
      for (int k = 1; k <= 2; k++) {
        F->kind = k;
        if (df_fit(df, F)) { const char *ls = pstr(lc); fmt(F->m, sizeof F->m, strcmp(ls, "x") ? "e^(%s)" : "e^%s", ls); return 1; }
      }
    }
    return 0;
  }
  int D = df_find_den(f);
  if (D >= 0) {
    double dc[PD];
    poly(D, dc);
    F->kind = 3, F->den = D;
    if (df_fit(df, F)) {
      const char *ds = pstr(dc);
      if (pdeg(dc) == 1 && fabs(dc[1] - 1) < 1e-12 && fabs(dc[0]) < 1e-12) fmt(F->m, sizeof F->m, "x²");
      else fmt(F->m, sizeof F->m, "(%s)²", ds);
      return 1;
    }
    return 0;
  }
  if (poly(df, F->q) >= 0 && pdeg(F->q) <= 4) { F->kind = 4; return 1; }
  return 0;
}
static int df_roots(const DFact *F, double *r) { /* les zéros de Q (degré 1 ou 2), dans l'ordre */
  const double *q = F->q;
  int dg = pdeg(q);
  if (dg == 1) { r[0] = -q[0] / q[1]; return 1; }
  if (dg == 2) {
    double D = q[1] * q[1] - 4 * q[2] * q[0];
    if (D < -1e-12) return 0;
    if (fabs(D) <= 1e-12) { r[0] = -q[1] / (2 * q[2]); return 1; }
    r[0] = (-q[1] - sqrt(D)) / (2 * q[2]), r[1] = (-q[1] + sqrt(D)) / (2 * q[2]);
    if (r[0] > r[1]) { double t = r[0]; r[0] = r[1]; r[1] = t; }
    return 2;
  }
  return 0;
}
static const char *df_qstr(const DFact *F) { /* Q, factorisé si c'est un trinôme à racines simples */
  char *b = tmpbuf();
  double r[2];
  const double *q = F->q;
  if (pdeg(q) == 2 && df_roots(F, r) == 2) {
    ll p0, q0, p1, q1;
    if (to_frac(r[0], &p0, &q0) && to_frac(r[1], &p1, &q1) && q0 <= 24 && q1 <= 24) {
      ll g0 = gcdll(p0 < 0 ? -p0 : p0, q0), g1 = gcdll(p1 < 0 ? -p1 : p1, q1);
      if (g0 > 1) p0 /= g0, q0 /= g0;
      if (g1 > 1) p1 /= g1, q1 /= g1;
      if (!p0) q0 = 1;
      if (!p1) q1 = 1;
      double a = q[2]; /* a(x - r0)(x - r1), en entiers si possible : (2x - 3)(2x + 3) */
      double k0 = (double)q0, k1 = (double)q1, rest = a / (k0 * k1);
      char f0[40], f1[40];
      fmt(f0, sizeof f0, "%sx %s %s", q0 == 1 ? "" : N(k0), p0 > 0 ? "-" : "+", N(fabs((double)p0)));
      fmt(f1, sizeof f1, "%sx %s %s", q1 == 1 ? "" : N(k1), p1 > 0 ? "-" : "+", N(fabs((double)p1)));
      const char *ks = fabs(rest - 1) < 1e-12 ? "" : fabs(rest + 1) < 1e-12 ? "-" : N(rest);
      if (fabs(r[0]) < 1e-12) fmt(b, 64, "%sx(%s)", ks, f1); /* x(x - 1) : le facteur x sans parenthèses */
      else if (fabs(r[1]) < 1e-12) fmt(b, 64, "%sx(%s)", ks, f0);
      else fmt(b, 64, "%s(%s)(%s)", ks, f0, f1);
      return b;
    }
  }
  fmt(b, 64, "%s", pstr(q));
  return b;
}
/* « (-2x + 6)e^(-0,5x) », « (2x - 3)(2x + 3)/x² » ; vide si rien de simple */
static void df_text(const DFact *F, char *out, size_t cap) {
  const char *qs = df_qstr(F);
  int single = pdeg(F->q) == 0 || (qs[0] != '-' && !strchr(qs + 1, ' ')) || (qs[0] == '(' || strchr(qs, ')') == qs + strlen(qs) - 1);
  char qq[80];
  fmt(qq, sizeof qq, single || F->kind == 4 ? "%s" : "(%s)", qs);
  if (F->kind == 1) fmt(out, cap, "%s%s", pdeg(F->q) == 0 && fabs(F->q[0] - 1) < 1e-12 ? "" : qq, F->m);
  else if (F->kind == 2 || F->kind == 3) fmt(out, cap, "%s/%s", qq, F->m);
  else fmt(out, cap, "%s", qs);
}
static void df_sign_text(const DFact *F, char *out, size_t cap) { /* la phrase qui justifie le signe de f' */
  const char *qs = df_qstr(F);
  if (F->kind == 1 || F->kind == 2) fmt(out, cap, "Comme %s > 0 pour tout x, f'(x) est du signe de %s", F->m, qs);
  else if (F->kind == 3) fmt(out, cap, "Comme %s > 0 là où f est définie, f'(x) est du signe de %s", F->m, qs);
  else out[0] = 0;
}
static int df_fval(int f, const DFact *F, double x, char *out, size_t cap) { /* « 8e^(-1.5) + 5 » ; 0 si pas de forme simple */
  if (F->kind != 1 && F->kind != 2) return 0;
  E e = ex[f];
  double C = 0;
  int part = f;
  if ((e.op == '+' || e.op == '-') && ex[e.b].op == 'n') C = e.op == '+' ? ex[e.b].v : -ex[e.b].v, part = e.a;
  else if (e.op == '+' && ex[e.a].op == 'n') C = ex[e.a].v, part = e.b;
  double L = F->la * x + F->lb, P = ev(part, x) / (F->kind == 1 ? exp(L) : exp(-L));
  ll p, q;
  if (!isfinite(P) || !(fabs(P - round(P)) < 1e-9 || (to_frac(P, &p, &q) && q <= 100))) return 0;
  if (fabs(L) < 1e-12 || fabs(P) < 1e-12) return 0; /* (e^0 = 1, ou 0 : la valeur seule suffit) */
  char Ls[24];
  double Le = F->kind == 1 ? L : -L;
  if (fabs(Le - 1) < 1e-12) Ls[0] = 0; /* e^1 = e */
  else fmt(Ls, sizeof Ls, "^(%s)", N(Le));
  fmt(out, cap, "%se%s%s%s", fabs(P - 1) < 1e-12 ? "" : fabs(P + 1) < 1e-12 ? "-" : N(P), Ls, C ? (C > 0 ? " + " : " - ") : "", C ? N(fabs(C)) : "");
  return 1;
}
static void run_deriv(const double *v, const char *const *s, Out *o) {
  cas_reset();
  int f = cas_parse(s[0]);
  CAS_NEED(f);
  double va = isfinite(v[1]) ? v[1] : -10, vb = isfinite(v[2]) ? v[2] : 10;
  NEED(vb > va, "Intervalle : la borne de droite (à) doit être plus grande que celle de gauche (de).");
  VarSeg sg[12];
  int nsg = 0, df0 = -1;
  if (!cst(f)) { /* le résultat d'abord, puis chaque règle */
    df0 = d(f);
    double pc[PD];
    if (!perr) nsg = var_segments(f, df0, va, vb, sg, 12);
    if (!perr) {
      outf(o, "= Les réponses\n! f'(x) = ");
      pr(o, df0);
      outf(o, "\n");
      if (poly(df0, pc) >= 0) {
        char t[200];
        Out w = {t, sizeof t, 0};
        t[0] = 0;
        pr(&w, df0);
        if (strcmp(t, pstr(pc))) outf(o, "Développé : f'(x) = %s\n", pstr(pc));
      }
      DFact F;
      char dtx[120] = "", sgt[200] = "";
      if (dfact(f, df0, &F) && F.kind != 4) {
        df_text(&F, dtx, sizeof dtx), df_sign_text(&F, sgt, sizeof sgt);
        outf(o, "! Factorisée : f'(x) = %s\n%s.\n", dtx, sgt);
      }
      int said = 0; /* le sens de variation, en une phrase (sans les morceaux où f n'existe pas) */
      for (int i = 0; i < nsg; i++)
        if (sg[i].s) outf(o, "%s%s sur %s", said++ ? ", " : "f ", var_word(sg[i].s), var_int(&sg[i]));
      if (said) outf(o, "\n");
      outf(o, "= Pour la copie\nf est dérivable sur son ensemble de définition et, pour tout x, f'(x) = ");
      prv(o, df0);
      outf(o, ".\n");
      if (dtx[0]) outf(o, "Donc f'(x) = %s.\n%s.\n", VS(dtx), VS(sgt));
      for (int i = 0; i < nsg; i++) {
        if (!sg[i].s) continue;
        if (sg[i].s == 2) outf(o, "Sur %s, f'(x) = 0, donc f est constante.\n", VS(var_int(&sg[i])));
        else outf(o, "Sur %s, f'(x) %s 0, donc f est %s.\n", VS(var_int(&sg[i])), sg[i].s > 0 ? ">" : "<", var_word(sg[i].s));
        if (i && sg[i - 1].s * sg[i].s == -1 && !sg[i].lo)
          outf(o, "f' s'annule en changeant de signe en x = %s : f admet un %s local, égal à f(%s) %s %s.\n", CP(sg[i].x0), sg[i - 1].s > 0 ? "maximum" : "minimum", CP(sg[i].x0), EQ(ev(f, sg[i].x0)), VIRG(M(ev(f, sg[i].x0))));
      }
      outf(o, "(Dans la copie, justifie le signe de f'(x) : étude du signe de chaque facteur ou tableau de signes.)\n");
    }
  }
  prl(o, "= Fonction\nf(x) = ", f, "\n");
  if (cst(f)) { outf(o, "f est constante : f'(x) = 0.\n"); return; }
  E e = ex[f];
  int a = e.a, b = e.b, ax = a >= 0 && ex[a].op == 'x';
  outf(o, "= Règle\n");
  switch (e.op) {
    case '+': case '-': outf(o, "Somme : on dérive chaque terme.\n"); sum_terms(o, f, 0); break;
    case 'm': outf(o, "(-u)' = -u' : on garde le signe -.\n"); uline(o, "u", a); break;
    case '*':
      if (cst(a)) { outf(o, "Constante × fonction : (k×u)' = k×u'.\n"); uline(o, "u", b); }
      else { outf(o, "Produit : (u×v)' = u'×v + u×v'.\n"); uline(o, "u", a); uline(o, "v", b); }
      break;
    case '/':
      if (cst(b)) { outf(o, "Divisé par une constante : (u/k)' = u'/k.\n"); uline(o, "u", a); }
      else if (cst(a)) { outf(o, "(k/v)' = -k×v'/v².\n"); uline(o, "v", b); }
      else { outf(o, "Quotient : (u/v)' = (u'v - uv')/v².\n"); uline(o, "u", a); uline(o, "v", b); }
      break;
    case '^':
      if (cst(b) && ax) outf(o, "Puissance : (x^n)' = n×x^(n-1).\n");
      else if (cst(b)) { outf(o, "Puissance d'une fonction : (u^n)' = n×u'×u^(n-1).\n"); uline(o, "u", a); }
      else if (cst(a)) { outf(o, "(a^u)' = ln(a)×u'×a^u.\n"); uline(o, "u", b); }
      else outf(o, "u^v = e^(v×ln(u)) : on dérive cette exponentielle.\n");
      break;
    case 'E':
      if (ax) outf(o, "(e^x)' = e^x.\n");
      else { outf(o, "Exponentielle : (e^u)' = u'×e^u.\n"); uline(o, "u", a); }
      break;
    case 'L':
      if (ax) outf(o, "(ln x)' = 1/x  (pour x > 0).\n");
      else { outf(o, "Logarithme : (ln u)' = u'/u  (où u > 0).\n"); uline(o, "u", a); }
      break;
    case 'S': outf(o, "(sin u)' = u'×cos(u).\n"); if (!ax) uline(o, "u", a); break;
    case 'C': outf(o, "(cos u)' = -u'×sin(u).\n"); if (!ax) uline(o, "u", a); break;
    case 'T': outf(o, "(tan u)' = u'/cos²(u).\n"); if (!ax) uline(o, "u", a); break;
    case 'R': outf(o, "Racine : (√u)' = u'/(2√u)  (où u > 0).\n"); if (!ax) uline(o, "u", a); break;
    case 'x': outf(o, "(x)' = 1.\n"); break;
  }
  int df = d(f);
  NEED(!perr, "Expression trop longue.");
  prl(o, "= Résultat\nf'(x) = ", df, "\n");
  double c[PD];
  if (poly(df, c) >= 0) { /* forme développée si elle est différente */
    char t[200];
    Out w = {t, sizeof t, 0};
    t[0] = 0;
    pr(&w, df);
    if (strcmp(t, pstr(c))) outf(o, "Développé : f'(x) = %s\n", pstr(c));
  } else if (ex[df].op == '/' && poly(ex[df].a, c) >= 0 && ex[ex[df].a].op != 'n') { /* numérateur réduit, s'il change */
    char t[200], r[200];
    Out w = {t, sizeof t, 0}, wr = {r, sizeof r, 0};
    t[0] = r[0] = 0;
    pr(&w, ex[df].a);
    const char *ps = pstr(c);
    if (strcmp(t, ps)) {
      outf(&wr, strchr(ps, ' ') ? "(%s)/" : "%s/", ps);
      prp(&wr, ex[df].b, 3);
      outf(o, "Réduit : f'(x) = %s\n", r);
    }
  } else factor_out(o, df);
  if (perr) outf(o, "! Expression trop longue : résultat incomplet.\n");
  if (nsg && df0 >= 0) { /* signe de f', puis variations de f */
    outf(o, "= Sens de variation sur [%s ; %s]\nOn étudie le signe de f'(x) :\n", N(va), N(vb));
    for (int i = 0; i < nsg; i++) {
      if (!sg[i].s) outf(o, "- sur %s : f n'est pas définie\n", var_int(&sg[i]));
      else if (sg[i].s == 2) outf(o, "- sur %s : f'(x) = 0 donc f constante\n", var_int(&sg[i]));
      else outf(o, "- sur %s : f'(x) %s 0 donc f %s %s\n", var_int(&sg[i]), sg[i].s > 0 ? ">" : "<", var_word(sg[i].s), sg[i].s > 0 ? "↗" : "↘");
      if (i && sg[i - 1].s * sg[i].s == -1 && !sg[i].lo) { /* f' change de signe en un point où f existe : extremum local */
        double x = sg[i].x0;
        outf(o, "! %s local en x %s %s : f(x) %s %s\n", sg[i - 1].s > 0 ? "Maximum" : "Minimum", EQ(x), M(x), EQ(ev(f, x)), M(ev(f, x)));
      }
    }
    outf(o, "En clair : f'(x) > 0, la courbe monte ; f'(x) < 0, elle descend.\n");
    if (!isfinite(v[1]) && !isfinite(v[2])) outf(o, "(Étude sur [-10 ; 10] : change les bornes avec les champs de et à.)\n");
  }
}

static void run_dev(const double *v, const char *const *s, Out *o) {
  (void)v;
  cas_reset();
  int f = cas_parse(s[0]);
  CAS_NEED(f);
  prl(o, "= Expression\nA = ", f, "\n");
  double c[PD];
  int dg = poly(f, c);
  NEED(dg >= 0, "Seulement les polynômes en x (pas de ln, e^x, √, ni de x au dénominateur), degré 8 au plus.");
  outf(o, "= Développé et réduit\nA = %s\n", pstr(c));
  outf(o, "Degré %d.\n", dg);
  outf(o, "Méthode : on enlève les parenthèses (distributivité, identités remarquables), puis on regroupe les termes de même degré.\n");
  outf(o, "Vérification en x = 1 : l'expression de départ et le résultat valent tous les deux %s.\n", N(ev(f, 1)));
  if (dg == 2) outf(o, "Pour le factoriser : le calculateur Second degré, avec a = %s, b = %s, c = %s.\n", N(c[2]), N(c[1]), N(c[0]));
  COPIE_BEGIN
  outf(W, "A = "); prv(W, f);
  outf(W, "\nOn développe (distributivité, identités remarquables) puis on réduit en regroupant les termes de même degré :\nA = %s.\n", VS(pstr(c)));
  COPIE_END
  answers(o, "! A = %s\n", pstr(c));
}

static void run_equa(const double *v, const char *const *s, Out *o) {
  (void)v;
  cas_reset();
  int L = cas_parse(s[0]), R = s[1][0] ? cas_parse(s[1]) : num(0);
  CAS_NEED(L);
  CAS_NEED(R);
  outf(o, "= Équation\n");
  pr(o, L);
  prl(o, " = ", R, "\n");
  int f = mk('-', L, R);
  double c[PD];
  int dg = poly(f, c);
  if (dg >= 0 && dg <= 2) {
    outf(o, "= Tout du même côté\n%s = 0\n", pstr(c));
    if (dg == 0) {
      COPIE_BEGIN
      prv(W, L); outf(W, " = "); prv(W, R);
      outf(W, "\n⇔ %s = 0 (on passe tout dans le membre de gauche : les termes en x s'annulent).\n", VS(pstr(c)));
      outf(W, fabs(c[0]) < 1e-12 ? "Cette égalité est toujours vraie, donc tout réel x est solution : S = R.\n"
                                 : "Cette égalité est toujours fausse, donc l'équation n'a pas de solution : S est vide.\n");
      COPIE_END
      if (fabs(c[0]) < 1e-12) { outf(o, "0 = 0 : tout réel x est solution.\n"); answers(o, "! S = R : tout réel x est solution.\n"); }
      else { outf(o, "%s = 0 est impossible : aucune solution.\n", N(c[0])); answers(o, "! Aucune solution : S est vide.\n"); }
      return;
    }
    if (dg == 1) {
      double r[PD] = {0};
      r[1] = c[1];
      outf(o, "= 1er degré\n%s = %s\n", pstr(r), N(-c[0]));
      outf(o, "On divise les deux membres par %s :\nx = %s / %s\n", N(c[1]), N(-c[0]), N(c[1]));
      outf(o, "! x = %s\nS = { %s }\n", N(-c[0] / c[1]), N(-c[0] / c[1]));
      outf(o, "= Vérification\nEn x = %s : gauche = %s et droite = %s.\n", N(-c[0] / c[1]), N(ev(L, -c[0] / c[1])), N(ev(R, -c[0] / c[1])));
      COPIE_BEGIN
      double x0 = -c[0] / c[1];
      prv(W, L); outf(W, " = "); prv(W, R);
      outf(W, "\n⇔ %s = 0\n", VS(pstr(c)));
      outf(W, "⇔ %s = %s\n", VS(lin3(c[1], 0, 0, "x", "", "")), CP(-c[0]));
      outf(W, "⇔ x = %s / %s\n⇔ x = %s\n", CP(-c[0]), CPP(c[1]), CP(x0));
      outf(W, "L'équation admet une unique solution : S = { %s }.\n", CP(x0));
      COPIE_END
      answers(o, "! x = %s\nS = { %s }\n", N(-c[0] / c[1]), N(-c[0] / c[1]));
      return;
    }
    outf(o, "2nd degré : a = %s, b = %s, c = %s.\n", N(c[2]), N(c[1]), N(c[0]));
    double w[3] = {c[2], c[1], c[0]};
    run_secdeg(w, s, o);
    { /* le second degré a écrit « Les réponses » après nos étapes : on les remonte en tête */
      char *bf = o->buf, *ans = strstr(bf, "\n= Les réponses\n");
      if (ans) {
        ans++;
        char *nx = strstr(ans + 1, "\n= ");
        size_t len = nx ? (size_t)(nx + 1 - ans) : strlen(ans);
        if (nx || ans[len - 1] == '\n') {
          char *lo = bf, *mid = ans, *hi = ans + len;
          for (char *x = lo, *y = mid - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
          for (char *x = mid, *y = hi - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
          for (char *x = lo, *y = hi - 1; x < y; x++, y--) { char t = *x; *x = *y; *y = t; }
        }
      }
    }
    return;
  }
  outf(o, "= Résolution approchée\n");
  if (dg > 2) outf(o, "Degré %d : pas de formule au lycée.\n", dg);
  outf(o, "On cherche où (gauche) - (droite) change de signe entre -100 et 100, puis on resserre par dichotomie.\n");
  int found = 0;
  char sols[160] = "";
  size_t sl = 0;
  double h = 0.05, x0 = -100, f0 = ev(f, x0);
  for (int k = 1; k <= 4000 && found < 8; k++) {
    double x1 = -100 + k * h, f1 = ev(f, x1);
    if (isfinite(f0) && isfinite(f1) && (f0 == 0 || f0 * f1 < 0)) {
      double lo = x0, hi = x1, flo = f0;
      for (int it = 0; it < 60 && f0 != 0; it++) {
        double m = (lo + hi) / 2, fm = ev(f, m);
        if (flo * fm <= 0) hi = m;
        else { lo = m; flo = fm; }
      }
      double r = f0 == 0 ? x0 : (lo + hi) / 2;
      if (fabs(ev(f, r)) < 1e-6) { /* sinon : saut (pôle), pas une solution */
        char t[32];
        fmt_g(t, fabs(r) < 1e-10 ? 0 : r, 8);
        outf(o, "- x ≈ %s\n", t);
        if (found < 6 && sl < sizeof sols - 24) sl += fmt(sols + sl, sizeof sols - sl, "%sx ≈ %s", found ? " ; " : "", G(fabs(r) < 1e-10 ? 0 : r));
        found++;
      }
    }
    x0 = x1;
    f0 = f1;
  }
  COPIE_BEGIN
  outf(W, "On ne sait pas résoudre cette équation de façon exacte au lycée (degré %d ou fonction non polynôme).\n", dg > 2 ? dg : 0);
  outf(W, found ? "À la calculatrice, on obtient des valeurs approchées des solutions : %s.\n" : "À la calculatrice, on ne trouve aucune solution entre -100 et 100.\n", VS(sols));
  outf(W, "On écrit dans la copie : \"à l'aide de la calculatrice, on conjecture que...\", sans prétendre à une valeur exacte.\n");
  COPIE_END
  if (!found) { outf(o, "Aucune solution trouvée entre -100 et 100.\n"); answers(o, "! Aucune solution trouvée entre -100 et 100.\n"); }
  else {
    outf(o, "! %d solution%s trouvée%s (valeurs approchées).\n", found, found > 1 ? "s" : "", found > 1 ? "s" : "");
    answers(o, "! %s\n%d solution%s entre -100 et 100 (valeurs approchées).\n", sols, found, found > 1 ? "s" : "");
  }
}


/* Compare deux courbes en étudiant le signe de f(x)-g(x). */
static void relative_quadratic_sign_table(Out *o, double a, double r1, double r2) {
  sign_table_two_roots(o, "h(x)", a, r1, r2);
}

static void relative_conclusion(Out *o, int sign, int equality_only) {
  if (equality_only) {
    outf(o, "Les courbes sont confondues : f(x) = g(x) pour tout réel x.\n");
  } else if (sign > 0) {
    outf(o, "Conclusion : f(x)-g(x) > 0 ; la courbe Cf est au-dessus de Cg.\n");
  } else if (sign < 0) {
    outf(o, "Conclusion : f(x)-g(x) < 0 ; la courbe Cf est en dessous de Cg.\n");
  }
}

static void relative_point(Out *o, int f, int g, double x) {
  double yf = ev(f, x), yg = ev(g, x);
  outf(o, "Intersection : x = %s ; y = f(x) = %s ; g(x) = %s.\n", N(x), N(yf), N(yg));
  outf(o, "Vérification : f(x)-g(x) = %s.\n", N(yf-yg));
}

/* Racines réelles d'un polynôme cubique, avec leurs multiplicités. */
static int cubic_real_roots(double A, double B, double C, double D,
                            double roots[3], int mult[3]) {
  double a=B/A, b=C/A, c=D/A;
  double p=b-a*a/3.0;
  double q=2.0*a*a*a/27.0-a*b/3.0+c;
  double half=q/2.0, third=p/3.0;
  double delta=half*half+third*third*third;
  double tol=1e-12*(fabs(half*half)+fabs(third*third*third)+1.0);
  double shift=a/3.0;
  int n=0;
  if (delta > tol) {
    double sd=sqrt(delta);
    roots[0]=cbrt(-half+sd)+cbrt(-half-sd)-shift;
    mult[0]=1; n=1;
  } else if (delta < -tol) {
    double radius=2.0*sqrt(-third);
    double arg=(-half)/sqrt(-(third*third*third));
    if (arg>1) arg=1;
    if (arg< -1) arg=-1;
    double theta=acos(arg)/3.0;
    const double twopi=6.28318530717958647692;
    for (int k=0;k<3;k++) {
      roots[k]=radius*cos(theta-twopi*k/3.0)-shift;
      mult[k]=1;
    }
    n=3;
  } else {
    double u=cbrt(-half);
    if (fabs(p)<1e-10 && fabs(q)<1e-10) {
      roots[0]=-shift; mult[0]=3; n=1;
    } else {
      roots[0]=2*u-shift; mult[0]=1;
      roots[1]=-u-shift; mult[1]=2;
      n=2;
    }
  }
  for (int i=0;i<n;i++) for (int j=i+1;j<n;j++) if (roots[j]<roots[i]) {
    double tr=roots[i]; roots[i]=roots[j]; roots[j]=tr;
    int tm=mult[i]; mult[i]=mult[j]; mult[j]=tm;
  }
  return n;
}

static void relative_cubic_sign_table(Out *o, double A,
                                      const double roots[3],
                                      const int mult[3], int n) {
  outf(o, "= Tableau de signes de h(x)\nx       ]-∞");
  for (int i=0;i<n;i++) outf(o, " | %s", N(roots[i]));
  outf(o, " | +∞\nh(x)    %s", A>0?"-":"+");
  int sign=A>0?-1:1;
  for (int i=0;i<n;i++) {
    if (mult[i]%2) sign=-sign;
    outf(o, " | 0 | %s", sign>0?"+":"-");
  }
  outf(o, "\n");
}

static void relative_cubic_conclusion(Out *o, double A,
                                      const double roots[3],
                                      const int mult[3], int n) {
  int sign=A>0?-1:1;
  outf(o, "= Position relative par intervalles\n");
  for (int i=0;i<=n;i++) {
    if (i==0) outf(o, "Sur ]-∞ ; %s[, ", N(roots[0]));
    else if (i==n) outf(o, "Sur ]%s ; +∞[, ", N(roots[n-1]));
    else outf(o, "Sur ]%s ; %s[, ", N(roots[i-1]), N(roots[i]));
    outf(o, "Cf est %s de Cg.\n", sign>0?"au-dessus":"en dessous");
    if (i<n && mult[i]%2) sign=-sign;
  }
  outf(o, "Intersections aux abscisses :");
  for (int i=0;i<n;i++) outf(o, " %s", N(roots[i]));
  outf(o, ".\n");
  for (int i=0;i<n;i++) if (mult[i]%2==0)
    outf(o, "À x = %s, les courbes se touchent sans se traverser.\n", N(roots[i]));
}

static void run_relative(const double *v, const char *const *s, Out *o) {
  (void)v;
  cas_reset();
  int f = cas_parse(s[0]);
  CAS_NEED(f);
  int g = cas_parse(s[1]);
  CAS_NEED(g);
  double cf[PD] = {0}, cg[PD] = {0};
  int df = poly(f, cf), dg = poly(g, cg);
  NEED(df >= 0 && df <= 8 && dg >= 0 && dg <= 8, "Entre deux fonctions polynômes de degré 8 maximum.");
  int h = mk('-', f, g);
  double c[PD] = {0};
  int dh = poly(h, c);
  NEED(dh >= 0 && dh <= 3, "La différence f(x)-g(x) doit être un polynôme de degré 0, 1, 2 ou 3.");
  dg = dh;
  outf(o, "= Fonctions étudiées\n");
  prl(o, "f(x) = ", f, "\n");
  prl(o, "g(x) = ", g, "\n");
  outf(o, "= Différence\nPour comparer les courbes, on étudie h(x) = f(x) - g(x).\n");
  outf(o, "h(x) = %s\n", pstr(c));
  outf(o, "Si h(x)>0, Cf est au-dessus ; si h(x)<0, Cf est en dessous.\n");
  outf(o, "Les fonctions peuvent être de degré supérieur si les termes de plus haut degré s'annulent dans f-g.\n");
  if (dg == 0) {
    if (fabs(c[0]) < 1e-12) {
      outf(o, "h(x)=0 pour tout x : les deux courbes sont confondues.\n");
      outf(o, "= Tableau de signes de h(x)\nx       ]-∞ ; +∞[\nh(x)    0\n");
      relative_conclusion(o, 0, 1);
      COPIE_BEGIN
      outf(W, "Pour comparer Cf et Cg, on étudie le signe de f(x) - g(x) = %s.\n", VS(pstr(c)));
      if (fabs(c[0]) < 1e-12) outf(W, "f(x) - g(x) = 0 pour tout x, donc les courbes sont confondues.\n");
      else outf(W, "f(x) - g(x) = %s %s 0 pour tout x, donc Cf est %s de Cg.\n", CP(c[0]), c[0] > 0 ? ">" : "<", c[0] > 0 ? "au-dessus" : "en dessous");
      COPIE_END
      answers(o, "! Cf et Cg sont confondues : f(x) = g(x) pour tout x.\n");
    } else {
      outf(o, "h(x) est une constante non nulle : aucune intersection.\n");
      sign_table_no_roots(o, "h(x)", c[0] > 0 ? 1 : -1);
      relative_conclusion(o, c[0] > 0 ? 1 : -1, 0);
      COPIE_BEGIN
      outf(W, "Pour comparer Cf et Cg, on étudie le signe de f(x) - g(x) = %s.\n", VS(pstr(c)));
      if (fabs(c[0]) < 1e-12) outf(W, "f(x) - g(x) = 0 pour tout x, donc les courbes sont confondues.\n");
      else outf(W, "f(x) - g(x) = %s %s 0 pour tout x, donc Cf est %s de Cg.\n", CP(c[0]), c[0] > 0 ? ">" : "<", c[0] > 0 ? "au-dessus" : "en dessous");
      COPIE_END
      answers(o, "! Cf est toujours %s de Cg (aucune intersection).\n", c[0] > 0 ? "au-dessus" : "en dessous");
    }
    return;
  }
  if (dg == 1) {
    double r = -c[0] / c[1];
    outf(o, "= Intersection\nh(x)=0\n%s x = -(%s)\nx = -(%s)/(%s) = %s\n", N(c[1]), N(c[0]), N(c[0]), N(c[1]), N(r));
    relative_point(o, f, g, r);
    sign_table_linear(o, "h(x)", c[1], r);
    outf(o, "= Comparaison\nPour x < %s : h(x) est %s.\nPour x > %s : h(x) est %s.\n", N(r), c[1] > 0 ? "négatif" : "positif", N(r), c[1] > 0 ? "positif" : "négatif");
    outf(o, "Donc Cf est %s avant l'intersection, puis %s après.\n", c[1] > 0 ? "en dessous de Cg" : "au-dessus de Cg", c[1] > 0 ? "au-dessus de Cg" : "en dessous de Cg");
    COPIE_BEGIN
    outf(W, "Pour comparer Cf et Cg, on étudie le signe de f(x) - g(x) = %s.\n", VS(pstr(c)));
    outf(W, "%s %s 0 ⇔ x %s %s.\n", VS(pstr(c)), ">", c[1] > 0 ? ">" : "<", CP(r));
    outf(W, "Donc Cf est au-dessus de Cg pour x %s %s, en dessous pour x %s %s, et les courbes se coupent en x = %s.\n", c[1] > 0 ? ">" : "<", CP(r), c[1] > 0 ? "<" : ">", CP(r), CP(r));
    COPIE_END
    answers(o, "! Cf est %s de Cg sur ]-∞ ; %s[, %s sur ]%s ; +∞[\nLes courbes se coupent en x = %s.\n", c[1] > 0 ? "en dessous" : "au-dessus", N(r),
            c[1] > 0 ? "au-dessus" : "en dessous", N(r), N(r));
    return;
  }
  if (dg == 3) {
    double roots[3]={0};
    int mult[3]={0};
    int nr=cubic_real_roots(c[3],c[2],c[1],c[0],roots,mult);
    outf(o, "= Équation cubique h(x)=0\nLe polynôme est de degré 3 ; ses racines réelles sont calculées numériquement.\n");
    if (nr==1) outf(o, "Une racine réelle : x = %s.\n", N(roots[0]));
    else if (nr==2) outf(o, "Deux racines réelles distinctes, dont une racine double.\n");
    else outf(o, "Trois racines réelles distinctes.\n");
    for (int i=0;i<nr;i++) {
      if (mult[i] > 1) outf(o, "Racine x%d = %s (multiplicité %d)\n", i+1, N(roots[i]), mult[i]);
      else outf(o, "Racine x%d = %s\n", i+1, N(roots[i]));
      relative_point(o,f,g,roots[i]);
    }
    relative_cubic_sign_table(o,c[3],roots,mult,nr);
    relative_cubic_conclusion(o,c[3],roots,mult,nr);
    {
      char xs[96] = "";
      size_t k = 0;
      for (int i = 0; i < nr; i++) k += fmt(xs + k, sizeof xs - k, "%s%s", i ? " ; " : "", N(roots[i]));
      answers(o, "! Intersections en x = %s\nAvant la première, Cf est %s de Cg ; le tableau de signes donne la suite.\n", xs,
              c[3] > 0 ? "en dessous" : "au-dessus");
    }
    return;
  }
  double a = c[2], b = c[1], cc = c[0];
  double D = b*b - 4*a*cc;
  outf(o, "= Discriminant\nΔ = b² - 4ac\n  = (%s)² - 4 × (%s) × (%s)\n  = %s\n", N(b), N(a), N(cc), N(D));
  if (D > 0) {
    double sd = sqrt(D), r1 = (-b-sd)/(2*a), r2 = (-b+sd)/(2*a);
    if (r1 > r2) { double t = r1; r1 = r2; r2 = t; }
    outf(o, "Δ > 0 : deux intersections.\nx1 = (-b - √Δ)/(2a) = %s\nx2 = (-b + √Δ)/(2a) = %s\n", N(r1), N(r2));
    relative_point(o, f, g, r1);
    relative_point(o, f, g, r2);
    relative_quadratic_sign_table(o, a, r1, r2);
    outf(o, "= Conclusion par intervalles\n");
    if (a > 0) {
      outf(o, "Sur ]-∞ ; %s[ et ]%s ; +∞[, h(x)>0 : Cf est au-dessus de Cg.\n", N(r1), N(r2));
      outf(o, "Sur ]%s ; %s[, h(x)<0 : Cf est en dessous de Cg.\nAux abscisses %s et %s, les courbes se coupent.\n", N(r1), N(r2), N(r1), N(r2));
      COPIE_BEGIN
      outf(W, "Pour comparer Cf et Cg, on étudie le signe de h(x) = f(x) - g(x) = %s.\n", VS(pstr(c)));
      outf(W, "C'est un trinôme : Δ = %s > 0, il a deux racines x1 = %s et x2 = %s.\n", CP(D), CP(r1), CP(r2));
      outf(W, "Il est du signe de a = %s à l'extérieur des racines. Donc Cf est %s de Cg pour x < %s ou x > %s,\n", CP(a), a > 0 ? "au-dessus" : "en dessous", CP(r1), CP(r2));
      outf(W, "%s pour %s < x < %s ; les courbes se coupent en x = %s et x = %s.\n", a > 0 ? "en dessous" : "au-dessus", CP(r1), CP(r2), CP(r1), CP(r2));
      COPIE_END
      answers(o, "! Cf au-dessus de Cg sur ]-∞ ; %s[ et ]%s ; +∞[\n! Cf en dessous de Cg sur ]%s ; %s[\nIntersections en x = %s et x = %s.\n", N(r1), N(r2), N(r1), N(r2), N(r1), N(r2));
    } else {
      outf(o, "Sur ]-∞ ; %s[ et ]%s ; +∞[, h(x)<0 : Cf est en dessous de Cg.\n", N(r1), N(r2));
      outf(o, "Sur ]%s ; %s[, h(x)>0 : Cf est au-dessus de Cg.\nAux abscisses %s et %s, les courbes se coupent.\n", N(r1), N(r2), N(r1), N(r2));
      COPIE_BEGIN
      outf(W, "Pour comparer Cf et Cg, on étudie le signe de h(x) = f(x) - g(x) = %s.\n", VS(pstr(c)));
      outf(W, "C'est un trinôme : Δ = %s > 0, il a deux racines x1 = %s et x2 = %s.\n", CP(D), CP(r1), CP(r2));
      outf(W, "Il est du signe de a = %s à l'extérieur des racines. Donc Cf est %s de Cg pour x < %s ou x > %s,\n", CP(a), a > 0 ? "au-dessus" : "en dessous", CP(r1), CP(r2));
      outf(W, "%s pour %s < x < %s ; les courbes se coupent en x = %s et x = %s.\n", a > 0 ? "en dessous" : "au-dessus", CP(r1), CP(r2), CP(r1), CP(r2));
      COPIE_END
      answers(o, "! Cf en dessous de Cg sur ]-∞ ; %s[ et ]%s ; +∞[\n! Cf au-dessus de Cg sur ]%s ; %s[\nIntersections en x = %s et x = %s.\n", N(r1), N(r2), N(r1), N(r2), N(r1), N(r2));
    }
  } else if (D == 0) {
    double r = -b/(2*a);
    outf(o, "Δ = 0 : une racine double.\nx0 = -b/(2a) = %s\n", N(r));
    relative_point(o, f, g, r);
    sign_table_double_root(o, "h(x)", a, r);
    outf(o, "Avant et après x = %s, h(x) est %s.\n", N(r), a > 0 ? "positif" : "négatif");
    outf(o, "Les courbes se touchent en x = %s sans se traverser.\n", N(r));
    relative_conclusion(o, a > 0 ? 1 : -1, 0);
    COPIE_BEGIN
    outf(W, "On étudie le signe de h(x) = f(x) - g(x) = %s. C'est un trinôme de discriminant Δ = 0 : il a une racine double x0 = %s.\n", VS(pstr(c)), CP(r));
    outf(W, "Il est du signe de a = %s et ne s'annule qu'en x0 : Cf est %s de Cg, et les courbes se touchent en x = %s.\n", CP(a), a > 0 ? "au-dessus" : "en dessous", CP(r));
    COPIE_END
    answers(o, "! Cf est %s de Cg partout\nElles se touchent en x = %s, sans se traverser.\n", a > 0 ? "au-dessus" : "en dessous", N(r));
  } else {
    outf(o, "Δ < 0 : aucune intersection réelle.\n");
    sign_table_no_roots(o, "h(x)", a > 0 ? 1 : -1);
    outf(o, "Le trinôme garde toujours le signe de a : %s.\n", a > 0 ? "positif" : "négatif");
    relative_conclusion(o, a > 0 ? 1 : -1, 0);
    COPIE_BEGIN
    outf(W, "On étudie le signe de h(x) = f(x) - g(x) = %s. C'est un trinôme de discriminant Δ = %s < 0 : il ne s'annule jamais.\n", VS(pstr(c)), CP(D));
    outf(W, "Il garde le signe de a = %s : Cf est toujours %s de Cg, sans point d'intersection.\n", CP(a), a > 0 ? "au-dessus" : "en dessous");
    COPIE_END
    answers(o, "! Cf est toujours %s de Cg (aucune intersection).\n", a > 0 ? "au-dessus" : "en dessous");
  }
}

/* Étude de fonction polynomiale : domaine, zéros, signe, dérivée et variations. */
static const char *DEC(double x) {
  char *b = tmpbuf();
  fmt_g(b, x, 10);
  return b;
}


/* k×π/12 simplifié : 4 -> "π/3", -2 -> "-π/6", 10 -> "5π/6", 0 -> "0" */
static const char *pi_str(int k) {
  char *b = tmpbuf();
  if (k == 0) return "0";
  int d = 12, g = (int)gcdll(k, d), n = k / g;
  d /= g;
  char num[12];
  if (n == 1) fmt(num, sizeof num, "π");
  else if (n == -1) fmt(num, sizeof num, "-π");
  else fmt(num, sizeof num, "%dπ", n);
  if (d == 1) fmt(b, 64, "%s", num);
  else fmt(b, 64, "%s/%d", num, d);
  return b;
}

/* Trigonométrie de première spécialité : cercle trigonométrique et équations. */
static void run_trigo1(const double *v, const char *const *s, Out *o) {
  (void)s;
  const double pi = PI, twopi = 2.0 * PI, eps = 1e-9;
  double a = v[0];
  NEED(isfinite(v[1]) && v[1] >= 1 && v[1] <= 3 && v[1] == floor(v[1]),
       "Choisis 1 pour cos, 2 pour sin ou 3 pour tan.");
  int mode_id = (int)v[1];
  const char *mode = mode_id == 1 ? "cos" : mode_id == 2 ? "sin" : "tan";
  NEED(isfinite(a) && fabs(a) <= 1e6, "Entre un angle a en radians (valeur finie, |a| <= 1 000 000).");

  static const char *const sins[12] = {"0", "1/2", "√3/2", "1", "√3/2", "1/2", "0", "-1/2", "-√3/2", "-1", "-√3/2", "-1/2"};
  static const char *const coss[12] = {"1", "√3/2", "1/2", "0", "-1/2", "-√3/2", "-1", "-√3/2", "-1/2", "0", "1/2", "√3/2"};
  static const char *const tans[12] = {"0", "√3/3", "√3", "non définie", "-√3", "-√3/3", "0", "√3/3", "√3", "non définie", "-√3", "-√3/3"};
  double sn = sin(a), cs = cos(a), tn = NAN;
  if (fabs(sn) < eps) sn = 0; /* sin(π) vaut 0, pas 1.2×10^-16 */
  if (fabs(cs) < eps) cs = 0;
  if (fabs(cs) > eps) tn = sn / cs;
  double r = remainder(a, twopi); /* représentant dans [-pi ; pi] */
  if (fabs(r) < eps) r = 0;
  if (fabs(fabs(r) - pi) < eps) r = copysign(pi, r);

  /* Angle multiple de π/12 : on l'écrit avec π (π/3 plutôt que 1.047197551) */
  char ra[24], aa[24], pa[24], ma[24]; /* a, angle principal, π - a, -a */
  {
    double qa = a / (PI / 12), qr = r / (PI / 12);
    int exact = fabs(qa - round(qa)) < 1e-8 && fabs(qa) < 1e6, ka = (int)round(qa);
    if (exact) {
      fmt(aa, sizeof aa, "%s", pi_str(ka));
      fmt(pa, sizeof pa, "%s", pi_str(12 - ka));
      fmt(ma, sizeof ma, "%s", pi_str(-ka));
    } else {
      fmt(aa, sizeof aa, "%s", G(a));
      fmt(pa, sizeof pa, "π - %s", G(a));
      fmt(ma, sizeof ma, "%s", G(-a));
    }
    if (fabs(qr - round(qr)) < 1e-8) fmt(ra, sizeof ra, "%s", pi_str((int)round(qr)));
    else fmt(ra, sizeof ra, "%s", G(r));
  }
  outf(o, "= Angle et cercle trigonométrique\na = %s rad %s %s°\n", aa, EQ(a * 180 / PI), G(a * 180 / PI));
  outf(o, "Conversion : degrés = radians × 180/π.\n");
  outf(o, "Un tour complet vaut 2π rad. L'angle principal (entre -π et π) est %s rad.\n", ra);
  outf(o, "Sur le cercle : cos(a) est l'abscisse et sin(a) l'ordonnée.\n");
  outf(o, "= Valeurs trigonométriques\nsin(a) %s %s\ncos(a) %s %s\n", EQ(sn), G(sn), EQ(cs), G(cs));
  if (isfinite(tn)) outf(o, "tan(a) = sin(a)/cos(a) %s %s\n", EQ(tn), G(tn));
  else outf(o, "tan(a) est non définie : cos(a) = 0.\n");
  const char *xs = NULL, *xc = NULL, *xt = NULL; /* valeurs exactes, si a est un angle remarquable */

  /* Valeurs exactes usuelles pour les angles multiples de π/6. */
  {
    double q = r / (pi / 6.0);
    int k = (int)llround(q);
    double q4 = r / (pi / 4.0);
    int k4 = (int)llround(q4);
    if (fabs(q4 - k4) < 1e-8 && (k4 & 1)) { /* π/4, 3π/4... : √2/2 */
      xs = sn > 0 ? "√2/2" : "-√2/2";
      xc = cs > 0 ? "√2/2" : "-√2/2";
      xt = sn * cs > 0 ? "1" : "-1";
      outf(o, "Valeurs exactes (angle remarquable) : sin(a) = %s ; cos(a) = %s ; tan(a) = %s.\n", xs, xc, xt);
    } else if (fabs(q - k) < 1e-8) {
      int j = k % 12; if (j < 0) j += 12;
      xs = sins[j]; xc = coss[j]; xt = tans[j];
      outf(o, "Valeurs exactes (angle remarquable) : sin(a) = %s ; cos(a) = %s ; tan(a) = %s.\n", xs, xc, xt);
    }
  }

  { /* angles associés : les formules du cours, appliquées à a */
    char c1[24], s1[24], mc[24], ms[24];
    if (xs) { fmt(c1, sizeof c1, "%s", xc); fmt(s1, sizeof s1, "%s", xs); }
    else { fmt(c1, sizeof c1, "%s", G(cs)); fmt(s1, sizeof s1, "%s", G(sn)); }
    fmt(mc, sizeof mc, "%s", !strcmp(c1, "0") ? "0" : c1[0] == '-' ? c1 + 1 : "-");
    if (mc[0] == '-' && !mc[1]) fmt(mc, sizeof mc, "-%s", c1);
    fmt(ms, sizeof ms, "%s", !strcmp(s1, "0") ? "0" : s1[0] == '-' ? s1 + 1 : "-");
    if (ms[0] == '-' && !ms[1]) fmt(ms, sizeof ms, "-%s", s1);
    outf(o, "= Angles associés\n");
    outf(o, "cos(-a) = cos a = %s ; sin(-a) = -sin a = %s\n", c1, ms);
    outf(o, "cos(π - a) = -cos a = %s ; sin(π - a) = sin a = %s\n", mc, s1);
    outf(o, "cos(π + a) = -cos a = %s ; sin(π + a) = -sin a = %s\n", mc, ms);
    outf(o, "cos(π/2 - a) = sin a = %s ; sin(π/2 - a) = cos a = %s\n", s1, c1);
    outf(o, "cos(π/2 + a) = -sin a = %s ; sin(π/2 + a) = cos a = %s\n", ms, c1);
  }
  outf(o, "= Équation trigonométrique\n");
  char sol[96];
  if (!strcmp(mode, "cos")) {
    outf(o, "On résout cos(x) = cos(a), avec a = %s.\n", aa);
    outf(o, "Deux points du cercle ont la même abscisse : a et -a.\n");
    if (sn == 0) fmt(sol, sizeof sol, "x = %s + 2kπ, k entier (a et -a sont le même point)", aa);
    else fmt(sol, sizeof sol, "x = %s + 2kπ ou x = %s + 2kπ, k entier", aa, ma);
  } else if (!strcmp(mode, "sin")) {
    outf(o, "On résout sin(x) = sin(a), avec a = %s.\n", aa);
    outf(o, "Deux points du cercle ont la même ordonnée : a et π - a.\n");
    if (cs == 0) fmt(sol, sizeof sol, "x = %s + 2kπ, k entier (a et π - a sont le même point)", aa);
    else fmt(sol, sizeof sol, "x = %s + 2kπ ou x = %s + 2kπ, k entier", aa, pa);
  } else {
    outf(o, "On résout tan(x) = tan(a), avec a = %s.\n", aa);
    if (isfinite(tn)) fmt(sol, sizeof sol, "x = %s + kπ, k entier", aa);
    else fmt(sol, sizeof sol, "Pas d'équation : tan(a) n'est pas définie.");
  }
  outf(o, "! %s\n", sol);
  if (!strcmp(mode, "cos") && fabs(r) > eps && fabs(fabs(r) - PI) > eps) {
    char nr[26];
    fmt(nr, sizeof nr, ra[0] == '-' ? "%s" : "-%s", ra[0] == '-' ? ra + 1 : ra);
    outf(o, "Dans ]-π ; π] : x = %s ou x = %s.\n", ra, nr);
  }
  outf(o, "Rappel : pour une solution dans un intervalle donné, garder uniquement les valeurs qui appartiennent à cet intervalle.\n");
  COPIE_BEGIN
  if (xs) outf(W, "a = %s est un angle remarquable. Sur le cercle trigonométrique, cos(a) = %s et sin(a) = %s,\ndonc tan(a) = sin(a) / cos(a) = %s.\n", VS(aa), xc, xs, xt);
  else outf(W, "À la calculatrice (en radians) : cos(a) ≈ %s et sin(a) ≈ %s.\n", VIRG(G(cs)), VIRG(G(sn)));
  if (!strcmp(mode, "cos")) outf(W, "cos(x) = cos(a) ⇔ x = a + 2kπ ou x = -a + 2kπ, avec k entier.\n");
  else if (!strcmp(mode, "sin")) outf(W, "sin(x) = sin(a) ⇔ x = a + 2kπ ou x = π - a + 2kπ, avec k entier.\n");
  else outf(W, "tan(x) = tan(a) ⇔ x = a + kπ, avec k entier.\n");
  outf(W, "Les solutions sont : %s.\n", VS(sol));
  COPIE_END
  if (xs) answers(o, "! cos(a) = %s ; sin(a) = %s ; tan(a) = %s\n%s\n", xc, xs, xt, sol);
  else answers(o, "! cos(a) ≈ %s ; sin(a) ≈ %s%s%s\n%s\n", G(cs), G(sn), isfinite(tn) ? " ; tan(a) ≈ " : "", isfinite(tn) ? G(tn) : "", sol);
}

/* ======================= Trigonométrie : le reste du chapitre ======================= */

/* Valeur d'une saisie sans x : "√(3)/2", "-1/2", "π/3", "0.4" ; NAN si incomprise */
static double cval(const char *s) {
  if (!s || !*s || strchr(s, 'x')) return NAN;
  cas_reset();
  int i = cas_parse(s);
  return i < 0 ? NAN : ev(i, 0);
}

/* x écrit comme un multiple simple de π : π/6, -5π/6, 37π/6 ; sinon un décimal */
static const char *pi_frac(double x) {
  char *b = tmpbuf();
  double q = x / PI;
  if (fabs(q) < 1e-10) return "0";
  for (ll d = 1; d <= 24; d++) {
    double n = round(q * (double)d);
    if (fabs(q * (double)d - n) < 1e-8 && fabs(n) < 1e6) {
      ll p = (ll)n, g = gcdll(p, d), dd = d / g;
      p /= g;
      char num[24];
      if (p == 1) fmt(num, sizeof num, "π");
      else if (p == -1) fmt(num, sizeof num, "-π");
      else fmt(num, sizeof num, "%lldπ", p);
      if (dd == 1) fmt(b, 64, "%s", num);
      else fmt(b, 64, "%s/%lld", num, dd);
      return b;
    }
  }
  return G(x);
}
static int is_pi_frac(double x) {
  double q = x / PI;
  if (fabs(q) < 1e-10) return 1;
  for (int d = 1; d <= 24; d++) if (fabs(q * d - round(q * d)) < 1e-8 && fabs(q * d) < 1e6) return 1;
  return 0;
}
/* « π/3 » ou « ≈ 1.159 » : une valeur d'angle lisible, exacte si possible */
static const char *ang(double x) {
  if (is_pi_frac(x)) return pi_frac(x);
  char *b = tmpbuf();
  fmt(b, 64, "≈ %s", G(x));
  return b;
}

/* √(x2) écrit exactement si x2 est une fraction : 16/25 -> 4/5, 1/2 -> √2/2, 24/25 -> 2√6/5 ; sign = -1 pour le négatif */
static const char *sqrt_frac(double x2, int sign) {
  char *b = tmpbuf();
  ll p = 0, q = 1;
  if (x2 < 1e-12) return "0";
  int ok = is_int(x2) ? (p = (ll)x2, q = 1, 1) : to_frac(x2, &p, &q);
  if (!ok || p <= 0 || q > 10000) {
    /* valeurs exactes classiques avec deux racines : cos et sin de π/12, 5π/12, π/5, 2π/5, π/8, 3π/8 */
    static const struct { double v; const char *s; } R[] = {
      {0.96592582628906829, "(√6 + √2)/4"}, {0.25881904510252076, "(√6 - √2)/4"}, {0.80901699437494742, "(√5 + 1)/4"},
      {0.30901699437494742, "(√5 - 1)/4"}, {0.95105651629515357, "√(10 + 2√5)/4"}, {0.58778525229247313, "√(10 - 2√5)/4"},
      {0.92387953251128676, "√(2 + √2)/2"}, {0.38268343236508977, "√(2 - √2)/2"}};
    double r = sqrt(x2);
    for (unsigned i = 0; i < sizeof R / sizeof R[0]; i++)
      if (fabs(r - R[i].v) < 1e-9) { fmt(b, 64, "%s%s", sign < 0 ? "-" : "", R[i].s); return b; }
    fmt(b, 64, "%s%s", sign < 0 ? "-" : "", G(r));
    return b;
  }
  ll g = gcdll(p, q); p /= g; q /= g;
  ll k, m; /* √(p/q) = √(pq)/q = k√m/q */
  sq_extract(p * q, &k, &m);
  ll g2 = gcdll(k, q), kk = k / g2, qq = q / g2;
  char num[32];
  if (m == 1) fmt(num, sizeof num, "%lld", kk);
  else if (kk == 1) fmt(num, sizeof num, "√%lld", m);
  else fmt(num, sizeof num, "%lld√%lld", kk, m);
  if (qq == 1) fmt(b, 64, "%s%s", sign < 0 ? "-" : "", num);
  else fmt(b, 64, "%s%s/%lld", sign < 0 ? "-" : "", num, qq);
  return b;
}

/* k écrit joliment : 1/2, √3/2, -√2/2, ou tel quel */
static const char *kstr(double k) {
  if (fabs(k) < 1e-12) return "0";
  if (is_int(k)) return N(k);
  ll p, q;
  if (to_frac(k, &p, &q) && q <= 100) { char *b = tmpbuf(); ll g = gcdll(p, q); fmt(b, 64, "%lld/%lld", p / g, q / g); return b; }
  if (to_frac(k * k, &p, &q) && q <= 100) return sqrt_frac(k * k, k < 0 ? -1 : 1);
  const char *r = sqrt_frac(k * k, k < 0 ? -1 : 1); /* (valeurs à deux racines : (√6 - √2)/4...) */
  if (strchr(r, '(')) return r;
  static const struct { double v; const char *s; } Q2[] = { /* leurs carrés */
    {0.066987298107780677, "(2 - √3)/4"}, {0.93301270189221932, "(2 + √3)/4"}, {0.65450849718747373, "(3 + √5)/8"},
    {0.34549150281252629, "(5 - √5)/8"}, {0.09549150281252629, "(3 - √5)/8"}, {0.90450849718747373, "(5 + √5)/8"},
    {0.85355339059327378, "(2 + √2)/4"}, {0.14644660940672624, "(2 - √2)/4"}};
  for (unsigned i = 0; i < sizeof Q2 / sizeof Q2[0]; i++) if (fabs(k - Q2[i].v) < 1e-9) return Q2[i].s;
  return N(k);
}

static const char *const FN[] = {"", "cos", "sin", "tan"};
static double trig(int f, double x) { return f == 1 ? cos(x) : f == 2 ? sin(x) : tan(x); }

typedef struct { double lo, hi; int lc, hc; } Piece;

/* Une partie de solution : [a ; b], ]a ; b[, {a} */
static void piece_str(char *b, size_t cap, const Piece *p, const char *const *lo_s, const char *const *hi_s) {
  if (fabs(p->hi - p->lo) < 1e-12) fmt(b, cap, "{%s}", *lo_s);
  else fmt(b, cap, "%s%s ; %s%s", p->lc ? "[" : "]", *lo_s, *hi_s, p->hc ? "]" : "[");
}

/* Équation et inéquation : cos x = k, sin x < k, tan x ≥ k... sur R, ]-π ; π] ou [0 ; 2π[ */
/* ---- Équation et inéquation : A·f(ax + b)ⁿ + B (f = cos, sin ou tan ; n = 1 ou 2), comparé à k, sur R,
   ]-π ; π] ou [0 ; 2π[ ; avec le détail (on isole, le carré, u = ax + b, l'angle de base, retour à x) et un graphique. */
TrigGraph trig_graph;
const char *trig_pi(double x) { return is_pi_frac(x) ? pi_frac(x) : G(x); }

typedef struct { int f, p; double A, a, b, B; } TrigExpr;
static double tx_g(const TrigExpr *t, double x) { double g = trig(t->f, t->a * x + t->b); return t->p == 2 ? g * g : g; }
static double tx_eval(const TrigExpr *t, double x) { return t->A * tx_g(t, x) + t->B; }

static int tx_walk(int i, int *trig_n, int *gi) { /* compte les sin/cos/tan ; faux s'il y en a un dans un autre */
  if (i < 0) return 1;
  char op = ex[i].op;
  if (op == 'S' || op == 'C' || op == 'T') {
    int before = *trig_n;
    (*trig_n)++, *gi = i;
    int n2 = 0, g2 = -1;
    tx_walk(ex[i].a, &n2, &g2);
    return n2 == 0 && before == 0;
  }
  if (op == 'n' || op == 'x' || op == 'p' || op == 'e') return 1;
  return tx_walk(ex[i].a, trig_n, gi) && tx_walk(ex[i].b, trig_n, gi);
}
static int tx_square(int i, int gi) { /* g^2 quelque part dans l'arbre */
  if (i < 0) return 0;
  if (ex[i].op == '^' && ex[i].a == gi && ex[i].b >= 0 && ex[i].b >= 0 && ex[ex[i].b].op == 'n' && ex[ex[i].b].v == 2) return 1;
  if (ex[i].op == 'S' || ex[i].op == 'C' || ex[i].op == 'T' || ex[i].op == 'n' || ex[i].op == 'x') return 0;
  return tx_square(ex[i].a, gi) || tx_square(ex[i].b, gi);
}
/* « sin^2(2x) », « sin²(2x) » -> « (sin(2x))^2 » */
static void tx_prep(const char *in, char *out, size_t cap) {
  size_t n = 0;
  while (*in && n + 8 < cap) {
    const char *f = NULL;
    if (!strncmp(in, "sin", 3) || !strncmp(in, "cos", 3) || !strncmp(in, "tan", 3)) f = in;
    if (f && f[3] == '(') { /* « sin(ARG)^2 » : le calcul formel lirait sin(ARG²) */
      const char *r = f + 4, *e = r;
      int depth = 1;
      while (*e && depth) { if (*e == '(') depth++; else if (*e == ')') depth--; if (depth) e++; }
      int sq = *e == ')' ? (!strncmp(e + 1, "^2", 2) ? 2 : !strncmp(e + 1, "²", 2) ? 2 : 0) : 0;
      if (sq && n + (size_t)(e - r) + 12 < cap) {
        out[n++] = '(';
        for (const char *c = f; c <= e; c++) out[n++] = *c;
        out[n++] = ')', out[n++] = '^', out[n++] = '2';
        in = e + 1 + sq;
        continue;
      }
    }
    if (f) {
      const char *q = f + 3;
      int sq = !strncmp(q, "^2", 2) ? 2 : !strncmp(q, "²", 2) ? 2 : 0;
      if (sq && q[sq] == '(') {
        const char *r = q + sq + 1;
        int depth = 1;
        const char *e = r;
        while (*e && depth) { if (*e == '(') depth++; else if (*e == ')') depth--; if (depth) e++; }
        if (*e == ')' && n + (size_t)(e - r) + 12 < cap) { /* « (sin( » + l'argument + « ))^2 » */
          out[n++] = '(';
          for (int k = 0; k < 3; k++) out[n++] = f[k];
          out[n++] = '(';
          for (const char *c = r; c < e; c++) out[n++] = *c;
          out[n++] = ')', out[n++] = ')', out[n++] = '^', out[n++] = '2';
          in = e + 1;
          continue;
        }
      }
    }
    if (!strncmp(in, "²", 2)) { out[n++] = '^'; out[n++] = '2'; in += 2; continue; }
    out[n++] = *in++;
  }
  out[n] = 0;
}
static int tx_parse(const char *s, TrigExpr *t) {
  memset(t, 0, sizeof *t);
  t->A = 1, t->a = 1, t->p = 1;
  if (s[0] >= '1' && s[0] <= '3' && !s[1]) { t->f = s[0] - '0'; return 1; } /* l'ancien choix : 1 cos, 2 sin, 3 tan */
  char buf[FIELD_LEN + 16];
  tx_prep(s, buf, sizeof buf);
  cas_reset();
  int r = cas_parse(buf);
  if (r < 0) return 0;
  int n = 0, gi = -1;
  if (!tx_walk(r, &n, &gi) || n != 1) return 0;
  t->f = ex[gi].op == 'C' ? 1 : ex[gi].op == 'S' ? 2 : 3;
  int arg = ex[gi].a;
  double b = ev(arg, 0), a = ev(arg, 1) - b;
  if (!isfinite(a) || fabs(a) < 1e-12 || fabs(ev(arg, 2.5) - (b + 2.5 * a)) > 1e-9 || fabs(ev(arg, -1.7) - (b - 1.7 * a)) > 1e-9) return 0;
  t->a = a, t->b = b, t->p = tx_square(r, gi) ? 2 : 1;
  /* f(x) = A·g + B : deux points pour A et B, les autres pour vérifier */
  static const double xs[] = {0.31, 1.13, 2.27, -0.71, 0.57, -1.9};
  double g1 = NAN, e1 = 0, g2 = NAN, e2 = 0;
  for (int i = 0; i < 6; i++) {
    double g = tx_g(t, xs[i]), e = ev(r, xs[i]);
    if (!isfinite(g) || fabs(g) > 50 || !isfinite(e)) continue;
    if (isnan(g1)) g1 = g, e1 = e;
    else if (isnan(g2) && fabs(g - g1) > 0.05) g2 = g, e2 = e;
  }
  if (isnan(g2)) return 0;
  t->A = (e1 - e2) / (g1 - g2), t->B = e1 - t->A * g1;
  if (fabs(t->A) < 1e-9) return 0;
  for (int i = 0; i < 6; i++) {
    double g = tx_g(t, xs[i]), e = ev(r, xs[i]);
    if (!isfinite(g) || fabs(g) > 50) continue;
    if (fabs(e - (t->A * g + t->B)) > 1e-7 * (1 + fabs(e))) return 0;
  }
  if (fabs(t->A - round(t->A)) < 1e-9) t->A = round(t->A);
  if (fabs(t->B - round(t->B)) < 1e-9) t->B = round(t->B);
  return 1;
}
/* « 2x + π/3 », « x », « -3x » */
static void tx_arg(char *b, size_t cap, double a, double c) {
  size_t n;
  if (a == 1) n = fmt(b, cap, "x");
  else if (a == -1) n = fmt(b, cap, "-x");
  else n = fmt(b, cap, "%sx", N(a));
  if (fabs(c) > 1e-12) fmt(b + n, cap - n, " %s %s", c > 0 ? "+" : "-", trig_pi(fabs(c)));
}
/* « 3cos²(2x) + 1 » */
static void tx_str(char *b, size_t cap, const TrigExpr *t, const char *arg) {
  size_t n = fmt(b, cap, "%s%s%s(%s)", t->A == 1 ? "" : t->A == -1 ? "-" : N(t->A), FN[t->f], t->p == 2 ? "²" : "", arg);
  if (fabs(t->B) > 1e-12) fmt(b + n, cap - n, " %s %s", t->B > 0 ? "+" : "-", N(fabs(t->B)));
}
/* « π/6 + 2kπ », ou « 2kπ » quand le premier terme est nul */
static const char *plus_k(double a, const char *k) {
  char *b = tmpbuf();
  if (fabs(a) < 1e-12) fmt(b, 64, "%s", k);
  else fmt(b, 64, "%s + %s", trig_pi(a), k);
  return b;
}
/* « k × 2π/3 » écrit « 2kπ/3 » */
static const char *kper(double P) {
  char *b = tmpbuf();
  const char *s = pi_frac(P), *pi = strstr(s, "π");
  if (!pi) { fmt(b, 64, "k × %s", s); return b; }
  size_t n = (size_t)(pi - s);
  memcpy(b, s, n);
  b[n] = 'k';
  fmt(b + n + 1, 63 - n, "%s", pi);
  return b;
}

static void run_trigeq(const double *v, const char *const *s, Out *o) {
  TrigExpr T;
  trig_graph.on = 0;
  NEED(tx_parse(s[0], &T), "Écris une expression avec un seul sin, cos ou tan, comme sin(2x), cos(x - π/4)^2 ou 2sin(3x) + 1.");
  NEED(is_int(v[1]) && v[1] >= 1 && v[1] <= 5, "Signe : 1 pour =, 2 pour <, 3 pour ≤, 4 pour >, 5 pour ≥.");
  double K = cval(s[2]);
  NEED(isfinite(K) && fabs(K) < 1e6, "Écris le nombre k (ex : 1/2, √(3)/2, -√(2)/2, 0.4).");
  /* l'intervalle : 1, 2, 3, ou écrit directement : [π ; 5π], ]-π ; 3π]... */
  double clo = 0, chi = 0;
  int clc = 1, chc = 1, custom = s[3][0] == '[' || s[3][0] == ']';
  if (custom) {
    char a_[48], b_[48];
    const char *sc = strchr(s[3], ';');
    size_t L3 = strlen(s[3]);
    NEED(sc && L3 >= 4 && (s[3][L3 - 1] == ']' || s[3][L3 - 1] == '['), "Intervalle : écris par exemple [π ; 5π] ou ]-π ; 3π] (touche ; avec alpha).");
    size_t la = (size_t)(sc - s[3]) - 1, lb = L3 - (size_t)(sc - s[3]) - 2;
    NEED(la < sizeof a_ && lb < sizeof b_, "Intervalle trop long.");
    memcpy(a_, s[3] + 1, la), a_[la] = 0, memcpy(b_, sc + 1, lb), b_[lb] = 0;
    clo = cval(a_), chi = cval(b_), clc = s[3][0] == '[', chc = s[3][L3 - 1] == ']';
    NEED(isfinite(clo) && isfinite(chi) && clo < chi && chi - clo < 200, "Intervalle : deux bornes, la plus petite d'abord (ex : [-π ; 3π]).");
  } else NEED(is_int(v[3]) && v[3] >= 1 && v[3] <= 3, "Intervalle : 1 = R ; 2 = ]-π ; π] ; 3 = [0 ; 2π[ ; ou écris-le : [π ; 5π].");
  int f = T.f, rel = (int)v[1], iv = custom ? 4 : (int)v[3];
  static const char *const RS[] = {"", "=", "<", "≤", ">", "≥"};
  char ksb[40];
  fmt(ksb, sizeof ksb, "%s", kstr(K)); /* (kstr écrit dans un tampon tournant : on garde une copie) */
  const char *fn = FN[f], *ks = ksb;
  int simple = T.a == 1 && fabs(T.b) < 1e-12, plain = simple && T.A == 1 && fabs(T.B) < 1e-12 && T.p == 1;
  char arg[48], ex_s[96], gu[24];
  tx_arg(arg, sizeof arg, T.a, T.b);
  tx_str(ex_s, sizeof ex_s, &T, arg);
  fmt(gu, sizeof gu, "%s(%s)", fn, simple ? "x" : "u");
  char gu2[28]; /* sin²(u) */
  fmt(gu2, sizeof gu2, "%s²(%s)", fn, simple ? "x" : "u");
  /* l'intervalle de travail ; sur R : une période en u (]-π ; π], ou ]-π/2 ; π/2[ pour tan), ramenée à x */
  double lo, hi;
  int lc, hc;
  if (iv == 1) {
    double ulo = f == 3 ? -PI / 2 : -PI, uhi = -ulo;
    int ulc = 0, uhc = f != 3;
    double x1 = (ulo - T.b) / T.a, x2 = (uhi - T.b) / T.a;
    if (T.a > 0) lo = x1, hi = x2, lc = ulc, hc = uhc;
    else lo = x2, hi = x1, lc = uhc, hc = ulc;
  } else if (iv == 4) lo = clo, hi = chi, lc = clc, hc = chc;
  else lo = iv == 3 ? 0 : -PI, hi = iv == 3 ? 2 * PI : PI, lc = iv == 3, hc = iv != 3;
  char I_s[64];
  fmt(I_s, sizeof I_s, "%s%s ; %s%s", lc ? "[" : "]", trig_pi(lo), trig_pi(hi), hc ? "]" : "[");
  double P = (f == 3 ? PI : 2 * PI) / fabs(T.a); /* période de u, vue en x */

  outf(o, "= Ce qu'on résout\n%s %s %s, ", ex_s, RS[rel], ks);
  if (iv == 1) outf(o, "x réel.\nOn cherche sur une période, %s, puis on ajoute %s.\n", I_s, kper(P));
  else outf(o, "x dans %s.\n", I_s);

  /* on isole f(u) (ou f²(u)) */
  double K1 = (K - T.B) / T.A;
  int rel1 = rel;
  if (T.A < 0 && rel != 1) rel1 = rel == 2 ? 4 : rel == 3 ? 5 : rel == 4 ? 2 : 3;
  char gs[32];
  fmt(gs, sizeof gs, "%s%s(%s)", fn, T.p == 2 ? "²" : "", simple ? "x" : arg);
  if (T.A != 1 || fabs(T.B) > 1e-12) {
    outf(o, "= On isole %s\n", gs);
    outf(o, "%s %s %s ⇔ %s %s (%s %s %s) / %s = %s\n", ex_s, RS[rel], ks, gs, RS[rel1], ks, T.B >= 0 ? "-" : "+", N(fabs(T.B)), N(T.A), kstr(K1));
    if (T.A < 0 && rel != 1) outf(o, "On divise par %s < 0 : le sens de l'inégalité change.\n", N(T.A));
  }
  /* les valeurs de f(u) : une seule, ou ±√k' avec le carré */
  double cs[2];
  int nc = 0;
  if (T.p == 2) {
    outf(o, "= Le carré\n");
    if (K1 < -1e-12) outf(o, "Un carré n'est jamais négatif : %s = %s est impossible.\n", gu2, kstr(K1));
    else if (fabs(K1) < 1e-12) { cs[nc++] = 0; outf(o, "%s = 0 ⇔ %s = 0\n", gu2, gu); }
    else {
      cs[nc++] = sqrt(K1), cs[nc++] = -sqrt(K1);
      outf(o, "%s = %s ⇔ %s = %s ou %s = %s\n", gu2, kstr(K1), gu, kstr(cs[0]), gu, kstr(cs[1]));
    }
  } else cs[nc++] = K1;
  if (!simple) {
    outf(o, "= On pose u = %s\n", arg);
    outf(o, "On résout d'abord en u, puis on revient à x.\n");
    if (iv != 1) outf(o, "Quand x parcourt %s, u parcourt de %s à %s.\n", I_s, trig_pi(T.a * lo + T.b), trig_pi(T.a * hi + T.b));
  }
  /* angles de base et familles de solutions en x : x = (base - b)/a + k·P */
  double fam[8];
  int nf = 0, any = 0, exact = 1;
  outf(o, "= L'angle de base\n");
  for (int i = 0; i < nc; i++) {
    double c = cs[i], al;
    if (f != 3 && fabs(c) > 1 + 1e-12) { outf(o, "%s = %s n'a pas de solution : %s est toujours entre -1 et 1.\n", gu, kstr(c), fn); continue; }
    any = 1;
    al = f == 1 ? acos(fmax(-1, fmin(1, c))) : f == 2 ? asin(fmax(-1, fmin(1, c))) : atan(c);
    if (is_pi_frac(al)) outf(o, "%s(%s) = %s (valeur remarquable).\n", fn, pi_frac(al), kstr(c));
    else {
      exact = 0;
      outf(o, "Pas une valeur remarquable : α = arc%s(%s) ≈ %s rad.\n", fn, kstr(c), G(al));
      outf(o, "Sur la NumWorks : shift puis %s donne a%s ; vérifier que l'unité d'angle est le radian.\n", fn, fn);
    }
    double us[2] = {al, f == 1 ? -al : PI - al};
    int nu = f == 3 ? 1 : 2;
    if (f == 1 && nf + nu <= 8 && plain) outf(o, "Deux points du cercle ont l'abscisse %s : α et -α.\n", kstr(c));
    if (f == 2 && nf + nu <= 8 && plain) outf(o, "Deux points du cercle ont l'ordonnée %s : α et π - α.\n", kstr(c));
    if (f == 3 && plain) outf(o, "tan a pour période π : un seul angle par demi-tour.\n");
    for (int w = 0; w < nu && nf < 8; w++) {
      double x0 = (us[w] - T.b) / T.a;
      int dup = 0;
      for (int j = 0; j < nf; j++) dup |= fabs(remainder(fam[j] - x0, P)) < 1e-9;
      if (!dup) fam[nf++] = x0;
    }
    { /* les solutions de cette valeur, en u (ou en x quand u = x) */
      const char *vn = simple ? "x" : "u";
      outf(o, "%s = %s ⇔ %s = %s", gu, kstr(c), vn, plus_k(us[0], f == 3 ? "kπ" : "2kπ"));
      if (nu == 2 && fabs(remainder(us[1] - us[0], 2 * PI)) > 1e-9) outf(o, " ou %s = %s", vn, plus_k(us[1], "2kπ"));
      outf(o, "\n");
    }
  }
  if (!simple && nf) {
    outf(o, "= Retour à x\n");
    for (int j = 0; j < nf; j++)
      outf(o, "%s = %s ⇔ x = %s\n", arg, plus_k(fam[j] * T.a + T.b, f == 3 ? "kπ" : "2kπ"), plus_k(fam[j], kper(P)));
  }
  /* période plus courte quand les familles se répètent (sin²x = 1/2 : x = π/4 + kπ/2) */
  double Pr = P;
  for (int m = 0; m < 3 && nf >= 2 && nf % 2 == 0; m++) {
    double h = Pr / 2;
    int ok = 1;
    for (int j = 0; j < nf && ok; j++) {
      int found = 0;
      for (int i = 0; i < nf; i++) found |= fabs(remainder(fam[i] - fam[j] - h, Pr)) < 1e-9;
      ok = found;
    }
    if (!ok) break;
    int keep = 0;
    for (int j = 0; j < nf; j++) {
      int dup = 0;
      for (int i = 0; i < keep; i++) dup |= fabs(remainder(fam[i] - fam[j], h)) < 1e-9;
      if (!dup) fam[keep++] = fam[j];
    }
    nf = keep, Pr = h;
  }
  for (int j = 0; j < nf; j++) { fam[j] = remainder(fam[j], Pr); if (fabs(fam[j] + Pr / 2) < 1e-9) fam[j] += Pr; }
  if (Pr < P - 1e-9 && rel == 1 && iv == 1) {
    outf(o, "= On regroupe\nCes solutions reviennent tous les %s :", pi_frac(Pr));
    for (int j = 0; j < nf; j++) outf(o, "%s x = %s", j ? " ou" : "", plus_k(fam[j], kper(Pr)));
    outf(o, ".\n");
  }

  /* toutes les racines dans l'intervalle de travail */
  double r[48];
  int nr = 0;
  for (int j = 0; j < nf; j++)
    for (int t = (int)floor((lo - fam[j]) / Pr) - 1; t <= (int)ceil((hi - fam[j]) / Pr) + 1 && nr < 48; t++) {
      double x = fam[j] + t * Pr;
      int in = (x > lo + 1e-9 || (lc && fabs(x - lo) < 1e-9)) && (x < hi - 1e-9 || (hc && fabs(x - hi) < 1e-9));
      int dup = 0;
      for (int q = 0; q < nr; q++) dup |= fabs(r[q] - x) < 1e-9;
      if (in && !dup) r[nr++] = x;
    }
  for (int i = 0; i < nr; i++) for (int j = i + 1; j < nr; j++) if (r[j] < r[i]) { double t = r[i]; r[i] = r[j]; r[j] = t; }

  char sol[360] = "";
  size_t L = 0;
  Piece Pc[32];
  int np = 0;
  if (rel == 1) {
    outf(o, "= Les solutions\n");
    if (!nf) L += fmt(sol + L, sizeof sol - L, "Aucune solution");
    else if (iv == 1) {
      if (plain && f == 1 && nf == 2) outf(o, "cos x = cos α ⇔ x = α + 2kπ ou x = -α + 2kπ.\n");
      if (plain && f == 2 && nf == 2) outf(o, "sin x = sin α ⇔ x = α + 2kπ ou x = π - α + 2kπ.\n");
      if (plain && f == 3) outf(o, "tan x = tan α ⇔ x = α + kπ.\n");
      for (int j = 0; j < nf && L < sizeof sol - 60; j++)
        L += fmt(sol + L, sizeof sol - L, "%sx %s %s", j ? " ou " : "", exact ? "=" : "≈", plus_k(fam[j], kper(Pr)));
      L += fmt(sol + L, sizeof sol - L, ", k entier");
    } else {
      L += fmt(sol + L, sizeof sol - L, exact ? "S = {" : "S ≈ {");
      for (int i = 0; i < nr && L < sizeof sol - 30; i++) L += fmt(sol + L, sizeof sol - L, "%s%s", i ? " ; " : "", trig_pi(r[i]));
      L += fmt(sol + L, sizeof sol - L, "}");
      if (!nr) { L = 0; L += fmt(sol, sizeof sol, "Aucune solution dans %s", I_s); }
      else { /* les valeurs de k, comme on les cherche sur une copie */
        outf(o, "On garde les solutions qui sont dans %s :\n", I_s);
        for (int j = 0; j < nf; j++) {
          outf(o, "- x = %s :", plus_k(fam[j], kper(Pr)));
          int any_k = 0;
          for (int t = (int)floor((lo - fam[j]) / Pr) - 1; t <= (int)ceil((hi - fam[j]) / Pr) + 1; t++) {
            double x = fam[j] + t * Pr;
            int in = (x > lo + 1e-9 || (lc && fabs(x - lo) < 1e-9)) && (x < hi - 1e-9 || (hc && fabs(x - hi) < 1e-9));
            if (in) outf(o, "%s k = %d donne %s", any_k++ ? " ;" : "", t, trig_pi(x));
          }
          outf(o, any_k ? ".\n" : " aucune valeur de k ne convient.\n");
        }
      }
    }
    outf(o, "! %s\n", sol);
  } else {
    /* inéquation : on découpe aux racines (et aux valeurs interdites de tan), on teste chaque morceau */
    double B[64];
    int nb = 0;
    B[nb++] = lo;
    for (int i = 0; i < nr; i++) B[nb++] = r[i];
    if (f == 3) /* tan(ax + b) non définie quand ax + b = π/2 + kπ */
      for (int t = -64; t <= 64 && nb < 62; t++) { double z = (PI / 2 + t * PI - T.b) / T.a; if (z > lo + 1e-9 && z < hi - 1e-9) B[nb++] = z; }
    B[nb++] = hi;
    for (int i = 0; i < nb; i++) for (int j = i + 1; j < nb; j++) if (B[j] < B[i]) { double t = B[i]; B[i] = B[j]; B[j] = t; }
    int strict = rel == 2 || rel == 4;
    #define SAT(y) (rel == 2 ? (y) < K - 1e-12 : rel == 3 ? (y) <= K + 1e-12 : rel == 4 ? (y) > K + 1e-12 : (y) >= K - 1e-12)
    #define FORBID(z) (f == 3 && fabs(cos(T.a * (z) + T.b)) < 1e-9)
    for (int i = 0; i + 1 < nb; i++) {
      double a = B[i], b = B[i + 1];
      if (b - a < 1e-9) continue;
      if (!SAT(tx_eval(&T, (a + b) / 2))) continue;
      int ca = !FORBID(a) && (fabs(a - lo) < 1e-9 ? lc : !strict), cb = !FORBID(b) && (fabs(b - hi) < 1e-9 ? hc : !strict);
      if (np && fabs(Pc[np - 1].hi - a) < 1e-9 && !FORBID(a) && (Pc[np - 1].hc || !strict)) { Pc[np - 1].hi = b; Pc[np - 1].hc = cb; continue; }
      if (np < 32) Pc[np++] = (Piece){a, b, ca, cb};
    }
    if (!strict)
      for (int i = 0; i < nr; i++) {
        int seen = 0;
        for (int j = 0; j < np; j++) seen |= r[i] >= Pc[j].lo - 1e-9 && r[i] <= Pc[j].hi + 1e-9;
        if (!seen && np < 32) {
          int at = np;
          while (at > 0 && Pc[at - 1].lo > r[i]) { Pc[at] = Pc[at - 1]; at--; }
          Pc[at] = (Piece){r[i], r[i], 1, 1};
          np++;
        }
      }
    #undef SAT
    #undef FORBID
    if (plain) {
      outf(o, "= Lecture sur le cercle\n");
      if (f == 1) outf(o, "cos x est l'abscisse : on garde les points %s la droite x = %s.\n", rel <= 3 ? "à gauche de" : "à droite de", ks);
      else if (f == 2) outf(o, "sin x est l'ordonnée : on garde les points %s la droite y = %s.\n", rel <= 3 ? "sous" : "au-dessus de", ks);
      else outf(o, "tan est croissante sur chaque ]-π/2 + kπ ; π/2 + kπ[ : on part de α et on va %s.\n", rel <= 3 ? "vers la gauche" : "vers la droite");
    } else outf(o, "= Le signe, morceau par morceau\nOn coupe %s aux solutions de l'équation, puis on teste une valeur dans chaque morceau.\n", I_s);
    outf(o, "= Les solutions\n");
    if (!np) L += fmt(sol + L, sizeof sol - L, "Aucune solution");
    for (int i = 0; i < np && L < sizeof sol - 50; i++) {
      const char *a = trig_pi(Pc[i].lo), *b = trig_pi(Pc[i].hi);
      char t[80];
      piece_str(t, sizeof t, &Pc[i], &a, &b);
      L += fmt(sol + L, sizeof sol - L, "%s%s", i ? " ∪ " : "S = ", t);
    }
    if (iv == 1 && np) L += fmt(sol + L, sizeof sol - L, ", à %s près", kper(P));
    outf(o, "! %s\n", sol);
    if (np && !exact) outf(o, "Les bornes non exactes sont arrondies.\n");
  }

  /* le graphique : la courbe, la droite y = k, les solutions ; repère choisi pour bien voir (pas orthonormé) */
  {
    TrigGraph *g = &trig_graph;
    memset(g, 0, sizeof *g);
    g->on = 1, g->kind = GR_TRIG, g->f = f, g->p = T.p, g->A = T.A, g->a = T.a, g->b = T.b, g->B = T.B, g->K = K, g->rel = rel;
    g->lo = lo, g->hi = hi;
    for (int i = 0; i < nr && i < 48; i++) g->u.t.r[g->nr++] = r[i];
    for (int i = 0; i < np && i < 32; i++) g->u.t.plo[g->np] = Pc[i].lo, g->u.t.phi[g->np++] = Pc[i].hi;
    double y0 = fmin(K, 0), y1 = fmax(K, 0);
    for (int i = 0; i <= 200; i++) {
      double y = tx_eval(&T, lo + (hi - lo) * i / 200);
      if (!isfinite(y) || (f == 3 && fabs(y - K) > 4)) continue;
      y0 = fmin(y0, y), y1 = fmax(y1, y);
    }
    if (f == 3) y0 = fmax(y0, fmin(K, 0) - 3), y1 = fmin(y1, fmax(K, 0) + 3);
    if (y1 - y0 < 1e-9) y0 -= 1, y1 += 1;
    double pad = (y1 - y0) * 0.1;
    g->ylo = y0 - pad, g->yhi = y1 + pad;
    static const double xst[] = {1.0 / 12, 1.0 / 6, 1.0 / 4, 1.0 / 3, 1.0 / 2, 1, 2, 4, 8}, yst[] = {0.1, 0.2, 0.25, 0.5, 1, 2, 5, 10, 20};
    g->xstep = 8 * PI;
    for (int i = 0; i < 9; i++) if ((hi - lo) / (xst[i] * PI) <= 8) { g->xstep = xst[i] * PI; break; }
    g->ystep = 50;
    for (int i = 0; i < 9; i++) if ((g->yhi - g->ylo) / yst[i] <= 5) { g->ystep = yst[i]; break; }
    outf(o, "= Le graphique\n@@G\nRepère non orthonormé : une graduation vaut %s en x et %s en y. En couleur la courbe, en pointillés y = %s.\n",
         pi_frac(g->xstep), N(g->ystep), ks);
  }

  /* Dans R, la suite habituelle de l'exercice : « puis dans [-π ; π] » (valeurs de k, solutions retenues) */
  char sol2[200] = "";
  if (iv == 1 && rel == 1 && nf) {
    double rr[24];
    int nr2 = 0;
    outf(o, "= Puis dans [-π ; π]\n");
    for (int j = 0; j < nf; j++) {
      outf(o, "- x = %s :", plus_k(fam[j], kper(Pr)));
      int any_k = 0;
      for (int t = (int)floor((-PI - fam[j]) / Pr) - 1; t <= (int)ceil((PI - fam[j]) / Pr) + 1; t++) {
        double x = fam[j] + t * Pr;
        if (x < -PI - 1e-9 || x > PI + 1e-9) continue;
        outf(o, "%s k = %d donne %s", any_k++ ? " ;" : "", t, trig_pi(x));
        int dup = 0;
        for (int q = 0; q < nr2; q++) if (fabs(rr[q] - x) < 1e-9) dup = 1;
        if (!dup && nr2 < 24) rr[nr2++] = x;
      }
      outf(o, any_k ? ".\n" : " aucune valeur de k ne convient.\n");
    }
    for (int i = 0; i < nr2; i++) for (int k = i + 1; k < nr2; k++) if (rr[k] < rr[i]) { double t = rr[i]; rr[i] = rr[k]; rr[k] = t; }
    size_t L2 = fmt(sol2, sizeof sol2, nr2 ? (exact ? "Dans [-π ; π] : S = {" : "Dans [-π ; π] : S ≈ {") : "Dans [-π ; π] : aucune solution");
    for (int i = 0; i < nr2 && L2 < sizeof sol2 - 20; i++) L2 += fmt(sol2 + L2, sizeof sol2 - L2, "%s%s", i ? " ; " : "", trig_pi(rr[i]));
    if (nr2) fmt(sol2 + L2, sizeof sol2 - L2, "}");
  }

  COPIE_BEGIN
  if (T.A != 1 || fabs(T.B) > 1e-12) outf(W, "%s %s %s ⇔ %s %s %s.\n", VS(ex_s), RS[rel], VS(ks), gs, RS[rel1], VS(kstr(K1)));
  if (T.p == 2 && nc == 2) outf(W, "%s = %s ⇔ %s = %s ou %s = %s.\n", gu2, VS(kstr(K1)), gu, VS(kstr(cs[0])), gu, VS(kstr(cs[1])));
  if (!any) outf(W, "Pour tout réel x, -1 ≤ %s ≤ 1 : il n'y a pas de solution.\n", gu);
  else if (plain && exact && nc == 1) {
    double al = f == 1 ? acos(fmax(-1, fmin(1, K))) : f == 2 ? asin(fmax(-1, fmin(1, K))) : atan(K);
    outf(W, "On sait que %s(%s) = %s.\n", fn, pi_frac(al), VS(ks));
  } else if (plain && nc == 1) {
    double al = f == 1 ? acos(fmax(-1, fmin(1, K))) : f == 2 ? asin(fmax(-1, fmin(1, K))) : atan(K);
    outf(W, "On note α = arc%s(%s) ≈ %s, de sorte que %s(α) = %s.\n", fn, VS(ks), VIRG(G(al)), fn, VS(ks));
  }
  if (any && rel == 1 && plain) {
    if (f == 1) outf(W, "cos(x) = cos(α) ⇔ x = α + 2kπ ou x = -α + 2kπ, avec k entier.\n");
    if (f == 2) outf(W, "sin(x) = sin(α) ⇔ x = α + 2kπ ou x = π - α + 2kπ, avec k entier.\n");
    if (f == 3) outf(W, "tan(x) = tan(α) ⇔ x = α + kπ, avec k entier.\n");
  } else if (any && !simple) {
    if (T.a == 1 || T.a == -1) outf(W, "On pose u = %s, on résout en u, puis on revient à x.\n", arg);
    else outf(W, "On pose u = %s, on résout en u, puis on revient à x en divisant par %s.\n", arg, VS(N(T.a)));
  }
  if (any && rel != 1) outf(W, "D'après le cercle trigonométrique (et le graphique), sur %s :\n", I_s);
  outf(W, "%s.\n", VS(sol));
  if (sol2[0]) outf(W, "%s.\n", VS(sol2));
  COPIE_END
  if (sol2[0]) answers(o, "! %s\n! %s\n", sol, sol2);
  else answers(o, "! %s\n", sol);
}

/* cos² + sin² = 1 : on connaît cos a (ou sin a) et l'intervalle de a, on trouve l'autre et tan a. */
static void run_trigpyth(const double *v, const char *const *s, Out *o) {
  NEED(is_int(v[0]) && (v[0] == 1 || v[0] == 2), "Ce que tu connais : 1 = cos a ; 2 = sin a.");
  double c = cval(s[1]);
  NEED(isfinite(c) && fabs(c) <= 1 + 1e-12, "La valeur doit être entre -1 et 1 (ex : 3/5, -√(2)/2).");
  NEED(is_int(v[2]) && v[2] >= 1 && v[2] <= 4, "Intervalle de a : 1 = [0 ; π/2] ; 2 = [π/2 ; π] ; 3 = [-π/2 ; 0] ; 4 = [-π ; -π/2].");
  int known = (int)v[0], q = (int)v[2];
  static const char *const Q[] = {"", "[0 ; π/2]", "[π/2 ; π]", "[-π/2 ; 0]", "[-π ; -π/2]"};
  int cpos[] = {0, 1, -1, 1, -1}, spos[] = {0, 1, 1, -1, -1}; /* signes de cos et sin dans chaque quart */
  int ksign = known == 1 ? cpos[q] : spos[q], osign = known == 1 ? spos[q] : cpos[q];
  NEED(fabs(c) < 1e-12 || (c > 0) == (ksign > 0), "Impossible : sur cet intervalle, ce nombre n'a pas ce signe. Vérifie l'intervalle.");
  const char *kn = known == 1 ? "cos" : "sin", *ot = known == 1 ? "sin" : "cos";
  double o2 = 1 - c * c;
  if (fabs(o2) < 1e-12) o2 = 0;
  char cs[64], os[64]; /* (copies : les tampons temporaires sont réutilisés plus loin) */
  fmt(cs, sizeof cs, "%s", kstr(c));
  fmt(os, sizeof os, "%s", sqrt_frac(o2, osign));
  double ov = osign * sqrt(o2);
  double cosv = known == 1 ? c : ov, sinv = known == 1 ? ov : c;
  outf(o, "= La relation\n! cos²(a) + sin²(a) = 1\n");
  outf(o, "= Le carré\n%s²(a) = 1 - %s²(a) = 1 - (%s)² = 1 - %s = %s\n", ot, kn, cs, kstr(c * c), kstr(o2));
  outf(o, "Donc %s(a) = %s ou %s(a) = %s.\n", ot, sqrt_frac(o2, 1), ot, sqrt_frac(o2, -1));
  outf(o, "= Le signe\na est dans %s : %s(a) y est %s.\n", Q[q], ot, osign > 0 ? "positif (ou nul)" : "négatif (ou nul)");
  outf(o, "! %s(a) = %s\n", ot, os);
  char tn[64] = "non définie (cos a = 0)";
  if (fabs(cosv) > 1e-12) {
    double t = sinv / cosv;
    fmt(tn, sizeof tn, "%s", sqrt_frac(t * t, t < 0 ? -1 : 1));
    outf(o, "= tan(a)\ntan(a) = sin(a)/cos(a) = %s\n", tn);
  }
  double a = atan2(sinv, cosv);
  outf(o, "= L'angle\na %s rad %s %s°\n", ang(a), EQ(a * 180 / PI), G(a * 180 / PI));
  COPIE_BEGIN
  outf(W, "Pour tout réel a, cos²(a) + sin²(a) = 1, donc %s²(a) = 1 - %s²(a) = 1 - %s = %s.\n", ot, kn, VS(kstr(c * c)), VS(kstr(o2)));
  outf(W, "Comme a appartient à %s, %s(a) %s 0, donc %s(a) = %s.\n", Q[q], ot, osign > 0 ? "≥" : "≤", ot, VS(os));
  if (fabs(cosv) > 1e-12) outf(W, "Enfin, tan(a) = sin(a) / cos(a) = %s.\n", VS(tn));
  COPIE_END
  answers(o, "! %s(a) = %s ; tan(a) = %s\n", ot, os, tn);
}

/* Degrés et radians, et la mesure principale (dans ]-π ; π]) avec le nombre de tours enlevés. */
static void run_trigconv(const double *v, const char *const *s, Out *o) {
  double a = cval(s[0]);
  NEED(isfinite(a) && fabs(a) < 1e7, "Écris l'angle (ex : 37π/6, -5π/4, 150).");
  NEED(is_int(v[1]) && (v[1] == 1 || v[1] == 2), "Unité : 1 = radians ; 2 = degrés.");
  int deg = v[1] == 2;
  double r = deg ? a * PI / 180 : a, d = deg ? a : a * 180 / PI;
  outf(o, "= Conversion\n! π rad = 180°\n");
  if (deg) outf(o, "%s° = %s × π/180 = %s rad %s %s rad\n", N(a), N(a), pi_frac(r), EQ(r), G(r));
  else outf(o, "%s rad = %s × 180/π %s %s°\n", pi_frac(r), pi_frac(r), EQ(d), G(d));
  /* mesure principale : r - 2kπ dans ]-π ; π] */
  double k = round(r / (2 * PI)), p = r - k * 2 * PI;
  if (p <= -PI + 1e-9) { p += 2 * PI; k -= 1; }
  if (p > PI + 1e-9) { p -= 2 * PI; k += 1; }
  ll kk = (ll)k;
  outf(o, "= Mesure principale\nOn enlève des tours complets (2π) pour arriver dans ]-π ; π].\n");
  if (kk == 0) outf(o, "%s est déjà dans ]-π ; π].\n", pi_frac(r));
  else outf(o, "%s = %s %s %lld × 2π\n", pi_frac(r), pi_frac(p), kk > 0 ? "+" : "-", kk > 0 ? kk : -kk);
  if (is_pi_frac(r) && kk) {
    double qn = r / PI; ll pn, pd = 1;
    if (!is_int(qn)) to_frac(qn, &pn, &pd); else pn = (ll)qn;
    ll g = gcdll(pn, pd); pn /= g; pd /= g;
    if (pd > 1) {
      ll rn = pn - 2 * kk * pd, tn = 2 * (kk > 0 ? kk : -kk) * pd;
      char rs[24];
      if (rn == 1) fmt(rs, sizeof rs, "π/%lld", pd); else if (rn == -1) fmt(rs, sizeof rs, "-π/%lld", pd); else fmt(rs, sizeof rs, "%lldπ/%lld", rn, pd);
      outf(o, "(2π = %lldπ/%lld, donc %lldπ/%lld = %s %s %lldπ/%lld)\n", 2 * pd, pd, pn, pd, rs, kk > 0 ? "+" : "-", tn, pd);
    }
  }
  outf(o, "! Mesure principale : %s rad (%s°)\n", pi_frac(p), G(p * 180 / PI));
  double cs = cos(p), sn = sin(p);
  if (fabs(cs) < 1e-12) cs = 0;
  if (fabs(sn) < 1e-12) sn = 0;
  outf(o, "= Sur le cercle\nLe point a le même cos et le même sin que %s :\ncos = %s ; sin = %s\n", pi_frac(p), kstr(cs), kstr(sn));
  COPIE_BEGIN
  if (deg) outf(W, "%s° = %s × π / 180 rad = %s rad.\n", VS(N(a)), VS(N(a)), pi_frac(r));
  else outf(W, "%s rad = %s × 180 / π degrés = %s°.\n", pi_frac(r), pi_frac(r), VS(G(d)));
  if (kk) outf(W, "%s = %s %s %lld × 2π, et %s ∈ ]-π ; π], donc la mesure principale est %s.\n", pi_frac(r), pi_frac(p), kk > 0 ? "+" : "-", kk > 0 ? kk : -kk, pi_frac(p), pi_frac(p));
  else outf(W, "%s ∈ ]-π ; π], c'est donc sa mesure principale.\n", pi_frac(r));
  COPIE_END
  if (!is_pi_frac(r) && kk) { /* un angle sans π (ex : 2013) : la mesure principale s'écrit 2013 - 640π */
    char e[64];
    fmt(e, sizeof e, "%s %s %lldπ ≈ %s", N(r), kk > 0 ? "-" : "+", 2 * (kk > 0 ? kk : -kk), G(p));
    answers(o, "! %s rad = %s° ; mesure principale %s\n", N(r), G(d), e);
  } else answers(o, "! %s rad = %s° ; mesure principale %s\n", pi_frac(r), G(d), pi_frac(p));
}

/* Fonction f(x) = a·cos(bx + c) + d (ou sin) : période, amplitude, extremums, dérivée, parité, zéros. */
static void run_trigfn(const double *v, const char *const *s, Out *o) {
  NEED(is_int(v[0]) && (v[0] == 1 || v[0] == 2), "Fonction : 1 = cos ; 2 = sin.");
  double a = cval(s[1]), b = cval(s[2]), c = s[3][0] ? cval(s[3]) : 0, d = s[4][0] ? cval(s[4]) : 0;
  NEED(isfinite(a) && a != 0 && isfinite(b) && b != 0 && isfinite(c) && isfinite(d), "Remplis a et b (non nuls), c et d (0 si absents). Ex : a = 3, b = 2, c = π/3, d = 1.");
  int f = (int)v[0];
  const char *fn = f == 1 ? "cos" : "sin", *df = f == 1 ? "sin" : "cos";
  char in[64], fx[128];
  if (fabs(c) < 1e-12) fmt(in, sizeof in, "%sx", b == 1 ? "" : b == -1 ? "-" : N(b));
  else fmt(in, sizeof in, "%sx %s %s", b == 1 ? "" : b == -1 ? "-" : N(b), c > 0 ? "+" : "-", pi_frac(fabs(c)));
  fmt(fx, sizeof fx, "%s%s(%s)", a == 1 ? "" : a == -1 ? "-" : N(a), fn, in);
  if (fabs(d) > 1e-12) { size_t n = strlen(fx); fmt(fx + n, sizeof fx - n, " %s %s", d > 0 ? "+" : "-", N(fabs(d))); }
  double T = 2 * PI / fabs(b), A = fabs(a);
  outf(o, "= La fonction\nf(x) = %s\n", fx);
  outf(o, "= Période\nT = 2π / |b| = 2π / %s = %s\nf(x + %s) = f(x) : on étudie f sur une période.\n", N(fabs(b)), pi_frac(T), pi_frac(T));
  outf(o, "= Amplitude et extremums\n-1 ≤ %s(%s) ≤ 1, donc f oscille entre %s et %s.\n! maximum %s ; minimum %s\n", fn, in, N(d - A), N(d + A), N(d + A), N(d - A));
  /* x du premier maximum dans [0 ; T[ : (bx + c) = u_max + 2kπ, u_max = 0 (cos) ou π/2 (sin), décalé de π si a < 0 */
  double um = (f == 1 ? 0 : PI / 2) + (a < 0 ? PI : 0);
  double xm = (um - c) / b;
  xm = fmod(xm, T); if (xm < -1e-12) xm += T; if (fabs(xm - T) < 1e-9) xm = 0;
  double xn = fmod(xm + T / 2, T);
  outf(o, "Maximum atteint en x = %s (+ kT), minimum en x = %s (+ kT).\n", ang(xm), ang(xn));
  outf(o, "= Dérivée\n(%s(u))' = %su' %s(u), avec u = %s et u' = %s\n", fn, f == 1 ? "-" : "", df, in, N(b));
  double k = f == 1 ? -a * b : a * b;
  outf(o, "! f'(x) = %s%s(%s)\n", k == 1 ? "" : k == -1 ? "-" : N(k), df, in);
  outf(o, "= Variations sur une période\nf décroît de %s à %s sur [%s ; %s], puis croît jusqu'à %s sur [%s ; %s].\n",
       N(d + A), N(d - A), ang(xm), ang(xm + T / 2), N(d + A), ang(xm + T / 2), ang(xm + T));
  /* parité */
  int even = 1, odd = 1;
  for (int i = 1; i <= 7; i++) {
    double x = 0.37 * i, p = a * (f == 1 ? cos(b * x + c) : sin(b * x + c)) + d, m = a * (f == 1 ? cos(-b * x + c) : sin(-b * x + c)) + d;
    even &= fabs(p - m) < 1e-9; odd &= fabs(p + m) < 1e-9;
  }
  outf(o, "= Parité\nOn compare f(-x) à f(x) et à -f(x).\n! f %s\n", even ? "est paire (courbe symétrique par rapport à l'axe des ordonnées)" : odd ? "est impaire (courbe symétrique par rapport à l'origine)" : "n'est ni paire ni impaire");
  /* zéros sur [0 ; T[ */
  outf(o, "= Zéros sur [0 ; %s[\n", pi_frac(T));
  double kk = -d / a;
  char zs[160] = "";
  size_t L = 0;
  if (fabs(kk) > 1 + 1e-12) L += fmt(zs, sizeof zs, "aucun : %s(u) = %s est impossible", fn, kstr(kk));
  else {
    double al = f == 1 ? acos(fmax(-1, fmin(1, kk))) : asin(fmax(-1, fmin(1, kk))), z[8];
    int nz = 0;
    for (int t = -4; t <= 4; t++)
      for (int w = 0; w < 2; w++) {
        double u = (f == 1 ? (w ? -al : al) : (w ? PI - al : al)) + 2 * PI * t, x = (u - c) / b;
        if (x < -1e-9 || x >= T - 1e-9) continue;
        int dup = 0; for (int j = 0; j < nz; j++) dup |= fabs(z[j] - x) < 1e-9;
        if (!dup && nz < 8) z[nz++] = x;
      }
    for (int i = 0; i < nz; i++) for (int j = i + 1; j < nz; j++) if (z[j] < z[i]) { double t = z[i]; z[i] = z[j]; z[j] = t; }
    outf(o, "f(x) = 0 ⇔ %s(%s) = %s\n", fn, in, kstr(kk));
    for (int i = 0; i < nz; i++) L += fmt(zs + L, sizeof zs - L, "%sx %s", i ? " ; " : "", ang(z[i]));
    if (!nz) L += fmt(zs, sizeof zs, "aucun");
  }
  outf(o, "! %s\n", zs);
  outf(o, "= Valeur en 0\nf(0) = %s%s(%s)%s%s %s %s\n", a == 1 ? "" : a == -1 ? "-" : N(a), fn, pi_frac(c), fabs(d) > 1e-12 ? (d > 0 ? " + " : " - ") : "",
       fabs(d) > 1e-12 ? N(fabs(d)) : "", EQ(a * (f == 1 ? cos(c) : sin(c)) + d), G(a * (f == 1 ? cos(c) : sin(c)) + d));
  COPIE_BEGIN
  {
    const char *dp = strchr(fx, ')') + 1; /* « + 1 » après la parenthèse, ou rien */
    char t[200]; /* (phrases à recopier : toutes les décimales avec une virgule) */
    fmt(t, sizeof t, "Pour tout réel x, f(x + %s) = %s%s(%s %s 2π)%s = f(x), car %s est 2π-périodique : f est %s-périodique",
        pi_frac(T), a == 1 ? "" : a == -1 ? "-" : N(a), fn, in, b > 0 ? "+" : "-", dp, fn, pi_frac(T));
    outf(W, "%s.\n", VS(t));
    fmt(t, sizeof t, "f est dérivable sur R et f'(x) = %s%s(%s)", k == 1 ? "" : k == -1 ? "-" : N(k), df, in);
    outf(W, "%s.\n", VS(t));
    fmt(t, sizeof t, "Comme -1 ≤ %s(%s) ≤ 1, on a %s ≤ f(x) ≤ %s", fn, in, N(d - A), N(d + A));
    outf(W, "%s.\n", VS(t));
  }
  COPIE_END
  answers(o, "! Période %s ; max %s ; min %s\nf'(x) = %s%s(%s)\n", pi_frac(T), N(d + A), N(d - A), k == 1 ? "" : k == -1 ? "-" : N(k), df, in);
}

/* Génère une correction d'algorithme et de tableur pour u(n+1)=a*u(n)+b. */
static void run_algo_suite(const double *v, const char *const *s, Out *o) {
  double u0 = v[0], a = v[1], b = v[2];
  NEED(isfinite(u0) && isfinite(a) && isfinite(b), "Entre u0, a et b pour la relation u(n+1)=a*u(n)+b.");
  outf(o, "= Modèle de suite\nTerme initial : u(0) = %s\nRelation de récurrence : u(n+1) = a×u(n) + b\nIci : u(n+1) = %s\n", N(u0), affine(a, b, "u(n)", "×"));
  outf(o, "= Calcul des premiers termes\n");
  double u = u0;
  for (int n = 0; n <= 5; n++) {
    outf(o, "u(%d) = %s\n", n, N(u));
    if (n < 5) {
      double next = a*u+b;
      if (!isfinite(next)) {
        outf(o, "Aperçu arrêté : dépassement numérique au-delà du rang %d. La recherche du seuil continue séparément.\n", n);
        break;
      }
      u = next;
    }
  }
  const char *op_in = s[4] && s[4][0] ? s[4] : ">";
  NEED(!strcmp(op_in, ">") || !strcmp(op_in, ">=") || !strcmp(op_in, "≥") ||
       !strcmp(op_in, "<") || !strcmp(op_in, "<=") || !strcmp(op_in, "≤") ||
       !strcmp(op_in, "=") || !strcmp(op_in, "=="),
       "Comparateur attendu : >, >=, <, <= ou =.");
  const char *op = (!strcmp(op_in, "≥")) ? ">=" :
                   (!strcmp(op_in, "≤")) ? "<=" :
                   (!strcmp(op_in, "=")) ? "==" : op_in;
  const char *while_op = !strcmp(op, ">") ? "<=" :
                         !strcmp(op, ">=") ? "<" :
                         !strcmp(op, "<") ? ">=" :
                         !strcmp(op, "<=") ? ">" : "!=";
  char while_condition[80];
  if (!strcmp(op, "==")) strcpy(while_condition, "abs(u - seuil) > 1e-9 * max(1, abs(seuil))");
  else fmt(while_condition, sizeof while_condition, "u %s seuil", while_op);
  outf(o, "= Algorithme Python expliqué comme une correction\n1. Initialisation : u reçoit u0, la valeur du premier terme, et n reçoit 0, son rang.\n2. Condition : while répète la boucle TANT QUE la condition cherchée n'est pas encore vraie.\n   On écrit donc le contraire : while %s.\n3. Mise à jour : on calcule le terme suivant avec u = a×u+b.\n4. Compteur : n augmente de 1 pour correspondre au nouveau terme calculé.\n5. Arrêt : dès que la condition recherchée est vérifiée, la boucle s'arrête.\nAttention : l'ordre des deux instructions dans la boucle est important : on calcule d'abord le nouveau terme, puis on augmente son rang.\n", while_condition);
  outf(o, "Exemple de code :\nu = %s\n", DEC(u0));
  if (s[3] && s[3][0] && isfinite(v[3])) outf(o, "seuil = %s\n", DEC(v[3]));
  else outf(o, "seuil = ...  # valeur à renseigner\n");
  outf(o, "n = 0\nn_max = 10000\nwhile %s and n < n_max:\n    u = %s\n    n = n + 1\n", while_condition, affine(a, b, "u", "*"));
  if (!strcmp(op, "==")) outf(o, "if abs(u - seuil) <= 1e-9 * max(1, abs(seuil)):\n");
  else outf(o, "if u %s seuil:\n", op);
  outf(o, "    print(\"Premier rang :\", n, u)\nelse:\n    print(\"Condition non vérifiée dans la limite de recherche\")\n");
  outf(o, "= Tableur\nA2 : 0 (rang initial)\nB2 : %s (valeur u(0))\nA3 : =A2+1\nB3 : =%s\nRecopie A3 et B3 vers le bas. La première ligne où B vérifie le comparateur choisi donne le rang recherché.\n", DEC(u0), affine(a, b, "B2", "*"));
  int rk = show_threshold(o, s[3], v[3], s[4], u0, 0, 2, a, b, 10000);
  if (rk >= 0) {
    double w = u0;
    for (int k = 0; k < rk; k++) w = a * w + b;
    /* a > 0 : u(n+1) - u(n) = a^n (u(1) - u(0)) garde son signe, la suite est monotone : les rangs suivants conviennent aussi */
    double u1 = a * u0 + b;
    int up = u1 > u0, mono = a > 0 && u1 != u0, keeps = mono && op[0] != '=' && ((op[0] == '>') == up);
    int year = s[5] && s[5][0] && isfinite(v[5]) && v[5] == floor(v[5]);
    COPIE_BEGIN
    double wprev = u0;
    for (int k = 0; k + 1 < rk; k++) wprev = a * wprev + b;
    outf(W, "La boucle while calcule les termes un par un et s'arrête dès que la condition de seuil est atteinte.\n");
    if (rk > 0) outf(W, "u(%d) = %s ne convient pas encore, mais u(%d) = %s convient.\n", rk - 1, CP(wprev), rk, CP(w));
    outf(W, "Le programme renvoie donc n = %d : c'est le premier rang qui convient.\n", rk);
    if (keeps) outf(W, "La suite est %s (a > 0), donc pour tout n ≥ %d, u(n) %s seuil : les rangs suivants conviennent aussi.\n", up ? "croissante" : "décroissante", rk, op);
    if (year) outf(W, "Le rang %d correspond à l'année %s + %d = %s.\n", rk, N(v[5]), rk, N(v[5] + rk));
    COPIE_END
    char yr[48] = "";
    if (year) fmt(yr, sizeof yr, "\n! Année : %s + %d = %s", N(v[5]), rk, N(v[5] + rk));
    char all[48] = "";
    if (keeps) fmt(all, sizeof all, "\nEt tous les rangs n ≥ %d conviennent.", rk);
    answers(o, "! Premier rang : n = %d, avec u(%d) = %s%s%s\nC'est ce qu'affiche le programme Python ci-dessous.\n", rk, rk, N(w), all, yr);
  } else if (rk == -1) answers(o, "! Aucun rang ne convient : la condition n'est jamais vraie.\nLe programme s'arrête grâce à n_max.\n");
  else if (rk == -2) answers(o, "u(n+1) = %s ; u(5) = %s\nRemplis le seuil pour trouver le premier rang.\n", affine(a, b, "u(n)", "×"), N(u));
}


/* Énoncé → suite : « chaque année, on retire t % et on ajoute b » devient u(n+1) = (1 + t/100) u(n) + b,
   avec la phrase qui le justifie, les premiers termes, la formule explicite et la limite. */
static void run_enonce(const double *v, const char *const *s, Out *o) {
  double u0 = v[0], t = v[1], b = isfinite(v[2]) ? v[2] : 0, n = v[3];
  NEED(isfinite(u0), "Entre la valeur de départ u(0).");
  NEED(isfinite(t) && t > -100, "Entre l'évolution en % : -5 pour une baisse de 5 %, 3 pour une hausse de 3 %.");
  NEED(!s[3][0] || (is_int(n) && n >= 0 && n <= 500), "Le rang n : un entier entre 0 et 500 (ou vide).");
  double q = 1 + t / 100, u1 = q * u0 + b, L = q != 1 ? b / (1 - q) : NAN;
  int year = s[4] && s[4][0] && isfinite(v[4]) && v[4] == floor(v[4]);
  char evo[64], add[64];
  if (t < 0) fmt(evo, sizeof evo, "Retirer %s %%", N(-t)); else fmt(evo, sizeof evo, "Ajouter %s %%", N(t));
  if (b < 0) fmt(add, sizeof add, "on enlève %s", N(-b)); else fmt(add, sizeof add, "on ajoute %s", N(b));
  double un = u0;
  int nn = s[3][0] ? (int)n : 0;
  for (int k = 0; k < nn; k++) un = q * un + b;
  COPIE_BEGIN
  outf(W, "%s %s %%, c'est multiplier par 1 %s %s/100 = %s.\n", t < 0 ? "Retirer" : "Ajouter", CP(fabs(t)), t < 0 ? "-" : "+", CP(fabs(t)), CP(q));
  if (b != 0) outf(W, "Puis %s chaque fois.\n", add);
  outf(W, "Donc, pour tout entier n : u(n+1) = %s u(n)%s%s.\n", CP(q), b < 0 ? " - " : b > 0 ? " + " : "", b != 0 ? CP(fabs(b)) : "");
  outf(W, "u(1) = %s × %s%s%s = %s.\n", CP(q), CP(u0), b < 0 ? " - " : b > 0 ? " + " : "", b != 0 ? CP(fabs(b)) : "", CP(u1));
  if (year) outf(W, "u(1) correspond à l'année %s + 1 = %s.\n", N(v[4]), N(v[4] + 1));
  if (q == 1) outf(W, "(u(n)) est arithmétique de raison %s : u(n) = %s + %s n.\n", CP(b), CP(u0), CP(b));
  else if (b != 0) {
    outf(W, "On pose v(n) = u(n) - %s (car %s = %s × %s + %s) : v(n+1) = %s v(n), (v(n)) est géométrique.\n", CP(L), CP(L), CP(q), CP(L), CP(b), CP(q));
    outf(W, "Donc u(n) = %s %s %s × %s^n.\n", CP(L), u0 - L < 0 ? "-" : "+", CP(fabs(u0 - L)), CP(q));
  } else if (b == 0) outf(W, "(u(n)) est géométrique de raison %s : u(n) = %s × %s^n.\n", CP(q), CP(u0), CP(q));
  if (q > 0 && q < 1 && b != 0) outf(W, "Comme 0 < %s < 1, %s^n tend vers 0 : u(n) tend vers %s.\n", CP(q), CP(q), CP(L));
  COPIE_END
  outf(o, "= Ce que dit l'énoncé\n%s, c'est multiplier par le coefficient %s. Ensuite %s.\n", evo, N(q), b ? add : "on n'ajoute rien");
  if (b != 0) outf(o, "Attention à l'ordre : ici on applique d'abord le pourcentage, puis l'ajout. Si l'énoncé ajoute avant de retirer, c'est u(n+1) = %s × (u(n) + %s).\n", N(q), N(b));

  outf(o, "= Premiers termes\n");
  double w = u0;
  for (int k = 0; k <= 4; k++) {
    if (year) outf(o, "u(%d) = %s (en %s)\n", k, N(w), N(v[4] + k));
    else outf(o, "u(%d) = %s\n", k, N(w));
    w = q * w + b;
  }
  char res[200];
  fmt(res, sizeof res, "! u(n+1) = %s × u(n)%s%s", N(q), b < 0 ? " - " : b > 0 ? " + " : "", b != 0 ? N(fabs(b)) : "");
  char extra[160] = "";
  if (nn) fmt(extra, sizeof extra, "\n! u(%d) = %s%s", nn, N(un), "");
  char lim[80] = "";
  if (q > 0 && q < 1 && b != 0) fmt(lim, sizeof lim, "\nLimite : %s", N(L));
  answers(o, "%s\nu(1) = %s%s%s\n", res, N(u1), extra, lim);
}


/* Angles associés : simplifie une somme de termes c·cos(±x + mπ/2) et c·sin(±x + mπ/2) en fonction de cos(x) et sin(x),
   en citant la règle de chaque terme (comme sur une copie). */
static int aa_skip(const char **p) { while (**p == ' ') (*p)++; return **p; }
static int aa_pi(const char **p) { /* « π » (UTF-8) ou « pi » */
  if (!strncmp(*p, "π", strlen("π"))) { *p += strlen("π"); return 1; }
  if ((*p)[0] == 'p' && (*p)[1] == 'i') { *p += 2; return 1; }
  return 0;
}
static double aa_pi_coef; /* (angle sans x : son coefficient de π, pour une valeur exacte) */
static int aa_arg(const char *p, const char *end, int *sx, int *m) { /* s·x + m·π/2 ; sx = 0 : un angle fixe ; 0 si autre chose */
  int sxv = 0;
  double pi = 0;
  while (p < end) {
    while (p < end && *p == ' ') p++;
    if (p >= end) break;
    int sg = 1;
    while (p < end && (*p == '+' || *p == '-' || *p == ' ')) { if (*p == '-') sg = -sg; p++; }
    double c = 1;
    if (p < end && isdigit((unsigned char)*p)) { c = strtod(p, (char **)&p); if (p < end && *p == '*') p++; }
    if (p < end && *p == 'x') { sxv += sg * (int)c; p++; continue; }
    if (p < end && aa_pi(&p)) {
      double d = 1;
      if (p < end && *p == '/') { p++; d = strtod(p, (char **)&p); if (d == 0) return 0; }
      pi += sg * c / d;
      continue;
    }
    if (p >= end || *p == '+' || *p == '-' || *p == ' ') { pi += sg * c / PI; continue; } /* un nombre seul (en radians) : cos(0) */
    return 0;
  }
  if (sxv == 0) { aa_pi_coef = pi; *sx = 0, *m = 0; return 1; }
  if (sxv != 1 && sxv != -1) return 0;
  double mm = pi * 2;
  if (fabs(mm - round(mm)) > 1e-9) return 0;
  *sx = sxv, *m = (int)round(mm);
  return 1;
}
static void aa_angle(char *b, size_t cap, int sx, int m) { /* « π - x », « -x », « x + π/2 »… */
  char pis[16] = "";
  int a = m < 0 ? -m : m;
  if (a) {
    if (a % 2 == 0) { if (a / 2 == 1) fmt(pis, sizeof pis, "π"); else fmt(pis, sizeof pis, "%dπ", a / 2); }
    else if (a == 1) fmt(pis, sizeof pis, "π/2"); else fmt(pis, sizeof pis, "%dπ/2", a);
  }
  if (!a) fmt(b, cap, sx > 0 ? "x" : "-x");
  else if (m > 0) fmt(b, cap, "%s %s x", pis, sx > 0 ? "+" : "-");
  else fmt(b, cap, sx > 0 ? "x - %s" : "-x - %s", pis);
}
/* Une valeur remarquable de cos ou sin (angle multiple de π/4 ou π/6), écrite q0 + q2·√2 + q3·√3. */
static int rem_val(double v, double *q0, double *q2, double *q3) {
  static const double R[][3] = {{0, 0, 0}, {1, 0, 0}, {-1, 0, 0}, {0.5, 0, 0}, {-0.5, 0, 0}, {0, 0.5, 0}, {0, -0.5, 0}, {0, 0, 0.5}, {0, 0, -0.5}};
  for (unsigned i = 0; i < sizeof R / sizeof R[0]; i++)
    if (fabs(v - (R[i][0] + R[i][1] * sqrt(2) + R[i][2] * sqrt(3))) < 1e-9) { *q0 = R[i][0], *q2 = R[i][1], *q3 = R[i][2]; return 1; }
  return 0;
}
static const char *rem_str(double q0, double q2, double q3) { /* « 2 + √3 », « -1 », « √2/2 - 1 »... */
  char *b = tmpbuf();
  size_t n = 0;
  b[0] = 0;
  const double qs[3] = {q0, q2, q3};
  const char *rt[3] = {"", "√2", "√3"};
  for (int i = 0; i < 3; i++) {
    double q = qs[i];
    if (fabs(q) < 1e-12) continue;
    const char *sg = q < 0 ? (n ? " - " : "-") : (n ? " + " : "");
    double a = fabs(q);
    ll p_, q_;
    char num[32];
    if (!i) fmt(num, sizeof num, "%s", kstr(a));
    else if (fabs(a - 1) < 1e-12) fmt(num, sizeof num, "%s", rt[i]);
    else if (to_frac(a, &p_, &q_) && q_ <= 12) { ll g = gcdll(p_, q_); p_ /= g, q_ /= g; if (p_ == 1) fmt(num, sizeof num, "%s/%lld", rt[i], q_); else if (q_ == 1) fmt(num, sizeof num, "%lld%s", p_, rt[i]); else fmt(num, sizeof num, "%lld%s/%lld", p_, rt[i], q_); }
    else fmt(num, sizeof num, "%s%s", N(a), rt[i]);
    n += fmt(b + n, 64 - n, "%s%s", sg, num);
  }
  if (!n) fmt(b, 64, "0");
  return b;
}
static void run_angles_assoc(const double *v, const char *const *s, Out *o) {
  (void)v;
  const char *p = s[0];
  double cc = 0, cs_ = 0; /* coefficients de cos(x) et de sin(x) */
  double k0 = 0, k2 = 0, k3 = 0; /* les valeurs exactes (angles sans x) : k0 + k2√2 + k3√3 */
  int exact_ok = 1;
  char work[400] = "", res_terms[400] = "";
  size_t lw = 0, lr = 0;
  int n = 0;
  outf(o, "= Chaque terme\n");
  while (aa_skip(&p)) {
    int sg = 1;
    while (*p == '+' || *p == '-' || *p == ' ') { if (*p == '-') sg = -sg; p++; }
    double c = 1;
    if (isdigit((unsigned char)*p)) { c = strtod(p, (char **)&p); if (*p == '*') p++; }
    aa_skip(&p);
    int f = !strncmp(p, "cos", 3) ? 1 : !strncmp(p, "sin", 3) ? 2 : 0;
    NEED(f, "Écris une somme de cos(...) et sin(...), ex : cos(π - x) + sin(π + x) - cos(-x).");
    p += 3;
    aa_skip(&p);
    NEED(*p == '(', "Mets l'angle entre parenthèses : cos(π - x).");
    const char *a0 = ++p;
    int depth = 1;
    while (*p && depth) { if (*p == '(') depth++; if (*p == ')') depth--; if (depth) p++; }
    NEED(*p == ')', "Il manque une parenthèse fermante.");
    int sx, m;
    NEED(aa_arg(a0, p, &sx, &m), "L'angle doit être x ou -x, plus ou moins un multiple de π/2 : π - x, π/2 + x, -x...");
    p++;
    n++;
    if (!sx) { /* un angle fixe : sa valeur exacte */
      double val = (f == 1 ? cos(aa_pi_coef * PI) : sin(aa_pi_coef * PI)), q0, q2, q3;
      char angs[40];
      fmt(angs, sizeof angs, "%s", trig_pi(aa_pi_coef * PI));
      if (rem_val(val, &q0, &q2, &q3)) {
        outf(o, "%s(%s) = %s\n", f == 1 ? "cos" : "sin", angs, rem_str(q0, q2, q3));
        k0 += sg * c * q0, k2 += sg * c * q2, k3 += sg * c * q3;
      } else { outf(o, "%s(%s) ≈ %s\n", f == 1 ? "cos" : "sin", angs, G(val)); k0 += sg * c * val; exact_ok = 0; }
      double vv = sg * c * val;
      lw += fmt(work + lw, sizeof work - lw, "%s%s", lw ? (vv < 0 ? " - " : " + ") : (vv < 0 ? "-" : ""), rem_val(fabs(vv), &q0, &q2, &q3) ? rem_str(q0, q2, q3) : G(fabs(vv)));
      continue;
    }
    /* cos est paire, sin impaire : on se ramène à +x */
    int g = f, sign = 1, mm = m;
    if (sx < 0) { mm = -m; if (f == 2) sign = -1; }
    int r = ((mm % 4) + 4) % 4; /* cos(x + rπ/2), sin(x + rπ/2) */
    if (g == 1) { static const int F[4] = {1, 2, 1, 2}, S[4] = {1, -1, -1, 1}; g = F[r], sign *= S[r]; }
    else { static const int F[4] = {2, 1, 2, 1}, S[4] = {1, 1, -1, -1}; g = F[r], sign *= S[r]; }
    char ang[32];
    aa_angle(ang, sizeof ang, sx, m);
    const char *why = "";
    if (m == 0) why = f == 1 ? "cos est paire" : "sin est impaire";
    else if (((m % 4) + 4) % 4 == 0) why = "on enlève des tours complets (2π)";
    else if ((m == 2 || m == -2) && sx < 0) why = "angles supplémentaires (π - x)";
    else if ((m == 2 || m == -2) && sx > 0) why = "angles opposés par le centre (π + x)";
    else if (m == 1 && sx < 0) why = "angles complémentaires (π/2 - x)";
    else if (m == 1 && sx > 0) why = "quart de tour (π/2 + x)";
    else why = "cercle trigonométrique";
    outf(o, "%s(%s) = %s%s(x)   (%s)\n", f == 1 ? "cos" : "sin", ang, sign < 0 ? "-" : "", g == 1 ? "cos" : "sin", why);
    double k = sg * c * sign;
    if (g == 1) cc += k; else cs_ += k;
    lw += fmt(work + lw, sizeof work - lw, "%s%s%s%s(x)", lw ? (k < 0 ? " - " : " + ") : (k < 0 ? "-" : ""), fabs(sg * c) != 1 ? N(fabs(sg * c)) : "", fabs(sg * c) != 1 ? "" : "", g == 1 ? "cos" : "sin");
    (void)res_terms, (void)lr;
  }
  NEED(n, "Écris l'expression, ex : cos(π - x) + sin(π + x) - cos(-x).");
  char fin[120] = "";
  size_t lf = 0;
  if (cc) lf += fmt(fin + lf, sizeof fin - lf, "%s%scos(x)", cc < 0 ? "-" : "", fabs(cc) != 1 ? N(fabs(cc)) : "");
  if (cs_) lf += fmt(fin + lf, sizeof fin - lf, "%s%ssin(x)", lf ? (cs_ < 0 ? " - " : " + ") : (cs_ < 0 ? "-" : ""), fabs(cs_) != 1 ? N(fabs(cs_)) : "");
  if (k0 || k2 || k3) { /* la partie constante */
    const char *ks_ = exact_ok ? rem_str(k0, k2, k3) : G(k0 + k2 * sqrt(2) + k3 * sqrt(3));
    if (!lf) lf += fmt(fin, sizeof fin, "%s", ks_);
    else lf += fmt(fin + lf, sizeof fin - lf, "%s%s", ks_[0] == '-' ? " - " : " + ", ks_[0] == '-' ? ks_ + 1 : ks_);
  }
  if (!lf) fmt(fin, sizeof fin, "0");
  const char *A_ = cc || cs_ ? "A(x)" : "A";
  outf(o, "= On regroupe\n%s = %s\n%s = %s\n", A_, work, A_, fin);
  outf(o, "= Les règles à connaître\ncos(-x) = cos x ; sin(-x) = -sin x\ncos(π - x) = -cos x ; sin(π - x) = sin x\ncos(π + x) = -cos x ; sin(π + x) = -sin x\n");
  outf(o, "cos(π/2 - x) = sin x ; sin(π/2 - x) = cos x\ncos(π/2 + x) = -sin x ; sin(π/2 + x) = cos x\n");
  COPIE_BEGIN
  if (cc || cs_) outf(W, "Pour tout réel x :\n");
  outf(W, "%s = %s\n%s = %s.\n", A_, work, A_, fin);
  COPIE_END
  answers(o, "! %s = %s\n", A_, fin);
}


/* a·cos²(x) + b·cos(x) + c = 0 (ou avec sin) : on pose X = cos(x), on résout le trinôme, on garde les racines de [-1 ; 1],
   puis chaque cos(x) = X sur R (ou sur un intervalle écrit [a ; b]). */
static void run_trigquad(const double *v, const char *const *s, Out *o) {
  double a = cval(s[0]), b = cval(s[1]), c = cval(s[2]);
  NEED(isfinite(a) && isfinite(b) && isfinite(c) && a != 0, "Entre a (non nul), b et c : a·cos²(x) + b·cos(x) + c = 0. √ et π acceptés.");
  NEED(is_int(v[3]) && (v[3] == 1 || v[3] == 2), "Fonction : 1 = cos ; 2 = sin.");
  int f = (int)v[3], custom = s[4][0] == '[' || s[4][0] == ']';
  const char *fn = f == 1 ? "cos" : "sin";
  double lo = 0, hi = 0;
  int lc = 1, hc = 1;
  if (custom) {
    char a_[48], b_[48];
    const char *sc = strchr(s[4], ';');
    size_t L4 = strlen(s[4]);
    NEED(sc && L4 >= 4, "Intervalle : écris par exemple [0 ; 2π], ou laisse vide pour R.");
    size_t la = (size_t)(sc - s[4]) - 1, lb = L4 - (size_t)(sc - s[4]) - 2;
    NEED(la < sizeof a_ && lb < sizeof b_, "Intervalle trop long.");
    memcpy(a_, s[4] + 1, la), a_[la] = 0, memcpy(b_, sc + 1, lb), b_[lb] = 0;
    lo = cval(a_), hi = cval(b_), lc = s[4][0] == '[', hc = s[4][L4 - 1] == ']';
    NEED(isfinite(lo) && isfinite(hi) && lo < hi && hi - lo < 200, "Intervalle : deux bornes, la plus petite d'abord.");
  }
  double D = b * b - 4 * a * c;
  char eq[160]; /* « 2X² + 9X + 4 » */
  {
    size_t m = 0;
    const char *ka = kstr(a);
    m += fmt(eq + m, sizeof eq - m, "%sX²", a == 1 ? "" : a == -1 ? "-" : ka);
    if (b) { const char *kb = kstr(fabs(b)); int par = strchr(kb, ' ') != NULL;
      m += fmt(eq + m, sizeof eq - m, " %s %s%s%sX", b < 0 ? "-" : "+", par ? "(" : "", fabs(b) == 1 ? "" : kb, par ? ")" : ""); }
    if (c) m += fmt(eq + m, sizeof eq - m, " %s %s", c < 0 ? "-" : "+", kstr(fabs(c)));
  }
  outf(o, "= On pose X = %s(x)\nL'équation devient %s = 0, avec X dans [-1 ; 1].\n", fn, eq);
  outf(o, "= Le trinôme en X\nΔ = b² - 4ac = %s\n", kstr(D));
  double X[2];
  int nx = 0;
  if (D > 1e-12) { X[0] = (-b - sqrt(D)) / (2 * a), X[1] = (-b + sqrt(D)) / (2 * a), nx = 2; if (X[0] > X[1]) { double t = X[0]; X[0] = X[1]; X[1] = t; } }
  else if (fabs(D) <= 1e-12) X[0] = -b / (2 * a), nx = 1;
  if (!nx) outf(o, "Δ < 0 : pas de X, donc pas de solution.\n");
  for (int i = 0; i < nx; i++) outf(o, "X%d = %s\n", i + 1, kstr(X[i]));
  outf(o, "= On revient à x\n");
  char sol[400] = "", cop[400] = "";
  size_t L = 0, lcp = 0;
  double all[48];
  int na = 0, exact = 1;
  for (int i = 0; i < nx; i++) {
    double k = X[i];
    if (k < -1 - 1e-12 || k > 1 + 1e-12) { outf(o, "%s(x) = %s : impossible, car -1 ≤ %s(x) ≤ 1.\n", fn, kstr(k), fn); lcp += fmt(cop + lcp, sizeof cop - lcp, "%s(x) = %s est impossible (-1 ≤ %s(x) ≤ 1). ", fn, VS(kstr(k)), fn); continue; }
    if (k > 1) k = 1;
    if (k < -1) k = -1;
    double al = f == 1 ? acos(k) : asin(k), fam[2] = {al, f == 1 ? -al : PI - al};
    int nf = fabs(fam[0] - fam[1]) < 1e-9 || fabs(fabs(fam[0] - fam[1]) - 2 * PI) < 1e-9 ? 1 : 2;
    if (!is_pi_frac(al)) exact = 0;
    char f0[40], f1[40];
    fmt(f0, sizeof f0, "%s", pi_frac(fam[0])), fmt(f1, sizeof f1, "%s", pi_frac(fam[1]));
    outf(o, "%s(x) = %s ⇔ x = %s + 2kπ%s%s%s, k entier\n", fn, kstr(k), f0, nf == 2 ? " ou x = " : "", nf == 2 ? f1 : "", nf == 2 ? " + 2kπ" : "");
    lcp += fmt(cop + lcp, sizeof cop - lcp, "%s(x) = %s ⇔ x = %s + 2kπ%s%s%s. ", fn, VS(kstr(k)), f0, nf == 2 ? " ou x = " : "", nf == 2 ? f1 : "", nf == 2 ? " + 2kπ" : "");
    for (int j = 0; j < nf; j++) {
      if (!custom) { L += fmt(sol + L, sizeof sol - L, "%s%s + 2kπ", L ? " ; " : "", pi_frac(fam[j])); continue; }
      for (int t = (int)floor((lo - fam[j]) / (2 * PI)) - 1; t <= (int)ceil((hi - fam[j]) / (2 * PI)) + 1; t++) {
        double xx = fam[j] + 2 * PI * t;
        int in = (xx > lo + 1e-9 || (lc && fabs(xx - lo) < 1e-9)) && (xx < hi - 1e-9 || (hc && fabs(xx - hi) < 1e-9));
        int dup = 0;
        for (int q = 0; q < na; q++) if (fabs(all[q] - xx) < 1e-9) dup = 1;
        if (in && !dup && na < 48) all[na++] = xx;
      }
    }
  }
  if (custom) {
    for (int i = 0; i < na; i++) for (int k = i + 1; k < na; k++) if (all[k] < all[i]) { double t = all[i]; all[i] = all[k]; all[k] = t; }
    L = fmt(sol, sizeof sol, na ? (exact ? "S = {" : "S ≈ {") : "Aucune solution dans l'intervalle");
    for (int i = 0; i < na && L < sizeof sol - 20; i++) L += fmt(sol + L, sizeof sol - L, "%s%s", i ? " ; " : "", pi_frac(all[i]));
    if (na) fmt(sol + L, sizeof sol - L, "}");
  } else if (L) { char t[400]; fmt(t, sizeof t, "S = {%s, k entier}", sol); fmt(sol, sizeof sol, "%s", t); }
  else fmt(sol, sizeof sol, "Aucune solution");
  outf(o, "! %s\n", sol);
  COPIE_BEGIN
  outf(W, "On pose X = %s(x). L'équation devient %s = 0.\n", fn, VS(eq));
  outf(W, "Δ = %s", VS(kstr(D)));
  if (nx == 2) outf(W, " > 0 : X1 = %s et X2 = %s.\n", VS(kstr(X[0])), VS(kstr(X[1])));
  else if (nx == 1) outf(W, " = 0 : X0 = %s.\n", VS(kstr(X[0])));
  else outf(W, " < 0 : pas de solution.\n");
  if (lcp) outf(W, "%s\n", cop);
  outf(W, "%s.\n", sol);
  COPIE_END
  answers(o, "! %s\n", sol);
}

/* Un intervalle écrit [a ; b], ]a ; b], ... : 1 si lu, 0 si vide, -1 si mal écrit. */
static int iv_parse(const char *s, double *lo, double *hi, int *lc, int *hc) {
  if (!s[0]) return 0;
  if (s[0] != '[' && s[0] != ']') return -1;
  const char *sc = strchr(s, ';');
  size_t L = strlen(s);
  if (!sc || L < 4 || (s[L - 1] != '[' && s[L - 1] != ']')) return -1;
  char a_[48], b_[48];
  size_t la = (size_t)(sc - s) - 1, lb = L - (size_t)(sc - s) - 2;
  if (la >= sizeof a_ || lb >= sizeof b_) return -1;
  memcpy(a_, s + 1, la), a_[la] = 0, memcpy(b_, sc + 1, lb), b_[lb] = 0;
  *lo = cval(a_), *hi = cval(b_), *lc = s[0] == '[', *hc = s[L - 1] == ']';
  return isfinite(*lo) && isfinite(*hi) && *lo < *hi && *hi - *lo < 200 ? 1 : -1;
}
static int iv_in(double x, double lo, double hi, int lc, int hc) {
  return (x > lo + 1e-9 || (lc && fabs(x - lo) < 1e-9)) && (x < hi - 1e-9 || (hc && fabs(x - hi) < 1e-9));
}
static const char *iv_str(double lo, double hi, int lc, int hc) {
  char *b = tmpbuf();
  char l_[24];
  fmt(l_, sizeof l_, "%s", pi_frac(lo));
  fmt(b, 64, "%s%s ; %s%s", lc ? "[" : "]", l_, pi_frac(hi), hc ? "]" : "[");
  return b;
}

/* Le signe de a·cos²(x) + b·cos(x) + c (ou avec sin, ou a = 0 : b·cos(x) + c) sur un intervalle : les zéros, puis le signe
   entre deux zéros consécutifs (valeur au milieu). */
static const char *coef_str(double x, const char *raw) { /* kstr, ou le texte tapé si kstr donne un long décimal */
  const char *k = kstr(x);
  if (!strchr(k, '.') || strlen(k) <= 7 || !raw[0]) return k;
  char *b = tmpbuf();
  fmt(b, 64, raw[0] == '-' ? "%s" : "%s", raw);
  return b;
}
static const char *minus_k(const char *fn, double k) { /* « cos(x) - 1/2 », « cos(x) + 1/2 » */
  char *b = tmpbuf();
  fmt(b, 64, "%s(x) %s %s", fn, k < 0 ? "+" : "-", kstr(fabs(k)));
  return b;
}
static void run_trigsigne(const double *v, const char *const *s, Out *o) {
  double a = cval(s[0]), b = cval(s[1]), c = cval(s[2]);
  NEED(isfinite(a) && isfinite(b) && isfinite(c) && (a != 0 || b != 0), "Entre a, b et c : a·cos²(x) + b·cos(x) + c (a = 0 pour b·cos(x) + c). √ et π acceptés.");
  NEED(is_int(v[3]) && (v[3] == 1 || v[3] == 2), "Fonction : 1 = cos ; 2 = sin.");
  int f = (int)v[3], lc = 1, hc = 1;
  const char *fn = f == 1 ? "cos" : "sin";
  double lo = 0, hi = 2 * PI;
  int r = iv_parse(s[4], &lo, &hi, &lc, &hc);
  NEED(r >= 0, "Intervalle : écris par exemple [0 ; 2π] ou ]-π ; π] (vide : [0 ; 2π]).");
  char ex_s[160];
  {
    size_t m = 0;
    if (a) m += fmt(ex_s + m, sizeof ex_s - m, "%s%s²(x)", a == 1 ? "" : a == -1 ? "-" : coef_str(a, s[0]), fn);
    if (b) { const char *kb = coef_str(fabs(b), b < 0 && s[1][0] == '-' ? s[1] + 1 : s[1]); int par = strchr(kb, ' ') != NULL || strchr(kb + 1, '-') || strchr(kb, '+');
      m += fmt(ex_s + m, sizeof ex_s - m, "%s%s%s%s%s(x)", m ? (b < 0 ? " - " : " + ") : (b < 0 ? "-" : ""), par ? "(" : "", fabs(b) == 1 ? "" : kb, par ? ")" : "", fn); }
    if (c) m += fmt(ex_s + m, sizeof ex_s - m, " %s %s", c < 0 ? "-" : "+", kstr(fabs(c)));
  }
  const char *ivs = iv_str(lo, hi, lc, hc);
  char ivc[64];
  fmt(ivc, sizeof ivc, "%s", ivs);
  outf(o, "= On pose X = %s(x)\nE(x) = %s, avec X dans [-1 ; 1].\n", fn, ex_s);
  double X[2];
  int nx = 0;
  if (a) {
    double D = b * b - 4 * a * c;
    outf(o, "Trinôme en X : Δ = b² - 4ac = %s\n", kstr(D));
    if (D > 1e-12) { X[0] = (-b - sqrt(D)) / (2 * a), X[1] = (-b + sqrt(D)) / (2 * a), nx = 2; if (X[0] > X[1]) { double t = X[0]; X[0] = X[1]; X[1] = t; } }
    else if (fabs(D) <= 1e-12) X[0] = -b / (2 * a), nx = 1;
    if (nx == 2) outf(o, "X1 = %s ; X2 = %s\nDonc E(x) = %s(%s)(%s)\n", kstr(X[0]), kstr(X[1]), a == 1 ? "" : a == -1 ? "-" : kstr(a), minus_k(fn, X[0]), minus_k(fn, X[1]));
    else if (nx == 1) outf(o, "X0 = %s\nDonc E(x) = %s(%s)²\n", kstr(X[0]), a == 1 ? "" : a == -1 ? "-" : kstr(a), minus_k(fn, X[0]));
    else outf(o, "Δ < 0 : le trinôme garde le signe de a.\n");
  } else { X[0] = -c / b, nx = 1; outf(o, "%s(x) = %s annule E(x).\n", fn, kstr(X[0])); }
  /* les zéros dans l'intervalle */
  double z[48];
  int nz = 0, exact = 1;
  for (int i = 0; i < nx; i++) {
    double k = X[i];
    if (k < -1 - 1e-12 || k > 1 + 1e-12) { outf(o, "%s(x) = %s : impossible (-1 ≤ %s(x) ≤ 1).\n", fn, kstr(k), fn); continue; }
    if (k > 1) k = 1;
    if (k < -1) k = -1;
    double al = f == 1 ? acos(k) : asin(k), fam[2] = {al, f == 1 ? -al : PI - al};
    if (!is_pi_frac(al)) exact = 0;
    for (int j = 0; j < 2; j++)
      for (int t = (int)floor((lo - fam[j]) / (2 * PI)) - 1; t <= (int)ceil((hi - fam[j]) / (2 * PI)) + 1; t++) {
        double xx = fam[j] + 2 * PI * t;
        int dup = 0;
        for (int q = 0; q < nz; q++) if (fabs(z[q] - xx) < 1e-9) dup = 1;
        if (iv_in(xx, lo, hi, 1, 1) && !dup && nz < 46) z[nz++] = xx;
      }
  }
  for (int i = 0; i < nz; i++) for (int k = i + 1; k < nz; k++) if (z[k] < z[i]) { double t = z[i]; z[i] = z[k]; z[k] = t; }
  outf(o, "= Les zéros sur %s\n", ivc);
  if (!nz) outf(o, "Aucun : E(x) ne s'annule pas.\n");
  for (int i = 0; i < nz; i++) outf(o, "x = %s\n", pi_frac(z[i]));
  /* les morceaux : de lo à z0, z0 à z1... ; le signe au milieu */
  double pt[50];
  int np = 0;
  pt[np++] = lo;
  for (int i = 0; i < nz; i++) if (z[i] > lo + 1e-9 && z[i] < hi - 1e-9) pt[np++] = z[i];
  pt[np++] = hi;
  char pos[300] = "", neg[300] = "", row[300] = "";
  size_t lp = 0, ln = 0, lr = 0;
  outf(o, "= Le tableau de signes\n");
  for (int i = 0; i + 1 < np; i++) {
    double m = (pt[i] + pt[i + 1]) / 2, F = f == 1 ? cos(m) : sin(m), e = a * F * F + b * F + c;
    int sg = e > 0 ? 1 : -1;
    int l_ = i == 0 ? lc && !(fabs(a * pow(f == 1 ? cos(lo) : sin(lo), 2) + b * (f == 1 ? cos(lo) : sin(lo)) + c) < 1e-9) : 0;
    int h_ = i + 2 == np ? hc && !(fabs(a * pow(f == 1 ? cos(hi) : sin(hi), 2) + b * (f == 1 ? cos(hi) : sin(hi)) + c) < 1e-9) : 0;
    char p0[24];
    fmt(p0, sizeof p0, "%s", pi_frac(pt[i]));
    const char *piece = tmpbuf();
    fmt((char *)piece, 64, "%s%s ; %s%s", l_ ? "[" : "]", p0, pi_frac(pt[i + 1]), h_ ? "]" : "[");
    outf(o, "Sur %s : E(x) %s 0\n", piece, sg > 0 ? ">" : "<");
    if (sg > 0) lp += fmt(pos + lp, sizeof pos - lp, "%s%s", lp ? " et sur " : "", piece);
    else ln += fmt(neg + ln, sizeof neg - ln, "%s%s", ln ? " et sur " : "", piece);
    lr += fmt(row + lr, sizeof row - lr, "%s%s %s ", i ? "" : "", p0, sg > 0 ? "(+)" : "(-)");
  }
  lr += fmt(row + lr, sizeof row - lr, "%s", pi_frac(hi));
  if (!exact) outf(o, "(zéros approchés : X n'est pas une valeur remarquable)\n");
  COPIE_BEGIN
  outf(W, "On pose X = %s(x) : E(x) = %s.\n", fn, VS(ex_s));
  if (a && nx == 2) {
    char f1[64], f2[64], x1[40], x2[40], ka[40];
    fmt(f1, sizeof f1, "%s", VS(minus_k(fn, X[0]))), fmt(f2, sizeof f2, "%s", VS(minus_k(fn, X[1])));
    fmt(x1, sizeof x1, "%s", VS(kstr(X[0]))), fmt(x2, sizeof x2, "%s", VS(kstr(X[1]))), fmt(ka, sizeof ka, "%s", a == 1 ? "" : a == -1 ? "-" : VS(kstr(a)));
    outf(W, "Les racines du trinôme sont X1 = %s et X2 = %s, donc E(x) = %s(%s)(%s).\n", x1, x2, ka, f1, f2);
  }
  {
    char zs[200] = "";
    size_t lz = 0;
    for (int i = 0; i < nz; i++) lz += fmt(zs + lz, sizeof zs - lz, "%s%s", i ? " ; " : "", pi_frac(z[i]));
    if (nz) outf(W, "Sur %s, E(x) s'annule en %s.\n", ivc, zs);
    else outf(W, "Sur %s, E(x) ne s'annule pas.\n", ivc);
  }
  if (lp) outf(W, "E(x) > 0 sur %s.\n", pos);
  if (ln) outf(W, "E(x) < 0 sur %s.\n", neg);
  COPIE_END
  answers(o, "! Signes : %s\n%s%s%s%s%s%s", row, lp ? "E(x) > 0 sur " : "", lp ? pos : "", lp ? "\n" : "", ln ? "E(x) < 0 sur " : "", ln ? neg : "", ln ? "\n" : "");
}

/* cos(x) = c et sin(x) = s : le point (c ; s) du cercle, puis ses mesures dans l'intervalle. */
static void run_cossin(const double *v, const char *const *s, Out *o) {
  (void)v;
  double c = cval(s[0]), sn = cval(s[1]), lo = -PI, hi = PI;
  int lc = 0, hc = 1;
  NEED(isfinite(c) && isfinite(sn), "Entre cos(x) et sin(x), ex : 1/2 et -√(3)/2 (touche √).");
  int r = iv_parse(s[2], &lo, &hi, &lc, &hc);
  NEED(r >= 0, "Intervalle : écris par exemple ]-π ; π] ou [0 ; 2π] (vide : ]-π ; π]).");
  double n2 = c * c + sn * sn;
  outf(o, "= Vérification\ncos²(x) + sin²(x) = %s\n", fabs(n2 - 1) < 1e-9 ? "1" : kstr(n2));
  if (fabs(n2 - 1) > 1e-6) {
    outf(o, "! Aucun x : il faudrait cos²(x) + sin²(x) = 1.\n");
    COPIE_BEGIN
    outf(W, "cos²(x) + sin²(x) = %s ≠ 1 : aucun réel x ne convient.\n", VS(kstr(n2)));
    COPIE_END
    answers(o, "! Aucune solution : cos²(x) + sin²(x) = %s ≠ 1\n", kstr(n2));
    return;
  }
  double x0 = atan2(sn, c);
  char ivc[64], a0[24];
  fmt(ivc, sizeof ivc, "%s", iv_str(lo, hi, lc, hc));
  fmt(a0, sizeof a0, "%s", pi_frac(x0));
  double al = acos(c > 1 ? 1 : c < -1 ? -1 : c);
  char al_[24];
  fmt(al_, sizeof al_, "%s", pi_frac(al));
  outf(o, "= Sur le cercle\ncos(x) = %s ⇔ x = %s + 2kπ ou x = -%s + 2kπ\n", kstr(c), al_, al_);
  outf(o, "sin(x) = %s %s 0 : on garde %s.\n", kstr(sn), sn < -1e-12 ? "<" : sn > 1e-12 ? ">" : "=", sn < -1e-12 ? "le point du bas" : sn > 1e-12 ? "le point du haut" : "le point de l'axe");
  outf(o, "Donc x = %s + 2kπ, k entier.\n", a0);
  double xs[24];
  int nxs = 0;
  for (int t = (int)floor((lo - x0) / (2 * PI)) - 1; t <= (int)ceil((hi - x0) / (2 * PI)) + 1 && nxs < 24; t++) {
    double xx = x0 + 2 * PI * t;
    if (iv_in(xx, lo, hi, lc, hc)) xs[nxs++] = xx;
  }
  char sol[200];
  size_t L = fmt(sol, sizeof sol, nxs ? "x = " : "Aucun x dans l'intervalle");
  for (int i = 0; i < nxs; i++) L += fmt(sol + L, sizeof sol - L, "%s%s", i ? " ou x = " : "", pi_frac(xs[i]));
  outf(o, "= Dans %s\n%s\n", ivc, sol);
  COPIE_BEGIN
  outf(W, "cos(x) = %s donne x = %s + 2kπ ou x = -%s + 2kπ (k entier).\n", VS(kstr(c)), al_, al_);
  outf(W, "Comme sin(x) = %s, on garde x = %s + 2kπ.\n", VS(kstr(sn)), a0);
  outf(W, "Dans %s : %s.\n", ivc, sol);
  COPIE_END
  answers(o, "! %s\n", sol);
}

/* cos et sin d'un angle qui dépend d'un entier n (2nπ, (2n+1)π, nπ/2...) : on remplace n par 0, 1, 2 pour lire
   θ = aπ + b·nπ, puis on regarde les cas selon le reste de n (le cercle ne tourne que par demi-tours ou quarts de tour). */
/* θ = aπ + b·nπ lu dans le texte (n remplacé par 0, 1, 2) ; renvoie la période P en n (le point revient au même endroit
   tous les P pas), -1 si mal écrit, -2 si n n'est pas au premier degré, 0 si b n'est pas une fraction simple. */
static int anglen_parse(const char *e, double *a_, double *bq_) {
  double f[3];
  for (int k = 0; k < 3; k++) {
    char b[160];
    size_t L = 0;
    for (const char *p = e; *p && L < sizeof b - 8; p++) {
      if (*p != 'n') { b[L++] = *p; continue; }
      unsigned char pc = p > e ? (unsigned char)p[-1] : 0, nc = (unsigned char)p[1];
      if (isdigit(pc) || pc == ')' || pc == 0x80) b[L++] = '*';
      L += (size_t)fmt(b + L, sizeof b - L, "(%d)", k);
      if (isdigit(nc) || nc == '(' || nc == 0xCF) b[L++] = '*';
    }
    b[L] = 0;
    f[k] = cval(b);
    if (!isfinite(f[k])) return -1;
  }
  if (fabs((f[2] - f[1]) - (f[1] - f[0])) >= 1e-9) return -2;
  double bq = (f[1] - f[0]) / PI;
  *a_ = f[0] / PI, *bq_ = bq;
  for (int q = 1; q <= 24; q++) { double t = bq * q / 2; if (fabs(t - floor(t + 0.5)) < 1e-9) return q; }
  return 0;
}
static void run_anglen(const double *v, const char *const *s, Out *o) {
  (void)v;
  const char *e = s[0];
  NEED(strchr(e, 'n'), "Écris l'angle avec n, ex : (2n+1)π, nπ/2, -π/2 + 2nπ.");
  double a, bq;
  int P = anglen_parse(e, &a, &bq);
  NEED(P != -1, "Angle mal écrit, ex : (2n+1)π, nπ/2, -π/2 + (2n+1)π.");
  NEED(P != -2, "L'angle doit être de la forme aπ + b·nπ (n au premier degré).");
  NEED(P > 0, "Le coefficient de nπ doit être une fraction simple (ex : 2, 1, 1/2, 2/3).");
  char aa[24], bb[24];
  fmt(aa, sizeof aa, "%s", pi_frac(a * PI)), fmt(bb, sizeof bb, "%s", pi_frac(bq * PI));
  outf(o, "= L'angle\nθ = %s + n × %s (n entier)\n", aa, bb);
  double cv[24], sv[24];
  for (int r = 0; r < P; r++) cv[r] = cos((a + bq * r) * PI), sv[r] = sin((a + bq * r) * PI);
  int cconst = 1, sconst = 1;
  for (int r = 1; r < P; r++) { if (fabs(cv[r] - cv[0]) > 1e-9) cconst = 0; if (fabs(sv[r] - sv[0]) > 1e-9) sconst = 0; }
#define EX(x) (rem_val(x, &q0, &q2, &q3) ? rem_str(q0, q2, q3) : G(x))
  double q0, q2, q3;
  char ans[300];
  size_t la = 0;
  if (P == 1) {
    outf(o, "n × %s est un nombre entier de tours (2π) : on l'enlève.\nθ a la même image que %s.\n", bb, aa);
    char c_[40];
    fmt(c_, sizeof c_, "%s", EX(cv[0]));
    la = fmt(ans, sizeof ans, "cos(θ) = %s et sin(θ) = %s, pour tout n", c_, EX(sv[0]));
  } else if (P == 2) {
    outf(o, "n × %s : un nombre entier de demi-tours (π).\nn pair : même point que %s ; n impair : le point opposé.\n", bb, aa);
    char c_[40], s_[40];
    fmt(c_, sizeof c_, "%s", EX(cv[0])), fmt(s_, sizeof s_, "%s", EX(sv[0]));
    if (cconst && sconst) la = fmt(ans, sizeof ans, "cos(θ) = %s et sin(θ) = %s, pour tout n", c_, s_);
    else {
      if (fabs(cv[0]) < 1e-12) la += fmt(ans + la, sizeof ans - la, "cos(θ) = 0 ; ");
      else la += fmt(ans + la, sizeof ans - la, "cos(θ) = %s(-1)ⁿ%s%s ; ", cv[0] < 0 ? "-" : "", fabs(fabs(cv[0]) - 1) < 1e-12 ? "" : " × ", fabs(fabs(cv[0]) - 1) < 1e-12 ? "" : (cv[0] < 0 ? c_ + 1 : c_));
      if (fabs(sv[0]) < 1e-12) la += fmt(ans + la, sizeof ans - la, "sin(θ) = 0");
      else la += fmt(ans + la, sizeof ans - la, "sin(θ) = %s(-1)ⁿ%s%s", sv[0] < 0 ? "-" : "", fabs(fabs(sv[0]) - 1) < 1e-12 ? "" : " × ", fabs(fabs(sv[0]) - 1) < 1e-12 ? "" : (sv[0] < 0 ? s_ + 1 : s_));
      outf(o, "n pair : cos(θ) = %s, sin(θ) = %s\n", c_, s_);
      fmt(c_, sizeof c_, "%s", EX(cv[1])), fmt(s_, sizeof s_, "%s", EX(sv[1]));
      outf(o, "n impair : cos(θ) = %s, sin(θ) = %s\n", c_, s_);
    }
  } else {
    outf(o, "Le point revient au même endroit tous les %d pas : on regarde le reste de n.\n", P);
    la = fmt(ans, sizeof ans, "Selon le reste de n par %d (k entier) :", P);
    for (int r = 0; r < P; r++) {
      char c_[40];
      fmt(c_, sizeof c_, "%s", EX(cv[r]));
      char s_[40];
      fmt(s_, sizeof s_, "%s", EX(sv[r]));
      outf(o, "n = %dk + %d : θ ≡ %s, cos(θ) = %s, sin(θ) = %s\n", P, r, pi_frac(fmod((a + bq * r) * PI, 2 * PI)), c_, s_);
      if (P <= 6) { char rr[8] = ""; if (r) fmt(rr, sizeof rr, " + %d", r); la += fmt(ans + la, sizeof ans - la, "\nn = %dk%s : cos = %s, sin = %s", P, rr, c_, s_); }
    }
  }
#undef EX
  COPIE_BEGIN
  outf(W, "Pour n entier, θ = %s + n × %s.\n", aa, bb);
  if (la) outf(W, "%s.\n", ans);
  COPIE_END
  if (P <= 6) answers(o, "! %s\n", ans);
  else answers(o, "! %s (voir le détail)\n", ans);
}

/* Génère une fonction Python avec for et montre son exécution terme par terme.
   Le modèle est u(0)=u0 et u(n+1)=a*u(n)+b. */
static void run_python_for_suite(const double *v, const char *const *s, Out *o) {
  (void)s;
  double u0 = v[0], a = v[1], b = v[2], nr = v[3];
  NEED(isfinite(u0) && isfinite(a) && isfinite(b), "Entre u0, a et b.");
  NEED(is_int(nr) && nr >= 0 && nr <= 500, "Le rang n doit être un entier entre 0 et 500.");
  int n = (int)nr;
  outf(o, "= Suite à programmer\nu(0) = %s\nu(n+1) = %s\n", N(u0), affine(a, b, "u(n)", " × "));
  outf(o, "= Code Python\ndef suite(n):\n    u = %s\n    for i in range(1, n + 1):\n        u = %s\n    return u\n\nprint(suite(%d))\n", DEC(u0), affine(a, b, "u", "*"), n);
  outf(o, "= Comprendre la boucle\n1. u reçoit le terme initial u(0).\n2. range(1, n + 1) fait parcourir i de 1 à n inclus.\n3. À chaque tour, u est remplacé par le terme suivant.\n4. Après n tours, u contient u(n).\n\n");
  outf(o, "= Trace d'exécution\nu(0) = %s\n", N(u0));
  double u = u0;
  int shown = n <= 12 ? n : 10;
  for (int i = 1; i <= n; i++) {
    double previous = u;
    double next = a * previous + b;
    if (!isfinite(next)) {
      outf(o, "! Dépassement numérique au rang %d : le calcul s'arrête.\n", i);
      return;
    }
    u = next;
    if (i <= shown) outf(o, "u(%d) = %s = %s\n", i, affine(a, b, NP(previous), " × "), N(u));
    else if (i == shown + 1) outf(o, "... étapes intermédiaires masquées ...\n");
  }
  outf(o, "= Résultat\nu(%d) = %s\n", n, N(u));
  if (n == 0) outf(o, "Vérification : avec n = 0, la boucle ne fait aucun tour ; u garde sa valeur de départ u(0).\n");
  else outf(o, "Vérification : la boucle fait exactement %d tour%s, un par terme calculé.\n", n, n > 1 ? "s" : "");
  COPIE_BEGIN
  outf(W, "La variable u vaut d'abord u(0) = %s. La boucle for i in range(1, n + 1) s'exécute %d fois :\n", CP(u0), n);
  outf(W, "à chaque tour, u est remplacé par %s × u + %s, c'est-à-dire par le terme suivant.\n", CP(a), CPP(b));
  outf(W, "Après %d tours, u contient u(%d) : print(suite(%d)) affiche %s.\n", n, n, n, CP(u));
  COPIE_END
  answers(o, "! print(suite(%d)) affiche %s\nC'est u(%d), le terme de rang %d.\n", n, N(u), n, n);
}

/* Étude de la limite d'une suite affine u(n+1)=a*u(n)+b. */

/* ---------- Économie : coûts, recette, bénéfice ----------
   Écrits pour un élève qui débute : chaque résultat est suivi d'une phrase \"En clair\". */


/* Plus grande (want_max) ou plus petite valeur de f sur [a ; b] : balayage puis affinage par trisection. */
static double best_on(int f, double a, double b, int want_max, double *at) {
  const int steps = 1000;
  double bx = a, by = NAN;
  for (int k = 0; k <= steps; k++) {
    double x = a + (b - a) * k / steps, y = ev(f, x);
    if (!isfinite(y)) continue;
    if (isnan(by) || (want_max ? y > by : y < by)) { by = y; bx = x; }
  }
  if (isnan(by)) { *at = NAN; return NAN; }
  double lo = bx - (b - a) / steps, hi = bx + (b - a) / steps;
  if (lo < a) lo = a;
  if (hi > b) hi = b;
  for (int it = 0; it < 80; it++) {
    double m1 = lo + (hi - lo) / 3, m2 = hi - (hi - lo) / 3, y1 = ev(f, m1), y2 = ev(f, m2);
    if (!isfinite(y1) || !isfinite(y2)) break;
    if (want_max ? y1 < y2 : y1 > y2) lo = m1;
    else hi = m2;
  }
  double x = (lo + hi) / 2, y = ev(f, x);
  if (isfinite(y) && (want_max ? y >= by : y <= by)) { by = y; bx = x; }
  if (fabs(bx - round(bx)) < 1e-6) { bx = round(bx); by = ev(f, bx); } /* 10.0000001 -> 10 */
  *at = bx;
  return by;
}

/* Valeurs où f s'annule (changement de signe) sur [a ; b], au plus max. */
static int roots_on(int f, double a, double b, double *r, int max) {
  const int steps = 2000;
  int n = 0;
  double x0 = a, f0 = ev(f, a);
  if (isfinite(f0) && fabs(f0) < 1e-12) r[n++] = a;
  for (int k = 1; k <= steps && n < max; k++) {
    double x1 = a + (b - a) * k / steps, f1 = ev(f, x1);
    if (isfinite(f0) && isfinite(f1) && f1 == 0) { r[n++] = x1; }
    else if (isfinite(f0) && isfinite(f1) && f0 * f1 < 0) {
      double lo = x0, hi = x1, flo = f0;
      for (int it = 0; it < 70; it++) {
        double m = (lo + hi) / 2, fm = ev(f, m);
        if (flo * fm <= 0) hi = m;
        else { lo = m; flo = fm; }
      }
      double x = (lo + hi) / 2;
      if (fabs(x - round(x)) < 1e-7) x = round(x);
      if (fabs(ev(f, x)) < 1e-6 * fmax(1, fabs(ev(f, x0)))) r[n++] = x;
    }
    x0 = x1;
    f0 = f1;
  }
  return n;
}

/* Écrit « nom(q) = expression », développée si c'est un polynôme plus lisible. */
static void show_fn(Out *o, const char *name, int f) {
  double c[PD];
  outf(o, "%s(q) = ", name);
  pr(o, f);
  outf(o, "\n");
  if (poly(f, c) >= 0) {
    char t[200];
    Out w = {t, sizeof t, 0};
    t[0] = 0;
    pr(&w, f);
    if (strcmp(t, pstr(c))) outf(o, "  = %s\n", pstr(c));
  }
}

static void cmarg(const double *v, const char *const *s, Out *o) {
  cas_reset();
  int C = cas_parse(s[0]);
  NEED(C >= 0, "Je ne comprends pas C(q). Exemple : q^2 + 10q + 400 (touche q : alpha puis q, ou x,n,t).");
  double q = v[1], p = v[2];
  NEED(isfinite(q) && q > 0, "Quantité q : un nombre plus grand que 0 (ex : 20).");
  int Cm = d(C), CM = mk('/', C, node('x', 0, -1, -1));
  NEED(!perr, "Expression trop longue.");
  double c = ev(C, q), cm = ev(Cm, q), cmoy = c / q, c1 = ev(C, q + 1);
  NEED(isfinite(c) && isfinite(cm), "C(q) n'est pas calculable pour cette quantité.");

  outf(o, "= Les réponses\n! Coût total C(%s) = %s ; coût moyen CM = %s ; coût marginal Cm = %s\n", N(q), M(c), M(cmoy), M(cm));
  outf(o, cm < cmoy - 1e-9 ? "Cm < CM : produire plus fait baisser le coût moyen.\n" : cm > cmoy + 1e-9 ? "Cm > CM : produire plus fait monter le coût moyen.\n" : "Cm = CM : le coût moyen est à son minimum.\n");
  outf(o, "= Pour la copie\nLe coût total de %s unités est C(%s) = %s.\n", CP(q), CP(q), CP(c));
  outf(o, "Le coût moyen est CM(%s) = C(%s) / %s = %s / %s", CP(q), CP(q), CP(q), CP(c), CP(q));
  outf(o, " = %s.\n", VIRG(M(cmoy)));
  outf(o, "Le coût marginal est approché par la dérivée : Cm(%s) = C'(%s) = %s.\n", CP(q), CP(q), CP(cm));
  outf(o, "(Exactement : la %s-ième unité coûte C(%s) - C(%s) = %s.)\n", CP(q + 1), CP(q + 1), CP(q), CP(c1 - c));
  outf(o, cm < cmoy - 1e-9 ? "Cm < CM : produire une unité de plus fait baisser le coût moyen.\n" : cm > cmoy + 1e-9 ? "Cm > CM : produire une unité de plus fait augmenter le coût moyen.\n" : "Cm = CM : le coût moyen est à son minimum.\n");
  outf(o, "= Ta fonction coût\n");
  show_fn(o, "C", C);
  outf(o, "C(q) = ce que coûte la fabrication de q unités, en tout.\n");

  outf(o, "= 1) Coût total\nC(%s) = %s\n", N(q), M(c));
  outf(o, "En clair : fabriquer %s unités coûte %s en tout.\n", N(q), M(c));

  outf(o, "= 2) Coût moyen (par unité)\n! CM(q) = C(q) / q\n");
  outf(o, "CM(%s) = %s / %s = %s\n", N(q), M(c), N(q), M(cmoy));
  outf(o, "En clair : chaque unité coûte en moyenne %s.\n", M(cmoy));

  outf(o, "= 3) Coût marginal\n! Cm(q) = C'(q) : la dérivée du coût\n");
  outf(o, "C'(q) = ");
  pr(o, Cm);
  outf(o, "\n");
  {
    double pc[PD];
    if (poly(Cm, pc) >= 0) {
      char t[200];
      Out w = {t, sizeof t, 0};
      t[0] = 0;
      pr(&w, Cm);
      if (strcmp(t, pstr(pc))) outf(o, "  = %s\n", pstr(pc));
    }
  }
  outf(o, "Cm(%s) = C'(%s) = %s\n", N(q), N(q), M(cm));
  outf(o, "Vérification \"une unité de plus\" :\nC(%s) - C(%s) = %s - %s = %s\n", N(q + 1), N(q), M(c1), M(c), M(c1 - c));
  outf(o, "En clair : fabriquer une unité de plus (la %se) coûte environ %s de plus.\n", N(q + 1), M(cm));

  outf(o, "= 4) Comparer Cm et CM\n");
  if (fabs(cm - cmoy) < 1e-9 * fmax(1, fabs(cmoy))) outf(o, "Cm = CM : le coût moyen est à son plus bas ici.\n");
  else if (cm < cmoy) outf(o, "Cm = %s < CM = %s\nLa prochaine unité coûte moins que la moyenne : produire un peu plus fait BAISSER le coût moyen.\n", M(cm), M(cmoy));
  else outf(o, "Cm = %s > CM = %s\nLa prochaine unité coûte plus que la moyenne : produire plus fait MONTER le coût moyen.\n", M(cm), M(cmoy));

  double qmax = fmax(4 * q, 50), at, best = best_on(CM, qmax / 4000, qmax, 0, &at);
  outf(o, "= 5) Coût moyen le plus bas\n");
  if (isfinite(best) && at > qmax / 4000 * 1.5 && at < qmax * 0.999) {
    outf(o, "Sur ]0 ; %s], CM est le plus bas pour q ≈ %s : CM ≈ %s.\n", N(qmax), M(at), M(best));
    outf(o, "! À ce point, Cm = CM (ici Cm ≈ %s).\n", M(ev(Cm, at)));
    outf(o, "En clair : c'est la quantité où chaque unité revient le moins cher.\n");
  } else outf(o, "Sur ]0 ; %s], le coût moyen n'a pas de minimum à l'intérieur : il ne fait que %s.\n", N(qmax),
              isfinite(best) && at >= qmax * 0.999 ? "baisser" : "monter");

  if (isfinite(p)) {
    double R = p * q, B = R - c;
    outf(o, "= 6) Avec le prix de vente p = %s\n", M(p));
    outf(o, "Recette : R(q) = p × q = %s × %s = %s\n", M(p), N(q), M(R));
    outf(o, "Bénéfice : B(q) = R(q) - C(q) = %s - %s = %s\n", M(R), M(c), M(B));
    outf(o, B >= 0 ? "En clair : l'entreprise gagne %s.\n" : "En clair : l'entreprise perd %s.\n", M(fabs(B)));
    outf(o, "Recette marginale = p = %s (chaque unité vendue rapporte p).\n", M(p));
    outf(o, cm < p ? "Cm = %s < p : une unité de plus rapporte plus qu'elle ne coûte. On a intérêt à produire plus.\n"
                   : "Cm = %s ≥ p : une unité de plus coûte plus qu'elle ne rapporte. Produire plus fait perdre.\n", M(cm));
    cas_reset(); /* nouvel arbre : B(q) = p×q - C(q) */
    int C2 = cas_parse(s[0]), Bf = mk('-', mk('*', num(p), node('x', 0, -1, -1)), C2);
    double bq, bb = best_on(Bf, 0, qmax, 1, &bq);
    if (!perr && isfinite(bb)) {
      outf(o, "Sur [0 ; %s], le bénéfice est le plus grand pour q ≈ %s : B ≈ %s.\n", N(qmax), M(bq), M(bb));
      if (bq > 0 && bq < qmax * 0.999) outf(o, "! Au bénéfice maximal : Cm = p (coût marginal = prix).\n");
    }
  }
}
static void run_cmarg(const double *v, const char *const *s, Out *o) { VAR = 'q'; cmarg(v, s, o); VAR = 'x'; }

static void benef(const double *v, const char *const *s, Out *o) {
  cas_reset();
  int C = cas_parse(s[0]);
  NEED(C >= 0, "Je ne comprends pas C(q). Exemple : q^2 + 10q + 400.");
  double price = v[1];
  int R = isfinite(price) ? mk('*', num(price), node('x', 0, -1, -1)) : cas_parse(s[1]);
  NEED(R >= 0, "R(q) : un prix (ex : 50) ou une expression (ex : 60q - 0.5q^2).");
  double a = isfinite(v[2]) ? v[2] : 0, b = v[3];
  NEED(isfinite(b) && b > a, "q max doit être plus grand que q min (ex : q min = 0, q max = 100).");
  int B = mk('-', R, C), dB = d(B);
  NEED(!perr, "Expression trop longue.");
  {
    double at0, best0 = best_on(B, a, b, 1, &at0), r0[8];
    int nr0 = roots_on(B, a, b, r0, 8);
    if (isfinite(best0)) {
      outf(o, "= Les réponses\n! Bénéfice le plus grand pour q ≈ %s : B ≈ %s\n", M(at0), M(best0));
      if (nr0 == 2) outf(o, "Rentable (B ≥ 0) pour q entre %s et %s.\n", M(r0[0]), M(r0[1]));
      else if (!nr0) outf(o, best0 > 0 ? "Toujours rentable sur l'intervalle.\n" : "Jamais rentable sur l'intervalle.\n");
    }
  }

  {
    double at1, best1 = best_on(B, a, b, 1, &at1);
    outf(o, "= Pour la copie\nLe bénéfice est B(q) = R(q) - C(q) = ");
    prv(o, B);
    outf(o, ".\nB'(q) = ");
    prv(o, dB);
    if (isfinite(best1)) {
      outf(o, " s'annule en q %s %s en passant du positif au négatif.\n", EQ(at1), VIRG(M(at1)));
      outf(o, "B est donc croissante puis décroissante : le bénéfice est maximal pour q %s %s, et vaut B %s %s.\n", EQ(at1), VIRG(M(at1)), EQ(best1), VIRG(M(best1)));
    } else outf(o, ".\n");
  }
  outf(o, "= Les fonctions\n");
  show_fn(o, "C", C);
  show_fn(o, "R", R);
  outf(o, "= Bénéfice\n! B(q) = R(q) - C(q)\n");
  show_fn(o, "B", B);
  outf(o, "En clair : B > 0, on gagne de l'argent ; B < 0, on en perd.\n");
  outf(o, "= Dérivée\nB'(q) = ");
  pr(o, dB);
  outf(o, "\n");

  /* Sens de variation : signe de B' entre ses zéros */
  double z[8];
  int nz = roots_on(dB, a, b, z, 8);
  outf(o, "= Variations sur [%s ; %s]\n", N(a), N(b));
  double pts[10];
  int np = 0;
  pts[np++] = a;
  for (int i = 0; i < nz; i++) if (z[i] > a && z[i] < b) pts[np++] = z[i];
  pts[np++] = b;
  for (int i = 0; i + 1 < np; i++) {
    double m = (pts[i] + pts[i + 1]) / 2, sg = ev(dB, m);
    outf(o, "- sur [%s ; %s] : B' %s 0, B %s\n", M(pts[i]), M(pts[i + 1]), sg > 0 ? ">" : "<", sg > 0 ? "augmente" : "diminue");
  }
  double at, best = best_on(B, a, b, 1, &at);
  outf(o, "= Bénéfice maximal\n");
  NEED(isfinite(best), "B(q) n'est pas calculable sur cet intervalle.");
  if (at > a && at < b) outf(o, "B'(q) = 0 pour q ≈ %s.\n", M(at));
  outf(o, "! B est le plus grand pour q ≈ %s : B ≈ %s\n", M(at), M(best));
  outf(o, best > 0 ? "En clair : en fabriquant et vendant %s unités, on gagne le plus : %s.\n"
                   : "En clair : même au mieux (q = %s), on perd de l'argent (%s).\n", M(at), M(best));
  double r[8];
  int nr = roots_on(B, a, b, r, 8);
  outf(o, "= Zone rentable (B ≥ 0)\n");
  if (!nr) outf(o, ev(B, (a + b) / 2) > 0 ? "B > 0 sur tout l'intervalle : toujours rentable.\n" : "B < 0 sur tout l'intervalle : jamais rentable.\n");
  else {
    for (int i = 0; i < nr; i++) outf(o, "B(q) = 0 pour q ≈ %s\n", M(r[i]));
    double edges[10];
    int ne = 0;
    edges[ne++] = a;
    for (int i = 0; i < nr; i++) if (r[i] > a && r[i] < b) edges[ne++] = r[i];
    edges[ne++] = b;
    for (int i = 0; i + 1 < ne; i++)
      if (ev(B, (edges[i] + edges[i + 1]) / 2) > 0) outf(o, "! Rentable pour q entre %s et %s.\n", M(edges[i]), M(edges[i + 1]));
  }
}
static void run_benef(const double *v, const char *const *s, Out *o) { VAR = 'q'; benef(v, s, o); VAR = 'x'; }

static void run_equil(const double *v, const char *const *s, Out *o) {
  (void)s;
  double a = v[0], b = v[1], c = v[2], dd = v[3], pt = v[4];
  NEED(isfinite(a) && isfinite(b) && isfinite(c) && isfinite(dd), "Remplis a, b, c et d (demande Qd = a - b×P, offre Qo = c + d×P).");
  outf(o, "= Les deux courbes\nDemande : Qd = %s\nOffre : Qo = %s\n", lin3(a, -b, 0, "", "P", NULL), lin3(c, dd, 0, "", "P", NULL));
  outf(o, "En clair : quand le prix monte, les acheteurs veulent moins (demande) et les vendeurs proposent plus (offre).\n");
  NEED(b + dd != 0, "b + d = 0 : les deux droites sont parallèles, pas d'équilibre.");
  double P = (a - c) / (b + dd), Q = a - b * P;
  outf(o, "= Prix d'équilibre\nOn cherche P tel que Qd = Qo :\n");
  outf(o, "%s = %s\n", lin3(a, -b, 0, "", "P", NULL), lin3(c, dd, 0, "", "P", NULL));
  outf(o, "%s - %s = (%s + %s) × P\n", N(a), NP(c), N(b), NP(dd));
  outf(o, "P = %s / %s\n", N(a - c), N(b + dd));
  outf(o, "! P* = %s\n", N(P));
  outf(o, "= Quantité d'équilibre\nQ* = %s - %s × %s = %s\n", N(a), N(b), N(P), N(Q));
  outf(o, "! Q* = %s\n", N(Q));
  if (P < 0 || Q < 0) outf(o, "Attention : un prix ou une quantité négatifs n'ont pas de sens ici. Vérifie les signes de a, b, c, d.\n");
  outf(o, "En clair : au prix %s, on vend exactement %s unités : ni stock en trop, ni manque.\n", N(P), N(Q));
  outf(o, "Vérification : Qd = %s et Qo = %s %s %s × %s = %s : c'est bien la même quantité.\n", N(Q), N(c), dd < 0 ? "-" : "+", N(fabs(dd)), N(P), N(c + dd * P));
  outf(o, "Dépense des acheteurs = P* × Q* = %s\n", N(P * Q));
  COPIE_BEGIN
  outf(W, "À l'équilibre, la quantité demandée est égale à la quantité offerte :\n%s = %s\n", VS(lin3(a, -b, 0, "", "P", NULL)), VS(lin3(c, dd, 0, "", "P", NULL)));
  outf(W, "⇔ %s = %s ⇔ P* = %s.\n", VS(lin3(b + dd, 0, 0, "P", "", NULL)), CP(a - c), CP(P));
  outf(W, "On remplace dans la demande : Q* = %s - %s × %s = %s.\n", CP(a), CP(b), CPP(P), CP(Q));
  outf(W, "Le prix d'équilibre est %s et la quantité échangée %s.\n", CP(P), CP(Q));
  COPIE_END
  answers(o, "! Prix d'équilibre P* = %s ; quantité Q* = %s\nÀ ce prix, offre = demande.\n", N(P), N(Q));
  if (isfinite(pt)) {
    double qd = a - b * pt, qo = c + dd * pt;
    outf(o, "= Au prix P = %s\nQd = %s ; Qo = %s\n", N(pt), N(qd), N(qo));
    if (fabs(qd - qo) < 1e-9) outf(o, "C'est le prix d'équilibre.\n");
    else if (qo > qd) outf(o, "! Excédent d'offre : %s unités en trop.\nLes vendeurs ne vendent pas tout : le prix va baisser.\n", N(qo - qd));
    else outf(o, "! Pénurie (excès de demande) : il manque %s unités.\nTrop d'acheteurs : le prix va monter.\n", N(qd - qo));
  }
}

/* ---------- Bases (Seconde) : pour reprendre confiance ---------- */

static void run_regle3(const double *v, const char *const *s, Out *o) {
  (void)s;
  double a = v[0], b = v[1], c = v[2];
  NEED(isfinite(a) && isfinite(b) && isfinite(c), "Remplis les trois nombres : a donne b, c donne ?");
  NEED(a != 0, "a ne peut pas valoir 0 (on divise par a).");
  double x = b * c / a;
  outf(o, "= Le tableau\n%s → %s\n%s → ?\n", N(a), N(b), N(c));
  outf(o, "= Produit en croix\n! ? = b × c / a\n? = %s × %s / %s\n? = %s / %s\n", N(b), N(c), N(a), N(b * c), N(a));
  outf(o, "! ? = %s\n", N(x));
  outf(o, "= Autre façon : le coefficient\nOn passe de la 1re ligne à la 2e en multipliant par k = b / a = %s.\n", N(b / a));
  outf(o, "%s × %s = %s\n", N(c), N(b / a), N(x));
  outf(o, "En clair : si %s donne %s, alors %s donne %s.\n", N(a), N(b), N(c), N(x));
  outf(o, "Vérification : %s / %s = %s / %s ? oui, les deux font %s.\n", N(b), N(a), N(x), N(c), N(b / a));
  COPIE_BEGIN
  outf(W, "Les deux grandeurs sont proportionnelles, donc d'après l'égalité des produits en croix :\n? = %s × %s / %s", CP(b), CP(c), CP(a));
  outf(W, " = %s / %s = %s.\n", CP(b * c), CP(a), CP(x));
  outf(W, "Si %s correspond à %s, alors %s correspond à %s.\n", CP(a), CP(b), CP(c), CP(x));
  COPIE_END
  answers(o, "! ? = %s\nSi %s donne %s, alors %s donne %s.\n", N(x), N(a), N(b), N(c), N(x));
}

static void run_pourc(const double *v, const char *const *s, Out *o) {
  (void)s;
  double tot = v[0], t = v[1], part = v[2];
  int n = isfinite(tot) + isfinite(t) + isfinite(part);
  NEED(n >= 2, "Remplis 2 cases sur 3 et laisse la dernière vide.");
  if (isfinite(tot) && isfinite(t)) {
    double p = tot * t / 100;
    outf(o, "= %s %% de %s\n! partie = total × t / 100\n  = %s × %s / 100 = %s\n", N(t), N(tot), N(tot), N(t), N(p));
    outf(o, "En clair : %s %% de %s, c'est %s.\n", N(t), N(tot), N(p));
    outf(o, "= Augmenter ou baisser de %s %%\n", N(t));
    outf(o, "Hausse : × (1 + %s/100) = × %s\n%s → %s\n", N(t), N(1 + t / 100), N(tot), N(tot * (1 + t / 100)));
    outf(o, "Baisse : × (1 - %s/100) = × %s\n%s → %s\n", N(t), N(1 - t / 100), N(tot), N(tot * (1 - t / 100)));
    if (isfinite(part) && fabs(part - p) > 1e-9) outf(o, "(la partie que tu as donnée, %s, ne correspond pas : on garde le calcul)\n", N(part));
    COPIE_BEGIN
    outf(W, "Prendre %s %% de %s revient à multiplier par %s / 100 : ", CP(t), CP(tot), CP(t));
    outf(W, "%s × %s / 100 = %s.\n", CP(tot), CP(t), CP(p));
    outf(W, "Augmenter de %s %% revient à multiplier par 1 + %s / 100 = %s : ", CP(t), CP(t), CP(1 + t / 100));
    outf(W, "%s × %s = %s.\n", CP(tot), CP(1 + t / 100), CP(tot * (1 + t / 100)));
    outf(W, "Diminuer de %s %% revient à multiplier par 1 - %s / 100 = %s : ", CP(t), CP(t), CP(1 - t / 100));
    outf(W, "%s × %s = %s.\n", CP(tot), CP(1 - t / 100), CP(tot * (1 - t / 100)));
    COPIE_END
    answers(o, "! %s %% de %s = %s\nAvec +%s %% : %s ; avec -%s %% : %s\n", N(t), N(tot), N(p), N(t), N(tot * (1 + t / 100)), N(t), N(tot * (1 - t / 100)));
  } else if (isfinite(tot) && isfinite(part)) {
    NEED(tot != 0, "Le total ne peut pas valoir 0.");
    double tt = part / tot * 100;
    outf(o, "= Quel pourcentage ?\n! t = partie / total × 100\n  = %s / %s × 100 %s %s %%\n", N(part), N(tot), EQ(tt), M(tt));
    outf(o, "En clair : %s représente %s %% de %s.\n", N(part), M(tt), N(tot));
    COPIE_BEGIN
    outf(W, "La proportion est partie / total = %s / %s %s %s, soit %s %%.\n", CP(part), CP(tot), EQ(tt / 100), VIRG(G(tt / 100)), VIRG(M(tt)));
    outf(W, "Donc %s représente %s%s %% de %s.\n", CP(part), EQ(tt)[0] == '=' ? "" : "environ ", VIRG(M(tt)), CP(tot));
    COPIE_END
    answers(o, "! %s représente %s%s %% de %s\n", N(part), EQ(tt)[0] == '=' ? "" : "environ ", M(tt), N(tot));
  } else {
    NEED(t != 0, "Le pourcentage ne peut pas valoir 0 ici.");
    double tt = part * 100 / t;
    outf(o, "= Retrouver le total\n! total = partie × 100 / t\n  = %s × 100 / %s = %s\n", N(part), N(t), N(tt));
    outf(o, "En clair : si %s %% font %s, le total est %s.\n", N(t), N(part), N(tt));
    COPIE_BEGIN
    outf(W, "On note T le total : %s %% de T vaut %s, donc T × %s / 100 = %s.\n", CP(t), CP(part), CP(t), CP(part));
    outf(W, "D'où T = %s × 100 / %s = %s.\n", CP(part), CP(t), CP(tt));
    COPIE_END
    answers(o, "! Total = %s\n%s %% de %s font bien %s.\n", N(tt), N(t), N(tt), N(tt * t / 100));
  }
}


static void run_pythag(const double *v, const char *const *s, Out *o) {
  (void)s;
  double a = v[0], b = v[1], c = v[2];
  int n = isfinite(a) + isfinite(b) + isfinite(c);
  NEED(n >= 2, "Remplis 2 longueurs (ou les 3 pour vérifier). c = le plus grand côté (l'hypoténuse).");
  NEED((!isfinite(a) || a > 0) && (!isfinite(b) || b > 0) && (!isfinite(c) || c > 0), "Les longueurs doivent être > 0.");
  outf(o, "= Théorème de Pythagore\n! Triangle rectangle : a² + b² = c²\nc = l'hypoténuse, le côté en face de l'angle droit (le plus long).\n");
  if (n == 3) {
    double l = a * a + b * b, r = c * c;
    outf(o, "= Vérifier si le triangle est rectangle\na² + b² = %s + %s = %s\nc² = %s\n", N(a * a), N(b * b), N(l), N(r));
    NEED(c >= a && c >= b, "c doit être le plus grand côté (l'hypoténuse) : échange les cases.");
    COPIE_BEGIN
    outf(W, "Le plus grand côté mesure %s. D'une part, c² = %s² = %s.\n", CP(c), CP(c), CP(r));
    outf(W, "D'autre part, a² + b² = %s² + %s² = %s.\n", CP(a), CP(b), CP(l));
    if (fabs(l - r) < 1e-9 * fmax(1, r)) outf(W, "On constate que c² = a² + b², donc d'après la réciproque du théorème de Pythagore, le triangle est rectangle ; l'angle droit est en face du côté de longueur %s.\n", CP(c));
    else outf(W, "On constate que c² ≠ a² + b², donc d'après la contraposée du théorème de Pythagore, le triangle n'est pas rectangle.\n");
    COPIE_END
    if (fabs(l - r) < 1e-9 * fmax(1, r)) { outf(o, "! Égalité : le triangle EST rectangle (réciproque de Pythagore).\n"); answers(o, "! Le triangle est rectangle (a² + b² = c²).\nL'angle droit est en face du côté c.\n"); }
    else { outf(o, "! Pas égal : le triangle N'EST PAS rectangle.\n"); answers(o, "! Le triangle n'est pas rectangle : a² + b² = %s, mais c² = %s.\n", N(l), N(r)); }
    return;
  }
  if (!isfinite(c)) {
    double s2 = a * a + b * b;
    outf(o, "= Calcul de l'hypoténuse c\nc² = a² + b² = %s + %s = %s\n", N(a * a), N(b * b), N(s2));
    outf(o, "c = %s", root_str(s2));
    if (is_int(sqrt(s2))) outf(o, "\n");
    else outf(o, " ≈ %s\n", N(round(sqrt(s2) * 1000) / 1000));
    outf(o, "En clair : le plus grand côté mesure %s %s.\n", is_int(sqrt(s2)) ? "exactement" : "environ", N(is_int(sqrt(s2)) ? sqrt(s2) : round(sqrt(s2) * 100) / 100));
    COPIE_BEGIN
    outf(W, "Le triangle est rectangle, donc d'après le théorème de Pythagore :\nc² = a² + b² = %s² + %s² = %s + %s = %s.\n", CP(a), CP(b), CP(a * a), CP(b * b), CP(s2));
    outf(W, "c est une longueur, donc c > 0 et c = √%s = %s%s%s.\n", CP(s2), VS(root_str(s2)), is_int(sqrt(s2)) ? "" : " ≈ ", is_int(sqrt(s2)) ? "" : CP(round(sqrt(s2) * 100) / 100));
    COPIE_END
    answers(o, "! c = %s%s%s\n", root_str(s2), is_int(sqrt(s2)) ? "" : " ≈ ", is_int(sqrt(s2)) ? "" : G(sqrt(s2)));
    return;
  }
  double k = isfinite(a) ? a : b;
  NEED(c > k, "c (l'hypoténuse) doit être plus grand que l'autre côté.");
  double s2 = c * c - k * k;
  outf(o, "= Calcul du côté manquant\ncôté² = c² - %s² = %s - %s = %s\n", N(k), N(c * c), N(k * k), N(s2));
  if (is_int(sqrt(s2))) outf(o, "côté = %s\n", root_str(s2));
  else outf(o, "côté = %s ≈ %s\n", root_str(s2), N(round(sqrt(s2) * 1000) / 1000));
  outf(o, "En clair : le côté manquant mesure %s %s.\n", is_int(sqrt(s2)) ? "exactement" : "environ", N(is_int(sqrt(s2)) ? sqrt(s2) : round(sqrt(s2) * 100) / 100));
  COPIE_BEGIN
  outf(W, "Le triangle est rectangle, d'hypoténuse %s, donc d'après le théorème de Pythagore :\n%s² = %s² + côté²,", CP(c), CP(c), CP(k));
  outf(W, " d'où côté² = %s - %s = %s.\n", CP(c * c), CP(k * k), CP(s2));
  outf(W, "Une longueur est positive, donc côté = √%s = %s%s%s.\n", CP(s2), VS(root_str(s2)), is_int(sqrt(s2)) ? "" : " ≈ ", is_int(sqrt(s2)) ? "" : CP(round(sqrt(s2) * 100) / 100));
  COPIE_END
  answers(o, "! Côté manquant = %s%s%s\n", root_str(s2), is_int(sqrt(s2)) ? "" : " ≈ ", is_int(sqrt(s2)) ? "" : G(sqrt(s2)));
}

/* Lit "12 15 9.5 ; 10" : nombres séparés par des espaces ou des ; (au plus max) */
static int parse_list(const char *s, double *x, int max) {
  int n = 0;
  while (*s && n < max) {
    while (*s == ' ' || *s == ';' || *s == ',' || *s == '+') s++;
    if (!*s) break;
    char *end;
    double val = strtod(s, &end);
    if (end == s) return -1;
    x[n++] = val;
    s = end;
  }
  return n;
}

static void run_stats(const double *v, const char *const *s, Out *o) {
  (void)v;
  double x[24], w[24];
  int n = parse_list(s[0], x, 24), nw = s[1][0] ? parse_list(s[1], w, 24) : 0;
  NEED(n > 0, "Écris les valeurs séparées par des espaces (touche espace, ou virgule). Ex : 12 15 9 10");
  NEED(nw == 0 || nw == n, "Il faut autant d'effectifs que de valeurs (ou laisser effectifs vide).");
  if (!nw) for (int i = 0; i < n; i++) w[i] = 1;
  double N_ = 0, sum = 0, sq = 0;
  for (int i = 0; i < n; i++) {
    NEED(w[i] >= 0, "Les effectifs doivent être ≥ 0.");
    N_ += w[i];
    sum += w[i] * x[i];
  }
  NEED(N_ > 0, "L'effectif total est nul.");
  double mean = sum / N_;
  for (int i = 0; i < n; i++) sq += w[i] * (x[i] - mean) * (x[i] - mean);
  /* tri par insertion des couples (valeur, effectif) */
  for (int i = 1; i < n; i++)
    for (int j = i; j > 0 && x[j - 1] > x[j]; j--) {
      double t = x[j]; x[j] = x[j - 1]; x[j - 1] = t;
      t = w[j]; w[j] = w[j - 1]; w[j - 1] = t;
    }
  {
    double md, a1, a2, k1, k3;
#define RANK0(r, out) do { double acc_ = 0; out = x[n - 1]; for (int i_ = 0; i_ < n; i_++) { acc_ += w[i_]; if (acc_ >= (r) - 1e-9) { out = x[i_]; break; } } } while (0)
    if (is_int(N_) && (ll)N_ % 2 == 1) RANK0((N_ + 1) / 2, md);
    else { RANK0(N_ / 2, a1); RANK0(N_ / 2 + 1, a2); md = (a1 + a2) / 2; }
    RANK0(ceil(N_ / 4 - 1e-9), k1);
    RANK0(ceil(3 * N_ / 4 - 1e-9), k3);
#undef RANK0
    outf(o, "= Les réponses\n! Moyenne = %s ; médiane = %s\n", N(round(mean * 1e4) / 1e4), N(md));
    outf(o, "Q1 = %s ; Q3 = %s ; écart-type σ ≈ %s\n", N(k1), N(k3), N(round(sqrt(sq / N_) * 1e4) / 1e4));
    outf(o, "= Pour la copie\nL'effectif total est N = %s.\n", CP(N_));
    outf(o, "La moyenne est x̄ = %s / %s %s %s.\n", CP(sum), CP(N_), EQ(mean), VIRG(M(mean)));
    if (is_int(N_) && (ll)N_ % 2 == 1) outf(o, "N est impair, donc la médiane est la valeur de rang (N + 1) / 2 = %s : Me = %s.\n", CP((N_ + 1) / 2), CP(md));
    else outf(o, "N est pair, donc la médiane est la moyenne des valeurs de rangs %s et %s : Me = %s.\n", CP(N_ / 2), CP(N_ / 2 + 1), CP(md));
    outf(o, "N / 4 = %s, donc Q1 est la valeur de rang %s : Q1 = %s.\n", CP(N_ / 4), CP(ceil(N_ / 4 - 1e-9)), CP(k1));
    outf(o, "3N / 4 = %s, donc Q3 est la valeur de rang %s : Q3 = %s.\n", CP(3 * N_ / 4), CP(ceil(3 * N_ / 4 - 1e-9)), CP(k3));
    outf(o, "L'écart interquartile vaut Q3 - Q1 = %s.\n", CP(k3 - k1));
  }
  outf(o, "= Valeurs rangées\n");
  for (int i = 0; i < n; i++) outf(o, nw ? "%s (×%s)%s" : "%s%s%s", N(x[i]), nw ? N(w[i]) : (i + 1 < n ? " ; " : ""), nw && i + 1 < n ? " ; " : "");
  outf(o, "\nEffectif total N = %s\n", N(N_));
  outf(o, "= Moyenne\n! moyenne = somme des valeurs / N\n");
  outf(o, nw ? "  = (somme des valeurs × effectifs) / N\n" : "");
  outf(o, "  = %s / %s = %s\n", N(sum), N(N_), N(round(mean * 1e6) / 1e6));
  outf(o, "En clair : si tout le monde avait la même valeur, ce serait %s.\n", M(mean));
  /* valeur de rang r (1 = la plus petite) en tenant compte des effectifs */
#define RANK(r, out) do { double acc_ = 0; out = x[n - 1]; for (int i_ = 0; i_ < n; i_++) { acc_ += w[i_]; if (acc_ >= (r) - 1e-9) { out = x[i_]; break; } } } while (0)
  double med, m1, m2, q1, q3;
  if (is_int(N_) && (ll)N_ % 2 == 1) {
    RANK((N_ + 1) / 2, med);
    outf(o, "= Médiane\nN = %s est impair : on prend la valeur du milieu, rang (N+1)/2 = %s.\n", N(N_), N((N_ + 1) / 2));
  } else {
    RANK(N_ / 2, m1);
    RANK(N_ / 2 + 1, m2);
    med = (m1 + m2) / 2;
    outf(o, "= Médiane\nN = %s est pair : moyenne des valeurs de rangs %s et %s : (%s + %s)/2.\n", N(N_), N(N_ / 2), N(N_ / 2 + 1), N(m1), N(m2));
  }
  outf(o, "! Médiane = %s\nEn clair : la moitié des valeurs est en dessous, l'autre moitié au-dessus.\n", N(med));
  RANK(ceil(N_ / 4 - 1e-9), q1);
  RANK(ceil(3 * N_ / 4 - 1e-9), q3);
  outf(o, "= Quartiles\nQ1 = %s (rang %s : au moins 25 %% des valeurs sont ≤ Q1)\n", N(q1), N(ceil(N_ / 4 - 1e-9)));
  outf(o, "Q3 = %s (rang %s : au moins 75 %% sont ≤ Q3)\n", N(q3), N(ceil(3 * N_ / 4 - 1e-9)));
  outf(o, "Écart interquartile Q3 - Q1 = %s\n", N(q3 - q1));
#undef RANK
  outf(o, "= Étendue et écart-type\nMin = %s ; Max = %s ; étendue = %s\n", N(x[0]), N(x[n - 1]), N(x[n - 1] - x[0]));
  outf(o, "Écart-type σ ≈ %s\nEn clair : plus σ est grand, plus les valeurs sont éloignées de la moyenne.\n", N(round(sqrt(sq / N_) * 1e4) / 1e4));
}

/* ---------- SES : comptabilité nationale ---------- */

static void run_reel(const double *v, const char *const *s, Out *o) {
  (void)s;
  double val = v[0], cm = v[1], ind = v[2];
  NEED(isfinite(val), "Valeur nominale : le montant en euros de l'époque (production ou revenu).");
  NEED(isfinite(cm) || isfinite(ind), "Donne le coefficient multiplicateur des prix (ex : 1.05) OU l'indice des prix (ex : 105).");
  if (!isfinite(cm)) cm = ind / 100;
  NEED(cm > 0, "Le coefficient (ou l'indice) des prix doit être positif.");
  double r = val / cm;
  outf(o, "= Enlever la hausse des prix\nLes prix ont été multipliés par %s", M(cm));
  outf(o, cm >= 1 ? " (+%s %%).\n" : " (%s %%).\n", M((cm - 1) * 100));
  if (isfinite(v[1])) outf(o, "! Valeur réelle = valeur nominale / CM des prix\n  = %s / %s = %s\n", M(val), M(cm), M(r));
  if (isfinite(ind)) outf(o, "! Valeur réelle = valeur nominale / indice des prix × 100\n  = %s / %s × 100 = %s\n", M(val), M(ind), M(val / ind * 100));
  if (isfinite(v[1]) && isfinite(ind) && fabs(v[1] * 100 - ind) > 1e-9) outf(o, "Attention : CM × 100 = %s, différent de l'indice %s. Vérifie tes données.\n", M(v[1] * 100), M(ind));
  outf(o, "= Ce que ça veut dire\nProduction : c'est la production en volume.\nRevenu : c'est le pouvoir d'achat.\n");
  outf(o, "En clair : %s d'aujourd'hui permettent d'acheter autant que %s avant la hausse des prix.\n", M(val), M(r));
  if (cm > 1) outf(o, "La hausse des prix fait perdre %s.\n", M(val - r));
  outf(o, "= Pour la copie\n\"En euros constants, c'est-à-dire une fois la hausse des prix enlevée, %s euros courants valent %s euros de l'année de base.\"\n", VIRG(M(val)), VIRG(M(r)));
  outf(o, "Évolution en volume : on compare des valeurs en euros constants, pas en euros courants.\n");
  answers(o, "! Valeur réelle %s %s\nPrix : %s%s %% ; %s\n", EQ(r), M(r), cm >= 1 ? "+" : "", M((cm - 1) * 100),
          cm > 1 ? "le pouvoir d'achat (ou le volume) est plus faible que la valeur affichée." : cm < 1 ? "les prix ont baissé : la valeur réelle est plus grande." : "les prix n'ont pas changé.");
}

static void run_pib(const double *v, const char *const *s, Out *o) {
  (void)s;
  double c = v[0], fbcf = v[1], ds = isfinite(v[2]) ? v[2] : 0, x = v[3], m = v[4];
  NEED(isfinite(c) && isfinite(fbcf) && isfinite(x) && isfinite(m), "Remplis C, FBCF, exportations et importations (variation des stocks : 0 si vide).");
  double pib = c + fbcf + ds + x - m;
  outf(o, "= PIB par la demande\n! PIB = C + FBCF + Variation des stocks + (X - M)\n");
  outf(o, "  = %s + %s + %s + (%s - %s)\n", M(c), M(fbcf), M(ds), M(x), M(m));
  outf(o, "! PIB = %s\n", M(pib));
  outf(o, "= Commerce extérieur\nSolde commercial = X - M = %s\n", M(x - m));
  outf(o, x >= m ? "En clair : le pays vend plus à l'étranger qu'il n'achète (excédent).\n" : "En clair : le pays achète plus à l'étranger qu'il ne vend (déficit commercial).\n");
  outf(o, "= Ressources = emplois\nRessources : PIB + M = %s\nEmplois : C + FBCF + stocks + X = %s\n", M(pib + m), M(c + fbcf + ds + x));
  if (pib != 0) {
    outf(o, "= Parts dans le PIB\n- Consommation : %s %%\n- Investissement (FBCF) : %s %%\n", M(round(c / pib * 1000) / 10), M(round(fbcf / pib * 1000) / 10));
    outf(o, "- Taux d'ouverture : (X + M)/2 / PIB = %s %%\n", M(round((x + m) / 2 / pib * 1000) / 10));
  }
  COPIE_BEGIN
  outf(W, "Par l'approche de la demande, PIB = C + FBCF + variation des stocks + (X - M),\n");
  outf(W, "soit PIB = %s + %s + %s + (%s - %s)", CP(c), CP(fbcf), CP(ds), CP(x), CP(m));
  outf(W, " = %s.\n", VIRG(M(pib)));
  outf(W, "Le solde commercial X - M = %s est %s : le pays %s.\n", VIRG(M(x - m)), x > m ? "positif" : x < m ? "négatif" : "nul",
       x > m ? "exporte plus qu'il n'importe (excédent)" : x < m ? "importe plus qu'il n'exporte (déficit)" : "est à l'équilibre");
  COPIE_END
  answers(o, "! PIB = %s\nSolde commercial X - M = %s : %s\n", M(pib), M(x - m), x > m ? "excédent" : x < m ? "déficit" : "équilibre");
}

static void run_salaire(const double *v, const char *const *s, Out *o) {
  (void)s;
  double brut = v[0], csal = v[1], cpat = v[2];
  NEED(isfinite(brut) && brut > 0, "Salaire brut : un montant positif (ex : 2000).");
  NEED(isfinite(csal) && csal >= 0, "Cotisations salariales : un montant en euros (ex : 440).");
  NEED(csal < brut, "Les cotisations salariales sont prises sur le brut : elles doivent être plus petites que lui.");
  NEED(!s[2][0] || (isfinite(cpat) && cpat >= 0), "Cotisations patronales : un montant ≥ 0 (ou laisse vide).");
  double net = brut - csal;
  outf(o, "= Salaire net\n! Salaire net = salaire brut - cotisations salariales\n  = %s - %s = %s\n", M(brut), M(csal), M(net));
  outf(o, "En clair : le salarié reçoit %s sur son compte.\n", M(net));
  if (isfinite(cpat)) {
    double cout = net + csal + cpat;
    outf(o, "= Coût pour l'employeur\n! Coût = net + cotisations salariales + cotisations patronales\n  = %s + %s + %s = %s\n", M(net), M(csal), M(cpat), M(cout));
    outf(o, "Les cotisations (%s en tout) financent la protection sociale : santé, retraite, chômage.\n", M(csal + cpat));
    outf(o, "En clair : pour verser %s au salarié, l'employeur dépense %s, soit %s %% de plus.\n", M(net), M(cout), M(round((cout / net - 1) * 1000) / 10));
    COPIE_BEGIN
    outf(W, "Salaire net = salaire brut - cotisations salariales = %s - %s = %s.\n", CP(brut), CP(csal), CP(net));
    outf(W, "Coût du travail pour l'employeur = salaire brut + cotisations patronales = %s + %s = %s.\n", CP(brut), CP(cpat), CP(cout));
    outf(W, "Les cotisations (%s en tout) financent la protection sociale (santé, retraite, chômage).\n", CP(csal + cpat));
    COPIE_END
    answers(o, "! Net = %s ; coût pour l'employeur = %s\nCotisations en tout : %s\n", M(net), M(cout), M(csal + cpat));
    return;
  }
  COPIE_BEGIN
  outf(W, "Salaire net = salaire brut - cotisations salariales = %s - %s = %s.\n", CP(brut), CP(csal), CP(net));
  COPIE_END
  answers(o, "! Salaire net = %s\n", M(net));
}

static void run_chomage(const double *v, const char *const *s, Out *o) {
  (void)s;
  double ch = v[0], occ = v[1], act = v[2];
  NEED(isfinite(ch) && ch >= 0, "Nombre de chômeurs : un nombre ≥ 0.");
  NEED(isfinite(occ) || isfinite(act), "Donne les actifs en emploi OU la population active.");
  if (!isfinite(act)) {
    act = occ + ch;
    outf(o, "= Population active\nActifs en emploi + chômeurs = %s + %s = %s\n", M(occ), M(ch), M(act));
  }
  NEED(act > 0 && ch <= act, "La population active doit être positive et contenir les chômeurs.");
  double t = ch / act * 100;
  outf(o, "= Taux de chômage\n! Taux = chômeurs / population active × 100\n  = %s / %s × 100 = %s %%\n", M(ch), M(act), M(round(t * 100) / 100));
  outf(o, "En clair : sur 100 personnes qui travaillent ou cherchent un emploi, environ %s n'en ont pas.\n", M(round(t)));
  outf(o, "= Pour la copie\n\"En [année], en France, selon l'INSEE, %s %% des actifs sont au chômage au sens du BIT.\"\n", VIRG(M(t)));
  outf(o, "= Piège\nLe taux se calcule sur les actifs, pas sur toute la population : les inactifs (élèves, retraités...) ne comptent pas.\n");
  outf(o, "* Chômeur (BIT) : sans emploi, disponible sous 15 jours, en recherche active.\n");
  answers(o, "! Taux de chômage %s %s %%\nPopulation active : %s\n", EQ(t), M(t), M(act));
}

/* SES : coûts, recette et profit à partir d'un tableau (quantités et coûts totaux), prix de marché donné. */
static void run_prod(const double *v, const char *const *s, Out *o) {
  double q[16], ct[16];
  int n = parse_list(s[0], q, 16), k = parse_list(s[1], ct, 16);
  double p = v[2], ci = v[3];
  NEED(n >= 2, "Quantités : au moins 2 valeurs, séparées par des espaces (ex : 0 1 2 3 4).");
  NEED(k == n, "Il faut autant de coûts totaux que de quantités (une colonne CT pour chaque q).");
  NEED(isfinite(p) && p >= 0, "Prix de vente d'une unité : un nombre positif (le prix du marché).");
  NEED(!s[3][0] || (isfinite(ci) && ci >= 0), "CI par unité : un nombre positif (ou laisse vide).");
  for (int i = 1; i < n; i++) NEED(q[i] > q[i - 1], "Les quantités doivent être rangées dans l'ordre croissant.");
  int has0 = q[0] == 0;
  double cf = has0 ? ct[0] : NAN;
  int best = 0, cmin = -1;
  for (int i = 0; i < n; i++) {
    if (p * q[i] - ct[i] > p * q[best] - ct[best] + 1e-9) best = i;
    if (q[i] > 0 && (cmin < 0 || ct[i] / q[i] < ct[cmin] / q[cmin] - 1e-9)) cmin = i;
  }
  outf(o, "= Le tableau\n");
  for (int i = 0; i < n; i++) {
    outf(o, "q = %s : CT = %s", N(q[i]), M(ct[i]));
    if (has0) outf(o, " (CF %s, CV %s)", M(cf), M(ct[i] - cf));
    if (q[i] > 0) outf(o, " ; CM = %s", M(ct[i] / q[i]));
    if (i) outf(o, " ; Cm = %s", M((ct[i] - ct[i - 1]) / (q[i] - q[i - 1])));
    outf(o, " ; RT = %s ; profit = %s\n", M(p * q[i]), M(p * q[i] - ct[i]));
  }
  outf(o, "= Les formules\n");
  outf(o, "* Coût total (CT) : coût fixe (CF) + coût variable (CV).\n");
  outf(o, "* Coût moyen (CM) : CT / q, le coût d'une unité en moyenne.\n");
  outf(o, "* Coût marginal (Cm) : variation du CT / variation de q, le coût d'une unité de plus.\n");
  outf(o, "* Recette totale (RT) : prix × q. Recette marginale (Rm) : ce que rapporte une unité de plus ; en concurrence, Rm = prix = %s.\n", M(p));
  outf(o, "* Profit : RT - CT.\n");
  outf(o, "= La quantité qui rapporte le plus\n");
  outf(o, "On produit une unité de plus tant qu'elle rapporte au moins ce qu'elle coûte : tant que Rm ≥ Cm.\n");
  for (int i = 1; i < n; i++) {
    double cm = (ct[i] - ct[i - 1]) / (q[i] - q[i - 1]);
    outf(o, "- de %s à %s : Cm = %s %s Rm = %s : %s\n", N(q[i - 1]), N(q[i]), M(cm), cm < p ? "<" : cm > p ? ">" : "=", M(p),
         cm < p ? "on y gagne" : cm > p ? "on y perd" : "ni gain ni perte");
  }
  int tie = best + 1 < n && fabs((p * q[best + 1] - ct[best + 1]) - (p * q[best] - ct[best])) < 1e-9;
  if (tie) outf(o, "! Profit maximal = %s pour q = %s ou %s (Cm = Rm entre les deux)\n", M(p * q[best] - ct[best]), N(q[best]), N(q[best + 1]));
  else outf(o, "! Profit maximal = %s pour q = %s\n", M(p * q[best] - ct[best]), N(q[best]));
  if (p * q[best] - ct[best] < 0) outf(o, "Le profit reste négatif : l'entreprise perd de l'argent même à son meilleur niveau (le prix est trop bas).\n");
  if (cmin >= 0) outf(o, "Le coût moyen est le plus bas pour q = %s (CM = %s).\n", N(q[cmin]), M(ct[cmin] / q[cmin]));
  if (isfinite(ci) && s[3][0]) {
    double rt = p * q[best], va = rt - ci * q[best];
    outf(o, "= Valeur ajoutée (pour q = %s)\n! Valeur ajoutée = chiffre d'affaires - consommations intermédiaires\n  = %s - %s × %s = %s\n", N(q[best]), M(rt), M(ci), N(q[best]), M(va));
    outf(o, "* Consommations intermédiaires (CI) : biens et services achetés à d'autres entreprises et détruits dans la production (matières, énergie).\n");
    outf(o, "En clair : la valeur ajoutée, c'est la richesse créée par l'entreprise elle-même.\n");
  }
  outf(o, "= Pour la copie\n");
  if (best > 0) {
    double cmb = (ct[best] - ct[best - 1]) / (q[best] - q[best - 1]);
    outf(o, "\"Passer de %s à %s unités fait augmenter le coût total de %s euros par unité (coût marginal) et rapporte %s euros par unité (recette marginale) : comme la recette marginale est supérieure ou égale au coût marginal, le producteur a intérêt à produire jusqu'à %s unités.\"\n",
         N(q[best - 1]), N(q[best]), VIRG(M(cmb)), VIRG(M(p)), N(q[best]));
  }
  outf(o, "Règle à retenir : le producteur augmente sa production tant que la recette marginale est supérieure ou égale au coût marginal.\n");
  char extra[120] = "";
  if (cmin >= 0) fmt(extra, sizeof extra, "Coût moyen minimal pour q = %s\n", N(q[cmin]));
  if (tie) answers(o, "! Profit maximal = %s pour q = %s ou %s\nRègle : on produit tant que Rm (%s) ≥ Cm\n%s", M(p * q[best] - ct[best]), N(q[best]), N(q[best + 1]), M(p), extra);
  else answers(o, "! Profit maximal = %s pour q = %s\nRègle : on produit tant que Rm (%s) ≥ Cm\n%s", M(p * q[best] - ct[best]), N(q[best]), M(p), extra);
}

/* ---------- SES : lire des données comme au bac (EC2) ---------- */

/* Points de pourcentage ou pourcentage : le piège classique des taux qui varient. */
static void run_points(const double *v, const char *const *s, Out *o) {
  (void)s;
  double a = v[0], b = v[1];
  NEED(isfinite(a) && isfinite(b), "Donne les deux taux, en % (ex : 8 et 10).");
  NEED(a != 0, "Le premier taux ne peut pas valoir 0 (on ne peut pas calculer une variation en %).");
  double d = b - a, t = d / a * 100;
  outf(o, "= Écart en points\n! Écart = taux 2 - taux 1 = %s - %s = %s%s points\n", N(b), N(a), d >= 0 ? "+" : "", G(d));
  outf(o, "En clair : c'est une soustraction de deux taux. On parle de points (de pourcentage).\n");
  outf(o, "= Variation en %%\n! Taux de variation = (%s - %s) / %s × 100\n  %s %s%s %%\n", N(b), N(a), N(a), EQ(t), t >= 0 ? "+" : "", G(t));
  outf(o, "En clair : le taux lui-même a %s de %s %%.\n", t >= 0 ? "augmenté" : "baissé", G(fabs(t)));
  outf(o, "= Pour la copie\n\"Entre [date 1] et [date 2], [le taux] est passé de %s %% à %s %% : il a %s de %s points de pourcentage, soit une %s de %s %%.\"\n",
       VIRG(N(a)), VIRG(N(b)), d >= 0 ? "augmenté" : "baissé", VIRG(G(fabs(d))), d >= 0 ? "hausse" : "baisse", VIRG(G(fabs(t))));
  outf(o, "= Piège\nNe pas écrire \"%s%s %%\" pour l'écart : un taux qui passe de %s %% à %s %% a varié de %s points, pas de %s %%.\n",
       d >= 0 ? "+" : "-", G(fabs(d)), N(a), N(b), G(fabs(d)), G(fabs(d)));
  answers(o, "! Écart = %s%s points\nVariation du taux : %s%s %%\n", d >= 0 ? "+" : "", G(d), t >= 0 ? "+" : "", G(t));
}

/* Part d'un ensemble, avec la phrase de lecture */
static void run_part(const double *v, const char *const *s, Out *o) {
  (void)s;
  double p = v[0], e = v[1];
  NEED(isfinite(p) && isfinite(e) && e != 0, "Donne la partie et l'ensemble (non nul), dans la même unité.");
  NEED(p >= 0 && p <= e, "La partie doit être entre 0 et l'ensemble (sinon, ce n'est pas une part).");
  double t = p / e * 100;
  outf(o, "= Part\n! Part = partie / ensemble × 100\n  = %s / %s × 100 %s %s %%\n", M(p), M(e), EQ(t), G(t));
  double k = round(100 / t);
  if (t > 0 && k >= 2 && k <= 20 && fabs(100 / t - k) < 0.08 * k) outf(o, "En clair : environ 1 sur %s.\n", N(k));
  else if (t >= 45 && t <= 55) outf(o, "En clair : environ la moitié.\n");
  else if (t >= 70 && t <= 80) outf(o, "En clair : environ les trois quarts.\n");
  outf(o, "= Pour la copie\n\"En [année], en [pays], selon [source], [la partie] représente %s %% de [l'ensemble].\"\n", VIRG(G(t)));
  outf(o, "Toujours : source, date, lieu, unité. Puis dire ce que le chiffre montre pour ta question.\n");
  outf(o, "= Piège\nUne part se lit dans l'ensemble de référence : \"25 %% des chômeurs sont jeunes\" ≠ \"25 %% des jeunes sont chômeurs\".\n");
  answers(o, "! Part = %s %%\n", G(t));
}

/* Rapport interdécile : D9/D1 (et D9/D5, D5/D1 si la médiane est donnée) */
static void run_interdec(const double *v, const char *const *s, Out *o) {
  (void)s;
  double d1 = v[0], d5 = v[1], d9 = v[2];
  NEED(isfinite(d1) && isfinite(d9) && d1 > 0 && d9 > d1, "Donne D1 et D9 (D9 plus grand que D1). La médiane est facultative.");
  NEED(!isfinite(d5) || (d5 > d1 && d5 < d9), "La médiane doit être entre D1 et D9 (ou laisse-la vide).");
  double r = d9 / d1;
  outf(o, "= Rapport interdécile\n! D9 / D1 = %s / %s %s %s\n", M(d9), M(d1), EQ(r), G(r));
  outf(o, "* D1 : niveau sous lequel se trouvent les 10 %% les plus modestes.\n* D9 : niveau au-dessus duquel se trouvent les 10 %% les plus aisés.\n");
  outf(o, "= Pour la copie\n\"En [année], en France, selon l'INSEE, le niveau de vie plancher des 10 %% les plus aisés est %s fois plus élevé que le niveau de vie plafond des 10 %% les plus modestes.\"\n", VIRG(M(r)));
  if (isfinite(d5)) {
    double h = d9 / d5, b = d5 / d1;
    outf(o, "= Haut et bas de l'échelle\nD9 / D5 %s %s (écart entre le haut et le milieu)\nD5 / D1 %s %s (écart entre le milieu et le bas)\n", EQ(h), G(h), EQ(b), G(b));
    outf(o, "En clair : les inégalités sont plus fortes %s.\n", h > b ? "dans le haut de la distribution" : h < b ? "dans le bas de la distribution" : "de façon égale en haut et en bas");
  }
  outf(o, "= Limites\n- Ne dit rien des extrêmes : ni des 10 %% les plus pauvres entre eux, ni du top 1 %%.\n- À compléter par le coefficient de Gini (toute la distribution) et la part du top 1 %%.\n");
  if (isfinite(d5)) answers(o, "! D9/D1 %s %s\nD9/D5 %s %s ; D5/D1 %s %s\n", EQ(r), G(r), EQ(d9 / d5), G(d9 / d5), EQ(d5 / d1), G(d5 / d1));
  else answers(o, "! D9/D1 %s %s\n", EQ(r), G(r));
}

/* Tables de mobilité : lire une case (destinée ou recrutement). PCS de 1 à 6 (nomenclature INSEE). */
static const char *const pcs_pere[6] = {"agriculteur", "artisan, commerçant ou chef d'entreprise", "cadre", "de profession intermédiaire", "employé", "ouvrier"};
static const char *const pcs_pl[6] = {"agriculteurs", "artisans, commerçants ou chefs d'entreprise", "cadres", "de profession intermédiaire", "employés", "ouvriers"};
static int pcs_rank(int k) { return k == 2 ? 3 : k == 3 ? 2 : k == 4 || k == 5 ? 1 : 0; } /* 0 : pas de hiérarchie claire */
static void run_mobil(const double *v, const char *const *s, Out *o) {
  double x = v[0], tb = v[1], og = v[2], ps = v[3];
  NEED(isfinite(x) && x >= 0 && x <= 100, "La valeur lue dans la case : un pourcentage entre 0 et 100.");
  NEED(tb == 1 || tb == 2, "Table : 1 = destinée (on lit en ligne), 2 = recrutement (on lit en colonne).");
  NEED(is_int(og) && og >= 1 && og <= 6 && is_int(ps) && ps >= 1 && ps <= 6, "Origine et position : un numéro de PCS de 1 à 6 (1 agri., 2 artisans, 3 cadres, 4 prof. inter., 5 employés, 6 ouvriers).");
  int a = (int)og - 1, b = (int)ps - 1;
  char an[24];
  if (s[4][0]) fmt(an, sizeof an, "En %s", s[4]); else fmt(an, sizeof an, "En [année]");
  outf(o, "= Quelle table ?\n");
  if (tb == 1) outf(o, "Table de destinée : on part de l'origine (le père) et on regarde ce que deviennent les enfants. Chaque ligne fait 100 %%.\n");
  else outf(o, "Table de recrutement : on part de la position actuelle et on regarde d'où viennent les gens. Chaque colonne fait 100 %%.\n");
  outf(o, "= Pour la copie\n");
  if (tb == 1) outf(o, "\"%s, en France, selon l'INSEE, sur 100 hommes de 35 à 59 ans dont le père était %s, %s %s %s.\"\n",
                    an, pcs_pere[a], VIRG(G(x)), a == b ? "sont eux-mêmes" : "sont", pcs_pl[b]);
  else outf(o, "\"%s, en France, selon l'INSEE, sur 100 hommes %s de 35 à 59 ans, %s ont un père %s.\"\n", an, pcs_pl[b], VIRG(G(x)), pcs_pere[a]);
  outf(o, "Adapte au document : hommes ou femmes, tranche d'âge, source.\n");
  outf(o, "= Ce que la case montre\n");
  if (a == b) outf(o, "Case sur la diagonale : immobilité sociale (reproduction). L'enfant a la même PCS que son père.\n");
  else if (pcs_rank(a) && pcs_rank(b) && pcs_rank(a) != pcs_rank(b))
    outf(o, "Mobilité %s : la position de l'enfant est %s que celle de son père.\n", pcs_rank(b) > pcs_rank(a) ? "ascendante" : "descendante", pcs_rank(b) > pcs_rank(a) ? "plus élevée" : "moins élevée");
  else outf(o, "Mobilité %s : les deux PCS ne se classent pas clairement l'une au-dessus de l'autre.\n", a == 4 || a == 5 ? "horizontale" : "dont le sens se discute");
  outf(o, "= Piège\nDestinée et recrutement ne se lisent pas pareil : \"sur 100 fils de cadres, 50 sont cadres\" ≠ \"sur 100 cadres, 50 sont fils de cadres\".\n");
  outf(o, "Pour comparer les chances de deux groupes, utilise l'odds ratio (calculateur \"Odds ratio\").\n");
  if (tb == 1) answers(o, "! Sur 100 fils %s, %s sont %s\n(table de destinée, lecture en ligne)\n", a == 1 ? "d'artisans ou commerçants" : a == 3 ? "de prof. intermédiaires" : a == 0 ? "d'agriculteurs" : a == 2 ? "de cadres" : a == 4 ? "d'employés" : "d'ouvriers", G(x), pcs_pl[b]);
  else answers(o, "! Sur 100 %s, %s ont un père %s\n(table de recrutement, lecture en colonne)\n", pcs_pl[b], G(x), pcs_pere[a]);
}

/* Odds ratio : comparer les chances relatives de deux groupes (fluidité sociale) */
static void run_odds(const double *v, const char *const *s, Out *o) {
  (void)s;
  double aa = v[0], ab = v[1], ba = v[2], bb = v[3];
  NEED(isfinite(aa) && isfinite(ab) && isfinite(ba) && isfinite(bb), "Remplis les 4 cases (en % ou en effectifs).");
  NEED(aa > 0 && ab > 0 && ba > 0 && bb > 0, "Les 4 valeurs doivent être strictement positives.");
  double ca = aa / ab, cb = ba / bb, r = ca / cb;
  outf(o, "= Chances relatives de chaque groupe\nGroupe A (ex : fils de cadres) : %s / %s %s %s\n", N(aa), N(ab), EQ(ca), G(ca));
  outf(o, "En clair : un fils de A a %s fois %s de chances de devenir A que de devenir B.\n", G(ca >= 1 ? ca : 1 / ca), ca >= 1 ? "plus" : "moins");
  outf(o, "Groupe B (ex : fils d'ouvriers) : %s / %s %s %s\n", N(ba), N(bb), EQ(cb), G(cb));
  outf(o, "= Odds ratio\n! OR = (%s / %s) / (%s / %s) %s %s\n", N(aa), N(ab), N(ba), N(bb), EQ(r), G(r));
  outf(o, "= Pour la copie\n\"%s, un fils de cadre a environ %s fois plus de chances qu'un fils d'ouvrier de devenir cadre plutôt qu'ouvrier.\"\n", "En [année]", VIRG(G(r)));
  outf(o, "(Remplace cadre et ouvrier par les groupes de ton document.)\n");
  outf(o, "= Interpréter\n- OR = 1 : parfaite fluidité, l'origine ne change rien.\n- OR > 1 : l'origine pèse sur la position ; plus il est grand, plus la société est rigide.\n");
  outf(o, "- S'il baisse au fil des enquêtes : la fluidité sociale (égalité des chances) progresse.\n");
  outf(o, "En clair : l'odds ratio mesure la fluidité sans l'effet des changements de structure des emplois (mobilité structurelle).\n");
  answers(o, "! OR %s %s\n%s\n", EQ(r), G(r), r > 1.05 ? "L'origine sociale pèse : la société n'est pas parfaitement fluide." : r < 0.95 ? "Le groupe B est avantagé (OR < 1)." : "Presque 1 : situation proche de la parfaite fluidité.");
}

/* ---------- Première spé : solveurs généraux ---------- */

/* u(n) = P(n) / Q(n) : u(n+1) - u(n) mis au même dénominateur, comme on le fait à la main.
   Renvoie 0 (rien écrit) si ce n'est pas un quotient de polynômes ou si les signes ne sont pas constants. */
static void pshift(const double *c, double *g) { /* g(n) = c(n + 1), développé */
  memset(g, 0, sizeof(double) * PD);
  for (int j = 0; j < PD; j++) { double bin = 1; for (int k = 0; k <= j; k++) { g[k] += c[j] * bin; bin = bin * (j - k) / (k + 1); } }
}
static void pmul_(const double *p, const double *q, double *r) {
  memset(r, 0, sizeof(double) * PD);
  for (int x = 0; x < PD; x++) for (int y = 0; x + y < PD; y++) r[x + y] += p[x] * q[y];
}
static double peval(const double *c, double x) { double t = 0; for (int j = PD - 1; j >= 0; j--) t = t * x + c[j]; return t; }
static int rat_diff(int f, int n0, Out *o, char *concl, size_t cc, char *diff, size_t dcap) {
  double P[PD], Q[PD], P1[PD], Q1[PD], A[PD], B[PD], Nm[PD];
  if (ex[f].op != '/') return 0;
  int dp = poly(ex[f].a, P), dq = poly(ex[f].b, Q);
  if (dp < 0 || dq < 1 || dp + dq >= PD - 1) return 0;
  pshift(P, P1), pshift(Q, Q1), pmul_(P1, Q, A), pmul_(P, Q1, B);
  for (int k = 0; k < PD; k++) Nm[k] = A[k] - B[k];
  int sq = 0, sn = 0, ok = 1; /* signes constants de Q(n) et du numérateur pour n ≥ n0 ? */
  for (int k = n0; k < n0 + 2000 && ok; k++) {
    double q = peval(Q, k), nn = peval(Nm, k);
    int a = q > 1e-12 ? 1 : q < -1e-12 ? -1 : 0, b = nn > 1e-12 ? 1 : nn < -1e-12 ? -1 : 0;
    if (!a || !b) ok = 0;
    if (!sq) sq = a; else if (a != sq) ok = 0;
    if (!sn) sn = b; else if (b != sn) ok = 0;
  }
  int dn = pdeg(Nm);
  if (!ok || (dn > 0 && Nm[dn] * sn < 0)) return 0; /* (le signe final du numérateur doit être celui de son terme dominant) */
  char sP[64], sQ[64], sP1[64], sQ1[64], sA[96], sB[96], sN[96];
  #define RP(dst, c) do { const char *t_ = pstr(c); fmt(dst, sizeof dst, strchr(t_ + 1, ' ') ? "(%s)" : "%s", t_); } while (0) /* parenthèses si plusieurs termes */
  RP(sP, P); RP(sQ, Q); RP(sP1, P1); RP(sQ1, Q1);
  #undef RP
  strcpy(sA, pstr(A)), strcpy(sB, pstr(B)), strcpy(sN, pstr(Nm));
  outf(o, "= Pour la copie\nPour tout entier n ≥ %d :\nu(n+1) - u(n) = %s/%s - %s/%s\n", n0, sP1, sQ1, sP, sQ);
  outf(o, "  = [%s × %s - %s × %s] / [%s × %s]\n", sP1, sQ, sP, sQ1, sQ, sQ1);
  outf(o, "  = [%s - (%s)] / [%s × %s]\n", sA, sB, sQ, sQ1);
  outf(o, "  = %s / [%s × %s]\n", sN, sQ, sQ1);
  fmt(diff, dcap, "%s / [%s × %s]", sN, sQ, sQ1);
  char q0[64], q1[64];
  strcpy(q0, pstr(Q)), strcpy(q1, pstr(Q1)); /* (pstr rend toujours le même tampon) */
  outf(o, "Dénominateur : pour n ≥ %d, %s et %s sont %s, donc leur produit est strictement positif.\n", n0, q0, q1, sq > 0 ? "strictement positifs" : "strictement négatifs");
  if (dn == 0) outf(o, "Numérateur : %s %s 0.\n", sN, sn > 0 ? ">" : "<");
  else outf(o, "Numérateur : %s est %s pour tout n ≥ %d.\n", sN, sn > 0 ? "strictement positif" : "strictement négatif", n0);
  outf(o, "Donc u(n+1) - u(n) %s 0 pour tout n ≥ %d.\n", sn > 0 ? ">" : "<", n0);
  fmt(concl, cc, "La suite (u(n)) est strictement %s.", sn > 0 ? "croissante" : "décroissante");
  outf(o, "Conclusion : %s\n", concl);
  return 1;
}

/* Sens de variation d'une suite donnée par u(n) = f(n), rédigé comme sur une copie : u(n+1) - u(n) = ..., son signe,
   la conclusion. Polynôme en n : calcul exact. A×q^n + B : factorisation par q^n. Sinon : la fonction associée f. */
static void suitevar(const double *v, const char *const *s, Out *o) {
  cas_reset();
  int f = cas_parse(s[0]);
  NEED(f >= 0, "Je ne comprends pas u(n). Exemple : n^2 - 4n + 1, 3×2^n, n/(n+1) (n : touche x,n,t).");
  int n0 = isfinite(v[1]) ? (int)v[1] : 0;
  NEED(!s[1][0] || (is_int(v[1]) && v[1] >= 0 && v[1] <= 1000), "Premier rang : un entier positif (0 en général).");
  double u[14];
  for (int k = 0; k < 14; k++) u[k] = ev(f, n0 + k);
  NEED(isfinite(u[0]) && isfinite(u[1]) && isfinite(u[2]), "u(n) n'est pas définie pour les premiers rangs : change le premier rang.");
  prl(o, "= La suite\nu(n) = ", f, "\n");
  outf(o, "Premiers termes : ");
  for (int k = 0; k < 6; k++) outf(o, "u(%d) = %s%s", n0 + k, M(u[k]), k < 5 ? " ; " : "\n");
  char concl[160] = "", diff[160] = "";
  double c[PD];
  int dg = poly(f, c);
  if (dg >= 0 && dg < PD - 1) { /* polynôme : u(n+1) = somme des c[j] (n+1)^j, développé */
    double g[PD] = {0}, dl[PD];
    for (int j = 0; j < PD; j++) {
      double bin = 1; /* C(j, k) */
      for (int k = 0; k <= j; k++) { g[k] += c[j] * bin; bin = bin * (j - k) / (k + 1); }
    }
    for (int k = 0; k < PD; k++) dl[k] = g[k] - c[k];
    char sg[200], sc[200];
    strcpy(sg, pstr(g));
    strcpy(sc, pstr(c));
    strcpy(diff, pstr(dl));
    int dd = pdeg(dl);
    outf(o, "= Pour la copie\nPour tout entier n ≥ %d :\nu(n+1) - u(n) = %s - (%s)\n  = %s\n", n0, sg, sc, diff);
    int rk = n0, up = 0; /* rk : rang à partir duquel le signe ne change plus ; up : 1 croissante, -1 décroissante, 0 constante */
    if (dd <= 0) {
      up = dl[0] > 1e-12 ? 1 : dl[0] < -1e-12 ? -1 : 0;
      outf(o, up ? "u(n+1) - u(n) = %s %s 0 pour tout n.\n" : "u(n+1) - u(n) = 0 pour tout n.\n", N(dl[0]), up > 0 ? ">" : "<");
    } else if (dd == 1) {
      double a = dl[1], b = dl[0], r = -b / a;
      up = a > 0 ? 1 : -1;
      rk = (int)ceil(r - 1e-9);
      if (rk < n0) rk = n0;
      outf(o, "%s %s 0 ⇔ n ≥ %s%s\n", diff, a > 0 ? "≥" : "≤", N(r), a < 0 ? " (on divise par un nombre négatif : le sens change)" : "");
      if (rk > n0) outf(o, "Pour n ≥ %d, u(n+1) - u(n) %s 0.\n", rk, a > 0 ? "≥" : "≤");
      else if (fabs(a * n0 + b) > 1e-9) /* au premier rang, déjà du bon signe, et ça ne fait que s'éloigner de 0 */
        outf(o, "Pour n ≥ %d : %s %s %s %s 0, donc u(n+1) - u(n) %s 0 pour tout n.\n", n0, diff, a > 0 ? "≥" : "≤", N(a * n0 + b), a > 0 ? ">" : "<", a > 0 ? ">" : "<");
      else outf(o, "Comme n ≥ %d, on a bien n ≥ %s : u(n+1) - u(n) %s 0 pour tout n.\n", n0, N(r), a > 0 ? "≥" : "≤");
    } else if (dd == 2) {
      double a = dl[2], b = dl[1], cc = dl[0], D = b * b - 4 * a * cc;
      up = a > 0 ? 1 : -1;
      outf(o, "C'est un trinôme en n : discriminant Δ = b² - 4ac = %s.\n", N(D));
      if (D < 0) outf(o, "Δ < 0 : le trinôme est toujours du signe de a = %s, donc u(n+1) - u(n) %s 0 pour tout n.\n", N(a), a > 0 ? ">" : "<");
      else {
        double r1 = (-b - sqrt(D)) / (2 * a), r2 = (-b + sqrt(D)) / (2 * a);
        if (r1 > r2) { double t = r1; r1 = r2; r2 = t; }
        rk = (int)ceil(r2 - 1e-9);
        if (rk < n0) rk = n0;
        outf(o, "Racines : %s et %s. Le trinôme est du signe de a = %s à l'extérieur des racines.\n", M(r1), M(r2), N(a));
        outf(o, "Donc pour n ≥ %d, u(n+1) - u(n) %s 0.\n", rk, a > 0 ? "≥" : "≤");
      }
    } else { /* degré 3 ou plus : signe final = celui du coefficient dominant ; rang trouvé en calculant */
      up = dl[dd] > 0 ? 1 : -1;
      rk = n0;
      for (int k = n0; k < n0 + 1000; k++) { double t = 0; for (int j = dd; j >= 0; j--) t = t * k + dl[j]; if (t * up < 0) rk = k + 1; }
      outf(o, "Le signe se lit sur le terme de plus haut degré : u(n+1) - u(n) %s 0 pour n ≥ %d (vérifié en calculant).\n", up > 0 ? "≥" : "≤", rk);
    }
    int strict = 1; /* u(n+1) - u(n) ne s'annule pour aucun entier n ≥ rk */
    for (int k = rk; k < rk + 2000 && dd > 0; k++) { double t = 0; for (int j = dd; j >= 0; j--) t = t * k + dl[j]; if (fabs(t) < 1e-9) strict = 0; }
    if (!up) fmt(concl, sizeof concl, "La suite est constante.");
    else if (dd <= 0) fmt(concl, sizeof concl, "La suite (u(n)) est strictement %s.", up > 0 ? "croissante" : "décroissante");
    else if (rk <= n0) fmt(concl, sizeof concl, "La suite (u(n)) est %s%s.", strict ? "strictement " : "", up > 0 ? "croissante" : "décroissante");
    else fmt(concl, sizeof concl, "La suite (u(n)) est %s%s à partir du rang %d.", strict ? "strictement " : "", up > 0 ? "croissante" : "décroissante", rk);
    outf(o, "Conclusion : %s\n", concl);
    if (rk > n0) outf(o, "(Avant le rang %d, elle va dans l'autre sens : regarde les premiers termes.)\n", rk);
  } else if (rat_diff(f, n0, o, concl, sizeof concl, diff, sizeof diff)) {
  } else { /* A×q^n + B ? les écarts successifs forment une suite géométrique */
    double d0 = u[1] - u[0], q = d0 != 0 ? (u[2] - u[1]) / d0 : NAN;
    int geo = isfinite(q) && q != 1 && q != 0;
    for (int k = 1; geo && k < 12; k++) {
      double want = d0 * pow(q, k), got = u[k + 1] - u[k];
      if (!isfinite(got) || fabs(got - want) > 1e-9 * fmax(1, fabs(want))) geo = 0;
    }
    if (geo) {
      double A = d0 / ((q - 1) * pow(q, n0)), B = u[0] - A * pow(q, n0), K = A * (q - 1);
      char sa[40], sq[40], sk[40];
      fmt(sa, sizeof sa, A < 0 ? "(%s)" : "%s", N(A));
      fmt(sq, sizeof sq, q < 0 ? "(%s)" : "%s", N(q));
      if (fabs(K - 1) < 1e-12) sk[0] = 0; else fmt(sk, sizeof sk, "%s × ", N(K));
      outf(o, "= Pour la copie\nu(n) s'écrit A × q^n + B avec A = %s, q = %s, B = %s.\nPour tout entier n ≥ %d :\n", N(A), N(q), N(B), n0);
      outf(o, "u(n+1) - u(n) = %s × %s^(n+1) - %s × %s^n\n  = %s × %s^n × (%s - 1)\n  = %s%s^n\n", sa, sq, sa, sq, sa, sq, N(q), sk, sq);
      fmt(diff, sizeof diff, "%s%s^n", sk, sq);
      if (q > 0) {
        outf(o, "Or %s^n > 0 pour tout n, donc u(n+1) - u(n) est du signe de %s : %s 0.\n", sq, N(K), K > 0 ? ">" : "<");
        fmt(concl, sizeof concl, "La suite (u(n)) est strictement %s.", K > 0 ? "croissante" : "décroissante");
      } else {
        outf(o, "q < 0 : %s^n change de signe à chaque rang, donc u(n+1) - u(n) aussi.\n", sq);
        fmt(concl, sizeof concl, "La suite n'est ni croissante ni décroissante.");
      }
      outf(o, "Conclusion : %s\n", concl);
      if (B == 0 && q > 0 && A > 0) outf(o, "Autre méthode (termes positifs) : u(n+1) / u(n) = %s, %s 1.\n", N(q), q > 1 ? "plus grand que" : "plus petit que");
    } else { /* fonction associée : si f est monotone sur [n0 ; +∞[, la suite l'est aussi */
      int df = d(f);
      VarSeg sg[12];
      int ns = var_segments(f, df, n0, n0 + 1000, sg, 12);
      int same = ns == 1 && sg[0].s && sg[0].s != 2;
      outf(o, "= Pour la copie\nOn pose f(x) = ");
      VAR = 'x'; /* la fonction associée s'écrit avec x */
      pr(o, f);
      outf(o, " sur [%d ; +∞[, de sorte que u(n) = f(n).\nf'(x) = ", n0);
      pr(o, df);
      VAR = 'n';
      outf(o, "\n");
      if (same) {
        outf(o, "f'(x) %s 0 sur [%d ; +∞[ (à justifier : signe de chaque facteur), donc f est %s,\n", sg[0].s > 0 ? ">" : "<", n0, var_word(sg[0].s));
        fmt(concl, sizeof concl, "La suite (u(n)) est %s.", var_word(sg[0].s));
        outf(o, "et la suite (u(n)) aussi : si n < n+1, alors f(n) %s f(n+1).\nConclusion : %s\n", sg[0].s > 0 ? "<" : ">", concl);
      } else {
        int inc = 1, dec = 1; /* une égalité ne change pas le sens */
        for (int k = 0; k < 13; k++) { if (u[k + 1] < u[k] - 1e-12) inc = 0; if (u[k + 1] > u[k] + 1e-12) dec = 0; }
        int up = inc, ok = inc || dec;
        fmt(concl, sizeof concl, ok ? "Sur les premiers rangs, la suite est %s." : "La suite change de sens sur les premiers rangs.", up ? "croissante" : "décroissante");
        outf(o, "Le signe de f' change sur [%d ; +∞[ : on ne peut pas conclure avec f seule.\n%s\n", n0, concl);
        outf(o, "Méthode : étudier le signe de u(n+1) - u(n), ou comparer u(n+1)/u(n) à 1 si tous les termes sont positifs.\n");
      }
    }
  }
  if (diff[0]) answers(o, "! %s\nu(n+1) - u(n) = %s\n", concl, diff);
  else answers(o, "! %s\n", concl);
}
static void run_suitevar(const double *v, const char *const *s, Out *o) { VAR = 'n'; suitevar(v, s, o); VAR = 'x'; }

/* Suite : on donne les premiers termes, le solveur trouve tout seul le type (on ajoute ? on multiplie ? les deux ?). */
/* Deux termes éloignés, « u2=50 u6=51 » : la raison (arithmétique) ou la raison (géométrique), puis le terme demandé. */
static int suite_two_terms(const double *v, const char *const *s, Out *o) {
  int k[4], n = 0;
  double val[4];
  for (const char *p = s[0]; *p && n < 4;) {
    while (*p && !isdigit((unsigned char)*p)) p++;
    if (!*p) break;
    char *e;
    long r = strtol(p, &e, 10);
    const char *q = e;
    while (*q == ')' || *q == ' ') q++;
    if (*q != '=') return 0;
    val[n] = strtod(q + 1, &e), k[n++] = (int)r;
    if (e == q + 1) return 0;
    p = e;
  }
  if (n != 2 || k[0] == k[1]) return -1;
  if (k[0] > k[1]) { int ti = k[0]; k[0] = k[1]; k[1] = ti; double tv = val[0]; val[0] = val[1]; val[1] = tv; }
  int gap = k[1] - k[0], want = is_int(v[2]) ? (int)v[2] : -1;
  double r = (val[1] - val[0]) / gap, u0 = val[0] - k[0] * r;
  outf(o, "= Les réponses\n! Si la suite est arithmétique : r = (u(%d) - u(%d)) / (%d - %d) = %s\n", k[1], k[0], k[1], k[0], N(r));
  outf(o, "u(n) = u(%d) + (n - %d) × r = %s\n", k[0], k[0], lin3(u0, r, 0, "", "n", NULL));
  if (want >= 0) outf(o, "! u(%d) = %s\n", want, N(u0 + want * r));
  int geo = val[0] != 0 && val[1] / val[0] > 0;
  double q = geo ? pow(val[1] / val[0], 1.0 / gap) : NAN;
  if (geo) {
    outf(o, "Si elle est géométrique : q^%d = u(%d) / u(%d) = %s, donc q = %s", gap, k[1], k[0], N(val[1] / val[0]), N(q));
    if (gap % 2 == 0) outf(o, " (ou %s)", N(-q));
    outf(o, "\n");
    if (want >= 0) outf(o, "u(%d) = %s\n", want, N(val[0] * pow(q, want - k[0])));
  }
  COPIE_BEGIN
  outf(W, "(u(n)) est arithmétique de raison r : u(%d) = u(%d) + %d r, soit %s = %s + %d r, donc r = %s.\n", k[1], k[0], gap, CP(val[1]), CP(val[0]), gap, CP(r));
  if (want >= 0) outf(W, "Alors u(%d) = u(%d) + (%d - %d) r = %s + %d × %s = %s.\n", want, k[0], want, k[0], CP(val[0]), want - k[0], CPP(r), CP(u0 + want * r));
  COPIE_END
  return 1;
}
static void run_suite_auto(const double *v, const char *const *s, Out *o) {
  if (strchr(s[0], '=')) { /* deux termes éloignés */
    int r = suite_two_terms(v, s, o);
    NEED(r != 0 && r != -1, "Deux termes avec leur rang, ex : u2=50 u6=51 (puis le rang n voulu).");
    return;
  }
  double t[12];
  int n = parse_list(s[0], t, 12), p = isfinite(v[1]) ? (int)v[1] : 0;
  NEED(n >= 3, "Écris au moins 3 termes qui se suivent, séparés par des espaces. Ex : 5 8 11 14");
  NEED(is_int(v[1]) || !s[1][0], "Rang du premier terme : 0 ou 1 en général.");
  double want = v[2];
  outf(o, "= Les termes donnés\n");
  for (int i = 0; i < n; i++) outf(o, "u(%d) = %s%s", p + i, N(t[i]), i + 1 < n ? " ; " : "\n");
  int arith = 1, geo = 1;
  double r = t[1] - t[0], q = t[0] != 0 ? t[1] / t[0] : NAN;
  for (int i = 1; i < n; i++) {
    if (fabs(t[i] - t[i - 1] - r) > 1e-9 * fmax(1, fabs(r))) arith = 0;
    if (t[i - 1] == 0 || !isfinite(q) || fabs(t[i] / t[i - 1] - q) > 1e-9 * fmax(1, fabs(q))) geo = 0;
  }
  { /* les réponses d'abord ; le raisonnement suit */
    double aa = t[1] != t[0] ? (t[2] - t[1]) / (t[1] - t[0]) : NAN, bb = t[1] - aa * t[0];
    int aff = !arith && !geo && isfinite(aa);
    for (int i = 1; aff && i < n; i++) if (fabs(aa * t[i - 1] + bb - t[i]) > 1e-7 * fmax(1, fabs(t[i]))) aff = 0;
    if (arith && !(geo && r == 0)) {
      outf(o, "= Les réponses\n! On ajoute toujours %s (suite arithmétique)\nu(n) = %s\n", N(r), p ? lin3(t[0] - p * r, r, 0, "", "n", NULL) : lin3(t[0], r, 0, "", "n", NULL));
      if (is_int(want) && want >= p) outf(o, "u(%s) = %s\n", N(want), N(t[0] + (want - p) * r));
      outf(o, "%s\n", r > 0 ? "Suite croissante (r > 0)" : r < 0 ? "Suite décroissante (r < 0)" : "Suite constante (r = 0)");
      if (s[3][0]) { int k = threshold_rank(v[3], s[4], t[0], p, 0, r, 0, 10000); if (k >= 0) outf(o, "! Seuil : premier rang n = %d (u(%d) = %s)\n", k, k, N(t[0] + (k - p) * r)); }
    } else if (geo) {
      outf(o, "= Les réponses\n! On multiplie toujours par %s (suite géométrique)\n", N(q));
      if (p) outf(o, "u(n) = %s × %s^(n - %d)\n", N(t[0]), N(q), p); else outf(o, "u(n) = %s × %s^n\n", N(t[0]), N(q));
      if (is_int(want) && want >= p) outf(o, "u(%s) = %s\n", N(want), N(t[0] * pow(q, want - p)));
      if (q == 1 || t[0] == 0) outf(o, "Suite constante\n");
      else if (q < 0) outf(o, "Ni croissante ni décroissante : le signe change à chaque terme (q < 0)\n");
      else if (q > 0 && q != 1) outf(o, "Suite %s (q %s 1 et u(%d) %s 0)\n", (q > 1) == (t[0] > 0) ? "croissante" : "décroissante", q > 1 ? ">" : "<", p, t[0] > 0 ? ">" : "<");
      if (s[3][0]) { int k = threshold_rank(v[3], s[4], t[0], p, 1, q, 0, 10000); if (k >= 0) outf(o, "! Seuil : premier rang n = %d (u(%d) %s %s)\n", k, k, EQ(t[0] * pow(q, k - p)), N(t[0] * pow(q, k - p))); }
    } else if (aff) {
      outf(o, "= Les réponses\n! u(n+1) = %s\n", affine(aa, bb, "u(n)", " × "));
      if (aa > 0) outf(o, "Suite %s : u(n+1) - u(n) garde le signe de u(%d) - u(%d)\n", t[1] > t[0] ? "croissante" : "décroissante", p + 1, p);
      else if (aa < 0) outf(o, "Ni croissante ni décroissante (a < 0 : les termes alternent autour de la limite)\n");
      if (aa != 1 && fabs(aa) < 1) outf(o, "La suite se rapproche de %s.\n", N(bb / (1 - aa)));
    }
  }
  outf(o, "= Je cherche la règle\nÉcarts : ");
  for (int i = 1; i < n; i++) outf(o, "%s%s", N(t[i] - t[i - 1]), i + 1 < n ? " ; " : "\n");
  if (arith && !(geo && r == 0)) {
    outf(o, "! On ajoute toujours %s : c'est une suite arithmétique de raison r = %s.\n", N(r), N(r));
    outf(o, "En clair : pour passer d'un terme au suivant, on fait + %s.\n", N(r));
    if (p) outf(o, "= Formule\nu(n) = u(%d) + (n - %d) × r = %s + (n - %d) × %s\n", p, p, N(t[0]), p, N(r));
    else outf(o, "= Formule\nu(n) = u(0) + n × r = %s\n", lin3(t[0], r, 0, "", "n", NULL));
    outf(o, "= Sens de variation\n%s\n", r > 0 ? "r > 0 : la suite augmente. Elle tend vers +∞." : r < 0 ? "r < 0 : la suite diminue. Elle tend vers -∞." : "r = 0 : la suite est constante.");
    outf(o, "= Pour la copie\nPour tout entier n, u(n+1) - u(n) = %s.\n%s\n", N(r), r > 0 ? "Comme r > 0, u(n+1) - u(n) > 0 : la suite est strictement croissante." : r < 0 ? "Comme r < 0, u(n+1) - u(n) < 0 : la suite est strictement décroissante." : "u(n+1) = u(n) : la suite est constante.");
    if (is_int(want) && want >= p) {
      double un = t[0] + (want - p) * r, nb = want - p + 1;
      outf(o, "= Terme demandé\nu(%s) = %s + %s × %s = %s\n", N(want), N(t[0]), N(want - p), N(r), N(un));
      outf(o, "= Somme de u(%d) à u(%s)\n! S = nombre de termes × (premier + dernier) / 2\n  = %s × (%s + %s) / 2 = %s\n", p, N(want), N(nb), N(t[0]), N(un), N(nb * (t[0] + un) / 2));
    }
    show_threshold(o, s[3], v[3], s[4], t[0], p, 0, r, 0, 100000);
    return;
  }
  outf(o, "Quotients : ");
  for (int i = 1; i < n; i++) outf(o, "%s%s", t[i - 1] ? N(t[i] / t[i - 1]) : "impossible", i + 1 < n ? " ; " : "\n");
  if (geo) {
    outf(o, "! On multiplie toujours par %s : c'est une suite géométrique de raison q = %s.\n", N(q), N(q));
    outf(o, "En clair : pour passer d'un terme au suivant, on fait × %s.\n", N(q));
    if (p) outf(o, "= Formule\nu(n) = u(%d) × q^(n - %d) = %s × %s^(n - %d)\n", p, p, N(t[0]), N(q), p);
    else outf(o, "= Formule\nu(n) = u(0) × q^n = %s × %s^n\n", N(t[0]), N(q));
    outf(o, "= Sens de variation et limite\n");
    if (q > 1) outf(o, t[0] > 0 ? "q > 1 et u(%d) > 0 : la suite augmente de plus en plus vite, vers +∞.\n" : "q > 1 et u(%d) < 0 : la suite diminue vers -∞.\n", p);
    else if (q > 0 && q < 1) outf(o, "0 < q < 1 : les termes se rapprochent de 0 (limite 0).\n");
    else if (q == 1) outf(o, "q = 1 : la suite est constante.\n");
    else outf(o, "q < 0 : le signe change à chaque terme (%s).\n", fabs(q) < 1 ? "les termes se rapprochent de 0" : "pas de limite");
    if (q > 0 && q != 1 && t[0] != 0) {
      outf(o, "= Pour la copie\nPour tout entier n ≥ %d, u(n) = %s × %s^(n - %d), donc :\n", p, N(t[0]), N(q), p);
      outf(o, "u(n+1) - u(n) = u(n) × %s - u(n) = u(n) × (%s - 1) = %s × u(n).\n", N(q), N(q), N(q - 1));
      outf(o, "Tous les termes sont du signe de u(%d), donc %s 0, et %s - 1 %s 0.\n", p, t[0] > 0 ? ">" : "<", N(q), q > 1 ? ">" : "<");
      outf(o, "Donc u(n+1) - u(n) %s 0 : la suite est strictement %s.\n", (t[0] > 0) == (q > 1) ? ">" : "<", (t[0] > 0) == (q > 1) ? "croissante" : "décroissante");
    }
    if (is_int(want) && want >= p) {
      double un = t[0] * pow(q, want - p), nb = want - p + 1;
      outf(o, "= Terme demandé\nu(%s) = %s × %s^%s = %s\n", N(want), N(t[0]), N(q), N(want - p), N(un));
      if (q != 1) outf(o, "= Somme de u(%d) à u(%s)\n! S = premier × (1 - q^nombre de termes) / (1 - q)\n  = %s × (1 - %s^%s) / (1 - %s) = %s\n", p, N(want), N(t[0]), N(q), N(nb), N(q), N(t[0] * (1 - pow(q, nb)) / (1 - q)));
    }
    show_threshold(o, s[3], v[3], s[4], t[0], p, 1, q, 0, 100000);
    return;
  }
  /* ni l'un ni l'autre : u(n+1) = a u(n) + b ? (deux équations avec les 3 premiers termes) */
  if (t[1] != t[0]) {
    double a = (t[2] - t[1]) / (t[1] - t[0]), b = t[1] - a * t[0];
    int ok = 1;
    for (int i = 1; i < n; i++) if (fabs(a * t[i - 1] + b - t[i]) > 1e-7 * fmax(1, fabs(t[i]))) ok = 0;
    if (ok) {
      outf(o, "Ni \"+ toujours pareil\", ni \"× toujours pareil\".\n! Règle trouvée : u(n+1) = %s × u(n) + %s\n", N(a), N(b));
      outf(o, "En clair : on multiplie par %s, puis on ajoute %s.\n", N(a), N(b));
      if (a != 1) {
        double L = b / (1 - a);
        outf(o, "= Limite\nPoint fixe L = b / (1 - a) = %s.\n", N(L));
        outf(o, fabs(a) < 1 ? "Comme -1 < a < 1, la suite se rapproche de L = %s.\n" : "Comme |a| ≥ 1, la suite s'éloigne de L = %s (pas de limite finie, sauf si u = L).\n", N(L));
      }
      if (is_int(want) && want >= p && want - p <= 1000) {
        double u = t[0];
        for (int k = p; k < want; k++) u = a * u + b;
        outf(o, "= Terme demandé\nu(%s) = %s (calculé terme après terme)\n", N(want), N(u));
      }
      show_threshold(o, s[3], v[3], s[4], t[0], p, 2, a, b, 100000);
      return;
    }
  }
  outf(o, "! Je ne reconnais pas de règle simple.\nCe n'est ni \"+ r\", ni \"× q\", ni \"× a puis + b\".\nEssaie le calculateur \"Suites : solveur unique\" si tu connais la formule de récurrence.\n");
}

/* Étude d'une fonction : dérivée, signe de f', variations, extremums sur [a ; b]. */
static void run_etude(const double *v, const char *const *s, Out *o) {
  cas_reset();
  int f = cas_parse(s[0]);
  NEED(f >= 0, "Je ne comprends pas f(x). Exemple : x^3 - 3x + 1 (x : touche x,n,t).");
  double a = isfinite(v[1]) ? v[1] : -10, b = isfinite(v[2]) ? v[2] : 10;
  NEED(b > a, "La borne de droite doit être plus grande que celle de gauche.");
  int df = d(f);
  NEED(!perr, "Expression trop longue.");
  { /* les réponses : où f monte, où elle descend, ses extremums */
    double zz[8], pp[10];
    int nz0 = roots_on(df, a, b, zz, 8), np0 = 0, prev0 = -1;
    pp[np0++] = a;
    for (int i = 0; i < nz0; i++) if (zz[i] > a && zz[i] < b) pp[np0++] = zz[i];
    pp[np0++] = b;
    outf(o, "= Les réponses\n");
    DFact F;
    double rr[2];
    int fok = dfact(f, df, &F), nrr = fok ? df_roots(&F, rr) : 0;
    char dtx[120] = "", sgt[200] = "";
    if (fok) { /* f'(x) factorisée, et pourquoi son signe est celui de Q */
      df_text(&F, dtx, sizeof dtx);
      df_sign_text(&F, sgt, sizeof sgt);
      outf(o, "! f'(x) = %s\n", dtx);
      if (sgt[0]) outf(o, "%s.\n", sgt);
    }
    for (int i = 0; i + 1 < np0; i++) {
      int up = ev(df, (pp[i] + pp[i + 1]) / 2) > 0;
      if (i > 0 && up != prev0) {
        const char *xs = NULL;
        char fv[80];
        for (int k = 0; k < nrr; k++) if (fabs(rr[k] - pp[i]) < 1e-6) xs = kstr(rr[k]), pp[i] = rr[k];
        if (xs && df_fval(f, &F, pp[i], fv, sizeof fv)) outf(o, "! %s local en x = %s : f(%s) = %s ≈ %s\n", prev0 ? "Maximum" : "Minimum", xs, xs, fv, M(ev(f, pp[i])));
        else if (xs) outf(o, "! %s local en x = %s : f(%s) %s %s\n", prev0 ? "Maximum" : "Minimum", xs, xs, EQ(ev(f, pp[i])), M(ev(f, pp[i])));
        else outf(o, "! %s local en x ≈ %s : f ≈ %s\n", prev0 ? "Maximum" : "Minimum", M(pp[i]), M(ev(f, pp[i])));
      }
      prev0 = up;
    }
    if (np0 == 2) outf(o, "! f est %s sur [%s ; %s]\n", ev(df, (a + b) / 2) > 0 ? "croissante" : "décroissante", N(a), N(b));
    outf(o, "Le tableau de variations est détaillé plus bas.\n");
    {
      VarSeg sg[12];
      int ns = var_segments(f, df, a, b, sg, 12);
      outf(o, "= Pour la copie\nf est dérivable sur [%s ; %s] et f'(x) = ", CP(a), CP(b));
      prv(o, df);
      outf(o, ".\n");
      if (fok && F.kind != 4) outf(o, "Donc f'(x) = %s.\n%s.\n", VS(dtx), VS(sgt));
      for (int i = 0; i < ns; i++) {
        if (!sg[i].s) continue;
        if (sg[i].s == 2) outf(o, "Sur %s, f'(x) = 0 : f est constante.\n", VS(var_int(&sg[i])));
        else outf(o, "Sur %s, f'(x) %s 0, donc f est %s.\n", VS(var_int(&sg[i])), sg[i].s > 0 ? ">" : "<", var_word(sg[i].s));
        if (i && sg[i - 1].s * sg[i].s == -1 && !sg[i].lo)
          outf(o, "f'(x) s'annule et change de signe en x %s %s : f admet un %s local, ", EQ(sg[i].x0), VIRG(M(sg[i].x0)), sg[i - 1].s > 0 ? "maximum" : "minimum");
        if (i && sg[i - 1].s * sg[i].s == -1 && !sg[i].lo) outf(o, "f(%s) %s %s.\n", VIRG(M(sg[i].x0)), EQ(ev(f, sg[i].x0)), VIRG(M(ev(f, sg[i].x0))));
      }
      outf(o, "On résume ces résultats dans le tableau de variations de f.\n");
    }
  }
  prl(o, "= La fonction\nf(x) = ", f, "\n");
  outf(o, "Étude sur [%s ; %s].\n= 1) Dérivée\nf'(x) = ", N(a), N(b));
  pr(o, df);
  outf(o, "\n");
  double c[PD];
  if (poly(df, c) >= 0) {
    char t[200];
    Out w = {t, sizeof t, 0};
    t[0] = 0;
    pr(&w, df);
    if (strcmp(t, pstr(c))) outf(o, "  = %s\n", pstr(c));
  }
  double z[8];
  int nz = roots_on(df, a, b, z, 8);
  outf(o, "= 2) Signe de f'\n");
  if (!nz) outf(o, "f'(x) ne s'annule pas sur l'intervalle.\n");
  for (int i = 0; i < nz; i++) outf(o, "f'(x) = 0 pour x ≈ %s\n", M(z[i]));
  double pts[10];
  int np = 0;
  pts[np++] = a;
  for (int i = 0; i < nz; i++) if (z[i] > a && z[i] < b) pts[np++] = z[i];
  pts[np++] = b;
  outf(o, "= 3) Variations\n");
  int prev = 0;
  for (int i = 0; i + 1 < np; i++) {
    double sg = ev(df, (pts[i] + pts[i + 1]) / 2);
    int up = sg > 0;
    outf(o, "- sur [%s ; %s] : f' %s 0 donc f %s\n", M(pts[i]), M(pts[i + 1]), up ? ">" : "<", up ? "croissante ↗" : "décroissante ↘");
    if (i > 0 && up != prev) outf(o, "! En x ≈ %s : %s local, f(x) ≈ %s\n", M(pts[i]), prev ? "maximum" : "minimum", M(ev(f, pts[i])));
    prev = up;
  }
  outf(o, "= 4) Valeurs utiles\n");
  for (int i = 0; i < np; i++) outf(o, "f(%s) ≈ %s\n", M(pts[i]), M(ev(f, pts[i])));
  outf(o, "En clair : f' positive, la courbe monte ; f' négative, elle descend.\n");
}

/* Tangente en a : y = f'(a)(x - a) + f(a). */
static void run_tangente(const double *v, const char *const *s, Out *o) {
  cas_reset();
  int f = cas_parse(s[0]);
  NEED(f >= 0, "Je ne comprends pas f(x). Exemple : x^2 + 1.");
  double a = v[1];
  int df = d(f);
  if (!isfinite(a) && isfinite(v[2])) { /* une pente m donnée : où la tangente a-t-elle cette pente ? (parallèle à y = mx + p, horizontale si m = 0) */
    double m = v[2], xs[6];
    int nx = 0;
    double pg = ev(df, -10) - m;
    for (int k = 1; k <= 4000 && nx < 6; k++) {
      double x1 = -10 + k * 0.005, g = ev(df, x1) - m, x0 = x1 - 0.005;
      if (isfinite(g) && isfinite(pg) && (g == 0 || (g > 0) != (pg > 0))) {
        double lo = x0, hi = x1, glo = pg;
        for (int it = 0; it < 60; it++) { double md = (lo + hi) / 2, gm = ev(df, md) - m; if ((gm > 0) == (glo > 0)) lo = md, glo = gm; else hi = md; }
        double r = (lo + hi) / 2;
        ll pp, qq;
        if (fabs(r - round(r)) < 1e-7) r = round(r);
        else if (to_frac(r, &pp, &qq) && qq <= 100 && fabs(r - (double)pp / qq) < 1e-7) r = (double)pp / qq;
        if (isfinite(ev(f, r)) && (!nx || fabs(xs[nx - 1] - r) > 1e-6)) xs[nx++] = r;
      }
      pg = g;
    }
    prl(o, "= La fonction\nf(x) = ", f, "\n");
    prl(o, "f'(x) = ", df, "\n");
    outf(o, "= Pente %s\nUne tangente de pente %s est parallèle à toute droite y = %sx + p. On résout f'(x) = %s.\n", N(m), N(m), N(m), N(m));
    char ans[400];
    size_t L = 0;
    if (!nx) L = fmt(ans, sizeof ans, "! Aucun point (entre -10 et 10) : f'(x) = %s n'a pas de solution.\n", N(m));
    for (int i = 0; i < nx; i++) {
      double x0 = xs[i], y0 = ev(f, x0);
      DFact F;
      char fv[80];
      if (m == 0 && dfact(f, df, &F) && df_fval(f, &F, x0, fv, sizeof fv)) /* tangente horizontale, valeur exacte : 8e^(-1.5) + 5 */
        L += fmt(ans + L, sizeof ans - L, "! En x = %s : f(%s) = %s ≈ %s, tangente horizontale y = %s\n", kstr(x0), kstr(x0), fv, G(y0), fv);
      else L += fmt(ans + L, sizeof ans - L, "! En x = %s : f(%s) %s %s, tangente y = %s\n", kstr(x0), kstr(x0), EQ(y0), N(y0), lin3(m, y0 - m * x0, 0, "x", "", NULL));
      outf(o, "f'(%s) = %s : au point (%s ; %s), y = %s(x - %s) + %s\n", kstr(x0), N(m), kstr(x0), N(y0), N(m), N(x0), N(y0));
    }
    if (nx) L += fmt(ans + L, sizeof ans - L, "Garde seulement les x de l'ensemble de définition de f.\n");
    COPIE_BEGIN
    outf(W, "La tangente au point d'abscisse a a pour coefficient directeur f'(a). Elle est %s si f'(a) = %s.\n", m == 0 ? "horizontale" : "parallèle à une droite de pente m", CP(m));
    outf(W, "f'(x) = "); prv(W, df); outf(W, ".\n");
    if (!nx) outf(W, "L'équation f'(x) = %s n'a pas de solution : il n'existe pas de telle tangente.\n", CP(m));
    for (int i = 0; i < nx; i++) outf(W, "f'(x) = %s pour x = %s : la tangente en ce point a pour équation y = %s.\n", CP(m), VS(kstr(xs[i])), VS(lin3(m, ev(f, xs[i]) - m * xs[i], 0, "x", "", NULL)));
    COPIE_END
    answers(o, "%s", ans);
    return;
  }
  NEED(isfinite(a), "Donne le nombre a (l'abscisse du point), ou une pente m.");
  double fa = ev(f, a), dfa = ev(df, a);
  NEED(isfinite(fa) && isfinite(dfa), "f n'est pas dérivable (ou pas définie) en ce point.");
  prl(o, "= La fonction\nf(x) = ", f, "\n");
  prl(o, "f'(x) = ", df, "\n");
  outf(o, "= Les deux nombres utiles\nf(%s) = %s\nf'(%s) = %s (le coefficient directeur)\n", N(a), N(fa), N(a), N(dfa));
  outf(o, "= Tangente\n! y = f'(a)(x - a) + f(a)\ny = %s(x - %s) + %s\n", N(dfa), N(a), N(fa));
  double p = fa - dfa * a;
  outf(o, "! y = %s\n", lin3(dfa, p, 0, "x", "", NULL));
  outf(o, "En clair : c'est la droite qui touche la courbe au point (%s ; %s) avec la même pente.\n", N(a), N(fa));
  if (dfa == 0) outf(o, "f'(a) = 0 : la tangente est horizontale (souvent un maximum ou un minimum).\n");
  COPIE_BEGIN
  outf(W, "f est dérivable en a = %s, avec f'(x) = ", CP(a)); prv(W, df);
  outf(W, ".\nf(%s) = %s et f'(%s) = %s.\n", CP(a), CP(fa), CP(a), CP(dfa));
  outf(W, "La tangente à Cf au point d'abscisse %s a pour équation y = f'(a)(x - a) + f(a),\n", CP(a));
  outf(W, "soit y = %s(x - %s) + %s, c'est-à-dire y = %s.\n", CP(dfa), CPP(a), CP(fa), VS(lin3(dfa, p, 0, "x", "", NULL)));
  COPIE_END
  answers(o, "! Tangente en %s : y = %s\nElle passe par (%s ; %s), de pente f'(%s) = %s.\n", N(a), lin3(dfa, p, 0, "x", "", NULL), N(a), N(fa), N(a), N(dfa));
}

/* Produit scalaire dans le plan */
static void run_scal(const double *v, const char *const *s, Out *o) {
  (void)s;
  double x = v[0], y = v[1], x2 = v[2], y2 = v[3];
  NEED(isfinite(x) && isfinite(y) && isfinite(x2) && isfinite(y2), "Remplis les coordonnées des deux vecteurs.");
  int pts = isfinite(v[4]) && isfinite(v[5]); /* trois points A, B, C : u = AB et v = AC */
  const char *U = pts ? "AB" : "u", *V = pts ? "AC" : "v";
  if (pts) {
    double ax = v[0], ay = v[1], bx = v[2], by = v[3], cx = v[4], cy = v[5];
    x = bx - ax, y = by - ay, x2 = cx - ax, y2 = cy - ay;
    outf(o, "= Les vecteurs\nAB(%s - %s ; %s - %s) = AB(%s ; %s)\nAC(%s - %s ; %s - %s) = AC(%s ; %s)\nOn note u = AB et v = AC.\n",
         N(bx), NP(ax), N(by), NP(ay), N(x), N(y), N(cx), NP(ax), N(cy), NP(ay), N(x2), N(y2));
  }
  double ps = x * x2 + y * y2, n1 = sqrt(x * x + y * y), n2 = sqrt(x2 * x2 + y2 * y2);
  outf(o, "= Produit scalaire\n! u·v = xx' + yy'\n  = %s × %s + %s × %s = %s\n", NP(x), NP(x2), NP(y), NP(y2), N(ps));
  outf(o, "= Longueurs (normes)\n‖u‖ = √(%s) = %s\n‖v‖ = √(%s) = %s\n", N(x * x + y * y), root_str(x * x + y * y), N(x2 * x2 + y2 * y2), root_str(x2 * x2 + y2 * y2));
  if (n1 > 0 && n2 > 0) {
    double c = ps / (n1 * n2);
    if (c > 1) c = 1;
    if (c < -1) c = -1;
    outf(o, "= Angle\ncos(u, v) = u·v / (‖u‖ × ‖v‖) %s %s\nangle %s %s°\n", EQ(c), G(c), EQ(acos(c) * 180 / PI), G(acos(c) * 180 / PI));
  }
  if (fabs(ps) < 1e-12) outf(o, "! u·v = 0 : les vecteurs sont orthogonaux (angle droit).\n");
  else outf(o, ps > 0 ? "u·v > 0 : l'angle est aigu (moins de 90°).\n" : "u·v < 0 : l'angle est obtus (plus de 90°).\n");
  if (fabs(x * y2 - y * x2) < 1e-12) outf(o, "xy' - yx' = 0 : les vecteurs sont colinéaires.\n");
  {
    char an[64] = "";
    double rad = n1 > 0 && n2 > 0 ? acos(fmax(-1, fmin(1, ps / (n1 * n2)))) : 0;
    if (n1 > 0 && n2 > 0) {
      double ang = rad * 180 / PI;
      if (is_pi_frac(rad)) fmt(an, sizeof an, " ; angle = %s rad = %s°", pi_frac(rad), G(ang));
      else fmt(an, sizeof an, " ; angle %s %s° %s %s rad", EQ(ang), G(ang), EQ(rad), G(rad));
    }
    COPIE_BEGIN
    if (pts) outf(W, "AB(%s ; %s) et AC(%s ; %s).\n", CP(x), CP(y), CP(x2), CP(y2));
    outf(W, "Dans un repère orthonormé, %s·%s = xx' + yy' = %s × %s + %s × %s = %s.\n", U, V, CPP(x), CPP(x2), CPP(y), CPP(y2), CP(ps));
    if (fabs(ps) < 1e-12) outf(W, "u·v = 0, donc les vecteurs u et v sont orthogonaux.\n");
    else if (n1 > 0 && n2 > 0) {
      outf(W, "‖u‖ = √(%s) = %s et ‖v‖ = √(%s) = %s.\n", CP(x * x + y * y), VS(root_str(x * x + y * y)), CP(x2 * x2 + y2 * y2), VS(root_str(x2 * x2 + y2 * y2)));
      double cc = fmax(-1, fmin(1, ps / (n1 * n2)));
      outf(W, "cos(u, v) = u·v / (‖u‖ × ‖v‖) %s %s, donc l'angle (u, v) mesure environ %s°.\n", EQ(cc), VIRG(G(cc)), VIRG(M(acos(cc) * 180 / PI)));
    }
    COPIE_END
    if (pts && n1 > 0 && n2 > 0) answers(o, "! AB·AC = %s ; AB = %s ; AC = %s%s\n%s\n", N(ps), root_str(x * x + y * y), root_str(x2 * x2 + y2 * y2), an,
                                         fabs(ps) < 1e-12 ? "(AB) et (AC) sont perpendiculaires : l'angle BAC est droit." : ps > 0 ? "L'angle BAC est aigu." : "L'angle BAC est obtus.");
    else answers(o, "! u·v = %s%s\n%s\n", N(ps), an, fabs(ps) < 1e-12 ? "Les vecteurs sont orthogonaux." : fabs(x * y2 - y * x2) < 1e-12 ? "Les vecteurs sont colinéaires." : ps > 0 ? "L'angle est aigu." : "L'angle est obtus.");
  }
}

/* Cercle : centre et rayon -> équation, ou équation x² + y² + ax + by + c = 0 -> centre et rayon. */
static const char *frac_or(double x);
static void run_cercle(const double *v, const char *const *s, Out *o) {
  double w_[6]; /* (√ et fractions acceptés : rayon √(37)/2) */
  for (int i = 0; i < 6; i++) w_[i] = s[i][0] ? cval(s[i]) : NAN;
  v = w_;
  if (isfinite(v[0]) && isfinite(v[1]) && isfinite(v[2])) {
    double xo = v[0], yo = v[1], R = v[2];
    NEED(R > 0, "Le rayon doit être positif.");
    outf(o, "= Équation du cercle\n! (x - xΩ)² + (y - yΩ)² = R²\n(%s)² + (%s)² = %s\n", lin3(1, -xo, 0, "x", "", NULL), lin3(0, 1, -yo, NULL, "y", ""), N(R * R));
    {
      const char *rest = lin3(-2 * xo, -2 * yo, xo * xo + yo * yo - R * R, "x", "y", "");
      int all0 = xo == 0 && yo == 0 && xo * xo + yo * yo == R * R;
      outf(o, "= Forme développée\nx² + y²%s%s = 0\n", all0 ? "" : rest[0] == '-' ? " - " : " + ", all0 ? "" : rest[0] == '-' ? rest + 1 : rest);
    }
    outf(o, "En clair : tous les points à la distance %s du centre (%s ; %s).\n", N(R), N(xo), N(yo));
    COPIE_BEGIN
    outf(W, "M(x ; y) appartient au cercle de centre Ω(%s ; %s) et de rayon %s\n⇔ ΩM = %s ⇔ ΩM² = %s\n", CP(xo), CP(yo), CP(R), CP(R), CP(R * R));
    outf(W, "⇔ (%s)² + (%s)² = %s.\n", VS(lin3(1, -xo, 0, "x", "", NULL)), VS(lin3(0, 1, -yo, NULL, "y", "")), CP(R * R));
    COPIE_END
    { const char *fr = frac_or(R * R), *rs = kstr(R);
      answers(o, "! (%s)² + (%s)² = %s\nCentre Ω(%s ; %s), rayon %s.\n", lin3(1, -xo, 0, "x", "", NULL), lin3(0, 1, -yo, NULL, "y", ""), fr[0] ? fr : N(R * R), N(xo), N(yo), rs); }
    return;
  }
  NEED(isfinite(v[3]) && isfinite(v[4]) && isfinite(v[5]), "Remplis le centre et le rayon, OU les nombres a, b, c de x² + y² + ax + by + c = 0.");
  double a = v[3], b = v[4], c = v[5], xo = -a / 2, yo = -b / 2, R2 = xo * xo + yo * yo - c;
  {
    const char *rest = lin3(a, b, c, "x", "y", "");
    outf(o, "= Équation donnée\nx² + y² %s %s = 0\n", rest[0] == '-' ? "-" : "+", rest[0] == '-' ? rest + 1 : rest);
  }
  outf(o, "= On complète les carrés\nx² + %s x = (x - %s)² - %s\ny² + %s y = (y - %s)² - %s\n", N(a), N(xo), N(xo * xo), N(b), N(yo), N(yo * yo));
  outf(o, "Donc (x - %s)² + (y - %s)² = %s\n", N(xo), N(yo), N(R2));
  if (R2 > 0) {
    outf(o, "! Cercle de centre Ω(%s ; %s) et de rayon R = %s\n", N(xo), N(yo), root_str(R2));
    COPIE_BEGIN
    outf(W, "On fait apparaître des carrés : %s = (%s)² - %s", VS(lin3(1, a, 0, "x²", "x", NULL)), VS(lin3(1, -xo, 0, "x", "", NULL)), CP(xo * xo));
    outf(W, " et %s = (%s)² - %s.\n", VS(lin3(1, b, 0, "y²", "y", NULL)), VS(lin3(1, -yo, 0, "y", "", NULL)), CP(yo * yo));
    outf(W, "L'équation équivaut donc à (%s)² + (%s)² = %s.\n", VS(lin3(1, -xo, 0, "x", "", NULL)), VS(lin3(1, -yo, 0, "y", "", NULL)), CP(R2));
    outf(W, "Or %s > 0, donc c'est le cercle de centre Ω(%s ; %s) et de rayon √%s = %s.\n", CP(R2), CP(xo), CP(yo), CP(R2), VS(root_str(R2)));
    COPIE_END
    answers(o, "! Centre Ω(%s ; %s) ; rayon R = %s%s%s\n", N(xo), N(yo), root_str(R2), is_int(sqrt(R2)) ? "" : " ≈ ", is_int(sqrt(R2)) ? "" : G(sqrt(R2)));
  } else if (R2 == 0) {
    outf(o, "! Ce n'est qu'un point : Ω(%s ; %s).\n", N(xo), N(yo));
    answers(o, "! Ce n'est pas un cercle : un seul point, Ω(%s ; %s).\n", N(xo), N(yo));
  } else {
    outf(o, "! %s < 0 : aucun point, ce n'est pas un cercle.\n", N(R2));
    answers(o, "! Ce n'est pas un cercle : aucun point ne vérifie l'équation.\n");
  }
}

/* Al-Kashi : a² = b² + c² - 2bc cos(A) ; donner b, c et l'angle A, ou les trois côtés. */
static void run_alkashi(const double *v, const char *const *s, Out *o) {
  (void)s;
  double a = v[0], b = v[1], c = v[2], A = v[3];
  NEED(isfinite(b) && isfinite(c) && b > 0 && c > 0, "Il faut au moins les côtés b et c (positifs).");
  outf(o, "= Théorème d'Al-Kashi\n! a² = b² + c² - 2bc × cos(Â)\nC'est Pythagore pour tous les triangles (si Â = 90°, cos Â = 0).\n");
  if (isfinite(A)) {
    double a2 = b * b + c * c - 2 * b * c * cos(A * PI / 180);
    NEED(A > 0 && A < 180, "L'angle Â d'un triangle est entre 0° et 180°.");
    if (fabs(a2 - round(a2)) < 1e-9) a2 = round(a2);
    outf(o, "= Calcul du côté a\na² = %s² + %s² - 2 × %s × %s × cos(%s°)\n   %s %s\n", N(b), N(c), N(b), N(c), N(A), EQ(a2), G(a2));
    if (is_int(a2)) outf(o, "! a = %s%s%s\n", root_str(a2), is_int(sqrt(a2)) ? "" : " ≈ ", is_int(sqrt(a2)) ? "" : G(sqrt(a2)));
    else outf(o, "! a ≈ %s\n", G(sqrt(a2)));
    if (A == 90) outf(o, "Â = 90° : on retrouve Pythagore.\n");
    COPIE_BEGIN
    outf(W, "Dans le triangle, d'après le théorème d'Al-Kashi :\na² = b² + c² - 2bc × cos(Â) = %s² + %s² - 2 × %s × %s × cos(%s°)\n", CP(b), CP(c), CP(b), CP(c), CP(A));
    outf(W, "a² = %s.\na est une longueur, donc a > 0 et a = √%s %s %s.\n", CP(a2), CP(a2), EQ(sqrt(a2)), VIRG(G(sqrt(a2))));
    COPIE_END
    if (is_int(a2) && !is_int(sqrt(a2))) answers(o, "! a = %s ≈ %s\n(côté en face de l'angle Â = %s°)\n", root_str(a2), G(sqrt(a2)), N(A));
    else answers(o, "! a %s %s\n(côté en face de l'angle Â = %s°)\n", EQ(sqrt(a2)), G(sqrt(a2)), N(A));
    return;
  }
  NEED(isfinite(a) && a > 0, "Donne l'angle Â (en degrés), ou le troisième côté a.");
  NEED(a < b + c && b < a + c && c < a + b, "Ces trois longueurs ne forment pas un triangle.");
  double cA = (b * b + c * c - a * a) / (2 * b * c), cB = (a * a + c * c - b * b) / (2 * a * c);
  double Ad = acos(cA) * 180 / PI, Bd = acos(cB) * 180 / PI;
  outf(o, "= Les angles\ncos(Â) = (b² + c² - a²) / (2bc) ≈ %s, Â ≈ %s°\n", M(cA), M(Ad));
  outf(o, "cos(B̂) = (a² + c² - b²) / (2ac) ≈ %s, B̂ ≈ %s°\nĈ = 180° - Â - B̂ ≈ %s°\n", M(cB), M(Bd), M(180 - Ad - Bd));
  outf(o, "Vérification : Â + B̂ + Ĉ = 180°.\n");
  COPIE_BEGIN
  outf(W, "D'après le théorème d'Al-Kashi, a² = b² + c² - 2bc × cos(Â), donc cos(Â) = (b² + c² - a²) / (2bc).\n");
  outf(W, "cos(Â) = (%s² + %s² - %s²) / (2 × %s × %s)", CP(b), CP(c), CP(a), CP(b), CP(c));
  outf(W, " %s %s, donc Â ≈ %s°.\n", EQ(cA), VIRG(G(cA)), VIRG(M(Ad)));
  outf(W, "De même, cos(B̂) = (a² + c² - b²) / (2ac) %s %s, donc B̂ ≈ %s°.\n", EQ(cB), VIRG(G(cB)), VIRG(M(Bd)));
  outf(W, "La somme des angles d'un triangle vaut 180°, donc Ĉ = 180° - Â - B̂ ≈ %s°.\n", VIRG(M(180 - Ad - Bd)));
  COPIE_END
  answers(o, "! Â ≈ %s° ; B̂ ≈ %s° ; Ĉ ≈ %s°\n%s\n", M(Ad), M(Bd), M(180 - Ad - Bd),
          fabs(Ad - 90) < 1e-6 || fabs(Bd - 90) < 1e-6 || fabs(180 - Ad - Bd - 90) < 1e-6 ? "Le triangle est rectangle." : Ad > 90 || Bd > 90 || 180 - Ad - Bd > 90 ? "Un angle dépasse 90° : le triangle est obtusangle." : "Les trois angles sont aigus.");
}

/* Arbre de probabilités : P(A), P_A(B), P_Ā(B) -> probabilités totales, Bayes, indépendance. */
static const char *cpw(const char *f, ...) { /* un petit texte formaté (tampon tournant) */
  char *b = tmpbuf();
  va_list ap;
  va_start(ap, f);
  vfmt(b, 64, f, ap);
  va_end(ap);
  return b;
}
static const char *frac_or(double x) { /* « 7/13 » si x est une fraction simple, sinon vide */
  char *b = tmpbuf();
  ll p, q;
  b[0] = 0;
  if (fabs(x - round(x)) > 1e-12 && to_frac(x, &p, &q) && q <= 1000) { ll g = gcdll(p < 0 ? -p : p, q); fmt(b, 64, "%lld/%lld", p / g, q / g); }
  return b;
}
static void run_probacond(const double *v, const char *const *s, Out *o) {
  (void)s;
  double pa = v[0], pba = v[1], pbna = v[2], pbk = v[3];
  int ded = 0; /* une branche manquante, déduite de P(B) (« 20 % des clients ont pris une assurance ») */
  if (isfinite(pbk) && isfinite(pa) && pa > 0 && pa < 1) {
    if (!isfinite(pbna) && isfinite(pba)) pbna = (pbk - pa * pba) / (1 - pa), ded = 2;
    else if (!isfinite(pba) && isfinite(pbna)) pba = (pbk - (1 - pa) * pbna) / pa, ded = 1;
  }
  NEED(isfinite(pa) && isfinite(pba) && isfinite(pbna) && pa >= 0 && pa <= 1 && pba >= 0 && pba <= 1 && pbna >= 0 && pbna <= 1,
       "Trois probabilités entre 0 et 1 : P(A), P_A(B) et P_Ā(B) (fractions acceptées, ex : 1/3).");
  double pab = pa * pba, pnab = (1 - pa) * pbna, pb = pab + pnab;
  outf(o, "= Les réponses\n");
  if (ded) { const char *fr = frac_or(ded == 1 ? pba : pbna); outf(o, "! %s = %s%s%s (déduite de P(B) = %s)\n", ded == 1 ? "P_A(B)" : "P_Ā(B)", N(ded == 1 ? pba : pbna), fr[0] ? " = " : "", fr, N(pbk)); }
  outf(o, "! P(B) = %s\nP(A ∩ B) = %s ; P(Ā ∩ B) = %s\n", N(pb), N(pab), N(pnab));
  if (pb > 0) {
    const char *fr = frac_or(pab / pb);
    outf(o, "! P_B(A) %s%s%s %s (la chance que A soit arrivé, sachant B)\n", fr[0] ? "= " : "", fr, fr[0] ? " ≈" : "≈", N(round(pab / pb * 10000) / 10000));
    if (pb < 1) { const char *f2 = frac_or(1 - pab / pb); outf(o, "P_B(Ā) %s%s%s %s\n", f2[0] ? "= " : "", f2, f2[0] ? " ≈" : "≈", N(round((1 - pab / pb) * 10000) / 10000)); }
  }
  outf(o, fabs(pba - pb) < 1e-12 ? "A et B sont indépendants.\n" : "A et B ne sont pas indépendants.\n");
  outf(o, "= Pour la copie\n");
  if (ded) outf(o, "D'après la formule des probabilités totales, P(B) = P(A) × P_A(B) + P(Ā) × P_Ā(B), soit %s = %s ; on en déduit %s = %s.\n",
                CP(pbk), ded == 1 ? VS(cpw("%s × P_A(B) + %s × %s", CP(pa), CP(1 - pa), CP(pbna))) : VS(cpw("%s × %s + %s × P_Ā(B)", CP(pa), CP(pba), CP(1 - pa))),
                ded == 1 ? "P_A(B)" : "P_Ā(B)", CP(ded == 1 ? pba : pbna));
  outf(o, "A et Ā forment une partition de l'univers, donc d'après la formule des probabilités totales :\n");
  outf(o, "P(B) = P(A ∩ B) + P(Ā ∩ B) = P(A) × P_A(B) + P(Ā) × P_Ā(B)\n");
  outf(o, "P(B) = %s × %s + %s × %s = %s.\n", CP(pa), CP(pba), CP(1 - pa), CP(pbna), CP(pb));
  if (pb > 0) { const char *fr = frac_or(pab / pb); if (fr[0]) outf(o, "P_B(A) = P(A ∩ B) / P(B) = %s / %s = %s.\n", CP(pab), CP(pb), fr); else outf(o, "P_B(A) = P(A ∩ B) / P(B) = %s / %s ≈ %s.\n", CP(pab), CP(pb), VIRG(G(pab / pb))); }
  outf(o, fabs(pba - pb) < 1e-12 ? "P_A(B) = P(B), donc les événements A et B sont indépendants.\n" : "P_A(B) ≠ P(B), donc les événements A et B ne sont pas indépendants.\n");
  outf(o, "= L'arbre\nP(A) = %s ; P(Ā) = 1 - P(A) = %s\nP_A(B) = %s ; P_A(B̄) = %s\nP_Ā(B) = %s ; P_Ā(B̄) = %s\n", N(pa), N(1 - pa), N(pba), N(1 - pba), N(pbna), N(1 - pbna));
  outf(o, "= Chemins (on multiplie le long des branches)\nP(A ∩ B) = %s × %s = %s\nP(Ā ∩ B) = %s × %s = %s\n", N(pa), N(pba), N(pab), N(1 - pa), N(pbna), N(pnab));
  outf(o, "= Probabilités totales\n! P(B) = P(A ∩ B) + P(Ā ∩ B) = %s\n", N(pb));
  if (pb > 0) outf(o, "= Dans l'autre sens (Bayes)\nP_B(A) = P(A ∩ B) / P(B) = %s / %s ≈ %s\n", N(pab), N(pb), N(round(pab / pb * 10000) / 10000));
  outf(o, "= Indépendance\n");
  if (fabs(pba - pb) < 1e-12) outf(o, "P_A(B) = P(B) : A et B sont indépendants.\nEn clair : savoir que A est arrivé ne change rien pour B.\n");
  else outf(o, "P_A(B) = %s ≠ P(B) = %s : A et B ne sont pas indépendants.\nEn clair : savoir que A est arrivé change la chance de B.\n", N(pba), N(pb));
}

/* Variable aléatoire : valeurs et probabilités -> loi, espérance, variance, écart-type. */
static void run_va(const double *v, const char *const *s, Out *o) {
  (void)v;
  double x[16], p[16];
  int n = parse_list(s[0], x, 16), m = parse_list(s[1], p, 16);
  NEED(n > 0, "Valeurs de X séparées par des espaces. Ex : -2 0 5");
  NEED(m == n, "Il faut une probabilité pour chaque valeur. Ex : 0.5 0.3 0.2 (fractions ok : 1/2)");
  double sp = 0, e = 0, e2 = 0;
  for (int i = 0; i < n; i++) { NEED(p[i] >= 0 && p[i] <= 1, "Chaque probabilité est entre 0 et 1."); sp += p[i]; e += x[i] * p[i]; e2 += x[i] * x[i] * p[i]; }
  outf(o, "= La loi de X\n");
  for (int i = 0; i < n; i++) outf(o, "P(X = %s) = %s\n", N(x[i]), N(p[i]));
  outf(o, fabs(sp - 1) < 1e-9 ? "Somme des probabilités = 1 : c'est bon.\n" : "Somme des probabilités = %s\n", N(sp));
  NEED(fabs(sp - 1) < 1e-9, "La somme doit faire 1 : vérifie les probabilités.");
  {
    double vv = e2 - e * e;
    outf(o, "= Les réponses\n! E(X) = %s ; V(X) = %s ; σ(X) ≈ %s\n", N(e), N(vv < 0 ? 0 : vv), M(sqrt(vv < 0 ? 0 : vv)));
    outf(o, fabs(e) < 1e-12 ? "Si X est un gain : jeu équitable.\n" : e > 0 ? "Si X est un gain : jeu favorable au joueur.\n" : "Si X est un gain : jeu défavorable au joueur.\n");
    outf(o, "= Pour la copie\nE(X) = ");
    for (int i = 0; i < n && i < 8; i++) outf(o, "%s × %s%s", CPP(x[i]), CP(p[i]), i + 1 < n && i < 7 ? " + " : "");
    outf(o, n > 8 ? " + ... = %s.\n" : " = %s.\n", CP(e));
    if (fabs(e) < 1e-12) outf(o, "E(X) = 0 : si X représente le gain du joueur, le jeu est équitable.\n");
    else outf(o, "E(X) %s 0 : si X représente le gain du joueur, le jeu lui est %s.\n", e > 0 ? ">" : "<", e > 0 ? "favorable" : "défavorable");
    outf(o, "V(X) = E(X²) - E(X)² = %s - %s² = %s, et σ(X) = √V(X) ≈ %s.\n", CP(e2), CPP(e), CP(vv < 0 ? 0 : vv), VIRG(M(sqrt(vv < 0 ? 0 : vv))));
  }
  outf(o, "= Espérance\n! E(X) = somme des xi × pi\n  = ");
  for (int i = 0; i < n; i++) outf(o, "%s×%s%s", N(x[i]), N(p[i]), i + 1 < n ? " + " : "");
  outf(o, "\n! E(X) = %s\n", N(e));
  outf(o, "En clair : en moyenne, sur un très grand nombre d'essais, X vaut %s.\n", N(e));
  if (fabs(e) < 1e-12) outf(o, "E(X) = 0 : si X est un gain, le jeu est équitable.\n");
  else outf(o, e > 0 ? "E(X) > 0 : jeu favorable au joueur (si X est son gain).\n" : "E(X) < 0 : jeu défavorable au joueur (si X est son gain).\n");
  double var = e2 - e * e;
  if (var < 0) var = 0;
  outf(o, "= Variance et écart-type\nV(X) = E(X²) - E(X)² = %s - %s² = %s\nσ(X) = √V(X) ≈ %s\n", N(e2), N(e), N(var), M(sqrt(var)));
  outf(o, "En clair : σ mesure de combien X s'écarte en général de sa moyenne.\n");
}

/* Droite ax + by + c = 0 : vecteurs, pente, points. */
static void run_droite_cart(const double *v, const char *const *s, Out *o) {
  (void)s;
  double a = v[0], b = v[1], c = isfinite(v[2]) ? v[2] : 0;
  NEED(isfinite(a) && isfinite(b) && (a != 0 || b != 0), "a et b ne peuvent pas être nuls tous les deux.");
  outf(o, "= La droite\n%s = 0\n", lin3(a, b, c, "x", "y", ""));
  outf(o, "= Vecteurs\nVecteur directeur : u(-b ; a) = (%s ; %s)\nVecteur normal : n(a ; b) = (%s ; %s)\n", N(-b), N(a), N(a), N(b));
  if (b != 0) {
    outf(o, "= Équation réduite\ny = %s\n", lin3(-a / b, -c / b, 0, "x", "", NULL));
    outf(o, "Coefficient directeur m = -a/b = %s ; ordonnée à l'origine p = -c/b = %s\n", N(-a / b), N(-c / b));
    outf(o, "= Deux points\n(0 ; %s) et (1 ; %s)\n", N(-c / b), N((-c - a) / b));
  } else outf(o, "b = 0 : droite verticale x = %s.\n", N(-c / a));
  outf(o, "En clair : le vecteur normal est perpendiculaire à la droite, le directeur va dans son sens.\n");
  COPIE_BEGIN
  outf(W, "La droite d'équation %s = 0 a pour vecteur directeur u(-b ; a) = u(%s ; %s) et pour vecteur normal n(a ; b) = n(%s ; %s).\n",
       VS(lin3(a, b, c, "x", "y", "")), CP(-b), CP(a), CP(a), CP(b));
  if (b != 0) outf(W, "b ≠ 0, donc on isole y : %s = %s, d'où y = %s.\nSon coefficient directeur est m = -a / b = %s.\n",
                   VS(lin3(b, 0, 0, "y", "", NULL)), VS(lin3(-a, -c, 0, "x", "", NULL)), VS(lin3(-a / b, -c / b, 0, "x", "", NULL)), CP(-a / b));
  else outf(W, "b = 0, donc la droite est parallèle à l'axe des ordonnées : x = %s.\n", CP(-c / a));
  COPIE_END
  if (b != 0) answers(o, "! y = %s\nDirecteur u(%s ; %s) ; normal n(%s ; %s) ; pente %s\n", lin3(-a / b, -c / b, 0, "x", "", NULL), N(-b), N(a), N(a), N(b), N(-a / b));
  else answers(o, "! Droite verticale x = %s\nDirecteur u(%s ; %s) ; normal n(%s ; %s)\n", N(-c / a), N(-b), N(a), N(a), N(b));
}

/* Python : une liste de nombres, et le code pour la parcourir (somme, moyenne, maximum). */
static void run_liste(const double *v, const char *const *s, Out *o) {
  (void)v;
  double x[16];
  int n = parse_list(s[0], x, 16);
  NEED(n > 0, "Écris des nombres séparés par des espaces. Ex : 12 7 15 9");
  outf(o, "= La liste en Python\nL = [");
  for (int i = 0; i < n; i++) outf(o, "%s%s", N(x[i]), i + 1 < n ? ", " : "]\n");
  outf(o, "len(L) = %d ; L[0] = %s ; L[%d] = %s (on compte à partir de 0)\n", n, N(x[0]), n - 1, N(x[n - 1]));
  outf(o, "= Somme avec une boucle\ns = 0\nfor x in L:\n    s = s + x\n");
  double sum = 0, mx = x[0];
  for (int i = 0; i < n && i < 6; i++) { sum += x[i]; outf(o, "- tour %d : x = %s, s = %s\n", i + 1, N(x[i]), N(sum)); }
  for (int i = 6; i < n; i++) sum += x[i];
  if (n > 6) outf(o, "- ... (%d tours en tout)\n", n);
  outf(o, "! s = %s ; moyenne = s / len(L) = %s\n", N(sum), N(sum / n));
  outf(o, "= Maximum\nm = L[0]\nfor x in L:\n    if x > m:\n        m = x\n");
  for (int i = 1; i < n; i++) if (x[i] > mx) mx = x[i];
  outf(o, "! m = %s\n", N(mx));
  outf(o, "= Liste en compréhension\n[x * 2 for x in L] = [");
  for (int i = 0; i < n; i++) outf(o, "%s%s", N(2 * x[i]), i + 1 < n ? ", " : "]\n");
  outf(o, "En clair : Python refait la même chose pour chaque élément de la liste.\n");
  COPIE_BEGIN
  outf(W, "La boucle for parcourt les %d éléments de L ; à chaque tour, s augmente de l'élément lu.\n", n);
  outf(W, "À la fin, s contient la somme : s = %s. La moyenne vaut s / len(L) = %s / %d = %s.\n", CP(sum), CP(sum), n, CP(sum / n));
  outf(W, "Le maximum, obtenu en gardant le plus grand élément rencontré, vaut %s.\n", CP(mx));
  COPIE_END
  answers(o, "! Somme = %s ; moyenne = %s ; maximum = %s\nlen(L) = %d éléments, numérotés de 0 à %d.\n", N(sum), N(sum / n), N(mx), n, n - 1);
}

const Solver solvers[] = {
  /* id, titre, phrase d'intro (une ligne), champs, valeurs d'exemple, aide du champ (une ligne), calcul */
  {"trigo1", "Angle : cos, sin, tan", "cos, sin, tan, angles associés, équation.", 2, {"angle a", "fonction"}, {"π/3", "1"},
   {"En radians : touche π (ex : π/3, 3π/4)", "1 = cos ; 2 = sin ; 3 = tan"}, run_trigo1},
  {"angles", "Angles associés", "Simplifie en cos(x) et sin(x).", 1, {"A(x)"}, {"cos(π-x)+sin(π+x)-cos(-x)"},
   {"Ex : cos(π-x) + sin(π/2-x) - 2sin(-x)"}, run_angles_assoc},
  {"trigquad", "a cos²x + b cos x + c = 0", "On pose X = cos x (ou sin x).", 5, {"a", "b", "c", "fonction", "intervalle"},
   {"2", "9", "4", "1", ""}, {"Le nombre devant cos²(x)", "Le nombre devant cos(x) ; √ accepté", "Le nombre seul", "1 = cos ; 2 = sin",
    "Vide : R ; ou [0 ; 2π]..."}, run_trigquad},
  {"trigsigne", "Signe en cos x ou sin x", "a cos²x + b cos x + c : tableau de signes.", 5, {"a", "b", "c", "fonction", "intervalle"},
   {"-4", "2√(3)-2", "√(3)", "1", "[0 ; 2π]"}, {"Devant cos²(x) ; 0 pour b cos(x) + c", "Devant cos(x) ; √ accepté", "Le nombre seul", "1 = cos ; 2 = sin",
    "Vide : [0 ; 2π] ; ou ]-π ; π]..."}, run_trigsigne},
  {"cossin", "cos x = … et sin x = …", "Les deux connus : un seul point du cercle.", 3, {"cos(x)", "sin(x)", "intervalle"},
   {"1/2", "-√(3)/2", "]-π ; π]"}, {"Ex : 1/2, -√(2)/2 (touche √)", "Ex : -√(3)/2, 0, -1", "Vide : ]-π ; π] ; ou [0 ; 2π]..."}, run_cossin},
  {"anglen", "cos et sin d'un angle en n", "2nπ, (2n+1)π, nπ/2... avec n entier.", 1, {"angle"}, {"-π/2+(2n+1)π"},
   {"Ex : (2n+1)π, nπ/2, π/3 + nπ"}, run_anglen},
  {"trigeq", "Équation, inéquation trigo", "sin(2x) = k, cos(x)^2 < k, 2tan(x)+1 ≥ k...", 4, {"f(x)", "signe", "k", "intervalle"}, {"sin(2x)", "1", "1/2", "3"},
   {"Ex : sin(2x), cos(x - π/4), sin(x)^2", "1 =  2 <  3 ≤  4 >  5 ≥", "Ex : 1/2, √(3)/2, -√(2)/2 (touche √)", "1 = R ; 2 = ]-π;π] ; 3 = [0;2π[ ; ou [π;5π]"}, run_trigeq},
  {"trigpyth", "cos² + sin² = 1", "On connaît cos a ou sin a : trouve l'autre.", 3, {"je connais", "valeur", "a est dans"}, {"1", "-3/5", "2"},
   {"1 = cos a ; 2 = sin a", "Ex : 3/5, -√(2)/2 (touche √)", "1=[0;π/2] 2=[π/2;π] 3=[-π/2;0] 4=[-π;-π/2]"}, run_trigpyth},
  {"trigconv", "Radians, mesure principale", "Degrés et radians, mesure dans ]-π ; π].", 2, {"angle", "unité"}, {"37π/6", "1"},
   {"Ex : 37π/6, -5π/4, 150 (touche π)", "1 = radians ; 2 = degrés"}, run_trigconv},
  {"trigfn", "Fonction a·cos(bx + c) + d", "Période, extremums, dérivée, parité, zéros.", 5, {"fonction", "a", "b", "c", "d"}, {"1", "3", "2", "0", "1"},
   {"1 = cos ; 2 = sin", "Le coefficient devant cos/sin", "Le coefficient de x", "Le décalage (ex : π/3), 0 sinon", "La constante ajoutée, 0 sinon"}, run_trigfn},
  {"relative", "Position de deux courbes", "Où Cf est au-dessus ou en dessous de Cg ?", 2, {"f(x)", "g(x)"}, {"x^2", "2x"},
   {"La 1re fonction (x : touche x,n,t)", "La 2e fonction"}, run_relative},
  {"algo_suite", "Seuil : Python et tableur", "Boucle while, termes et premier rang.", 6, {"u0", "a", "b", "seuil", "signe", "année u0"},
   {"42", "0.95", "6", "100", ">", ""},
   {"Le premier terme u(0)", "Le nombre qui multiplie u(n)", "Le nombre ajouté à chaque étape", "La valeur à dépasser", ">, >=, <, <= ou =",
    "Facultatif : l'année de u(0) (ex. 2026)"}, run_algo_suite},
  {"enonce", "Énoncé → suite", "Retirer t %, puis ajouter b : la suite.", 5, {"u0", "évol. %", "ajout", "rang n", "année u0"},
   {"42", "-5", "6", "4", ""},
   {"La valeur de départ u(0)", "-5 : baisse de 5 % ; 3 : hausse de 3 %", "Ce qu'on ajoute (négatif : ce qu'on enlève)",
    "Facultatif : un terme à calculer", "Facultatif : l'année de u(0) (ex. 2026)"}, run_enonce},
  {"python_for", "Python : suite avec for", "Écrit le code et montre chaque tour.", 4, {"u0", "a", "b", "n"}, {"7", "3", "-5", "3"},
   {"Le premier terme u(0)", "Le nombre qui multiplie u(n)", "Le nombre ajouté", "Jusqu'à quel rang ? (0 à 500)"}, run_python_for_suite},
  {"suitevar", "Sens de variation (suite)", "u(n) donnée : la rédaction pour la copie.", 2, {"u(n)", "1er rang"}, {"n^2-4n+1", "0"},
   {"Ex : n^2-4n+1, 3*2^n, n/(n+1)", "Premier rang (0 en général)"}, run_suitevar},
  {"suite", "Suites : solveur unique", "u(n+1) = a u(n) + c2 n² + c1 n + d", 6, {"u0", "a", "c2", "c1", "d", "n"}, {"42", "0.95", "0", "0", "6", "4"},
   {"Le premier terme u(0)", "Le nombre qui multiplie u(n)", "Devant n² (0 si rien)", "Devant n (0 si rien)", "Le nombre ajouté", "Rang à calculer (0 à 500)"}, run_suite},
  {"deriv", "Dérivée pas à pas", "Dérivée, règles et sens de variation.", 3, {"f(x)", "de", "à"}, {"x^2*e^x", "", ""},
   {"x : touche x,n,t ; e^x ln √ : leurs touches", "Début de l'intervalle (vide : -10)", "Fin de l'intervalle (vide : 10)"}, run_deriv},
  {"equa", "Équation pas à pas", "Résout gauche = droite (inconnue x).", 2, {"gauche", "droite"}, {"x^2+2x", "3"},
   {"x : touche x,n,t ; puissance : touche ^", "Vide = 0"}, run_equa},
  {"dev", "Développer, réduire", "Enlève les parenthèses et regroupe.", 1, {"A"}, {"(x+1)^2-3(x-2)"},
   {"x : touche x,n,t ; ^ : puissance"}, run_dev},
  {"trinome", "Second degré ax²+bx+c", "Δ, racines, signe, variations, inéquations.", 3, {"a", "b", "c"}, {"1", "-5", "6"},
   {"Le nombre devant x² (0 permis)", "Le nombre devant x", "Le nombre tout seul"}, run_secdeg},
  {"sys2", "Système de 2 équations", "ax + by = c   et   dx + ey = f", 6, {"a", "b", "c", "d", "e", "f"}, {"2", "1", "5", "1", "-1", "1"},
   {"1re équation : devant x", "1re équation : devant y", "1re équation : après le =",
    "2e équation : devant x", "2e équation : devant y", "2e équation : après le ="}, run_sys2},
  {"droite", "Droite par 2 points", "Équation de (AB), milieu et distance AB.", 4, {"xA", "yA", "xB", "yB"}, {"1", "2", "3", "6"},
   {"Abscisse de A (le x)", "Ordonnée de A (le y)", "Abscisse de B", "Ordonnée de B"}, run_droite},
  {"binom", "Loi binomiale", "X compte les succès sur n essais.", 3, {"n", "p", "k"}, {"10", "1/6", "2"},
   {"Nombre d'essais", "Chance d'un succès (ex : 1/6)", "Nombre de succès voulu"}, run_binom},
  {"pgcd", "PGCD et PPCM", "Avec les étapes d'Euclide.", 2, {"a", "b"}, {"252", "198"},
   {"Premier nombre entier", "Deuxième nombre entier"}, run_pgcd},
  {"vect", "Vecteurs dans l'espace", "Produit scalaire, longueurs, angle.", 6, {"ux", "uy", "uz", "vx", "vy", "vz"}, {"1", "2", "2", "2", "-1", "0"},
   {"x du vecteur u", "y du vecteur u", "z du vecteur u", "x du vecteur v", "y du vecteur v", "z du vecteur v"}, run_vect},
  {"frac", "Fractions exactes", "Simplifie, ou calcule avec + - × ÷.", 3, {"nombre 1", "opération", "nombre 2"}, {"3/4", "+", "5/6"},
   {"Ex : 3/4, 0.75 ou -2", "+ - × ÷ (vide = simplifier)", "Ex : 5/6"}, run_frac},
  {"bases", "Décimal → binaire/hexa", "Convertit un nombre entier.", 1, {"n"}, {"-42"},
   {"Un entier, négatif permis"}, run_bases},
  {"todec", "Binaire/hexa → décimal", "Lettres A à F : touche alpha.", 2, {"nombre", "base"}, {"1011", "2"},
   {"Ex : 1011 ou FF", "2 = binaire, 16 = hexadécimal"}, run_todec},
  {"comp2", "Complément à 2", "Remplis le décimal OU le binaire.", 3, {"décimal", "binaire", "n bits"}, {"-42", "", "8"},
   {"Un entier (ex : -42)", "Ex : 11010110 (sinon vide)", "Nombre de bits (8, 16...)"}, run_comp2},
  {"ip", "Adresse IP et masque", "Réseau, diffusion et nombre de machines.", 3, {"adresse IP", "masque", "autre IP"}, {"192.168.1.37", "/24", ""},
   {"Ex : 192.168.1.37", "/24, 24 ou 255.255.255.0", "Facultatif : est-elle sur le même réseau ?"}, run_ip},
  {"evol", "Taux d'évolution", "Hausse/baisse en %, coefficient, indice.", 3, {"départ", "arrivée", "périodes"}, {"200", "250", "5"},
   {"Valeur au début", "Valeur à la fin", "Nombre d'années (taux moyen)"}, run_evol},
  {"elast", "Élasticité-prix", "Les achats réagissent-ils au prix ?", 2, {"prix %", "quantité %"}, {"10", "-15"},
   {"Variation du prix en % (ex : 10)", "Variation des achats en % (ex : -15)"}, run_elast},
  {"prod", "Coûts, recette, profit", "À partir d'un tableau : Cm, Rm, profit.", 4, {"q", "CT", "prix", "CI/unité"},
   {"0 1 2 3 4 5 6", "40 70 90 115 150 200 270", "50", ""},
   {"Quantités produites", "Coûts totaux (un par quantité)", "Prix de vente d'une unité", "Facultatif : consommations interm."}, run_prod},
  {"cmarg", "Coût marginal", "Coût total, moyen et marginal de q unités.", 3, {"C(q)", "q", "prix"}, {"q^2+10q+400", "20", ""},
   {"Coût total. q : alpha puis q (ou x,n,t)", "Nombre d'unités fabriquées", "Facultatif : prix de vente d'une unité"}, run_cmarg},
  {"benef", "Bénéfice maximal", "B = R - C : quand gagne-t-on le plus ?", 4, {"C(q)", "R(q)", "q min", "q max"}, {"q^2+10q+400", "60q", "0", "50"},
   {"Coût total. q : alpha puis q", "Recette : un prix (ex : 60) ou 60q", "Plus petite quantité (souvent 0)", "Plus grande quantité possible"}, run_benef},
  {"equil", "Équilibre de marché", "Le prix où offre = demande.", 5, {"a", "b", "c", "d", "prix testé"}, {"100", "2", "10", "1", ""},
   {"Demande Qd = a - b×P : a", "Demande Qd = a - b×P : b", "Offre Qo = c + d×P : c", "Offre Qo = c + d×P : d", "Facultatif : un prix à tester"}, run_equil},
  {"regle3", "Proportionnalité", "Règle de trois : a donne b, c donne ?", 3, {"a", "b", "c"}, {"4", "6", "10"},
   {"Ex : 4 cahiers...", "...coûtent 6 euros", "Combien pour 10 cahiers ?"}, run_regle3},
  {"pourc", "Pourcentages simples", "Remplis 2 cases sur 3.", 3, {"total", "%", "partie"}, {"80", "25", ""},
   {"Le tout (100 %)", "Le pourcentage (25 pour 25 %)", "Le morceau (laisser vide si inconnu)"}, run_pourc},
  {"pythag", "Pythagore", "Côté manquant, ou triangle rectangle ?", 3, {"a", "b", "c (grand)"}, {"3", "4", ""},
   {"Un côté de l'angle droit", "L'autre côté de l'angle droit", "Hypoténuse (vide si inconnue)"}, run_pythag},
  {"stats", "Moyenne, médiane", "Moyenne, médiane, quartiles, écart-type.", 2, {"valeurs", "effectifs"}, {"12 15 9 10 14", ""},
   {"Séparer par espace (touche virgule ok)", "Facultatif : combien de fois chacune"}, run_stats},
  {"suite_auto", "Suite : je trouve le type", "Donne 3 termes ou plus : je trouve la règle.", 5, {"termes", "1er rang", "rang n", "seuil", "signe"}, {"5 8 11 14", "0", "10", "", ">"},
   {"3 termes ou plus ; ou u2=50 u6=51", "Rang du 1er terme : 0 ou 1", "Facultatif : terme à calculer", "Facultatif : seuil à dépasser", ">, >=, <, <= ou ="}, run_suite_auto},
  {"etude", "Étude de fonction", "Dérivée, variations, maximum, minimum.", 3, {"f(x)", "de", "à"}, {"x^3-3x+1", "-3", "3"},
   {"x : touche x,n,t", "Borne de gauche (vide : -10)", "Borne de droite (vide : 10)"}, run_etude},
  {"tangente", "Tangente en un point", "y = f'(a)(x - a) + f(a), ou de pente m", 3, {"f(x)", "a", "ou pente m"}, {"x^2+1", "2", ""},
   {"x : touche x,n,t", "Abscisse du point (vide si pente m)", "Parallèle à y = mx + p ; 0 : horizontale"}, run_tangente},
  {"scal", "Produit scalaire", "u·v ou AB·AC : longueurs, angle.", 6, {"x de u ou xA", "y de u ou yA", "x de v ou xB", "y de v ou yB", "xC", "yC"}, {"3", "4", "-4", "3", "", ""},
   {"Vecteur u (ou le point A si C est rempli)", "Vecteur u (ou le point A)", "Vecteur v (ou le point B)", "Vecteur v (ou le point B)",
    "Facultatif : avec C, calcule AB·AC", "Facultatif : ordonnée de C"}, run_scal},
  {"cercle", "Équation de cercle", "Centre et rayon <-> équation.", 6, {"xΩ", "yΩ", "R", "a", "b", "c"}, {"2", "-1", "3", "", "", ""},
   {"Centre : abscisse (ou vide)", "Centre : ordonnée", "Rayon", "Ou bien : x² + y² + ax + by + c = 0, a", "b", "c"}, run_cercle},
  {"alkashi", "Al-Kashi", "Côté ou angles d'un triangle quelconque.", 4, {"a", "b", "c", "Â (°)"}, {"", "5", "7", "60"},
   {"Côté en face de Â (vide si inconnu)", "Côté b", "Côté c", "Angle Â en degrés (vide si inconnu)"}, run_alkashi},
  {"probacond", "Arbre de probabilités", "Probabilités totales, Bayes, indépendance.", 4, {"P(A)", "P_A(B)", "P_Ā(B)", "P(B)"}, {"0.01", "0.95", "0.02", ""},
   {"Probabilité de A (ex : 0.3 ou 3/10)", "Probabilité de B quand A est arrivé", "B si A n'est pas arrivé (vide : inconnue)",
    "Facultatif : P(B), trouve la branche vide"}, run_probacond},
  {"va", "Variable aléatoire", "Espérance, variance, écart-type.", 2, {"valeurs", "probas"}, {"-2 0 5", "0.5 0.3 0.2"},
   {"Valeurs de X, séparées par des espaces", "Leurs probabilités, dans le même ordre"}, run_va},
  {"droite_cart", "Droite ax + by + c = 0", "Vecteurs directeur et normal, pente.", 3, {"a", "b", "c"}, {"2", "-1", "3"},
   {"Le nombre devant x", "Le nombre devant y", "Le nombre seul (0 si vide)"}, run_droite_cart},
  {"liste", "Python : listes", "Somme, moyenne, maximum avec une boucle.", 1, {"liste"}, {"12 7 15 9"},
   {"Des nombres séparés par des espaces"}, run_liste},
  {"reel", "Volume, pouvoir d'achat", "Enlève la hausse des prix d'un montant.", 3, {"valeur", "CM prix", "indice"}, {"2000", "", "110"},
   {"Production ou revenu, en euros", "Ex : 1.05 (ou laisse vide)", "Ex : 105 (ou laisse vide)"}, run_reel},
  {"pib", "PIB par la demande", "PIB = C + FBCF + stocks + X - M", 5, {"C", "FBCF", "stocks", "X", "M"}, {"1200", "500", "10", "700", "750"},
   {"Consommation finale des ménages", "Investissement (FBCF)", "Variation des stocks (0 si vide)", "Exportations", "Importations"}, run_pib},
  {"salaire", "Salaire et coût du travail", "Du brut au net, et le coût employeur.", 3, {"brut", "cot. sal.", "cot. patr."}, {"2000", "440", "900"},
   {"Salaire brut, en euros", "Cotisations salariales, en euros", "Facultatif : cotisations patronales"}, run_salaire},
  {"chomage", "Taux de chômage", "Chômeurs / population active.", 3, {"chômeurs", "en emploi", "actifs"}, {"2.3", "28", ""},
   {"Nombre de chômeurs (ex : en millions)", "Actifs qui ont un emploi", "Ou : population active totale"}, run_chomage},
  {"points", "Points ou pourcentage ?", "Deux taux : écart en points et en %.", 2, {"taux 1 %", "taux 2 %"}, {"8", "10"},
   {"Le taux de départ, en % (ex : 8)", "Le taux d'arrivée, en % (ex : 10)"}, run_points},
  {"part", "Part, proportion", "Quelle part de l'ensemble, en % ?", 2, {"partie", "ensemble"}, {"300", "1200"},
   {"La partie (ex : nombre de cadres)", "L'ensemble (même unité)"}, run_part},
  {"interdec", "Inégalités : D9/D1", "Rapport interdécile et sa phrase.", 3, {"D1", "médiane", "D9"}, {"12000", "23000", "40000"},
   {"1er décile : plafond des 10 % du bas", "Médiane (facultatif)", "9e décile : plancher des 10 % du haut"}, run_interdec},
  {"mobil", "Table de mobilité : lire", "Phrase de lecture d'une case.", 5, {"valeur %", "table", "origine", "position", "année"}, {"50", "1", "3", "3", "2015"},
   {"Le chiffre de la case, en %", "1 = destinée, 2 = recrutement", "PCS du père : 1 à 6 (3 cadres, 6 ouvr.)", "PCS de l'enfant : 1 à 6", "Année de l'enquête (facultatif)"}, run_mobil},
  {"odds", "Odds ratio (fluidité)", "Comparer les chances de deux groupes.", 4, {"A → A", "A → B", "B → A", "B → B"}, {"50", "10", "10", "45"},
   {"% des fils de A devenus A (ex : cadres)", "% des fils de A devenus B (ex : ouvriers)", "% des fils de B devenus A", "% des fils de B devenus B"}, run_odds},
};
const int solver_count = sizeof solvers / sizeof solvers[0];

const Solver *solver_find(const char *id) {
  for (int i = 0; i < solver_count; i++)
    if (strcmp(solvers[i].id, id) == 0) return &solvers[i];
  return NULL;
}

/* ---------- Le graphique de la réponse ----------
   Après un calcul réussi, un dessin quand il aide à comprendre : la parabole, la courbe (et sa tangente, ou l'autre
   courbe), les termes d'une suite, le cercle trigonométrique avec ses points, le cercle d'une équation de cercle.
   Il est fait à partir des valeurs tapées (pas du texte de la réponse) et rangé dans trig_graph ; la ligne « @@G » de
   la sortie marque sa place. */
static void gr_begin(int kind, double lo, double hi) {
  memset(&trig_graph, 0, sizeof trig_graph);
  trig_graph.on = 1, trig_graph.kind = kind, trig_graph.lo = lo, trig_graph.hi = hi;
}
static double gr_x(int k) { return trig_graph.lo + (trig_graph.hi - trig_graph.lo) * k / (GR_N - 1); }
static int gr_expr(int c, const char *e) { /* échantillonne f(x) (texte) dans la courbe c */
  cas_reset();
  int i = cas_parse(e);
  if (i < 0) return 0;
  int ok = 0;
  for (int k = 0; k < GR_N; k++) { double y = ev(i, gr_x(k)); trig_graph.u.c.y[c][k] = (float)y; ok += isfinite(y); }
  if (trig_graph.u.c.nc <= c) trig_graph.u.c.nc = c + 1;
  return ok > GR_N / 3;
}
static double gr_eval(const char *e, double x) { cas_reset(); int i = cas_parse(e); return i < 0 ? NAN : ev(i, x); }
static void gr_mark(double x, double y) {
  TrigGraph *g = &trig_graph;
  if (g->u.c.nm < 8 && isfinite(x) && isfinite(y)) g->u.c.mx[g->u.c.nm] = (float)x, g->u.c.my[g->u.c.nm++] = (float)y;
}
static double gr_nice(double span, int maxn) { /* un pas 1, 2 ou 5 × 10^k : au plus maxn graduations */
  double p = pow(10, floor(log10(span / maxn)));
  static const double m[] = {1, 2, 5, 10};
  for (int i = 0; i < 4; i++) if (span / (m[i] * p) <= maxn) return m[i] * p;
  return 10 * p;
}
static void gr_fit(int pi_x) { /* la hauteur : les valeurs de la courbe (sans les envolées), les points, et 0 */
  TrigGraph *g = &trig_graph;
  float v[2 * GR_N + 72];
  int n = 0;
  if (g->kind == GR_COURBES) {
    for (int c = 0; c < g->u.c.nc; c++) for (int k = 0; k < GR_N; k++) if (isfinite(g->u.c.y[c][k])) v[n++] = g->u.c.y[c][k];
  } else for (int k = 0; k < g->u.s.n; k++) v[n++] = g->u.s.u[k];
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && v[j] < v[j - 1]; j--) { float t = v[j]; v[j] = v[j - 1]; v[j - 1] = t; }
  double lo = n ? v[n / 20] : -1, hi = n ? v[n - 1 - n / 20] : 1;
  if (g->kind == GR_COURBES) for (int i = 0; i < g->u.c.nm; i++) lo = fmin(lo, g->u.c.my[i]), hi = fmax(hi, g->u.c.my[i]);
  if (g->kind == GR_SUITE && g->u.s.hasL) lo = fmin(lo, g->u.s.L), hi = fmax(hi, g->u.s.L);
  lo = fmin(lo, 0), hi = fmax(hi, 0);
  if (hi - lo < 1e-9) lo -= 1, hi += 1;
  double pad = (hi - lo) * 0.08;
  g->ylo = lo - pad, g->yhi = hi + pad;
  g->ystep = gr_nice(g->yhi - g->ylo, 5);
  if (pi_x) {
    static const double xst[] = {1.0 / 12, 1.0 / 6, 1.0 / 4, 1.0 / 3, 1.0 / 2, 1, 2, 4, 8};
    g->xstep = 8 * PI;
    for (int i = 0; i < 9; i++) if ((g->hi - g->lo) / (xst[i] * PI) <= 8) { g->xstep = xst[i] * PI; break; }
  } else g->xstep = gr_nice(g->hi - g->lo, 8);
}
static void gr_out(Out *o, const char *legend) { outf(o, "= Le graphique\n@@G\n%s\n", legend); }
static void gr_angle(double a) { /* un point du cercle trigonométrique, repéré par son angle */
  TrigGraph *g = &trig_graph;
  for (int i = 0; i < g->u.k.np; i++) if (fabs(remainder(g->u.k.ang[i] - a, 2 * PI)) < 1e-6) return;
  if (g->u.k.np < 12) g->u.k.px[g->u.k.np] = (float)cos(a), g->u.k.py[g->u.k.np] = (float)sin(a), g->u.k.ang[g->u.k.np++] = a;
}
static void gr_trig_circle(void) { gr_begin(GR_CERCLE, -1, 1); trig_graph.u.k.trig = 1, trig_graph.u.k.R = 1; }

void solver_graph(const char *id, const double *v, const char *const *s, Out *o) {
  if (trig_graph.on || !o->len || (o->buf[0] == '!' && !strchr(o->buf, '='))) return; /* (déjà fait, ou saisie à corriger) */
  char leg[160];
  if (!strcmp(id, "trinome")) {
    double a = cval(s[0]), b = cval(s[1]), c = cval(s[2]);
    if (!isfinite(a) || !isfinite(b) || !isfinite(c) || a == 0) return;
    double al = -b / (2 * a), be = a * al * al + b * al + c, D = b * b - 4 * a * c, w = 3;
    if (D > 0) w = fmax(w, 1.4 * sqrt(D) / (2 * fabs(a)) + 1);
    gr_begin(GR_COURBES, al - w, al + w);
    for (int k = 0; k < GR_N; k++) { double x = gr_x(k); trig_graph.u.c.y[0][k] = (float)(a * x * x + b * x + c); }
    trig_graph.u.c.nc = 1;
    gr_mark(al, be);
    if (D > 1e-12) gr_mark((-b - sqrt(D)) / (2 * a), 0), gr_mark((-b + sqrt(D)) / (2 * a), 0);
    else if (fabs(D) <= 1e-12) gr_mark(al, 0);
    gr_fit(0);
    fmt(leg, sizeof leg, "La parabole. Les points : le sommet S(%s ; %s)%s.", G(al), G(be), D >= -1e-12 ? " et les racines" : " (pas de racine : elle ne coupe pas l'axe)");
    gr_out(o, leg);
  } else if (!strcmp(id, "tangente") || !strcmp(id, "deriv") || !strcmp(id, "etude")) {
    double lo = -5, hi = 5, a = 0;
    int tg = !strcmp(id, "tangente");
    if (tg) { a = cval(s[1]); if (!isfinite(a)) return; lo = a - 4, hi = a + 4; }
    else {
      double l = s[1][0] ? cval(s[1]) : (!strcmp(id, "etude") ? -10 : -5), h = s[2][0] ? cval(s[2]) : (!strcmp(id, "etude") ? 10 : 5);
      if (isfinite(l) && isfinite(h) && l < h) lo = l, hi = h;
    }
    gr_begin(GR_COURBES, lo, hi);
    if (!gr_expr(0, s[0])) { trig_graph.on = 0; return; }
    double fa = gr_eval(s[0], a), d = (gr_eval(s[0], a + 1e-5) - gr_eval(s[0], a - 1e-5)) / 2e-5;
    if (tg) {
      if (!isfinite(fa) || !isfinite(d)) { trig_graph.on = 0; return; }
      for (int k = 0; k < GR_N; k++) trig_graph.u.c.y[1][k] = (float)(d * (gr_x(k) - a) + fa);
      trig_graph.u.c.nc = 2;
      gr_mark(a, fa);
      fmt(leg, sizeof leg, "En couleur la courbe de f, en vert sa tangente au point (%s ; %s).", G(a), G(fa));
    } else if (!strcmp(id, "deriv")) {
      cas_reset();
      int i = cas_parse(s[0]);
      for (int k = 0; k < GR_N && i >= 0; k++) { double x = gr_x(k); trig_graph.u.c.y[1][k] = (float)((ev(i, x + 1e-5) - ev(i, x - 1e-5)) / 2e-5); }
      trig_graph.u.c.nc = 2;
      fmt(leg, sizeof leg, "En couleur f, en vert sa dérivée f' : f monte là où f' est au-dessus de l'axe.");
    } else {
      const float *y = trig_graph.u.c.y[0];
      for (int k = 1; k + 1 < GR_N; k++) /* les extremums : là où la courbe change de sens */
        if (isfinite(y[k - 1]) && isfinite(y[k + 1]) && ((y[k] > y[k - 1] && y[k] >= y[k + 1]) || (y[k] < y[k - 1] && y[k] <= y[k + 1]))) gr_mark(gr_x(k), y[k]);
      fmt(leg, sizeof leg, "La courbe de f sur [%s ; %s] ; les points : ses maximums et minimums.", G(lo), G(hi));
    }
    gr_fit(0);
    gr_out(o, leg);
  } else if (!strcmp(id, "relative")) {
    double z[8];
    int nz = 0;
    double pf = gr_eval(s[0], -10) - gr_eval(s[1], -10);
    for (int k = 1; k <= 400 && nz < 8; k++) { /* les points d'intersection, entre -10 et 10 */
      double x = -10 + k * 0.05, q = gr_eval(s[0], x) - gr_eval(s[1], x);
      if (isfinite(q) && isfinite(pf) && ((q == 0) || (q > 0) != (pf > 0))) z[nz++] = x - (pf == q ? 0 : 0.05 * q / (q - pf));
      pf = q;
    }
    double lo = -5, hi = 5;
    if (nz) { lo = z[0] - 2, hi = z[nz - 1] + 2; if (hi - lo < 6) lo -= (6 - (hi - lo)) / 2, hi = lo + 6; }
    gr_begin(GR_COURBES, lo, hi);
    if (!gr_expr(0, s[0]) || !gr_expr(1, s[1])) { trig_graph.on = 0; return; }
    for (int i = 0; i < nz; i++) gr_mark(z[i], gr_eval(s[0], z[i]));
    gr_fit(0);
    gr_out(o, "En couleur Cf, en vert Cg ; les points : là où elles se coupent.");
  } else if (!strcmp(id, "trigsigne")) {
    double lo = 0, hi = 2 * PI, a = cval(s[0]), b = cval(s[1]), c = cval(s[2]);
    int lc, hc;
    if (iv_parse(s[4], &lo, &hi, &lc, &hc) != 1) lo = 0, hi = 2 * PI;
    gr_begin(GR_COURBES, lo, hi);
    for (int k = 0; k < GR_N; k++) { double X = v[3] == 2 ? sin(gr_x(k)) : cos(gr_x(k)); trig_graph.u.c.y[0][k] = (float)(a * X * X + b * X + c); }
    trig_graph.u.c.nc = 1;
    const float *y = trig_graph.u.c.y[0];
    for (int k = 1; k < GR_N; k++) if ((y[k - 1] > 0) != (y[k] > 0)) gr_mark(gr_x(k - 1) + (gr_x(k) - gr_x(k - 1)) * y[k - 1] / (y[k - 1] - y[k]), 0);
    trig_graph.f = 1; /* (graduations en π) */
    gr_fit(1);
    gr_out(o, "La courbe de E(x) : positif au-dessus de l'axe, négatif en dessous ; les points : les zéros.");
  } else if (!strcmp(id, "trigfn")) {
    double A = cval(s[1]), B = cval(s[2]), C = cval(s[3]), D = cval(s[4]);
    if (!isfinite(A) || !isfinite(B) || !isfinite(C) || !isfinite(D) || B == 0) return;
    double T = 2 * PI / fabs(B);
    gr_begin(GR_COURBES, -T, T);
    for (int k = 0; k < GR_N; k++) { double u = B * gr_x(k) + C; trig_graph.u.c.y[0][k] = (float)(A * (v[0] == 2 ? sin(u) : cos(u)) + D); }
    trig_graph.u.c.nc = 1, trig_graph.f = 1;
    gr_fit(1);
    gr_out(o, "La courbe, sur deux périodes.");
  } else if (!strcmp(id, "suite") || !strcmp(id, "algo_suite") || !strcmp(id, "suite_auto")) {
    TrigGraph *g = &trig_graph;
    gr_begin(GR_SUITE, 0, 1);
    if (!strcmp(id, "suite_auto")) {
      const char *p = s[0];
      if (strchr(p, '=')) { g->on = 0; return; } /* (deux termes éloignés : pas de points à dessiner) */
      char *e;
      g->u.s.n0 = isfinite(v[1]) ? (int)v[1] : 0;
      while (*p && g->u.s.n < 64) { double x = strtod(p, &e); if (e == p) { p++; continue; } g->u.s.u[g->u.s.n++] = (float)x; p = e; }
      if (g->u.s.n < 2) { g->on = 0; return; }
      fmt(leg, sizeof leg, "Les points (n ; u(n)) des termes donnés.");
    } else {
      int alg = !strcmp(id, "algo_suite");
      double u = v[0], a = v[1], c2 = alg ? 0 : v[2], c1 = alg ? 0 : v[3], d = alg ? v[2] : v[4];
      int N = alg ? 40 : (isfinite(v[5]) && v[5] > 15 ? (int)v[5] + 1 : 16);
      if (N > 64) N = 64;
      if (!isfinite(u) || !isfinite(a) || !isfinite(d)) { g->on = 0; return; }
      for (int k = 0; k < N && isfinite(u) && fabs(u) < 1e12; k++) {
        g->u.s.u[g->u.s.n++] = (float)u;
        if (alg && isfinite(v[3]) && g->u.s.n > 1 && ((u - v[3]) * (g->u.s.u[0] - v[3]) <= 0)) break; /* le seuil est franchi */
        u = a * u + c2 * k * k + c1 * k + d;
      }
      if (alg && isfinite(v[3])) g->u.s.hasL = 1, g->u.s.L = (float)v[3];
      else if (!alg && fabs(a) < 1 && c2 == 0 && c1 == 0) g->u.s.hasL = 1, g->u.s.L = (float)(d / (1 - a));
      fmt(leg, sizeof leg, g->u.s.hasL ? (alg ? "Les points (n ; u(n)) ; en vert le seuil." : "Les points (n ; u(n)) ; en vert la limite.") : "Les points (n ; u(n)).");
    }
    g->lo = g->u.s.n0 - 0.5, g->hi = g->u.s.n0 + g->u.s.n - 0.5;
    gr_fit(0);
    g->xstep = gr_nice(g->hi - g->lo, 8);
    if (g->xstep < 1) g->xstep = 1;
    gr_out(o, leg);
  } else if (!strcmp(id, "cercle")) {
    double cx = cval(s[0]), cy = cval(s[1]), R = cval(s[2]);
    if (!(isfinite(cx) && isfinite(cy) && isfinite(R))) {
      double a = cval(s[3]), b = cval(s[4]), c = cval(s[5]);
      if (!(isfinite(a) && isfinite(b) && isfinite(c))) return;
      cx = -a / 2, cy = -b / 2, R = sqrt(cx * cx + cy * cy - c);
    }
    if (!(isfinite(R) && R > 0)) return;
    gr_begin(GR_CERCLE, cx - R, cx + R);
    trig_graph.u.k.cx = (float)cx, trig_graph.u.k.cy = (float)cy, trig_graph.u.k.R = (float)R;
    fmt(leg, sizeof leg, "Le cercle de centre Ω(%s ; %s) et de rayon %s (repère orthonormé).", G(cx), G(cy), G(R));
    gr_out(o, leg);
  } else if (!strcmp(id, "trigo1") || !strcmp(id, "trigconv")) {
    double a = cval(s[0]);
    if (!isfinite(a)) return;
    if (!strcmp(id, "trigconv") && v[1] == 2) a = a * PI / 180;
    gr_trig_circle();
    double p = remainder(a, 2 * PI);
    if (p <= -PI + 1e-9) p += 2 * PI;
    gr_angle(p);
    fmt(leg, sizeof leg, "Le point du cercle trigonométrique repéré par %s : cos en abscisse, sin en ordonnée.", pi_frac(p));
    gr_out(o, leg);
  } else if (!strcmp(id, "cossin")) {
    double c = cval(s[0]), sn = cval(s[1]);
    if (!isfinite(c) || !isfinite(sn) || fabs(c * c + sn * sn - 1) > 1e-6) return;
    gr_trig_circle();
    trig_graph.u.k.line = 3, trig_graph.u.k.k = (float)c, trig_graph.A = sn;
    gr_angle(atan2(sn, c));
    gr_out(o, "En pointillés x = cos(x) et y = sin(x) : ils se croisent en un seul point du cercle.");
  } else if (!strcmp(id, "anglen")) {
    double a, bq;
    int P = anglen_parse(s[0], &a, &bq);
    if (P <= 0 || P > 12) return;
    gr_trig_circle();
    for (int r = 0; r < P; r++) { double t = remainder((a + bq * r) * PI, 2 * PI); if (t <= -PI + 1e-9) t += 2 * PI; gr_angle(t); }
    fmt(leg, sizeof leg, "Les %d point%s du cercle que prend l'angle quand n varie.", trig_graph.u.k.np, trig_graph.u.k.np > 1 ? "s" : "");
    gr_out(o, leg);
  } else if (!strcmp(id, "trigquad")) {
    double a = cval(s[0]), b = cval(s[1]), c = cval(s[2]), D = b * b - 4 * a * c;
    if (!isfinite(D) || a == 0 || D < 0) return;
    gr_trig_circle();
    int f = v[3] == 2 ? 2 : 1, nl = 0;
    for (int i = -1; i <= 1; i += 2) {
      double X = (-b + i * sqrt(D)) / (2 * a);
      if (X < -1 - 1e-9 || X > 1 + 1e-9) continue;
      X = fmax(-1, fmin(1, X));
      double al = f == 1 ? acos(X) : asin(X);
      gr_angle(al), gr_angle(f == 1 ? -al : PI - al);
      if (!nl++) trig_graph.u.k.line = f == 1 ? 1 : 2, trig_graph.u.k.k = (float)X;
      else trig_graph.u.k.line |= 4, trig_graph.A = X;
    }
    if (!trig_graph.u.k.np) { trig_graph.on = 0; return; }
    fmt(leg, sizeof leg, "Les solutions sur le cercle (à 2π près) ; en pointillés %s(x) = X.", f == 1 ? "cos" : "sin");
    gr_out(o, leg);
  }
}
