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
  return *end || !(fabs(a) < 1e15) ? NAN : a; /* (au-delà de 10^15, plus aucun calcul n'est exact) */
}

static ll gcdll(ll a, ll b) {
  if (a < 0) a = -a;
  if (b < 0) b = -b;
  while (b) { ll t = a % b; a = b; b = t; }
  return a;
}

static int is_int(double x) { return isfinite(x) && fabs(x) < 1e9 && x == floor(x); }

/* Petite rotation de tampons : permet plusieurs N(...) dans un même outf. */
static char *tmpbuf(void) {
#ifdef SCRATCH_ON
  char(*bufs)[64] = (char(*)[64])(void *)(rn_arena + SCR_NUM);
#else
  static char bufs[12][64];
#endif
  static int k;
  return bufs[k++ % 12];
}

static int to_frac(double x, ll *p, ll *q) {
  if (!isfinite(x) || fabs(x) > 1e12) return 0; /* (au-delà, x * d ne tient plus dans un entier 64 bits) */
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

static const char *FRP(ll p, ll q) { /* FR entre parenthèses si négatif : 3/4 + (-1/2) */
  const char *f = FR(p, q);
  if (f[0] != '-') return f;
  char *b = tmpbuf();
  fmt(b, 64, "(%s)", f);
  return b;
}
static const char *NPL(ll x) { char *b = tmpbuf(); fmt(b, 64, x < 0 ? "(%lld)" : "%lld", x); return b; }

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
             paren ? "(" : "", (!strcmp(num, "1") && *v[i]) ? "" : num, paren ? ")" : "", v[i], "");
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
static const char *PMV(double x) { /* « + 7 » ou « - 7 » : un terme ajouté, sans « + -7 » */
  char *b = tmpbuf();
  fmt(b, 64, "%s %s", x < 0 ? "-" : "+", CP(fabs(x)));
  return b;
}
#define MNV(x) PMV(-(x))
#define CPP(x) VIRG(NP(x))
static const char *VS(const char *t) { /* une expression entière, virgules décimales (tampon tournant) */
#ifdef SCRATCH_ON
  char(*b)[220] = (char(*)[220])(void *)(rn_arena + SCR_TXT);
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
static void copie_reorder_(Out *o);
/* Virgule décimale dans « Les réponses » (3228.53 -> 3228,53) ; une adresse 192.168.1.1 ou une version 1.2.3 reste telle quelle. */
void copie_reorder(Out *o) {
  copie_reorder_(o);
  /* Virgule décimale dans tout le texte (7.59 -> 7,59), sauf dans le code Python (« Exemple de code : » jusqu'à la
     rubrique suivante), où le point est obligatoire. Les adresses IP (plusieurs points) restent telles quelles. */
  char *b = o->buf, *end = b + strlen(b);
  int code = 0;
  for (char *x = b; x < end; x++) {
    if (x == b || x[-1] == '\n') {
      if (!strncmp(x, "= ", 2)) code = 0;
      else if (!strncmp(x, "Exemple de code :", 17)) code = 1;
    }
    if (code || *x != '.' || x == b || !isdigit((unsigned char)x[-1]) || !isdigit((unsigned char)x[1])) continue;
    char *l = x - 1, *r = x + 1;
    while (l > b && isdigit((unsigned char)l[-1])) l--;
    while (isdigit((unsigned char)*r)) r++;
    if ((l > b && l[-1] == '.') || (*r == '.' && isdigit((unsigned char)r[1]))) { x = r - 1; continue; }
    *x = ',';
  }
  /* « Ta réponse » (le verdict de la réponse de l'élève) passe tout en haut, avant « Les réponses » */
  static const char ta_[] = "\n= Ta réponse\n";
  char *ta = strncmp(b, ta_ + 1, sizeof ta_ - 2) ? strstr(b, ta_) : NULL;
  if (ta) {
    char *te = strstr(ta + 1, "\n= "), *hi = te ? te + 1 : end;
    if (te || hi[-1] == '\n') rot_front(b, ta + 1, hi);
  }
}
static void copie_reorder_(Out *o) {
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
    if (sides_ok) outf(o, strict ? "]-∞ ; %s[ ∪ ]%s ; +∞[\n" : "R\n", N(r), N(r));
    else if (strict) outf(o, "%s\n", empty);
    else outf(o, "{%s}\n", N(r));
    return;
  }
  double sd = sqrt(D), r1 = (-b-sd)/(2*a), r2 = (-b+sd)/(2*a);
  if (r1 > r2) { double t=r1; r1=r2; r2=t; }
  int outer_ok = positive ? a > 0 : a < 0;
  if (outer_ok) outf(o, strict ? "]-∞ ; %s[ ∪ ]%s ; +∞[\n" : "]-∞ ; %s] ∪ [%s ; +∞[\n", N(r1), N(r2));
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

/* ---------- Vérifier ma réponse ----------
   Champ facultatif « ta réponse » (le dernier champ) : rempli, il donne un verdict en tête des résultats
   (copie_reorder le place avant « Les réponses »). Juste ; ou faux, avec l'erreur probable quand un motif connu la
   reproduit exactement, et une piste qui ne donne pas la réponse ; ou « je ne peux pas vérifier cette forme ».
   Règle : ne jamais déclarer faux une réponse juste. Au moindre doute de lecture, on ne juge pas. */
static double cval(const char *s);
static int cas_parse(const char *s);
static void cas_reset(void);
static double ev(int i, double x);
#define CK_MAX 8
typedef struct { int n; signed char dec[CK_MAX]; double x[CK_MAX], per[CK_MAX]; } Ans; /* dec : décimales tapées, -1 : exacte ; per : x + k·per (0 : une valeur) */
static int ck_operand_end(char c) { return isdigit((unsigned char)c) || c == ')' || (unsigned char)c == 0x80; /* (fin de π) */ }
/* Longueur du séparateur de valeurs en p (« ; », « , », « ou », « et »), 0 sinon. Une espace aussi sépare deux valeurs
   (la touche virgule de la calculatrice tape une espace, comme dans les listes) : « 3 -1 », « 2 x=5 » ; mais pas
   « 5 - √13 », écrit avec des espaces autour du signe. */
static int ck_sep(const char *t, const char *p) {
  if (*p == ';' || *p == '{' || *p == '}' || *p == '|' || *p == ',') return 1;
  if (!strncmp(p, " ou ", 4) || !strncmp(p, " et ", 4)) return 4;
  if (*p == ' ' && p > t && ck_operand_end(p[-1])) {
    const char *q = p;
    while (*q == ' ') q++;
    unsigned char c = (unsigned char)*q;
    if (isdigit(c) || c == 'x' || c == 'k' || c == 'S' || c == '(' || c == 0xE2 || c == 0xCF || (c == '-' && q[1] && q[1] != ' ')) return (int)(q - p);
  }
  return 0;
}
/* La réponse de l'élève lue comme une liste de nombres : « x = 2 ou x = 3 », « S = {2 ; 3} », « (5 - √13)/2 », « 1,5 »,
   « ≈ 0,33 ». Renvoie le nombre de valeurs, 0 pour « aucune » (vide, {}, pas de solution), -1 si un morceau ne se lit pas. */
static int ans_read(const char *s, Ans *A, int fam) { /* fam : familles « π/3 + 2kπ » permises */
  char t[FIELD_LEN + 4];
  size_t L = strlen(s);
  A->n = 0;
  if (strstr(s, "aucun") || strstr(s, "vide") || strstr(s, "pas de")) return 0;
  if (L >= sizeof t) return -1;
  memcpy(t, s, L + 1);
  for (char *p = t + 1; *p; p++) /* virgule décimale : 1,5 -> 1.5 */
    if (*p == ',' && isdigit((unsigned char)p[-1]) && isdigit((unsigned char)p[1])) *p = '.';
  for (char *p = t; (p = strstr(p, "≈"));) memcpy(p, "=  ", 3); /* x ≈ 1,62 : comme x = 1,62 */
  int braces = strchr(t, '{') != NULL;
  for (char *p = t; *p;) {
    char *q = p;
    int k = 0;
    while (*q && !(k = ck_sep(t, q))) q++;
    char save = *q;
    *q = 0;
    char *e = strrchr(p, '='), *w = e ? e + 1 : p;
    if (e && strchr(p, '=') != e) return -1; /* deux = dans un même morceau : on ne devine pas */
    while (*w == ' ') w++;
    if (fam && w[0] == 'k' && (!w[1] || w[1] == ' ')) w += strlen(w); /* « k entier » */
    if (*w) {
      double x, per = 0;
      if (A->n >= CK_MAX) return -1;
      if (strchr(w, 'k')) { /* une famille α + 2kπ : k devient x, on lit α (k = 0) et la période (k = 1) */
        char e2[FIELD_LEN + 4];
        size_t m = 0;
        for (const char *c = w; *c && m < sizeof e2 - 1; c++) e2[m++] = *c == 'k' ? 'x' : *c;
        e2[m] = 0;
        cas_reset();
        int i = fam && !strchr(w, 'x') ? cas_parse(e2) : -1;
        if (i < 0) return -1;
        x = ev(i, 0), per = ev(i, 1) - x;
        if (!isfinite(per) || fabs(per) < 1e-9 || fabs(ev(i, 2) - x - 2 * per) > 1e-9) return -1;
      } else x = cval(w);
      if (!isfinite(x)) return -1;
      const char *dot = strchr(w, '.');
      int d = -1;
      if (dot) for (d = 0; isdigit((unsigned char)dot[d + 1]); d++) {}
      A->dec[A->n] = (signed char)(d > 0 ? d : -1), A->per[A->n] = fabs(per), A->x[A->n++] = x;
    }
    *q = save;
    p = *q ? q + k : q;
  }
  return A->n ? A->n : braces ? 0 : -1;
}
/* Un seul nombre, avec son unité ou son nom : « +25 % », « ≈ 4,56 % », « 2 points », « CM = 1,25 ». Les lettres, %
   et le + de tête sont retirés. Renvoie 1, ou -1 si ce n'est pas un seul nombre. */
static int ans_one(const char *s, Ans *A) {
  char t[FIELD_LEN + 4];
  size_t k = 0;
  for (; *s && k < sizeof t - 1; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '%' || isalpha(c) || (c == '+' && (!k || t[k - 1] == ' ' || t[k - 1] == '='))) continue;
    t[k++] = *s;
  }
  t[k] = 0;
  return ans_read(t, A, 0) == 1 ? 1 : -1;
}
/* u (tapé avec dec décimales, -1 : exact) vaut-il e ? 2 : égal ; 1 : bonne valeur approchée (arrondie ou tronquée) ; 0 : non. */
static int ck_near(double u, int dec, double e) {
  if (!isfinite(u) || !isfinite(e)) return 0;
  double tol = 1e-9 * fmax(1, fabs(e)), q = dec > 0 ? pow(10, -dec) : 0;
  if (fabs(u - e) <= tol) return 2;
  if (dec <= 0) return 0;
  if (fabs(u - e) <= q / 2 * (1 + 1e-9)) return 1;
  return u * e >= 0 && fabs(e) - fabs(u) > 0 && fabs(e) - fabs(u) < q * (1 - 1e-9); /* troncature */
}
/* Les valeurs de l'élève sont-elles exactement les m valeurs attendues e (n'importe quel ordre, doublons permis) ?
   2 : oui, exactes ; 1 : oui, avec des valeurs approchées ; 0 : non. hit : valeurs attendues trouvées ; bad : valeurs
   de l'élève qui ne sont pas attendues. */
static int ck_set(const Ans *A, const double *e, int m, int *hit, int *bad) {
  int h = 0, b = 0, ej = 2;
  for (int j = 0; j < m; j++) {
    int f = 0;
    for (int i = 0; i < A->n; i++) { int r = ck_near(A->x[i], A->dec[i], e[j]); if (r > f) f = r; }
    if (f) h++;
  }
  for (int i = 0; i < A->n; i++) {
    int f = 0;
    for (int j = 0; j < m; j++) { int r = ck_near(A->x[i], A->dec[i], e[j]); if (r > f) f = r; }
    if (!f) b++;
    else if (f < ej) ej = f;
  }
  if (hit) *hit = h;
  if (bad) *bad = b;
  return h == m && !b ? ej : 0;
}
/* Le verdict, en tête : r = 2 juste, 1 juste en valeur approchée, 3 juste arrondi (un taux, une probabilité), 4 pas fini (err : ce qui reste), 0 faux (err : l'erreur probable, ou NULL), -1 forme
   non vérifiable (hint : un exemple d'écriture), -2 cas non traité. hint : la piste pour corriger. */
static void ck_say(Out *o, int r, const char *err, const char *hint) {
  char t[400];
  size_t n = fmt(t, sizeof t, "= Ta réponse\n");
  if (r == 2) n += fmt(t + n, sizeof t - n, "! Juste.\n");
  else if (r == 1) n += fmt(t + n, sizeof t - n, "! Juste (valeur approchée).\nSur la copie, garde la valeur exacte.\n");
  else if (r == 3) n += fmt(t + n, sizeof t - n, "! Juste (valeur arrondie).\n");
  else if (r == 4) n += fmt(t + n, sizeof t - n, "Pas fini : %s.\n", err);
  else if (r == 0 && err) n += fmt(t + n, sizeof t - n, "Faux. Erreur probable : %s.\n", err);
  else if (r == 0) n += fmt(t + n, sizeof t - n, "Faux.\n");
  else if (r == -2) n += fmt(t + n, sizeof t - n, "Je ne vérifie pas encore ce cas.\n");
  else n += fmt(t + n, sizeof t - n, "Je ne peux pas vérifier cette forme.\n");
  if (hint) n += fmt(t + n, sizeof t - n, r == -1 ? "Écris par exemple : %s\n" : r == 0 || r == 4 ? "Piste : %s\n" : "%s\n", hint);
  if (n >= sizeof t) n = sizeof t - 1;
  if (n + 1 >= o->cap) return;
  if (o->len + n + 1 > o->cap) o->len = o->cap - 1 - n;
  o->buf[o->len] = 0;
  memmove(o->buf + n, o->buf, o->len + 1);
  memcpy(o->buf, t, n);
  o->len += n;
}
/* Second degré : les racines (« x = 2 ou x = 3 », « aucune ») ou Δ (« Δ = 49 ») ; eq : l'équation tapée, pas f(x) = 0. */
static void ck_secdeg(Out *o, const char *ans, double a, double b, double c, int eq) {
  static const char ej[] = "x=2 ou x=3 ; 2 3 ; aucune ; D=49";
  Ans A;
  int n = ans_read(ans, &A, 0), hit = 0, bad = 0, r;
  if (n < 0) { ck_say(o, -1, NULL, ej); return; }
  double D = b * b - 4 * a * c, e[2];
  if (strstr(ans, "Δ") || strchr(ans, 'D') || strstr(ans, "delta") || strstr(ans, "d=") || strstr(ans, "d =")) { /* la valeur de Δ (Δ ne se tape pas : D = 49) */
    if (n != 1) { ck_say(o, -1, NULL, ej); return; }
    if ((r = ck_set(&A, &D, 1, NULL, NULL))) { ck_say(o, r, NULL, NULL); return; }
    double s1 = b * b + 4 * a * c, s2 = -b * b - 4 * a * c;
    if (a * c != 0 && ck_set(&A, &s1, 1, NULL, NULL)) ck_say(o, 0, "le signe dans Δ = b² - 4ac", "c'est moins 4ac ; garde le signe de a et de c.");
    else if (b < 0 && ck_set(&A, &s2, 1, NULL, NULL)) ck_say(o, 0, "le carré de b", "un carré est positif : écris b entre parenthèses, (-3)² = 9.");
    else ck_say(o, 0, NULL, "Δ = b² - 4ac, avec les nombres négatifs entre parenthèses.");
    return;
  }
  int m = 0;
  if (a == 0) {
    if (b == 0) { ck_say(o, -1, NULL, "x = 2 (ici a = 0 et b = 0 : vois le détail)"); return; }
    e[m++] = -c / b;
  } else if (D > 0) e[m++] = (-b - sqrt(D)) / (2 * a), e[m++] = (-b + sqrt(D)) / (2 * a);
  else if (D == 0) e[m++] = -b / (2 * a);
  if ((r = ck_set(&A, e, m, &hit, &bad))) { ck_say(o, r, NULL, NULL); return; }
  const char *chk = eq ? "remplace x par ta valeur : les deux membres doivent être égaux." : "remplace x par ta valeur dans f(x) : on doit trouver 0.";
  if (a != 0) { /* les erreurs connues : la formule (num ± √Δ')/den refaite avec l'erreur redonne exactement ta réponse */
    const struct { signed char nb, d, den; const char *err, *hint; } M[] = {
      {-1, 0, 1, "le dénominateur 2a", "on divise par 2a, le double de a."},
      {-1, 0, 2, "le dénominateur 2a", "on divise par 2a, pas par 2."},
      {1, 0, 0, "le signe de -b", "au numérateur, -b est l'opposé de b."},
      {-1, 1, 0, "le signe dans Δ = b² - 4ac", "c'est moins 4ac ; garde le signe de a et de c."},
      {-1, 2, 0, "le carré de b", "un carré est positif : écris b entre parenthèses, (-3)² = 9."},
      {-1, 3, 0, "l'oubli de la racine carrée", "au numérateur, c'est √Δ, pas Δ."},
    };
    for (unsigned k = 0; k < sizeof M / sizeof *M; k++) {
      double nb = M[k].nb * b, den = M[k].den == 1 ? a : M[k].den == 2 ? 2 : 2 * a, d = D, w;
      if (M[k].den == 2 && a == 1) continue;
      if (M[k].nb == 1 && b == 0) continue;
      if (M[k].d == 1) { if (a * c == 0) continue; d = b * b + 4 * a * c; }
      if (M[k].d == 2) { if (b >= 0) continue; d = -b * b - 4 * a * c; }
      if (d < 0) { if (n == 0 && D >= 0 && M[k].d && M[k].d < 3) { ck_say(o, 0, M[k].err, M[k].hint); return; } continue; }
      w = M[k].d == 3 ? d : sqrt(d);
      if (M[k].d == 3 && (D <= 0 || D == 1)) continue;
      double alt[2] = {(nb - w) / den, (nb + w) / den};
      if (n && ck_set(&A, alt, d > 0 ? 2 : 1, NULL, NULL)) { ck_say(o, 0, M[k].err, M[k].hint); return; }
    }
    if (D > 0 && n == 1 && hit == 1 && b == 0) { ck_say(o, 0, "l'oubli du ±", "x² = k, avec k > 0, a deux solutions : √k et -√k."); return; }
    if (D > 0 && n == 1 && hit == 1) { ck_say(o, 0, "une seule des deux solutions", "Δ > 0 : il y a deux solutions, avec -√Δ et avec +√Δ."); return; }
    if ((D < 0) != (n == 0)) { ck_say(o, 0, NULL, "calcule Δ = b² - 4ac : son signe donne le nombre de solutions."); return; }
  }
  if (hit && bad) { ck_say(o, 0, NULL, eq ? "une de tes valeurs est juste, pas l'autre : remplace chacune dans l'équation." : "une de tes valeurs est juste, pas l'autre : remplace chacune dans f(x), on doit trouver 0."); return; }
  ck_say(o, 0, NULL, n ? chk : "calcule Δ = b² - 4ac : son signe donne le nombre de solutions.");
}

static void run_secdeg(const double *v, const char *const *s, Out *o) {
  (void)s;
  double a = v[0], b = v[1], c = v[2];
  /* Le solveur choisit lui-même les étapes : équation, signes et quatre inéquations. */
  NEED(isfinite(a), s[0][0] ? "a n'est pas un nombre (ex : 2, -1/3, 0.5)." : "Le champ a est vide : entre le nombre devant x².");
  NEED(isfinite(b), s[1][0] ? "b n'est pas un nombre (ex : 2, -1/3, 0.5)." : "Le champ b est vide : entre le nombre devant x (0 s'il n'y en a pas).");
  NEED(isfinite(c), s[2][0] ? "c n'est pas un nombre (ex : 2, -1/3, 0.5)." : "Le champ c est vide : entre le nombre seul (0 s'il n'y en a pas).");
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
  /* racines exactes (fractions, ou (num ± k√m)/den), rangées dans l'ordre croissant */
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
  char in_iv[140], out_iv[160]; /* ]x1 ; x2[ et ]-∞ ; x1[ ∪ ]x2 ; +∞[ */
  fmt(in_iv, sizeof in_iv, "]%s ; %s[", x1s, x2s);
  fmt(out_iv, sizeof out_iv, "]-∞ ; %s[ ∪ ]%s ; +∞[", x1s, x2s);
  if (D < 0) outf(o, "= Les réponses\nΔ = %s < 0\n", N(D)); /* (la phrase « aucune solution » suit, une seule fois) */
  else outf(o, "= Les réponses\nΔ = %s : %s\n", N(D), D > 0 ? "deux solutions" : "une solution (double)");
  if (D > 0) {
    double r1 = (-b - sqrt(D)) / (2*a), r2 = (-b + sqrt(D)) / (2*a);
    if (r1 > r2) { double t = r1; r1 = r2; r2 = t; }
    outf(o, "! f(x) = 0 pour x = %s ou x = %s\n", x1s, x2s);
    if (strstr(x1s, "√")) /* racines avec √ : la forme exacte, pas des décimaux */
      outf(o, "Forme factorisée : f(x) = %s(x %s %s)(x %s %s)\n", AP(a), x1s[0] == '-' ? "+" : "-", x1s + (x1s[0] == '-'), x2s[0] == '-' ? "+" : "-", x2s + (x2s[0] == '-'));
    else outf(o, "Forme factorisée : f(x) = %s%s%s\n", AP(a), xminus(r1), xminus(r2));
    outf(o, "f(x) > 0 sur %s\nf(x) < 0 sur %s\n", a > 0 ? out_iv : in_iv, a > 0 ? in_iv : out_iv);
  } else if (D == 0) outf(o, "! f(x) = 0 pour x = %s\nf(x) %s 0 pour tout x ≠ %s\n", N(alpha), a > 0 ? ">" : "<", N(alpha));
  else outf(o, "! Aucune solution réelle : S est vide.\nf(x) %s 0 pour tout réel x\n", a > 0 ? ">" : "<");
  outf(o, "Sommet S(%s ; %s) : %s de f.\n", N(alpha), N(beta), a > 0 ? "minimum" : "maximum");
  outf(o, "f %s sur ]-∞ ; %s], puis %s sur [%s ; +∞[\n", a > 0 ? "décroissante" : "croissante", N(alpha), a > 0 ? "croissante" : "décroissante", N(alpha));
  {
    outf(o, "= Pour la copie\nf(x) = %s est un trinôme du second degré, avec a = %s, b = %s et c = %s.\n", VS(lin3(a, b, c, "x²", "x", "")), CP(a), CP(b), CP(c));
    outf(o, "Δ = b² - 4ac = %s² - 4 × %s × %s = %s.\n", CPP(b), CPP(a), CPP(c), CP(D));
    if (D > 0) {
      char rd[24], sb[24], dn[24]; /* √Δ écrit 8 si Δ = 64, sinon √40 */
      if (is_int(sqrt(D))) fmt(rd, sizeof rd, "%s", CP(sqrt(D))); else fmt(rd, sizeof rd, "√%s", CP(D));
      fmt(sb, sizeof sb, "%s", CP(-b)), fmt(dn, sizeof dn, "%s", CPP(2 * a));
      char s1 = a > 0 ? '-' : '+', s2 = a > 0 ? '+' : '-'; /* (avec a < 0, c'est (-b + √Δ)/(2a) la plus petite) */
      outf(o, "Δ > 0, donc l'équation f(x) = 0 admet deux solutions :\nx1 = (-b %c √Δ)/(2a) = (%s %c %s)/%s = %s et x2 = (-b %c √Δ)/(2a) = (%s %c %s)/%s = %s.\n",
           s1, sb, s1, rd, dn, x1s, s2, sb, s2, rd, dn, x2s);
      outf(o, "Donc S = { %s ; %s } et f(x) = %s(x - x1)(x - x2).\n", x1s, x2s, a == 1 ? "" : a == -1 ? "-" : CP(a));
      outf(o, "Comme a %s 0, f(x) est du signe de a à l'extérieur des racines : f(x) > 0 sur %s et f(x) < 0 sur %s.\n",
           a > 0 ? ">" : "<", a > 0 ? VIRG(out_iv) : VIRG(in_iv), a > 0 ? VIRG(in_iv) : VIRG(out_iv));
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
  outf(o, "= Discriminant\nLe discriminant permet de connaître le nombre de racines réelles.\nFormule : Δ = b² - 4ac\nRemplacement : Δ = %s² - 4 × %s × %s\nCalcul : Δ = %s\n", NP(b), NP(a), NP(c), N(D));
  if (D > 0) {
    double sd = sqrt(D), xm = (-b-sd)/(2*a), xp = (-b+sd)/(2*a);
    double r1=xm, r2=xp; if (r1>r2) { double t=r1; r1=r2; r2=t; }
    outf(o, "Δ > 0 : deux racines réelles distinctes. On calcule les deux solutions de f(x)=0 avec les formules (-b-√Δ)/(2a) et (-b+√Δ)/(2a).\n");
    if (is_int(sd)) {
      outf(o, "x1 = (-b - √Δ)/(2a)\n   = (%s - √%s)/%s\n   = (%s - %s)/%s\n   = %s\n", N(-b), N(D), NP(2*a), N(-b), N(sd), NP(2*a), N(xm));
      outf(o, "x2 = (-b + √Δ)/(2a)\n   = (%s + √%s)/%s\n   = (%s + %s)/%s\n   = %s\n", N(-b), N(D), NP(2*a), N(-b), N(sd), NP(2*a), N(xp));
    } else { /* √Δ n'est pas entier : on garde la racine, puis une valeur approchée */
      outf(o, "x1 = (-b - √Δ)/(2a) = (%s - √%s)/%s ≈ %s\n", N(-b), N(D), NP(2*a), N(xm));
      outf(o, "x2 = (-b + √Δ)/(2a) = (%s + √%s)/%s ≈ %s\n", N(-b), N(D), NP(2*a), N(xp));
    }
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
    outf(o, "Δ = 0 : une racine réelle double. Les deux solutions se confondent : x0 = -b/(2a).\nx0 = -b/(2a) = %s/(2 × %s) = %s\n", N(-b), NP(a), N(alpha));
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
  outf(o, "= Forme canonique\nLa forme canonique est f(x)=a(x-α)²+β. Elle permet de lire directement le sommet et l'extremum de la parabole.\nα = -b/(2a) = %s/(2 × %s) = %s\n", N(-b), NP(a), N(alpha));
  outf(o, "β = f(α) = aα² + bα + c\n  = %s × %s² + %s × %s + %s\n  = %s\n", NP(a), NP(alpha), NP(b), NP(alpha), NP(c), N(beta));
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

/* Le verdict n'a de sens qu'après un calcul réussi (pas sur un message « saisie à corriger »). */
static int ck_want(const Out *o, const char *ans) { return ans[0] && o->len && !(o->buf[0] == '!' && !strchr(o->buf, '=')); }
static void run_trinome(const double *v, const char *const *s, Out *o) {
  run_secdeg(v, s, o);
  if (ck_want(o, s[3])) ck_secdeg(o, s[3], v[0], v[1], v[2], 0);
}

static const char *fmt_x(double k) { /* « 2 × » devant une ligne : « 2 », « (1/2) » */
  const char *n = N(k);
  if (!strchr(n, '/') && n[0] != '-') { char *b = tmpbuf(); fmt(b, 64, "%s × ", n); return b; }
  char *b = tmpbuf(); fmt(b, 64, "(%s) × ", n); return b;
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
    outf(o, "x = (c×e - b×f)/det = %s/%s = %s\n", N(c * e - b * f), NP(det), N(x));
    outf(o, "y = (a×f - c×d)/det = %s/%s = %s\n", N(a * f - c * d), NP(det), N(y));
    outf(o, "= Vérification\nOn remplace x par %s et y par %s :\n", N(x), N(y));
    outf(o, "%s × %s + %s × %s = %s  (on attendait %s)\n", NP(a), NP(x), NP(b), NP(y), N(a * x + b * y), N(c));
    outf(o, "%s × %s + %s × %s = %s  (on attendait %s)\n", NP(d), NP(x), NP(e), NP(y), N(d * x + e * y), N(f));
    outf(o, "En clair : les deux droites se coupent au point (%s ; %s).\n", N(x), N(y));
    COPIE_BEGIN
    outf(W, "On note (L1) : %s = %s et (L2) : %s = %s.\n", VS(lin3(a, b, 0, "x", "y", NULL)), CP(c), VS(lin3(d, e, 0, "x", "y", NULL)), CP(f));
    outf(W, "Déterminant : %s × %s - %s × %s = %s ≠ 0, donc une unique solution.\n", CPP(a), CPP(e), CPP(b), CPP(d), CP(det));
    if (d == 0 || a == 0) outf(W, (d == 0 ? e : b) == 1 ? "(L%d) donne %s = %s.\n" : "(L%d) donne %s = %s, donc y = %s.\n", d == 0 ? 2 : 1,
                              VS(lin3(d == 0 ? e : b, 0, 0, "y", NULL, NULL)), CP(d == 0 ? f : c), CP(y));
    else { /* on élimine x : a × (L2) - d × (L1) */
      char cmb[40];
      if (a == 1) fmt(cmb, sizeof cmb, "(L2) %s %s(L1)", d > 0 ? "-" : "+", fabs(d) == 1 ? "" : VS(fmt_x(fabs(d))));
      else fmt(cmb, sizeof cmb, "%s(L2) %s %s(L1)", VS(fmt_x(a)), d > 0 ? "-" : "+", fabs(d) == 1 ? "" : VS(fmt_x(fabs(d))));
      outf(W, "%s : %s = %s, donc y = %s.\n", cmb, VS(lin3(det, 0, 0, "y", NULL, NULL)), CP(a * f - c * d), CP(y));
    }
    if (a != 0) outf(W, "On remplace dans (L1) : %s = %s, donc x = %s.\n", VS(lin3(a, b * y, 0, "x", "", NULL)), CP(c), CP(x));
    else outf(W, "On remplace dans (L2) : %s = %s, donc x = %s.\n", VS(lin3(d, e * y, 0, "x", "", NULL)), CP(f), CP(x));
    outf(W, "S = {(%s ; %s)}\n", CP(x), CP(y));
    COPIE_END
    answers(o, "! x = %s ; y = %s\nS = {(%s ; %s)}\n", N(x), N(y), N(x), N(y));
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

static void droite_mil(Out *W, double xa, double ya, double xb, double yb) { /* milieu et distance, avec les nombres */
  double d2 = (xb - xa) * (xb - xa) + (yb - ya) * (yb - ya);
  outf(W, "I((%s + %s)/2 ; (%s + %s)/2) = I(%s ; %s).\n", CP(xa), CPP(xb), CP(ya), CPP(yb), CP((xa + xb) / 2), CP((ya + yb) / 2));
  outf(W, "AB = √((%s - %s)² + (%s - %s)²) = √%s", CP(xb), CPP(xa), CP(yb), CPP(ya), CP(d2));
  if (is_int(d2)) outf(W, is_int(sqrt(d2)) ? " = %s.\n" : " = %s ≈ %s.\n", VS(root_str(d2)), CP(round(sqrt(d2) * 1000) / 1000));
  else outf(W, " ≈ %s.\n", CP(round(sqrt(d2) * 1000) / 1000));
}
static void run_droite_cart(const double *v, const char *const *s, Out *o);
static int cas_parse(const char *s);
static void cas_reset(void);
static int poly(int i, double *c);
/* « 2x - y + 3 = 0 », « y = 2x + 3 » -> a x + b y + c = 0 ; 0 si ce n'est pas une droite. On remplace y par 0, 1 puis 2
   et on lit le polynôme en x obtenu (degré ≤ 1, même coefficient de x, termes en y alignés). */
static int line_parse(const char *in, double *a, double *b, double *c) {
  double k[3][9];
  for (int t = 0; t < 3; t++) {
    char e[320];
    size_t n = fmt(e, sizeof e, "(");
    for (const char *p = in; *p && n < sizeof e - 8; p++)
      n += *p == '=' ? fmt(e + n, sizeof e - n, ")-(") : *p == 'y' || *p == 'Y' ? fmt(e + n, sizeof e - n, "(%d)", t) : fmt(e + n, sizeof e - n, "%c", *p);
    fmt(e + n, sizeof e - n, ")");
    cas_reset();
    int f = cas_parse(e);
    for (int i = 0; i < 9; i++) k[t][i] = 0;
    if (f < 0 || poly(f, k[t]) < 0 || poly(f, k[t]) > 1) return 0;
  }
  *a = k[0][1], *c = k[0][0], *b = k[1][0] - k[0][0];
  if (fabs(k[1][1] - *a) > 1e-9 || fabs(k[2][1] - *a) > 1e-9 || fabs(k[2][0] - *c - 2 * *b) > 1e-9 || (*a == 0 && *b == 0)) return 0;
  if (*a < 0 || (*a == 0 && *b < 0)) *a = -*a, *b = -*b, *c = -*c;
  return 1;
}
static void run_droite(const double *v, const char *const *s, Out *o) {
  if (s[4][0]) { /* une équation : vecteurs, pente, équation réduite ; et le point A est-il dessus ? */
    double e[3];
    NEED(strchr(s[4], 'y') || strchr(s[4], 'x'), "Équation : ex. 2x - y + 3 = 0 ou y = 2x + 3 (y : touche alpha).");
    NEED(line_parse(s[4], &e[0], &e[1], &e[2]), "Ce n'est pas l'équation d'une droite. Ex : 2x - y + 3 = 0 ou y = 2x + 3.");
    run_droite_cart(e, s, o);
    if (isfinite(v[0]) && isfinite(v[1])) {
      double r = e[0] * v[0] + e[1] * v[1] + e[2];
      outf(o, "= Le point A(%s ; %s)\n", CP(v[0]), CP(v[1]));
      outf(o, "%s × %s + %s × %s", CP(e[0]), CPP(v[0]), CPP(e[1]), CPP(v[1]));
      outf(o, " %s = %s", PMV(e[2]), CP(r));
      outf(o, fabs(r) < 1e-9 ? ", donc A appartient à la droite.\n" : " ≠ 0, donc A n'appartient pas à la droite.\n");
    }
    return;
  }
  for (int i = 0; i < 4; i++) NEED(isfinite(v[i]), "Entre les coordonnées de A et B (ou une équation dans le dernier champ).");
  double xa = v[0], ya = v[1], xb = v[2], yb = v[3];
  NEED(!(xa == xb && ya == yb), "A et B sont confondus.");
  outf(o, "= Points\nA(%s ; %s)  B(%s ; %s)\n", CP(xa), CP(ya), CP(xb), CP(yb));
  outf(o, "Milieu I(%s ; %s)\n", CP((xa + xb) / 2), CP((ya + yb) / 2));
  double dx = xb - xa, dy = yb - ya;
  {
    double d2 = dx * dx + dy * dy;
    outf(o, "AB = √((xB-xA)² + (yB-yA)²) = √%s", CP(d2));
    if (is_int(d2) && !is_int(sqrt(d2))) outf(o, " = %s", root_str(d2));
    outf(o, is_int(sqrt(d2)) ? " = %s\n" : " ≈ %s\n", CP(is_int(sqrt(d2)) ? sqrt(d2) : round(sqrt(d2) * 1000) / 1000));
  }
  outf(o, "Vecteur AB(%s ; %s)\n", CP(dx), CP(dy));
  if (dx == 0) {
    outf(o, "= Droite (AB)\nDroite verticale : x = %s\n", CP(xa));
    COPIE_BEGIN
    outf(W, "xA = xB = %s, donc la droite (AB) est parallèle à l'axe des ordonnées : elle a pour équation x = %s.\n", CP(xa), CP(xa));
    droite_mil(W, xa, ya, xb, yb);
    COPIE_END
    answers(o, "! (AB) : x = %s (droite verticale)\nMilieu I(%s ; %s) ; AB = %s\n", N(xa), N((xa + xb) / 2), N((ya + yb) / 2), root_str(dx * dx + dy * dy));
  } else {
    double m = dy / dx, p = ya - m * xa;
    outf(o, "= Droite (AB)\nm = (yB - yA)/(xB - xA) = %s/%s = %s\np = yA - m×xA = %s\n", CP(dy), CP(dx), CP(m), CP(p));
    outf(o, "y = %s\n", VS(lin3(m, p, 0, "x", "", NULL)));
    outf(o, "Vérification avec B : %s × %s + %s = %s = yB.\n", CPP(m), CPP(xb), CPP(p), CP(m * xb + p));
    outf(o, "En clair : %s\n", m > 0 ? "m > 0, la droite monte." : m < 0 ? "m < 0, la droite descend." : "m = 0, la droite est horizontale.");
    COPIE_BEGIN
    outf(W, "xA ≠ xB, donc (AB) : y = mx + p.\n");
    outf(W, "m = (yB - yA)/(xB - xA) = (%s - %s)/(%s - %s) = %s.\n", CP(yb), CPP(ya), CP(xb), CPP(xa), CP(m));
    outf(W, "A appartient à (AB), donc yA = m × xA + p, soit %s = %s × %s + p, d'où p = %s.\n", CP(ya), CPP(m), CPP(xa), CP(p));
    outf(W, "Donc (AB) : y = %s.\n", VS(lin3(m, p, 0, "x", "", NULL)));
    droite_mil(W, xa, ya, xb, yb);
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
    outf(o, "Cartésienne : %s = 0\n", VS(lin3(A, B, Cc, "x", "y", "")));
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
  NEED(isfinite(u0)&&isfinite(a)&&isfinite(c2)&&isfinite(c1)&&isfinite(d0), "Renseigne u(0) et a (b vaut 0 si vide).");
  NEED(is_int(n)&&n>=0&&n<=500, "Le rang n doit être un entier entre 0 et 500.");
  outf(o,"= Comprendre la définition\nOn part de u(0) = %s. À chaque rang k, on calcule le terme suivant avec :\nu(k+1) = %s\n",N(u0),rec_expr(a,c2,c1,d0,"u(k)","k"));
  if (a==1 && c2==0 && c1==0) outf(o,"Cas particulier : suite arithmétique de raison r = %s, car on ajoute toujours le même nombre.\n",N(d0));
  else if (a!=0 && c2==0 && c1==0 && d0==0) outf(o,"Cas particulier : suite géométrique de raison q = %s, car on multiplie toujours par le même nombre.\n",N(a));
  else outf(o,"Il n'est pas nécessaire de classer la suite : on applique directement sa relation de récurrence.\n");
  if (a > 0 && a != 1 && c2 == 0 && c1 == 0) { /* traduire un énoncé en pourcentage : « baisse de 10 % puis ajout de 500 » */
    double pc = (a - 1) * 100;
    outf(o,"= Traduire l'énoncé\nMultiplier par %s, c'est %s de %s %% (car %s = 1 %s %s/100).\n",N(a),pc>0?"une hausse":"une baisse",N(fabs(pc)),N(a),pc>0?"+":"-",N(fabs(pc)));
    if (d0) outf(o,"Puis on %s %s à chaque étape.\nPour retenir : %s de %s %% puis %s de %s donne u(n+1) = %s.\n",d0>0?"ajoute":"retire",N(fabs(d0)),pc>0?"hausse":"baisse",N(fabs(pc)),d0>0?"ajout":"retrait",N(fabs(d0)),rec_expr(a,0,0,d0,"u(n)","n"));
    if (d0 && a < 1) outf(o,"Le niveau d'équilibre L = d/(1-a) = %s est celui où la %s de %s %% (%s %% de %s = %s) compense exactement l'ajout de %s.\n",N(d0/(1-a)),"perte",N(fabs(pc)),N(fabs(pc)),N(d0/(1-a)),N(fabs(d0)),N(fabs(d0)));
  }
  outf(o,"= Calcul des termes, étape par étape\nu(0) = %s\n",N(u0));
  double u=u0, prev=u0; int increasing=1,decreasing=1, constant=1;
  for(int k=0;k<(int)n;k++) {
    double add=c2*k*k+c1*k+d0, next=a*u+add, diff=next-u;
    if(!isfinite(next)) { outf(o,"Calcul arrêté au rang %d : dépassement numérique.\n",k+1); return; }
    if(k<12 || k==(int)n-1) { char kk[12]; fmt(kk, sizeof kk, "%d", k); outf(o,"u(%d) = %s = %s\n",k+1,rec_expr(a,c2,c1,d0,NP(u),kk),N(next)); }
    else if(k==12) outf(o,"...\n");
    if(diff < -1e-10) increasing=0;
    if(diff > 1e-10) decreasing=0;
    if(fabs(diff)>1e-10) constant=0;
    prev=u; u=next;
  }
  outf(o,"= Résultat\nAprès %d étape%s, u(%s) = %s.\n",(int)n,n>1?"s":"",N(n),N(u));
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
  (void)prev;
  {
    char var[80] = "", lim[160] = "";
    if (n > 0) fmt(var, sizeof var, "%s", constant ? "Les termes calculés sont égaux." : increasing ? "Croissante sur les rangs calculés." : decreasing ? "Décroissante sur les rangs calculés." : "Ni croissante ni décroissante sur ces rangs.");
    if (a == 1) fmt(var, sizeof var, "%s", d0 > 0 ? "Strictement croissante (r > 0)." : d0 < 0 ? "Strictement décroissante (r < 0)." : "Constante.");
    if (d0 == 0 && a != 1) fmt(var, sizeof var, "%s", u0 == 0 || a == 0 ? "Nulle à partir du rang 1." : a < 0 ? "Ni croissante ni décroissante (q < 0)." :
                                                 (a > 1) == (u0 > 0) ? "Strictement croissante." : "Strictement décroissante.");
    if (a > 0 && a < 1 && c2 == 0 && c1 == 0 && u0 != d0 / (1 - a)) fmt(var, sizeof var, "Strictement %s.", u0 < d0 / (1 - a) ? "croissante" : "décroissante");
    if (a != 1 && c2 == 0 && c1 == 0 && d0 != 0) {
      double L = d0 / (1 - a), C = u0 - L;
      size_t m = C == 0 ? fmt(lim, sizeof lim, "\nu(n) = %s pour tout n", N(L)) : fmt(lim, sizeof lim, "\nu(n) = %s %s %s×%s^n", N(L), C < 0 ? "-" : "+", N(fabs(C)), PW(a));
      if (fabs(a) < 1) fmt(lim + m, sizeof lim - m, "\nLimite : u(n) tend vers %s.", N(L));
    } else if (a != 1 && c2 == 0 && c1 == 0 && fabs(a) < 1) fmt(lim, sizeof lim, "\nLimite : u(n) tend vers %s.", N(d0 / (1 - a)));
    COPIE_BEGIN
    if (a == 1 && c2 == 0 && c1 == 0) {
      outf(W, "Pour tout entier n, u(n+1) - u(n) = %s : la suite est arithmétique de raison r = %s.\n", CP(d0), CP(d0));
      outf(W, "Donc u(n) = u(0) + n × r = %s + %s n, et u(%s) = %s.\n", CP(u0), CPP(d0), CP(n), CP(u));
      outf(W, d0 > 0 ? "r > 0, donc la suite est strictement croissante.\n" : d0 < 0 ? "r < 0, donc la suite est strictement décroissante.\n" : "r = 0 : la suite est constante.\n");
    } else if (c2 == 0 && c1 == 0 && d0 == 0) {
      outf(W, "Pour tout entier n, u(n+1) = %s × u(n) : la suite est géométrique de raison q = %s.\n", CP(a), CP(a));
      outf(W, "Donc u(n) = u(0) × q^n = %s × %s^n, et u(%s) = %s.\n", CP(u0), VIRG(PW(a)), CP(n), CP(u));
      if (a > 0 && u0 != 0) outf(W, "u(n+1) - u(n) = u(n)(q - 1) = %s × %s^n × %s %s 0 : la suite est strictement %s.\n", CP(u0), VIRG(PW(a)), CPP(a - 1), u0 * (a - 1) > 0 ? ">" : "<",
                                 u0 * (a - 1) > 0 ? "croissante" : "décroissante");
    } else if (a != 1 && c2 == 0 && c1 == 0) {
      double L = d0 / (1 - a);
      outf(W, "On pose v(n) = u(n) %s. Pour tout n :\n", MNV(L));
      outf(W, "v(n+1) = u(n+1) %s = %s u(n) %s %s", MNV(L), CP(a), PMV(d0), MNV(L));
      outf(W, " = %s (u(n) %s) = %s v(n).\n", CP(a), MNV(L), CP(a));
      outf(W, "Donc (v(n)) est géométrique de raison %s et de premier terme v(0) = %s %s = %s.\n", CP(a), CP(u0), MNV(L), CP(u0 - L));
      outf(W, "Ainsi v(n) = %s × %s^n ", CP(u0 - L), VIRG(PW(a)));
      outf(W, "et u(n) = v(n) %s = %s %s %s × %s^n.\n", PMV(L), CP(L), u0 - L < 0 ? "-" : "+", CP(fabs(u0 - L)), VIRG(PW(a)));
      if (a > 0 && a < 1 && u0 != L) {
        outf(W, "u(n+1) - u(n) = %s × %s^n × (%s - 1) = %s × %s^n", CP(u0 - L), VIRG(PW(a)), CP(a), CP((u0 - L) * (a - 1)), VIRG(PW(a)));
        outf(W, " %s 0, donc la suite est strictement %s.\n", (u0 - L) * (a - 1) > 0 ? ">" : "<", (u0 - L) * (a - 1) > 0 ? "croissante" : "décroissante");
        outf(W, "Comme 0 < %s < 1, %s^n tend vers 0 : u(n) tend vers %s.\n", CP(a), VIRG(PW(a)), CP(L));
      }
      outf(W, "Enfin u(%s) = %s.\n", CP(n), CP(u));
    }
    COPIE_END
    { /* la somme u(0) + ... + u(n), quand la suite est arithmétique ou géométrique */
      char sum[96] = "";
      if (c2 == 0 && c1 == 0 && a == 1) fmt(sum, sizeof sum, "\nS = u(0) + ... + u(%s) = %s × (%s + %s) / 2 = %s", N(n), N(n + 1), N(u0), N(u), N((n + 1) * (u0 + u) / 2));
      else if (c2 == 0 && c1 == 0 && d0 == 0 && a != 1) fmt(sum, sizeof sum, "\nS = u(0) + ... + u(%s) = %s × (1 - %s^%s) / (1 - %s) %s %s", N(n), N(u0), PW(a), N(n + 1), NP(a), EQ(u0 * (1 - pow(a, n + 1)) / (1 - a)), M(u0 * (1 - pow(a, n + 1)) / (1 - a)));
      answers(o, "! u(%s) = %s\n%s%s%s\n", N(n), N(u), var, lim, sum);
    }
  }
}

static void run_binom(const double *v, const char *const *s, Out *o) {
  (void)s;
  double n = v[0], p = v[1], k = v[2];
  NEED(is_int(n) && n >= 0 && n <= 100000, "n : entier entre 0 et 100000.");
  NEED(isfinite(p) && p >= 0 && p <= 1, "p doit être entre 0 et 1.");
  NEED(is_int(k) || !s[2][0], "k doit être un entier (ou laisse vide).");
  if (!s[2][0]) { /* sans k : la loi et ses indicateurs */
    COPIE_BEGIN
    outf(W, "On répète %s fois, de façon identique et indépendante, une épreuve de Bernoulli de succès p = %s : X suit la loi B(%s ; %s).\n", N(n), CP(p), N(n), CP(p));
    outf(W, "E(X) = np = %s × %s = %s\n", N(n), CP(p), CP(n * p));
    outf(W, "V(X) = np(1 - p) = %s × %s × %s = %s\n", N(n), CP(p), CP(1 - p), CP(n * p * (1 - p)));
    outf(W, "σ(X) = √V(X) ≈ %s\n", VIRG(G(sqrt(n * p * (1 - p)))));
    COPIE_END
    answers(o, "! E(X) = %s ; V(X) = %s ; σ(X) ≈ %s\nTape k pour P(X = k), P(X ≤ k), P(X ≥ k).\n", N(n * p), N(n * p * (1 - p)), G(sqrt(n * p * (1 - p))));
    return;
  }
  int N_ = (int)n, K = (int)k;
  /* P(X=i) en log pour éviter les dépassements */
  double le = 0, below = 0, at = 0, lc = 0; /* lc : ln C(n, i), de proche en proche */
  for (int i = 0; i <= N_; i++) {
    double pi;
    if (i) lc += log((double)(N_ - i + 1) / i);
    if (p == 0) pi = i == 0;
    else if (p == 1) pi = i == N_;
    else {
      le = lc + i * log(p) + (N_ - i) * log1p(-p);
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
  ll x = a < 0 ? -a : a, y = b < 0 ? -b : b;
  int sw = x < y; /* on divise toujours le plus grand par le plus petit */
  ll r0 = sw ? y : x, r1 = sw ? x : y, s0 = 1, s1 = 0, t0 = 0, t1 = 1; /* Bézout étendu */
  int steps = 0;
  ll d;
  COPIE_BEGIN
  outf(W, "Algorithme d'Euclide :\n");
  while (r1 != 0) {
    ll q = r0 / r1, r2 = r0 - q * r1;
    if (steps < 12) outf(W, "%lld = %lld × %lld + %lld\n", r0, r1, q, r2);
    steps++;
    ll s2 = s0 - q * s1, t2 = t0 - q * t1;
    r0 = r1; r1 = r2; s0 = s1; s1 = s2; t0 = t1; t1 = t2;
  }
  if (steps >= 12) outf(W, "... (%d divisions)\n", steps);
  if (!steps) outf(W, "%lld = %lld × 0 + 0\n", r1, r0);
  d = r0;
  if (sw) { ll t = s0; s0 = t0; t0 = t; }
  if (a < 0) s0 = -s0;
  if (b < 0) t0 = -t0;
  outf(W, "Le dernier reste non nul est %lld, donc PGCD(%lld ; %lld) = %lld.\n", d, a, b, d);
  if (a && b) outf(W, "PPCM = %lld × %lld / %lld = %lld.\n", x, y, d, (x / d) * y);
  if (d == 1) outf(W, "PGCD = 1, donc %lld et %lld sont premiers entre eux.\n", a, b);
  COPIE_END
  outf(o, "= Égalité de Bézout (maths expertes)\n%s × %s + %s × %s = %lld\n", NP((double)a), NP((double)s0), NP((double)b), NP((double)t0), d);
  outf(o, "= Décompositions en facteurs premiers\n%lld = ", x);
  factor_str(o, x);
  outf(o, "\n%lld = ", y);
  factor_str(o, y);
  outf(o, "\n");
  if (a && b) answers(o, "! PGCD(%lld ; %lld) = %lld ; PPCM = %lld\n%s\n", a, b, d, (x / d) * y,
                      d == 1 ? "Premiers entre eux." : "Pas premiers entre eux.");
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
static ll q_simpl; /* le PGCD par lequel parse_q a simplifié */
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
  q_simpl = g;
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

/* Fractions : le résultat (« 19/12 », « -3/4 », « 2 », ou un décimal approché). */
static void ck_frac(Out *o, const char *const *s) {
  const char *ans = s[3];
  ll a, b, c = 0, d = 1;
  char op = 0;
  for (const char *t = s[1]; *t; t++) if (*t != ' ') { op = *t; break; }
  if (!parse_q(s[0], &a, &b) || (op && !parse_q(s[2], &c, &d))) return;
  double x = (double)a / (double)b, y = (double)c / (double)d, R = op == '+' ? x + y : op == '-' ? x - y : op == '*' ? x * y : op == '/' ? x / y : x;
  Ans A;
  int r;
  if (ans_read(ans, &A, 0) != 1) { ck_say(o, -1, NULL, "19/12 ; -3/4 ; 2"); return; }
  if ((r = ck_set(&A, &R, 1, NULL, NULL))) {
    const char *sl = strchr(ans, '/');
    char *e;
    long long nu = sl ? strtoll(sl > ans && strchr(ans, '=') ? strrchr(ans, '=') + 1 : ans, &e, 10) : 0, de = sl ? strtoll(sl + 1, NULL, 10) : 1;
    ck_say(o, r, NULL, r == 2 && sl && de && gcdll(nu, de) > 1 ? "Simplifie encore : divise le haut et le bas par leur PGCD." : NULL);
    return;
  }
  ll L = b / gcdll(b, d) * d;
  double w1 = op == '+' ? (double)(a + c) / (double)(b + d) : op == '-' && b != d ? (double)(a - c) / (double)(b - d) : NAN,
         w2 = (op == '+' || op == '-') && b != d ? (double)(op == '+' ? a + c : a - c) / (double)L : NAN,
         w3 = op == '/' ? (double)(a * c) / (double)(b * d) : op == '*' && c ? (double)(a * d) / (double)(b * c) : NAN,
         w4 = op == '/' && a ? (double)(b * c) / (double)(a * d) : NAN;
  if (ck_set(&A, &w1, 1, NULL, NULL)) ck_say(o, 0, op == '+' ? "numérateurs et dénominateurs additionnés" : "numérateurs et dénominateurs soustraits", "on met d'abord les deux fractions au même dénominateur.");
  else if (ck_set(&A, &w2, 1, NULL, NULL)) ck_say(o, 0, "des numérateurs non multipliés", "au même dénominateur, on multiplie aussi le numérateur par le même nombre.");
  else if (ck_set(&A, &w3, 1, NULL, NULL)) ck_say(o, 0, op == '/' ? "l'oubli de l'inverse" : "une division au lieu d'une multiplication",
                                                    op == '/' ? "diviser par une fraction, c'est multiplier par son inverse." : "on multiplie les numérateurs entre eux, et les dénominateurs entre eux.");
  else if (ck_set(&A, &w4, 1, NULL, NULL)) ck_say(o, 0, "la mauvaise fraction inversée", "on inverse la 2e fraction (celle par laquelle on divise), pas la 1re.");
  else ck_say(o, 0, NULL, !op ? "on divise le haut et le bas par le même nombre." : op == '+' || op == '-' ? "même dénominateur d'abord, puis on ajoute les numérateurs."
                          : op == '*' ? "numérateur × numérateur, dénominateur × dénominateur." : "multiplie par l'inverse de la 2e fraction.");
}
static void run_frac_(const double *v, const char *const *s, Out *o);
static void run_frac(const double *v, const char *const *s, Out *o) {
  run_frac_(v, s, o);
  if (ck_want(o, s[3])) ck_frac(o, s);
}
static void run_frac_(const double *v, const char *const *s, Out *o) {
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
    { ll g0 = q_simpl;
      if (strchr(s[0], '.')) outf(W, "%s = %lld/%lld%s%s.\n", s[0], a * g0, b * g0, g0 > 1 ? " = " : "", g0 > 1 ? FR(a, b) : "");
      else if (g0 > 1) outf(W, "On divise le numérateur et le dénominateur par leur PGCD, %lld : %s = %s.\n", g0, s[0], FR(a, b));
      else outf(W, "Le numérateur et le dénominateur n'ont pas de diviseur commun autre que 1 : %s est irréductible.\n", FR(a, b)); }
    COPIE_END
    answers(o, "! %s = %s\n", s[0], FR(a, b));
    return;
  }
  NEED(op == '+' || op == '-' || op == '*' || op == '/', "Opération : + - × ou ÷");
  NEED(parse_q(s[2], &c, &d), "2e nombre : entier, décimal ou fraction (ex : 5/6).");
  NEED(op != '/' || c != 0, "Division par 0 impossible.");
  const char *sym = op == '*' ? "×" : op == '/' ? "÷" : op == '+' ? "+" : "-";
  char lhs[80], mid[100] = "";
  fmt(lhs, sizeof lhs, "%s %s %s", FR(a, b), sym, FRP(c, d));
  ll p, q;
  if (op == '+' || op == '-') { /* 3/4 + 5/6 = 9/12 + 10/12 = 19/12 */
    ll L = b / gcdll(b, d) * d;
    p = a * (L / b) + (op == '+' ? 1 : -1) * c * (L / d);
    q = L;
    if (L > 1 && (b != L || d != L)) fmt(mid, sizeof mid, " = %lld/%lld %s %s/%lld", a * (L / b), L, sym, NPL(c * (L / d)), L);
  } else { /* 3/4 × 5/6 = (3 × 5)/(4 × 6) ; ÷ : × l'inverse */
    if (op == '/') { ll t = c; c = d; d = t; if (d < 0) { c = -c; d = -d; } }
    p = a * c;
    q = b * d;
    if (b == 1 && c == 1 && d > 0) { /* 7 ÷ 2 = 7/2 */ }
    else { size_t n = op == '/' ? fmt(mid, sizeof mid, " = %s × %s", FR(a, b), FRP(c, d)) : 0;
    if (b != 1 && d != 1) fmt(mid + n, sizeof mid - n, " = (%lld × %s)/(%lld × %lld)", a, NPL(c), b, d);
    else if (q != 1) fmt(mid + n, sizeof mid - n, " = (%lld × %s)/%lld", a, NPL(c), q); }
  }
  ll g = gcdll(p, q);
  char raw[40] = "";
  if (g > 1 && q / g != q) fmt(raw, sizeof raw, " = %lld/%lld", p, q);
  outf(o, "= Résultat\n");
  if (*raw) outf(o, "On simplifie par %lld.\n", g);
  frac_show(o, "", p, q);
  COPIE_BEGIN
  outf(W, "%s%s%s = %s\n", lhs, mid, raw, FR(p, q));
  COPIE_END
  answers(o, "! %s = %s%s%s\n", lhs, FR(p, q), q / (g ? g : 1) != 1 ? " ≈ " : "", q / (g ? g : 1) != 1 ? G((double)p / (double)q) : "");
}

/* ---------- NSI ---------- */

static void bits(Out *o, unsigned long long x, int width) {
  for (int i = width - 1; i >= 0; i--) {
    outf(o, "%c", (x >> i) & 1 ? '1' : '0');
    if (i && i % 4 == 0) outf(o, " ");
  }
}

static void run_bases(const double *v, const char *const *s, Out *o) { /* entier positif -> binaire et hexa */
  (void)s;
  ll a = (ll)v[0];
  int w = 1;
  while (w < 63 && (a >> w)) w++;
  w = (w + 3) / 4 * 4; /* des paquets de 4 bits complets : 0010 1010 */
  char bb[80];
  size_t k = 0;
  for (int i = w - 1; i >= 0 && k < sizeof bb - 3; i--) { bb[k++] = (char)('0' + ((a >> i) & 1)); if (i && i % 4 == 0) bb[k++] = ' '; }
  bb[k] = 0;
  COPIE_BEGIN
  if (a <= 4095) {
    outf(W, "Divisions successives par 2 :\n");
    ll x = a;
    do { outf(W, "%lld = 2 × %lld + %lld\n", x, x / 2, x % 2); x /= 2; } while (x);
    outf(W, "On lit les restes de bas en haut : %lld = %s en binaire.\n", a, bb);
  } else outf(W, "Divisions successives par 2, restes lus de bas en haut : %lld = %s en binaire.\n", a, bb);
  outf(W, "Paquets de 4 bits, chacun donne un chiffre hexadécimal :\n");
  for (int i = w / 4 - 1; i >= 0; i--) outf(W, "%s%c", i == w / 4 - 1 ? "" : " ", "0123456789ABCDEF"[(a >> (4 * i)) & 15]);
  outf(W, ", donc %lld = %llX en hexadécimal.\n", a, a);
  COPIE_END
  outf(o, "= Vérification\n%llX en hexadécimal = ", a);
  for (int i = w / 4 - 1; i >= 0; i--) outf(o, "%s%d × 16^%d", i == w / 4 - 1 ? "" : " + ", (int)((a >> (4 * i)) & 15), i);
  outf(o, " = %lld\n", a);
  answers(o, "! %lld = %s en binaire\n! %lld = %llX en hexadécimal\n", a, bb, a, a);
}

static void run_comp2(const double *v, const char *const *s, Out *o);
static void run_todec(const double *v, const char *const *s, Out *o);
/* NSI : un seul calculateur de conversion. Base 10 : vers binaire et hexa (négatif : complément à 2) ;
   base 2 avec n bits : lecture en complément à 2 ; autre base : vers le décimal. */
/* Un nombre écrit dans la base b (espaces ignorés) ; -1 si un chiffre n'est pas de cette base. rev : lu à l'envers. */
static ll ck_digits(const char *s, int b, int rev, int *len) {
  char t[FIELD_LEN];
  int n = 0;
  for (; *s && n < FIELD_LEN - 1; s++) if (*s != ' ') t[n++] = *s;
  ll acc = 0;
  *len = n;
  if (!n || n > 40) return -1;
  for (int i = 0; i < n; i++) {
    char c = t[rev ? n - 1 - i : i];
    int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : 99;
    if (d >= b || acc >= (1LL << 52)) return -1;
    acc = acc * b + d;
  }
  return acc;
}
/* Binaire, hexa, décimal : la conversion demandée (binaire ou hexa d'un entier positif ; complément à 2 sur n bits ;
   valeur décimale). */
static void ck_conv(Out *o, const double *v, const char *const *s) {
  const char *ans = s[3], *eq = strrchr(ans, '=');
  if (eq) ans = eq + 1;
  int base = s[1][0] ? (int)v[1] : 10, L, L2;
  if (base == 10 && v[0] >= 0 && !s[2][0]) { /* vers le binaire ou l'hexadécimal */
    ll a = (ll)v[0], b2 = ck_digits(ans, 2, 0, &L), h = ck_digits(ans, 16, 0, &L2);
    if (b2 == a || h == a) ck_say(o, 2, NULL, NULL);
    else if (b2 >= 0 && ck_digits(ans, 2, 1, &L) == a) ck_say(o, 0, "les restes lus dans le mauvais sens", "on lit les restes de bas en haut : le dernier reste est le bit de gauche.");
    else if (b2 >= 0) ck_say(o, 0, NULL, "divise par 2 jusqu'à 0, et lis les restes de bas en haut.");
    else if (h >= 0) ck_say(o, 0, NULL, "des paquets de 4 bits ; chacun donne un chiffre (A = 10, ..., F = 15).");
    else ck_say(o, -1, NULL, "101010 (binaire) ou 2A (hexa)");
    return;
  }
  if (base == 10) { /* complément à 2 sur w bits */
    int w = s[2][0] ? (int)v[2] : v[0] >= -128 ? 8 : v[0] >= -32768 ? 16 : 32;
    ll n = (ll)v[0], m = (1LL << w) - 1, want = n & m, u = ck_digits(ans, 2, 0, &L), an = n < 0 ? -n : n;
    char hw[48];
    fmt(hw, sizeof hw, "écris exactement %d bits.", w);
    if (u < 0) ck_say(o, -1, NULL, "1101 0110 (des 0 et des 1)");
    else if (L == w && u == want) ck_say(o, 2, NULL, NULL);
    else if (L < w && n >= 0 && u == n) ck_say(o, 2, NULL, "Sur la copie, complète à gauche avec des 0.");
    else if (L != w) ck_say(o, 0, NULL, hw);
    else if (n < 0 && u == (~an & m)) ck_say(o, 0, "l'oubli du +1", "complément à 2 : on inverse les bits de |n|, puis on ajoute 1.");
    else if (n < 0 && u == ((1LL << (w - 1)) | an)) ck_say(o, 0, "bit de signe + valeur absolue", "ce n'est pas le complément à 2 : inverse les bits de |n|, puis ajoute 1.");
    else if (n < 0 && u == an) ck_say(o, 0, "le signe oublié", "pour un nombre négatif : inverse les bits de |n|, puis ajoute 1.");
    else ck_say(o, 0, NULL, n < 0 ? "inverse les bits de |n|, puis ajoute 1." : "divise par 2 jusqu'à 0, et lis les restes de bas en haut.");
    return;
  }
  Ans A; /* vers le décimal */
  if (ans_read(ans, &A, 0) != 1 || A.dec[0] > 0) { ck_say(o, -1, NULL, "42"); return; }
  ll u = (ll)A.x[0], val = ck_digits(s[0], base, 0, &L), want = val;
  if (base == 2 && s[2][0]) want = val >= (1LL << ((int)v[2] - 1)) ? val - (1LL << (int)v[2]) : val;
  if (A.x[0] == (double)want) ck_say(o, 2, NULL, NULL);
  else if (want != val && u == val) ck_say(o, 0, "lu sans le complément à 2", "le bit de gauche vaut 1 : le nombre est négatif, il vaut -2^(n-1).");
  else if (u == ck_digits(s[0], base, 1, &L)) ck_say(o, 0, "les rangs comptés à l'envers", "le rang 0 est le chiffre de droite.");
  else ck_say(o, 0, NULL, "chaque chiffre × la base puissance son rang (rang 0 à droite), puis la somme.");
}
static void run_conv_(const double *v, const char *const *s, Out *o);
static void run_conv(const double *v, const char *const *s, Out *o) {
  run_conv_(v, s, o);
  if (ck_want(o, s[3])) ck_conv(o, v, s);
}
static void run_conv_(const double *v, const char *const *s, Out *o) {
  int base = s[1][0] ? (int)(is_int(v[1]) ? v[1] : 0) : 10;
  NEED(base >= 2 && base <= 16, "Base : 10, 2 ou 16 (de 2 à 16).");
  NEED(!s[2][0] || (is_int(v[2]) && v[2] >= 2 && v[2] <= 32), "n bits : un entier de 2 à 32 (ou laisse vide).");
  if (base == 10) {
    NEED(is_int(v[0]) && fabs(v[0]) < 2147483648.0, "Un entier entre -2^31 et 2^31 - 1.");
    if (v[0] >= 0 && !s[2][0]) { run_bases(v, s, o); return; }
    double nb = s[2][0] ? v[2] : v[0] >= -128 ? 8 : v[0] >= -32768 ? 16 : 32;
    const double v2[3] = {v[0], NAN, nb};
    const char *const s2[3] = {s[0], "", "8"};
    run_comp2(v2, s2, o);
  } else if (base == 2 && s[2][0]) {
    const double v2[3] = {NAN, NAN, v[2]};
    const char *const s2[3] = {"", s[0], s[2]};
    run_comp2(v2, s2, o);
  } else run_todec(v, s, o);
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

static const char *bitstr(ll x, int w) { /* 1101 0110 */
  char *b = tmpbuf();
  int k = 0;
  for (int i = w - 1; i >= 0 && k < 60; i--) { b[k++] = (char)('0' + ((x >> i) & 1)); if (i && i % 4 == 0) b[k++] = ' '; }
  b[k] = 0;
  return b;
}
static void run_comp2(const double *v, const char *const *s, Out *o) {
  NEED(is_int(v[2]) && v[2] >= 2 && v[2] <= 32, "Nombre de bits n : entier de 2 à 32.");
  int w = (int)v[2];
  ll lo = -(1LL << (w - 1)), hi = (1LL << (w - 1)) - 1, mask = (1LL << w) - 1;
  if (s[0][0]) {
    NEED(is_int(v[0]), "Décimal : un entier (négatif possible).");
    ll n = (ll)v[0];
    if (n < lo || n > hi) { outf(o, "! Sur %d bits : de %lld à %lld seulement (dépassement).\n", w, lo, hi); return; }
    outf(o, "= En hexadécimal\n");
    for (int i = (w + 3) / 4 - 1; i >= 0; i--) outf(o, "%c", "0123456789ABCDEF"[((n & mask) >> (4 * i)) & 15]);
    outf(o, "\nSur %d bits : de %lld à %lld.\n", w, lo, hi);
    {
      char bb[48];
      size_t k = 0;
      for (int i = w - 1; i >= 0; i--) { bb[k++] = (char)('0' + (((n & mask) >> i) & 1)); if (i && i % 4 == 0) bb[k++] = ' '; }
      bb[k] = 0;
      COPIE_BEGIN
      if (n >= 0) outf(W, "%lld ≥ 0 : on l'écrit en binaire et on complète à gauche par des 0 jusqu'à %d bits : %s.\n", n, w, bb);
      else outf(W, "|%lld| = %lld = %s sur %d bits.\nOn inverse les bits : %s\nOn ajoute 1 : %s\nVérification : 2^%d - %lld = %lld = %s en binaire.\n", n, -n, bitstr(-n, w), w,
                bitstr(~(-n) & mask, w), bb, w, -n, (1LL << w) + n, bb);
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
  outf(W, "%s = %lld en base 10 (sans signe).\n", bitstr(x, w), x);
  if (neg) outf(W, "Le bit de poids fort vaut 1 : le nombre est négatif, il vaut %lld - 2^%d = %lld.\n", x, w, x - (1LL << w));
  else outf(W, "Le bit de poids fort vaut 0 : le nombre est positif, il vaut %lld.\n", x);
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

/* Taux d'évolution : le taux en % (ou en décimal), le taux moyen, ou le CM (« CM = 1,25 »). */
static void ck_evol(Out *o, const double *v, const char *const *s) {
  const char *ans = s[4];
  double vd = v[0], va = v[1], n = s[3][0] ? v[3] : 1, cm = va / vd, t = cm - 1, T = t * 100, tm = (pow(cm, 1 / n) - 1) * 100;
  Ans A;
  if (ans_one(ans, &A) < 0) { ck_say(o, -1, NULL, "25 (pour 25 %) ; -3.5 ; cm=1.25"); return; }
  double u = A.x[0];
  int d = A.dec[0], pct = strchr(ans, '%') || strstr(ans, "pourcent"), r;
  if (strstr(ans, "CM") || strstr(ans, "cm") || strchr(ans, '*') || strstr(ans, "×")) {
    if ((r = ck_near(u, d, cm))) ck_say(o, r == 2 ? 2 : 3, NULL, NULL);
    else ck_say(o, 0, NULL, "CM = valeur d'arrivée / valeur de départ.");
  } else if ((r = ck_near(u, d, T)) || (!pct && (r = ck_near(u, d, t))) || (n > 1 && (r = ck_near(u, d, tm)))) ck_say(o, r == 2 ? 2 : 3, NULL, NULL);
  else if (n > 1 && vd * va > 0 && ck_near(u, d, T / n)) ck_say(o, 0, "taux additionnés au lieu de multipliés", "taux moyen = CM^(1/n) - 1 : des taux successifs se multiplient.");
  else if (ck_near(u, d, (va - vd) / va * 100)) ck_say(o, 0, "la mauvaise base", "on divise par la valeur de départ.");
  else if (ck_near(u, d, cm * 100)) ck_say(o, 0, "l'indice au lieu du taux", "taux = indice - 100.");
  else if (!pct && ck_near(u, d, cm)) ck_say(o, 0, "le CM au lieu du taux", "taux = CM - 1, puis × 100 pour l'avoir en %.");
  else if (ck_near(u, d, -T)) ck_say(o, 0, "le sens de la variation", "VA - VD : la valeur d'arrivée moins celle de départ.");
  else if (ck_near(u, d, va - vd)) ck_say(o, 0, "la variation absolue au lieu du taux", "le taux divise la variation par la valeur de départ.");
  else ck_say(o, 0, NULL, "t = (VA - VD) / VD × 100.");
}
/* Taux tapés dans le champ « taux % » : « 20 », « 20 -10 5 » (évolutions successives). Renvoie leur nombre, -1 si mal écrit. */
#define EV_MAX 12
static int ev_rates(const char *p, double *t) {
  int n = 0;
  while (*p) {
    while (*p == ' ' || *p == ';') p++;
    if (!*p) break;
    char tok[24];
    int k = 0;
    while (*p && *p != ' ' && *p != ';' && k < 23) tok[k++] = *p++;
    tok[k] = 0;
    if (k && tok[k - 1] == '%') tok[--k] = 0;
    double x = parse_number(tok);
    if (!isfinite(x) || n >= EV_MAX) return -1;
    t[n++] = x;
  }
  return n;
}
static const char *ev_pct(double t) { /* « +20 % », « -10 % » */
  char *b = tmpbuf();
  fmt(b, 64, "%s%s %%", t >= 0 ? "+" : "", VIRG(M(t)));
  return b;
}
/* Avec des taux : valeur d'arrivée (départ connu), valeur de départ (arrivée connue), ou taux global (rien d'autre). */
static double ev_res; /* le résultat principal, pour « ta réponse » */
static int ev_mode;   /* 0 : départ et arrivée ; 1 : on cherche l'arrivée ; 2 : le départ ; 3 : le taux global */
static void run_evol_rates(const double *t, int nt, const double *v, const char *const *s, Out *o) {
  double n = s[3][0] ? v[3] : 1;
  int hd = s[0][0] != 0, ha = s[1][0] != 0;
  NEED(!hd || (isfinite(v[0]) && fabs(v[0]) < 1e15), "Valeur de départ : un nombre (ou laisse vide pour la trouver).");
  NEED(!ha || (isfinite(v[1]) && fabs(v[1]) < 1e15), "Valeur d'arrivée : un nombre (ou laisse vide pour la trouver).");
  NEED(!(hd && ha), "Avec un taux, laisse vide la valeur à trouver (départ ou arrivée).");
  NEED(is_int(n) && n >= 1 && n <= 200, "Nombre d'années : entier de 1 à 200 (vide : 1).");
  NEED(nt == 1 || n == 1, "Plusieurs taux : laisse le nombre d'années vide (chaque taux compte pour une période).");
  for (int i = 0; i < nt; i++) NEED(t[i] > -100 && fabs(t[i]) < 1e6, "Une baisse ne peut pas dépasser 100 % (et un taux reste raisonnable).");
  double cm = 1;
  for (int i = 0; i < nt; i++) cm *= 1 + t[i] / 100;
  if (nt == 1 && n > 1) cm = pow(1 + t[0] / 100, n);
  double tg = (cm - 1) * 100;
  /* le CM écrit comme dans un exercice : 1,2 × 0,9 ou 1,03^10 */
  char cms[200];
  size_t m = 0;
  if (nt == 1 && n > 1) m = fmt(cms, sizeof cms, "%s^%s", VIRG(G(1 + t[0] / 100)), N(n));
  else for (int i = 0; i < nt && m < sizeof cms - 30; i++) m += fmt(cms + m, sizeof cms - m, "%s%s", i ? " × " : "", VIRG(G(1 + t[i] / 100)));
  outf(o, "= Les coefficients multiplicateurs\n");
  for (int i = 0; i < nt; i++) outf(o, "%s : CM = 1 %s %s/100 = %s\n", ev_pct(t[i]), t[i] < 0 ? "-" : "+", VIRG(N(fabs(t[i]))), VIRG(G(1 + t[i] / 100)));
  if (nt > 1 || n > 1) {
    outf(o, "= Le CM global\nDes évolutions successives : on multiplie les CM.\nCM global = %s %s %s\n", cms, EQ(cm), VIRG(G(cm)));
    outf(o, "Taux global = (CM - 1) × 100 %s %s\n", EQ(tg), ev_pct(tg));
    double sum = 0;
    for (int i = 0; i < nt; i++) sum += nt == 1 ? t[i] * n : t[i];
    if (fabs(sum - tg) > 1e-9) outf(o, "Piège : ce n'est pas %s (les taux ne s'additionnent pas).\n", ev_pct(sum));
  }
  outf(o, "Taux réciproque (pour revenir au départ) = 1/CM - 1 ≈ %s\n", ev_pct((1 / cm - 1) * 100));
  if (hd) {
    double vd = v[0], va = vd * cm;
    ev_mode = 1, ev_res = va;
    outf(o, "= La valeur d'arrivée\nVA = VD × CM = %s × %s %s %s\n", CP(vd), VIRG(G(cm)), EQ(va), VIRG(M(va)));
    COPIE_BEGIN
    if (nt > 1 || n > 1) outf(W, "Le coefficient multiplicateur global vaut CM = %s %s %s.\n", cms, EQ(cm), VIRG(G(cm)));
    else outf(W, "Une évolution de %s correspond à un coefficient multiplicateur CM = 1 %s %s/100 = %s.\n", ev_pct(t[0]), t[0] < 0 ? "-" : "+", VIRG(N(fabs(t[0]))), VIRG(G(cm)));
    outf(W, "La valeur d'arrivée vaut VA = VD × CM = %s × %s %s %s.\n", CP(vd), VIRG(G(cm)), EQ(va), VIRG(M(va)));
    COPIE_END
    answers(o, "! Valeur d'arrivée %s %s\nCM = %s, soit %s au total\n", EQ(va)[0] == '=' ? ":" : "≈", M(va), G(cm), ev_pct(tg));
  } else if (ha) {
    double va = v[1], vd = va / cm;
    ev_mode = 2, ev_res = vd;
    outf(o, "= La valeur de départ\nVA = VD × CM, donc VD = VA / CM = %s / %s %s %s\n", CP(va), VIRG(G(cm)), EQ(vd), VIRG(M(vd)));
    if (nt == 1 && n == 1 && va != 0)
      outf(o, "Piège : ce n'est pas %s %s %s %% de %s = %s (le pourcentage porte sur la valeur de départ, pas sur celle d'arrivée).\n",
           CP(va), t[0] >= 0 ? "-" : "+", VIRG(N(fabs(t[0]))), CP(va), VIRG(M(va * (1 - t[0] / 100))));
    COPIE_BEGIN
    if (nt > 1 || n > 1) outf(W, "Le coefficient multiplicateur global vaut CM = %s %s %s.\n", cms, EQ(cm), VIRG(G(cm)));
    else outf(W, "Une évolution de %s correspond à un coefficient multiplicateur CM = %s.\n", ev_pct(t[0]), VIRG(G(cm)));
    outf(W, "Comme VA = VD × CM, on a VD = VA / CM = %s / %s %s %s.\n", CP(va), VIRG(G(cm)), EQ(vd), VIRG(M(vd)));
    COPIE_END
    answers(o, "! Valeur de départ %s %s\nCM = %s ; vérification : %s × %s %s %s\n", EQ(vd)[0] == '=' ? ":" : "≈", M(vd), G(cm), M(vd), G(cm), EQ(vd), N(va));
  } else {
    ev_mode = 3, ev_res = tg;
    COPIE_BEGIN
    if (nt == 1 && n == 1)
      outf(W, "Une évolution de %s correspond à un CM = %s ; l'évolution réciproque vaut 1/%s - 1 ≈ %s.\n", ev_pct(t[0]), VIRG(G(cm)), VIRG(G(cm)), ev_pct((1 / cm - 1) * 100));
    else {
      outf(W, "Des évolutions successives : les coefficients multiplicateurs se multiplient, CM = %s %s %s.\n", cms, EQ(cm), VIRG(G(cm)));
      outf(W, "Le taux d'évolution global vaut (%s - 1) × 100 %s %s.\n", VIRG(G(cm)), EQ(tg), ev_pct(tg));
    }
    COPIE_END
    if (nt == 1 && n == 1) answers(o, "! CM = %s ; taux réciproque ≈ %s\n", G(cm), ev_pct((1 / cm - 1) * 100));
    else answers(o, "! Taux global : %s (CM = %s)\n", ev_pct(tg), G(cm));
  }
}
static void ck_evol_rates(Out *o, const double *t, int nt, const double *v, const char *const *s) {
  Ans A;
  if (ans_one(s[4], &A) < 0) { ck_say(o, -1, NULL, ev_mode == 3 ? "8 (pour 8 %) ou -3.5" : "216 ou 52.5"); return; }
  double u = A.x[0], n = s[3][0] ? v[3] : 1, sum = 0, cm = 1;
  int d = A.dec[0], r;
  for (int i = 0; i < nt; i++) sum += nt == 1 ? t[i] * n : t[i], cm *= 1 + t[i] / 100;
  if ((r = ck_near(u, d, ev_res))) { ck_say(o, r == 2 ? 2 : 3, NULL, NULL); return; }
  if (ev_mode == 3) {
    if (ck_near(u, d, sum)) ck_say(o, 0, "taux additionnés au lieu de multipliés", "on multiplie les CM, puis taux = (CM - 1) × 100.");
    else ck_say(o, 0, NULL, "CM global = produit des CM ; taux = (CM - 1) × 100.");
  } else if (ev_mode == 1) {
    if (ck_near(u, d, v[0] * (1 + sum / 100))) ck_say(o, 0, "taux additionnés au lieu de multipliés", "on multiplie les CM, puis VA = VD × CM.");
    else if (ck_near(u, d, ev_res - v[0])) ck_say(o, 0, "la variation au lieu de la valeur d'arrivée", "VA = VD × CM.");
    else ck_say(o, 0, NULL, "VA = VD × CM.");
  } else {
    if (nt == 1 && n == 1 && ck_near(u, d, v[1] * (1 - t[0] / 100))) ck_say(o, 0, "le pourcentage appliqué à la valeur d'arrivée", "on divise par le CM : VD = VA / CM.");
    else if (ck_near(u, d, v[1] * cm)) ck_say(o, 0, "multiplié au lieu de diviser", "VD = VA / CM.");
    else ck_say(o, 0, NULL, "VD = VA / CM.");
  }
}
static void run_evol_(const double *v, const char *const *s, Out *o);
static void run_evol(const double *v, const char *const *s, Out *o) {
  double t[EV_MAX];
  int nt = ev_rates(s[2], t);
  NEED(nt >= 0, "Taux en % : un nombre (20 pour +20 %, -10 pour -10 %), ou plusieurs séparés par des espaces.");
  ev_mode = 0;
  if (nt > 0) {
    run_evol_rates(t, nt, v, s, o);
    if (ev_mode && ck_want(o, s[4])) ck_evol_rates(o, t, nt, v, s);
    return;
  }
  run_evol_(v, s, o);
  if (ck_want(o, s[4])) ck_evol(o, v, s);
}
static void run_evol_(const double *v, const char *const *s, Out *o) {
  (void)s;
  double vd = v[0], va = v[1], n = s[3][0] ? v[3] : 1;
  NEED(isfinite(vd) && isfinite(va) && vd != 0, "Donne la valeur de départ (non nulle) et la valeur d'arrivée.");
  NEED(is_int(n) && n >= 1, "Nombre d'années (ou de périodes) : entier ≥ 1.");
  double cm = va / vd, t = cm - 1;
  outf(o, "= Évolution de %s à %s\n", N(vd), N(va));
  outf(o, "Variation absolue = VA - VD = %s\n", N(va - vd));
  outf(o, "Taux de variation = (VA-VD)/VD = %s/%s\n  %s %s %%\n", N(va - vd), N(vd), EQ(t * 100), M(t * 100));
  outf(o, "Coef. multiplicateur CM = VA/VD %s %s\n", EQ(cm), G(cm));
  outf(o, "Indice (base 100 au départ) %s %s\n", EQ(cm * 100), M(cm * 100));
  double tm = NAN;
  if (vd * va > 0) {
    outf(o, "Taux réciproque (retour) = 1/CM - 1\n  ≈ %s %%\n", M((1 / cm - 1) * 100));
    outf(o, "En clair : pour revenir à %s, il faudrait %s de %s %% : ce n'est pas le même pourcentage.\n", N(vd), cm > 1 ? "une baisse" : "une hausse", M(fabs(1 / cm - 1) * 100));
    if (n > 1) {
      tm = (pow(cm, 1 / n) - 1) * 100;
      outf(o, "= Sur %s ans : le TCAM\nTaux de croissance annuel moyen = CM^(1/n) - 1 = %s^(1/%s) - 1\n  ≈ %s %% par an\n", N(n), G(cm), N(n), M(tm));
      outf(o, "C'est le taux constant qui, répété %s fois, donne la même évolution. Ce n'est pas %s / %s = %s %% : les taux ne s'additionnent pas.\n", N(n), M(t * 100), N(n), M(t * 100 / n));
      outf(o, "Vérification : %s %% répété %s fois redonne × %s.\n", M(tm), N(n), G(pow(1 + tm / 100, n)));
    }
  }
  outf(o, "= Pour la copie\nTaux d'évolution : t = (%s - %s)/%s × 100 %s %s %%\n", CP(va), CPP(vd), CPP(vd), EQ(t * 100), VIRG(M(t * 100)));
  outf(o, "CM = %s/%s %s %s ; indice = %s\n", CP(va), CPP(vd), EQ(cm), VIRG(G(cm)), VIRG(M(cm * 100)));
  if (isfinite(tm)) outf(o, "TCAM : %s^(1/%s) - 1 ≈ %s, soit ≈ %s %% par an.\n", VIRG(G(cm)), N(n), VIRG(G(tm / 100)), VIRG(M(tm)));
  outf(o, "\"Entre [date 1] et [date 2], [la grandeur] a %s de %s %% : elle a été multipliée par %s.\"\n", t >= 0 ? "augmenté" : "baissé", VIRG(M(fabs(t) * 100)), VIRG(G(cm)));
  outf(o, "\"Base 100 en [date 1], l'indice vaut %s en [date 2].\"\n", VIRG(M(cm * 100)));
  if (cm >= 2) outf(o, "Multipliée par %s = hausse de %s %% (et non de %s %%).\n", G(cm), M(t * 100), M(cm * 100));
  if (isfinite(tm)) outf(o, "\"Entre [date 1] et [date 2], elle a %s en moyenne de %s %% par an.\"\n", tm >= 0 ? "augmenté" : "baissé", VIRG(M(fabs(tm))));
  outf(o, "= Rappel\nDes taux successifs se multiplient\n(via les CM), ils ne s'additionnent pas.\n");
  if (isfinite(tm)) answers(o, "! %s%s %% (CM = %s)\nTCAM ≈ %s %% par an, sur %s ans\n", t >= 0 ? "+" : "", M(t * 100), G(cm), M(tm), N(n));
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
#if defined(PLATFORM_DEVICE) && !defined(REVIA_SIM)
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
static const char *skip_def(const char *t) { /* « f(x) = 2x - 5 », « y = ... » -> « 2x - 5 » */
  const char *q = t;
  while (*q == ' ') q++;
  if (*q >= 'a' && *q <= 'z' && q[1] == '(' && q[2] && q[3] == ')') q += 4;
  else if (*q == 'y') q++;
  while (*q == ' ') q++;
  return q != t && *q == '=' ? q + 1 : t;
}
static int cas_parse(const char *s) {
  pp = s;
  skip();
  pp = skip_def(pp); /* « f(x) = 2x - 5 » ou « y = 2x - 5 » : on garde ce qui suit le = */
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
static double var_lo = NAN, var_hi = NAN; /* bornes affichées -∞ et +∞ (étude sur R) */
static const char *var_int(const VarSeg *g) {
  char *b = tmpbuf();
  size_t n = g->x0 == var_lo ? fmt(b, 64, "]-∞ ; ") : fmt(b, 64, "%s%s ; ", g->lo ? "]" : "[", M(g->x0));
  if (g->x1 == var_hi) fmt(b + n, 64 - n, "+∞[");
  else fmt(b + n, 64 - n, "%s%s", M(g->x1), g->hi ? "[" : "]");
  return b;
}
/* Sans bornes saisies, l'étude se fait sur [-10 ; 10] ; si f' garde le même signe (et f existe) bien au-delà,
   jusqu'à ±1000, le premier ou le dernier intervalle s'écrit avec -∞ ou +∞. */
static void var_infinite(int f, int df, const VarSeg *sg, int n, double a, double b) {
  static const double far[] = {1.5, 2, 5, 10, 30};
  int okl = n && sg[0].s && sg[0].s != 2 && sg[0].x0 == a, okr = n && sg[n - 1].s && sg[n - 1].s != 2 && sg[n - 1].x1 == b;
  for (unsigned k = 0; k < sizeof far / sizeof *far; k++) {
    double xl = a * far[k], xr = b * far[k], dl = ev(df, xl), dr = ev(df, xr);
    if (!isfinite(ev(f, xl)) || !(dl * sg[0].s > 0)) okl = 0;
    if (!isfinite(ev(f, xr)) || !(dr * sg[n - 1].s > 0)) okr = 0;
  }
  var_lo = okl ? a : NAN;
  var_hi = okr ? b : NAN;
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
  var_lo = var_hi = NAN; /* (bornes saisies : pas de ±∞) */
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
      if (!isfinite(v[1]) && !isfinite(v[2])) var_infinite(f, df0, sg, nsg, va, vb);
      DFact F;
      char dtx[120] = "", sgt[200] = "", ext[3][90];
      double rr[2];
      int fok = dfact(f, df0, &F), nrr = fok ? df_roots(&F, rr) : 0, ne = 0;
      if (fok) df_text(&F, dtx, sizeof dtx), df_sign_text(&F, sgt, sizeof sgt);
      outf(o, "= Les réponses\n! f'(x) = ");
      if (fok) outf(o, sgt[0] ? "%s\n%s.\n" : "%s\n", dtx, sgt);
      else {
        pr(o, df0);
        outf(o, "\n");
        if (poly(df0, pc) >= 0) {
          char t[200];
          Out w = {t, sizeof t, 0};
          t[0] = 0;
          pr(&w, df0);
          if (strcmp(t, pstr(pc))) outf(o, "Développé : f'(x) = %s\n", pstr(pc));
        }
      }
      int said = 0; /* le sens de variation, en une phrase (sans les morceaux où f n'existe pas) */
      for (int i = 0; i < nsg; i++)
        if (sg[i].s) outf(o, "%s%s sur %s", said++ ? ", " : "f ", var_word(sg[i].s), var_int(&sg[i]));
      if (said) outf(o, "\n");
      for (int i = 1; i < nsg && ne < 3; i++) /* extremums locaux, valeurs exactes si possible : « f(3) = 8e^(-1,5) + 5 » */
        if (sg[i - 1].s * sg[i].s == -1 && !sg[i].lo) {
          double x = sg[i].x0;
          const char *xs = NULL;
          char fv[80];
          for (int k = 0; k < nrr; k++) if (fabs(rr[k] - x) < 1e-6) xs = kstr(rr[k]), x = rr[k];
          if (!xs) xs = M(x);
          if (fok && df_fval(f, &F, x, fv, sizeof fv)) fmt(ext[ne], 90, "%s local en x = %s : f(%s) = %s ≈ %s", sg[i - 1].s > 0 ? "maximum" : "minimum", xs, xs, fv, M(ev(f, x)));
          else fmt(ext[ne], 90, "%s local en x %s %s : f(%s) %s %s", sg[i - 1].s > 0 ? "maximum" : "minimum", EQ(x), xs, xs, EQ(ev(f, x)), M(ev(f, x)));
          outf(o, "! %c%s\n", ext[ne][0] - 32, ext[ne] + 1);
          ne++;
        }
      outf(o, "= Pour la copie\nf est dérivable sur %s et f'(x) = ", nsg ? "son ensemble de définition" : "R");
      prv(o, df0);
      outf(o, ".\n");
      if (dtx[0]) { /* la forme factorisée, si elle diffère */
        char t[200];
        Out w = {t, sizeof t, 0};
        t[0] = 0;
        prv(&w, df0);
        if (strcmp(t, VS(dtx))) outf(o, "Donc f'(x) = %s.\n", VS(dtx));
        if (sgt[0]) outf(o, "%s.\n", VS(sgt));
      }
      for (int i = 0, k = 0; i < nsg; i++) {
        if (!sg[i].s) continue;
        if (sg[i].s == 2) outf(o, "Sur %s, f'(x) = 0, donc f est constante.\n", VS(var_int(&sg[i])));
        else outf(o, "Sur %s, f'(x) %s 0, donc f est %s.\n", VS(var_int(&sg[i])), sg[i].s > 0 ? ">" : "<", var_word(sg[i].s));
        if (i && sg[i - 1].s * sg[i].s == -1 && !sg[i].lo && k < ne) outf(o, "f' s'annule en changeant de signe : f admet un %s.\n", VS(ext[k++]));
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
    if (!isfinite(v[1]) && !isfinite(v[2])) outf(o, "(Étude sur [-10 ; 10] : change les bornes avec les champs de et à.)\n");
  }
}

/* Nom de la fonction tapé par l'élève : g, h... (la variable reste x). */
static int alpha_b(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (unsigned char)c >= 0x80; }
static char def_letter(const char *t) { /* « g(x) = ... » -> 'g' ; 0 sinon */
  while (*t == ' ') t++;
  if (!(*t >= 'a' && *t <= 'z' && *t != 'x' && t[1] == '(' && t[2] && t[3] == ')')) return 0;
  const char *q = t + 4;
  while (*q == ' ') q++;
  return *q == '=' ? *t : 0;
}
/* Lettre seule suivie de « ( » : g(3) (pas sin(, ni x(x+1)) ; h seulement si aucune autre, et si hok */
static char call_letter(const char *t, int hok, char skipl) {
  char hseen = 0;
  for (const char *p = t; *p; p++)
    if (*p >= 'a' && *p <= 'z' && p[1] == '(' && (p == t || !alpha_b(p[-1])) && *p != 'x' && *p != 'e' && *p != skipl) {
      if (*p != 'h') return *p;
      hseen = 1;
    }
  return hseen && hok ? 'h' : 0;
}
/* Les phrases du calculateur disent f : on les réécrit avec la lettre de l'élève (f seul, pas dans un mot ni Cf). */
static void fn_rename(Out *o, char L) {
  if (!L || L == 'f') return;
  for (size_t i = 0; i < o->len; i++)
    if (o->buf[i] == 'f' && (!i || !alpha_b(o->buf[i - 1])) && !alpha_b(o->buf[i + 1])) o->buf[i] = L;
}

/* « f(3+h) » avec f(x) = 2x - 5 -> « (2(3+h) - 5) » ; 0 si la place manque ou une parenthèse ne ferme pas.
   show : pour l'affichage, un nombre positif sans parenthèses et « × » après un nombre (2 × 1^2 - 1, 2 × (-3)). */
static int dev_subst(const char *in, const char *fx, char *out, size_t cap, int show, char L) {
  size_t n = 0;
  const char *in0 = in;
  while (*in) {
    if (in[0] == L && in[1] == '(' && (in == in0 || !alpha_b(in[-1]))) {
      const char *a = in + 2, *e = a;
      int depth = 1;
      while (*e && depth) { if (*e == '(') depth++; else if (*e == ')') depth--; if (depth) e++; }
      if (!*e) return 0;
      if (n + 1 >= cap) return 0;
      out[n++] = '(';
      for (const char *c = fx; *c; c++) {
        size_t need = *c == 'x' ? (size_t)(e - a) + 2 : 1;
        if (n + need + 2 >= cap) return 0;
        if (*c != 'x') { out[n++] = *c; continue; }
        int plain = a < e, neg = *a == '-' && a + 1 < e;
        for (const char *d = a; d < e; d++) {
          int dig = (*d >= '0' && *d <= '9') || *d == '.';
          plain &= dig;
          if (d > a) neg &= dig;
        }
        int let = show && e - a == 1 && *a >= 'a' && *a <= 'z'; /* f(h) : 2h^2, sans parenthèses */
        if (let) { out[n++] = *a; continue; }
        if (show && (plain || neg) && n && ((out[n - 1] >= '0' && out[n - 1] <= '9') || out[n - 1] == ')')) {
          if (n + 2 >= cap) return 0;
          out[n++] = '*'; /* (écrit « × » par dev_spaced) */
        }
        if (n + (size_t)(e - a) + 3 >= cap) return 0;
        if (!(show && plain)) out[n++] = '(';
        for (const char *d = a; d < e; d++) out[n++] = *d;
        if (!(show && plain)) out[n++] = ')';
      }
      out[n++] = ')';
      in = e + 1;
      continue;
    }
    if (n + 2 >= cap) return 0;
    out[n++] = *in++;
  }
  out[n] = 0;
  return 1;
}
/* « f(1+h)-f(1) » -> « f(1 + h) - f(1) » : espaces autour des + et - entre deux termes */
static void dev_spaced(const char *in, char *out, size_t cap) {
  size_t n = 0;
  char prev = 0;
  for (; *in && n + 4 < cap; in++) {
    if (*in == ' ') continue;
    if ((*in == '+' || *in == '-') && prev && !strchr("(^*/+-", prev)) { out[n++] = ' '; out[n++] = *in; out[n++] = ' '; }
    else if (*in == '*') { if (n + 6 >= cap) break; memcpy(out + n, " × ", 4); n += 4; }
    else out[n++] = *in;
    prev = *in;
  }
  out[n] = 0;
}
/* f(arg) écrit avec le remplacement : fx = 2x^2-x+3, arg = 1 -> « 2 × 1^2 - 1 + 3 » ; "" si impossible */
static const char *fx_show(const char *fx, const char *arg) {
  static char out[200];
  char call[64], d[256];
  fmt(call, sizeof call, "f(%s)", arg);
  out[0] = 0;
  if (dev_subst(call, fx, d, sizeof d, 1, 'f')) { d[strlen(d) - 1] = 0; dev_spaced(d + 1, out, sizeof out); }
  return out;
}
/* Les termes d'une somme, avec leur signe : (x + 1)^2 - 3(x - 2) -> +(x + 1)^2, -3(x - 2) */
static int sum_list(int e, int sg, int *t, int *sgn, int n) {
  if (n >= 8) return n;
  E x = ex[e];
  if (x.op == '+' || x.op == '-') return sum_list(x.b, x.op == '-' ? -sg : sg, t, sgn, sum_list(x.a, sg, t, sgn, n));
  t[n] = e, sgn[n] = sg;
  return n + 1;
}
static void dev_body(const char *const *s, const char *in, Out *o, char L) {
  int fx = L != 0;
  char lab[128], fs[128];
  dev_spaced(s[0], lab, sizeof lab);
  dev_spaced(s[1], fs, sizeof fs);
  cas_reset();
  int f = cas_parse(in);
  CAS_NEED(f);
  char sub[256];
  if (fx) { /* le remplacement écrit tel quel (le calcul formel, lui, simplifierait 2 × (-3) - 5 en -11) */
    char d[256];
    if (!dev_subst(s[0], s[1], d, sizeof d, 1, L)) fmt(d, sizeof d, "%s", in);
    size_t L = strlen(d), e = 1;
    int depth = 1;
    while (d[e] && depth) { depth += d[e] == '(' ? 1 : d[e] == ')' ? -1 : 0; if (depth) e++; }
    if (d[0] == '(' && e == L - 1) d[L - 1] = 0; /* A n'est qu'un f(...) : sans les parenthèses du remplacement */
    dev_spaced(d[0] == '(' && !d[L - 1] ? d + 1 : d, sub, sizeof sub);
    outf(o, "= Expression\nf(x) = %s. On remplace chaque x par ce qu'il y a entre les parenthèses :\n%s = %s\n", VS(fs), VS(lab), VS(sub));
  } else prl(o, "= Expression\nA = ", f, "\n");
  double c[PD];
  int dg = poly(f, c);
  NEED(dg >= 0, "Seulement les polynômes en x ou en h (pas de ln, e^x, √, ni de lettre au dénominateur), degré 8 au plus.");
  const char *A = fx ? VS(lab) : "A";
  outf(o, "= Développé et réduit\n%s = %s\n", A, pstr(c));
  if (dg > 0) {
    outf(o, "Degré %d.\n", dg);
    outf(o, "Méthode : on enlève les parenthèses (distributivité, identités remarquables), puis on regroupe les termes de même degré.\n");
    outf(o, "Vérification en %c = 1 : l'expression de départ et le résultat valent tous les deux %s.\n", VAR, CP(ev(f, 1)));
    if (dg == 2) outf(o, "Pour le factoriser : le calculateur Second degré, avec a = %s, b = %s, c = %s.\n", CP(c[2]), CP(c[1]), CP(c[0]));
  }
  char mid[200] = ""; /* l'étape développée, terme par terme, avant de réduire : x^2 + 2x + 1 - 3x + 6 */
  {
    int t[8], sg[8], n = sum_list(f, 1, t, sg, 0);
    size_t m = 0;
    for (int i = 0; i < n && n > 1 && m < sizeof mid - 60; i++) {
      double ci[PD];
      if (poly(t[i], ci) < 0) { m = 0; break; }
      for (int k = 0; k < PD; k++) ci[k] *= sg[i];
      const char *ps = pstr(ci);
      m += fmt(mid + m, sizeof mid - m, i == 0 ? "%s" : ps[0] == '-' ? " - %s" : " + %s", i && ps[0] == '-' ? ps + 1 : ps);
    }
    if (!m || !strcmp(mid, pstr(c))) mid[0] = 0;
  }
  COPIE_BEGIN
  size_t w0 = W->len;
  if (fx) outf(W, "%s = %s\n", A, VS(sub)); else { outf(W, "%s = ", A); prv(W, f); outf(W, "\n"); }
  if (mid[0]) outf(W, "%s = %s\n", A, VS(mid));
  char red[220];
  fmt(red, sizeof red, "%s = %s\n", A, VS(pstr(c)));
  if (strcmp(W->buf + w0, red)) outf(W, "%s", red); /* (déjà réduit : une seule ligne) */
  COPIE_END
  answers(o, "! %s = %s\n", A, pstr(c));
}
/* Développer : A en x ou en h ; avec f(x) au 2e champ, A peut contenir f(-3), f(3+h)... */
static void run_dev1(const char *const *s0, Out *o, char *pL) {
  const char *s[2] = {skip_def(s0[0]), skip_def(s0[1])};
  char in[256], D = def_letter(s0[1]), C = call_letter(s[0], s[1][0] != 0, 0);
  NEED(!D || !C || C == D, "La fonction du 2e champ n'a pas le même nom que dans A (ex : g(x) et g(3)).");
  char L = C;
  *pL = L ? L : 'f';
  int fx = L != 0;
  NEED(!fx || s[1][0], "Pour écrire f(-3) ou f(3+h), donne f(x) dans le 2e champ (ex : 2x-5).");
  NEED(!fx || !call_letter(s[0], 1, L), "Une seule fonction à la fois dans A.");
  NEED(!fx || !call_letter(s[1], 1, 0), "Dans le 2e champ, écris seulement l'expression de f(x) (ex : 2x-5).");
  NEED(fx ? dev_subst(s[0], s[1], in, sizeof in, 0, L) : fmt(in, sizeof in, "%s", s[0]) < sizeof in, "Saisie non comprise : vérifie les parenthèses.");
  int hx = 0, hh = 0;
  for (const char *c = in; *c; c++) hx |= *c == 'x', hh |= *c == 'h';
  NEED(L != 'h' || !hh, "Ta fonction s'appelle h, comme l'accroissement h : renomme-la (g par exemple).");
  NEED(!(hx && hh), "Une seule lettre à la fois : x ou h.");
  VAR = hh ? 'h' : 'x';
  dev_body(s, in, o, L);
  VAR = 'x';
}
static void run_dev(const double *v, const char *const *s0, Out *o) {
  (void)v;
  char L = 'f';
  run_dev1(s0, o, &L);
  fn_rename(o, L);
}

/* Une solution trouvée par dichotomie qui est en fait exacte : 2, -1/3, √2, ln(2), e. On ne garde la forme exacte que si
   f s'y annule vraiment (à 10^-10 près). */
static const char *exact_root(int f, double r) {
  char *b = tmpbuf();
  ll p, q;
  double c[3] = {round(r), NAN, NAN};
  if (to_frac(r, &p, &q) && q <= 100) c[1] = (double)p / (double)q;
  if (fabs(r) < 1e6 && is_int(round(r * r)) && round(r * r) > 1) c[2] = (r < 0 ? -1 : 1) * sqrt(round(r * r));
  for (int k = 0; k < 3; k++) {
    if (!isfinite(c[k]) || fabs(c[k] - r) > 1e-6 || !(fabs(ev(f, c[k])) < 1e-10)) continue;
    if (k < 2) return N(c[k]);
    fmt(b, 64, "%s√%s", r < 0 ? "-" : "", N(round(r * r)));
    return b;
  }
  for (int m = 1; m <= 3 && fabs(r) < 10; m++) /* e^(mx) = p/q : x = ln(p/q)/m */
    if (to_frac(exp(m * r), &p, &q) && q <= 20 && p <= 1000) {
      ll g = gcdll(p, q);
      p /= g, q /= g;
      double x = log((double)p / (double)q) / m;
      if (fabs(x - r) > 1e-6 || !(fabs(ev(f, x)) < 1e-10)) continue;
      size_t n = fmt(b, 64, q == 1 ? "ln(%lld)" : "ln(%lld/%lld)", p, q);
      if (m > 1) fmt(b + n, 64 - n, "/%d", m);
      return b;
    }
  if (r > 0 && is_int(round(log(r))) && fabs(log(r) - round(log(r))) < 1e-9 && fabs(ev(f, exp(round(log(r))))) < 1e-10) {
    fmt(b, 64, round(log(r)) == 1 ? "e" : "e^%s", N(round(log(r))));
    return b;
  }
  return NULL;
}
/* u (dec décimales tapées) est-il une solution de f(x) = 0 ? Exacte : f(u) ≈ 0. Approchée : f change de signe à moins
   d'une unité du dernier chiffre de u, et ce n'est pas un saut (pôle). 2 : exacte ; 1 : approchée ; 0 : non. */
static int ck_root(int f, double u, int dec) {
  double fu = ev(f, u);
  if (isfinite(fu) && fabs(fu) < 1e-9) return 2;
  if (dec <= 0) return 0;
  double lo = u - pow(10, -dec), hi = u + pow(10, -dec), flo = ev(f, lo), fhi = ev(f, hi);
  if (!isfinite(flo) || !isfinite(fhi) || flo * fhi > 0) return 0;
  for (int it = 0; it < 60; it++) { double m = (lo + hi) / 2, fm = ev(f, m); if (flo * fm <= 0) hi = m; else lo = m, flo = fm; }
  double r = (lo + hi) / 2;
  return fabs(ev(f, r)) < 1e-6 && ck_near(u, dec, r) ? 1 : 0;
}
/* Équation : les solutions (« x = 2 ou x = -3 », « aucune », « R »). Du 2nd degré : comme le trinôme. Sinon chaque
   valeur est remplacée dans l'équation, et on compte les solutions entre -100 et 100 comme le calcul. */
static void ck_equa(Out *o, const char *ans, const char *g, const char *d) {
  static const char ej[] = "x=2 ou x=-3 ; 2 -3 ; aucune ; tout", chk[] = "remplace x par ta valeur : les deux membres doivent être égaux.";
  Ans A;
  int n = ans_read(ans, &A, 0), all = !strcmp(ans, "R") || !strcmp(ans, "r") || strstr(ans, "= R") || strstr(ans, "=r") || strstr(ans, "= r") || strstr(ans, "tout"), r;
  cas_reset();
  int L = cas_parse(g), R = d[0] ? cas_parse(d) : num(0);
  if (L < 0 || R < 0) return;
  int f = mk('-', L, R);
  double c[PD];
  int dg = poly(f, c);
  if (dg == 0) { /* les x se simplifient : S = R ou S vide */
    int vrai = fabs(c[0]) < 1e-12;
    if (all || n == 0) ck_say(o, all == vrai ? 2 : 0, NULL, all == vrai ? NULL : "les x se simplifient : l'égalité qui reste est-elle vraie ?");
    else if (n > 0) ck_say(o, 0, NULL, "les x se simplifient : l'égalité qui reste est-elle vraie ?");
    else ck_say(o, -1, NULL, ej);
    return;
  }
  if (all) { ck_say(o, 0, NULL, chk); return; }
  if (n < 0) { ck_say(o, -1, NULL, ej); return; }
  if (dg == 2) { ck_secdeg(o, ans, c[2], c[1], c[0], 1); return; }
  if (dg == 1) {
    double x0 = -c[0] / c[1], w1 = c[0] / c[1], w2 = c[0] ? -c[1] / c[0] : NAN, w3 = -c[0] - c[1];
    if ((r = ck_set(&A, &x0, 1, NULL, NULL))) ck_say(o, r, NULL, NULL);
    else if (n == 1 && c[0] && ck_set(&A, &w1, 1, NULL, NULL)) ck_say(o, 0, "le signe en changeant de membre", "un terme qui passe de l'autre côté du = change de signe.");
    else if (n == 1 && ck_set(&A, &w2, 1, NULL, NULL)) ck_say(o, 0, "la division à l'envers", "ax = b donne x = b/a : on divise par le nombre devant x.");
    else if (n == 1 && c[1] != 1 && ck_set(&A, &w3, 1, NULL, NULL)) ck_say(o, 0, "une soustraction au lieu d'une division", "ax = b donne x = b/a : on divise par le nombre devant x.");
    else ck_say(o, 0, NULL, chk);
    return;
  }
  int good = 0, bad = 0, ej2 = 2, found = 0;
  for (int i = 0; i < A.n; i++) {
    int k = 0;
    for (int j = 0; j < i; j++) if (fabs(A.x[j] - A.x[i]) < 1e-9 * fmax(1, fabs(A.x[i]))) k = 1;
    if (k) continue; /* (la même valeur deux fois) */
    r = ck_root(f, A.x[i], A.dec[i]);
    if (r) good++, ej2 = r < ej2 ? r : ej2; else bad++;
  }
  double x0 = -100, f0 = ev(f, x0); /* les solutions entre -100 et 100, comme le calcul */
  for (int k = 1; k <= 4000; k++) {
    double x1 = -100 + k * 0.05, f1 = ev(f, x1);
    if (isfinite(f0) && isfinite(f1) && (f0 == 0 || f0 * f1 < 0)) {
      double lo = x0, hi = x1, flo = f0;
      for (int it = 0; it < 60 && f0 != 0; it++) { double m = (lo + hi) / 2, fm = ev(f, m); if (flo * fm <= 0) hi = m; else lo = m, flo = fm; }
      found += fabs(ev(f, f0 == 0 ? x0 : (lo + hi) / 2)) < 1e-6;
    }
    x0 = x1, f0 = f1;
  }
  if (bad) ck_say(o, 0, NULL, good ? "une de tes valeurs n'est pas solution : remplace chacune dans l'équation." : chk);
  else if (good < found) ck_say(o, 0, "il manque des solutions", "trace gauche - droite : chaque passage par 0 est une solution.");
  else if (!good && !found) ck_say(o, 2, NULL, "(aucune solution entre -100 et 100)");
  else ck_say(o, ej2, NULL, NULL);
}

static void run_equa_(const double *v, const char *const *s, Out *o);
static void run_equa(const double *v, const char *const *s, Out *o) {
  run_equa_(v, s, o);
  if (ck_want(o, s[2])) ck_equa(o, s[2], s[0], s[1]);
}
static void run_equa_(const double *v, const char *const *s, Out *o) {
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
      if (c[0] != 0) outf(W, "⇔ %s = %s\n", VS(lin3(c[1], 0, 0, "x", "", "")), CP(-c[0])); /* (sinon : même ligne que la précédente) */
      outf(W, "⇔ x = %s / %s\n⇔ x = %s\n", CP(-c[0]), CPP(c[1]), CP(x0));
      outf(W, "L'équation admet une unique solution : S = { %s }.\n", CP(x0));
      COPIE_END
      answers(o, "! x = %s\nS = { %s }\n", N(-c[0] / c[1]), N(-c[0] / c[1]));
      return;
    }
    outf(o, "On pose f(x) = (gauche) - (droite) : l'équation équivaut à f(x) = 0, du 2nd degré avec a = %s, b = %s, c = %s.\n", N(c[2]), N(c[1]), N(c[0]));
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
      /* « Les réponses » : seulement les solutions de l'équation tapée (le reste de l'étude du trinôme est plus bas) */
      char *hd = strstr(o->buf, "= Les réponses\n"), *bang = hd ? strstr(hd, "\n!") : NULL, *end = hd ? strstr(hd + 1, "\n= ") : NULL;
      if (hd && bang && end && bang < end) {
        char *l1 = bang + 1, *e1 = strchr(l1, '\n');
        char line[200];
        static const char from[] = "! f(x) = 0 pour x", head[] = "= Les réponses\n";
        int fx = !strncmp(l1, from, sizeof from - 1);
        if (fx) l1 += sizeof from - 1; /* « ! f(x) = 0 pour x = 2 » -> « ! x = 2 » */
        size_t n = fmt(line, sizeof line, fx ? "%s! x" : "%s", head), k = (size_t)(e1 - l1);
        if (n + k + 2 > sizeof line) k = sizeof line - n - 2;
        memcpy(line + n, l1, k);
        n += k;
        line[n++] = '\n';
        size_t old = (size_t)(end + 1 - hd);
        if (n <= old) {
          memmove(hd + n, end + 1, o->len - (size_t)(end + 1 - o->buf) + 1);
          memcpy(hd, line, n);
          o->len -= old - n;
        }
      }
    }
    return;
  }
  outf(o, "= Résolution approchée\n");
  if (dg > 2) outf(o, "Degré %d : pas de formule au lycée.\n", dg);
  outf(o, "On cherche où (gauche) - (droite) change de signe entre -100 et 100, puis on resserre par dichotomie.\n");
  int found = 0, approx = 0;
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
        const char *xr = exact_root(f, r);
        fmt_g(t, fabs(r) < 1e-10 ? 0 : r, 8);
        if (xr) outf(o, "- x = %s (en x = %s, gauche = droite exactement)\n", xr, xr);
        else outf(o, "- x ≈ %s\n", t), approx++;
        if (found < 6 && sl < sizeof sols - 24) sl += xr ? fmt(sols + sl, sizeof sols - sl, "%sx = %s", found ? " ; " : "", xr)
                                                         : fmt(sols + sl, sizeof sols - sl, "%sx ≈ %s", found ? " ; " : "", G(fabs(r) < 1e-10 ? 0 : r));
        found++;
      }
    }
    x0 = x1;
    f0 = f1;
  }
  COPIE_BEGIN
  if (found && !approx) outf(W, "À la calculatrice, on conjecture : %s.\nOn vérifie en remplaçant : gauche = droite pour chacune. Reste à justifier qu'il n'y en a pas d'autre (factorisation, variations...).\n", VS(sols));
  else {
    outf(W, found ? "À la calculatrice, on obtient des valeurs approchées des solutions : %s.\n" : "À la calculatrice, on ne trouve aucune solution entre -100 et 100.\n", VS(sols));
    outf(W, "On écrit dans la copie : \"à l'aide de la calculatrice, on conjecture que...\", sans prétendre à une valeur exacte.\n");
  }
  COPIE_END
  if (!found) { outf(o, "Aucune solution trouvée entre -100 et 100.\n"); answers(o, "! Aucune solution trouvée entre -100 et 100.\n"); }
  else {
    outf(o, "! %d solution%s trouvée%s (valeurs approchées).\n", found, found > 1 ? "s" : "", found > 1 ? "s" : "");
    answers(o, approx ? "! %s\n%d solution%s entre -100 et 100 (valeurs approchées).\n" : "! %s\n%d solution%s entre -100 et 100.\n", sols, found, found > 1 ? "s" : "");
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

/* Position de Cf et Cg dans le cas général (degré ≥ 3, e^x, ln, 1/x...) : signe de h = f - g par morceaux, comme pour
   les variations (var_segments avec f' remplacée par h), et les intersections là où h s'annule. */
static void relative_num(Out *o, int h) {
  VarSeg sg[12];
  double z[8];
  int n = var_segments(h, h, -10, 10, sg, 12), nz = roots_on(h, -10, 10, z, 8);
  var_infinite(h, h, sg, n, -10, 10);
  char up[160] = "", dn[160] = "", xs[120] = "";
  size_t lu = 0, ld = 0, lx = 0;
  for (int i = 0; i < n; i++) { /* intervalles ouverts, coupés aux points où les courbes se touchent */
    if (sg[i].s != 1 && sg[i].s != -1) continue;
    VarSeg t = sg[i];
    t.lo = t.hi = 1;
    for (int k = 0; k <= nz; k++) {
      if (k < nz && !(z[k] > t.x0 && z[k] < sg[i].x1)) continue;
      double x1 = t.x1;
      if (k < nz) t.x1 = z[k];
      if (sg[i].s == 1 && lu < 120) lu += fmt(up + lu, sizeof up - lu, "%s%s", lu ? " ∪ " : "", var_int(&t));
      if (sg[i].s == -1 && ld < 120) ld += fmt(dn + ld, sizeof dn - ld, "%s%s", ld ? " ∪ " : "", var_int(&t));
      if (k < nz) t.x0 = z[k], t.x1 = x1;
    }
  }
  int approx = 0;
  for (int i = 0; i < nz && lx < 90; i++) {
    const char *e = exact_root(h, z[i]);
    if (!e) approx = 1;
    lx += fmt(xs + lx, sizeof xs - lx, "%s%s", i ? " ; " : "", e ? e : G(z[i]));
  }
  for (int i = 0; i < n; i++) /* les intervalles ouverts : on ne garde pas les points où h s'annule */
    sg[i].lo = sg[i].hi = 1;
  COPIE_BEGIN
  outf(W, "On étudie le signe de h(x) = f(x) - g(x) = ");
  prv(W, h);
  outf(W, " (tableau de signes, à justifier : factorisation ou variations de h).\n");
  for (int i = 0; i < n; i++)
    if (sg[i].s == 1 || sg[i].s == -1) outf(W, "Sur %s, h(x) %s 0 : Cf est %s de Cg.\n", VS(var_int(&sg[i])), sg[i].s > 0 ? ">" : "<", sg[i].s > 0 ? "au-dessus" : "en dessous");
  if (nz) outf(W, "h(x) = 0 pour x %s %s : les courbes se coupent (ou se touchent) en ces points.\n", approx ? "≈" : "=", VS(xs));
  COPIE_END
  char ans[460];
  size_t la = 0;
  if (lu) la += fmt(ans + la, sizeof ans - la, "! Cf au-dessus de Cg sur %s\n", up);
  if (ld) la += fmt(ans + la, sizeof ans - la, "! Cf en dessous de Cg sur %s\n", dn);
  la += fmt(ans + la, sizeof ans - la, nz ? "Intersections en x %s %s%s\n" : "Aucune intersection%s%s%s\n", approx ? "≈" : "=", xs,
            var_lo == var_lo && var_hi == var_hi ? "" : nz ? " (cherchées sur [-10 ; 10])" : " sur [-10 ; 10]"); /* (NAN : pas d'infini) */
  answers(o, "%s", ans);
  var_lo = var_hi = NAN;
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
  int h = mk('-', f, g);
  double c[PD] = {0};
  int dh = df >= 0 && dg >= 0 ? poly(h, c) : -1;
  NEED(!perr, "Expression trop longue.");
  if (dh < 0 || dh > 3) { /* e^x, ln, 1/x, degré 4... : signe de f - g lu par morceaux */
    prl(o, "= Fonctions étudiées\nf(x) = ", f, "\n");
    prl(o, "g(x) = ", g, "\n");
    relative_num(o, h);
    return;
  }
  dg = dh;
  outf(o, "= Fonctions étudiées\n");
  prl(o, "f(x) = ", f, "\n");
  prl(o, "g(x) = ", g, "\n");
  outf(o, "= Différence\nPour comparer les courbes, on étudie h(x) = f(x) - g(x).\n");
  outf(o, "h(x) = %s\n", pstr(c));
  outf(o, "Si h(x)>0, Cf est au-dessus ; si h(x)<0, Cf est en dessous.\n");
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
    outf(o, "= Intersection\nh(x) = 0 ⇔ %s = %s ⇔ x = %s/%s = %s\n", lin3(c[1], 0, 0, "x", NULL, NULL), N(-c[0]), N(-c[0]), NP(c[1]), N(r));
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
      (void)xs;
      relative_num(o, h);
    }
    return;
  }
  double a = c[2], b = c[1], cc = c[0];
  double D = b*b - 4*a*cc;
  outf(o, "= Discriminant\nΔ = b² - 4ac = %s² - 4 × %s × %s = %s\n", NP(b), NP(a), NP(cc), N(D));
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
#ifndef SCRATCH_ON
TrigGraph trig_graph;
#endif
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

static void run_trigquad(const double *v, const char *const *s, Out *o);
static int iv_parse(const char *s, double *lo, double *hi, int *lc, int *hc);
static void run_trigsigne(const double *v, const char *const *s, Out *o);
static int ts_rel; /* 2 <, 3 ≤, 4 >, 5 ≥ : run_trigsigne donne aussi S (appelé par l'équation, inéquation trigo) */
/* Un coefficient lu sur des valeurs (donc à 1e-15 près) remis à sa valeur exacte : entier, fraction, ±√(p/q),
   ou r + s√n (n = 2, 3, 5, 6) ; str l'écrit (paren : un négatif à deux termes s'écrit -(2√3 - 2)). */
static double tq_snap(double q, char *str, size_t cap, int paren) {
  for (int d = 1; d <= 100; d++) if (fabs(q * d - round(q * d)) < 1e-9 * d) { q = round(q * d) / d; fmt(str, cap, "%s", kstr(q)); return q; }
  for (int d = 1; d <= 100; d++) if (fabs(q * q * d - round(q * q * d)) < 1e-9 * d) {
    q = (q < 0 ? -1 : 1) * sqrt(round(q * q * d) / d); fmt(str, cap, "%s", kstr(q)); return q; }
  static const int rad[] = {2, 3, 5, 6};
  for (int i = 0; i < 4; i++) for (int s2 = -20; s2 <= 20; s2++) {
    if (!s2) continue;
    double sv = s2 / 2.0, t = q - sv * sqrt(rad[i]);
    for (int d = 1; d <= 12; d++) if (fabs(t * d - round(t * d)) < 1e-9 * d) {
      t = round(t * d) / d;
      double v = t + sv * sqrt(rad[i]), av = v < 0 ? -1 : 1;
      double S = sv * av, T = t * av; /* |v| = S√n + T */
      char a_[24], b_[24];
      if (S == 1 || S == -1) fmt(a_, sizeof a_, S == 1 ? "√%d" : "-√%d", rad[i]);
      else fmt(a_, sizeof a_, "%s√%d", N(S), rad[i]);
      fmt(b_, sizeof b_, "%s", T == 0 ? "" : N(fabs(T)));
      char m[56];
      if (T == 0) fmt(m, sizeof m, "%s", a_);
      else if (S < 0) fmt(m, sizeof m, "%s - %s", b_, a_ + 1); /* 16 - 8√3 plutôt que -8√3 + 16 */
      else fmt(m, sizeof m, "%s %s %s", a_, T < 0 ? "-" : "+", b_);
      if (v < 0) fmt(str, cap, paren && T != 0 ? "-(%s)" : "-%s", m); else fmt(str, cap, "%s", m);
      return v;
    }
  }
  fmt(str, cap, "%s", kstr(q));
  return q;
}
/* a·cos²(x) + b·cos(x) + c (ou en sin) comparé à k : lu sur des valeurs, puis confié à la résolution par X = cos x
   (équation) ou au tableau de signes (inéquation). 0 si l'expression n'a pas cette forme. */
static int trig_quad(const double *v, const char *const *s, Out *o) {
  char buf[FIELD_LEN + 16];
  tx_prep(s[0], buf, sizeof buf);
  cas_reset();
  int r = cas_parse(buf);
  if (r < 0) return 0;
  static const double xs[] = {0.3, 1.2, 2.4, -0.3, -1.2, -2.4, 0.77, -2.9, 1.9};
  for (int f = 1; f <= 2; f++) {
    double g[3], e[3], q[3];
    for (int i = 0; i < 3; i++) g[i] = trig(f, xs[i]), e[i] = ev(r, xs[i]);
    if (!isfinite(e[0]) || !isfinite(e[1]) || !isfinite(e[2])) return 0;
    /* parabole par trois points (g ; e) : a g² + b g + c */
    double d01 = (e[1] - e[0]) / (g[1] - g[0]), d12 = (e[2] - e[1]) / (g[2] - g[1]);
    q[2] = (d12 - d01) / (g[2] - g[0]), q[1] = d01 - q[2] * (g[0] + g[1]), q[0] = e[0] - q[2] * g[0] * g[0] - q[1] * g[0];
    int ok = 1;
    for (int i = 3; i < 9 && ok; i++) { double G = trig(f, xs[i]), E = ev(r, xs[i]); ok = isfinite(E) && fabs(E - (q[2] * G * G + q[1] * G + q[0])) < 1e-7 * (1 + fabs(E)); }
    if (!ok) continue;
    for (int i = 0; i < 3; i++) if (fabs(q[i] - round(q[i])) < 1e-9) q[i] = round(q[i]);
    if (fabs(q[2]) < 1e-9) return 0;
    if (!(is_int(v[1]) && v[1] >= 1 && v[1] <= 5)) { outf(o, "! Signe : 1 pour =, 2 pour <, 3 pour ≤, 4 pour >, 5 pour ≥.\n"); return 1; }
    double K = cval(s[2]);
    if (!(isfinite(K) && fabs(K) < 1e6)) { outf(o, "! Écris le nombre k (ex : 0, 1/2, √(3)/2).\n"); return 1; }
    int rel = (int)v[1], custom = s[3][0] == '[' || s[3][0] == ']';
    if (!custom && !(is_int(v[3]) && v[3] >= 1 && v[3] <= 3)) { outf(o, "! Intervalle : 1 = R ; 2 = ]-π ; π] ; 3 = [0 ; 2π[ ; ou écris-le : [π ; 5π].\n"); return 1; }
    int iv = custom ? 4 : (int)v[3];
    { double l_, h_; int a_, b_;
      if (custom && iv_parse(s[3], &l_, &h_, &a_, &b_) != 1) { outf(o, "! Intervalle : deux bornes, la plus petite d'abord (ex : [-π ; 3π]).\n"); return 1; } }
    char A[64], B[64], C[64], F[2] = {(char)('0' + f), 0}, I[FIELD_LEN];
    q[2] = tq_snap(q[2], A, sizeof A, 1), q[1] = tq_snap(q[1], B, sizeof B, 0), q[0] = tq_snap(q[0] - K, C, sizeof C, 1) + K;
    fmt(I, sizeof I, "%s", custom ? s[3] : iv == 2 ? "]-π ; π]" : iv == 3 ? "[0 ; 2π[" : rel == 1 ? "" : "]-π ; π]");
    const char *s2[6] = {A, B, C, F, I, ""};
    double v2[6] = {q[2], q[1], q[0] - K, f, NAN, NAN};
    const char *fn = FN[f];
    static const char *const RS[] = {"", "=", "<", "≤", ">", "≥"};
    char sp[FIELD_LEN * 2];
    dev_spaced(s[0], sp, sizeof sp);
    outf(o, "= Du second degré en %s(x)\nOn résout %s %s %s, c'est-à-dire E(x) %s 0 avec E(x) = %s%s²(x)", fn, sp, RS[rel], kstr(K), RS[rel], q[2] == 1 ? "" : q[2] == -1 ? "-" : A, fn);
    if (q[1]) { const char *m = B + (B[0] == '-'); int par = strchr(m, ' ') != NULL;
      outf(o, " %s %s%s%s%s(x)", q[1] < 0 ? "-" : "+", par ? "(" : "", fabs(q[1]) == 1 ? "" : m, par ? ")" : "", fn); }
    if (q[0] - K) outf(o, " %s %s", q[0] - K < 0 ? "-" : "+", C + (C[0] == '-'));
    outf(o, ".\n");
    if (rel != 1 && iv == 1) outf(o, "Sur R, tout se répète tous les 2π : on étudie ]-π ; π], puis on ajoute 2kπ.\n");
    if (rel == 1) { run_trigquad(v2, s2, o); solver_graph("trigquad", v2, s2, o); }
    else { ts_rel = rel; run_trigsigne(v2, s2, o); ts_rel = 0; solver_graph("trigsigne", v2, s2, o); }
    return 1;
  }
  return 0;
}
/* x (dec décimales) est-il une solution ? Parmi les racines r du graphique, à per près (per = 0 : sans décalage). */
static int ck_troot(double x, int dec, double per) {
  const TrigGraph *g = &trig_graph;
  int best = 0;
  for (int i = 0; i < g->nr; i++) {
    double e = g->u.t.r[i] + (per > 0 ? per * round((x - g->u.t.r[i]) / per) : 0);
    int r = ck_near(x, dec, e);
    if (r > best) best = r;
  }
  return best;
}
/* Un nombre de la réponse : sa valeur et ses décimales (-1 : exact). */
static int ck_num(const char *w, double *x, int *dec) {
  while (*w == ' ') w++;
  *x = cval(w);
  const char *dot = strchr(w, '.');
  *dec = -1;
  if (dot) for (*dec = 0; isdigit((unsigned char)dot[*dec + 1]); (*dec)++) {}
  if (*dec == 0) *dec = -1;
  return isfinite(*x);
}
/* Inéquation : la réponse écrite avec x, « π/3<x<=π », « x<-π/3 ou x>π/3 », « x=0 » ; un côté sans borne va jusqu'au
   bout de l'intervalle d'étude [lo ; hi] (crochets lc, hc). Renvoie le nombre de morceaux, -1 si illisible. */
typedef struct { double lo, hi; signed char lc, hc, dl, dh; } CkPiece;
static int ans_ineq(const char *s, CkPiece *P, int max, double lo, double hi, int lc, int hc) {
  char t[FIELD_LEN + 4];
  size_t L = strlen(s);
  int n = 0;
  if (L >= sizeof t) return -1;
  memcpy(t, s, L + 1);
  for (char *p = t; *p;) {
    char *q = p;
    int k = 0;
    while (*q && !(k = ck_sep(t, q))) q++;
    char save = *q;
    *q = 0;
    char *opd[3] = {p, NULL, NULL}, *w = p;
    int no = 0, ge = 0, eqs[2] = {0, 0};
    while (*w == ' ') w++;
    if (*w) {
      if (n >= max) return -1;
      opd[0] = w;
      for (char *c = w; *c; c++) /* les signes : < <= > >= (≤ et ≥ aussi) ; chaque opérande devient une chaîne */
        if (*c == '<' || *c == '>' || !strncmp(c, "≤", 3) || !strncmp(c, "≥", 3)) {
          if (no >= 2) return -1;
          int big = *c == '>' || !strncmp(c, "≥", 3), uni = (unsigned char)*c == 0xE2, eq = uni || c[1] == '=', len = uni ? 3 : 1 + (c[1] == '=');
          if (no && big != ge) return -1;
          ge = big, eqs[no] = eq;
          memset(c, 0, (size_t)len);
          opd[++no] = c + len, c += len - 1;
        }
      CkPiece c = {lo, hi, (signed char)lc, (signed char)hc, -1, -1};
      int xi = -1, dd;
      double val;
      for (int i = 0; i <= no; i++) { char *e = opd[i]; while (*e == ' ') e++; size_t m = strlen(e); while (m && e[m - 1] == ' ') e[--m] = 0; opd[i] = e; if (!strcmp(e, "x")) xi = i; }
      if (no == 0) { /* x = a : un point */
        char *e = strchr(w, '=');
        if (!e || !ck_num(e + 1, &val, &dd)) return -1;
        c.lo = c.hi = val, c.lc = c.hc = 1, c.dl = c.dh = (signed char)dd;
      } else {
        if (xi < 0 || (no == 2 && xi != 1)) return -1;
        for (int i = 0; i <= no; i++) {
          if (i == xi) continue;
          if (!ck_num(opd[i], &val, &dd)) return -1;
          int before = i < xi, low = before != ge, eq = eqs[before ? i : i - 1]; /* a < x : a est la borne du bas ; a > x : du haut */
          if (low) c.lo = val, c.lc = (signed char)eq, c.dl = (signed char)dd;
          else c.hi = val, c.hc = (signed char)eq, c.dh = (signed char)dd;
        }
      }
      P[n++] = c;
    }
    *q = save;
    p = *q ? q + k : q;
  }
  for (int i = 1; i < n; i++) for (int j = i; j > 0 && P[j].lo < P[j - 1].lo; j--) { CkPiece x = P[j]; P[j] = P[j - 1]; P[j - 1] = x; }
  return n;
}
/* Équation, inéquation trigo : les solutions (familles α + 2kπ sur R, liste sur un intervalle) ou l'ensemble d'une
   inéquation écrit avec x. Tout est comparé aux racines et aux morceaux que le calcul a rangés dans le graphique. */
static void ck_trigeq(Out *o, const double *v, const char *const *s) {
  const TrigGraph *g = &trig_graph;
  const char *ans = s[4];
  if (!g->on || g->kind != GR_TRIG) { ck_say(o, -2, NULL, "Je vérifie les équations comme cos(x) = k, sin(2x) < k ou sin²(x) = k."); return; }
  int custom = s[3][0] == '[' || s[3][0] == ']', iv = custom ? 4 : (int)v[3], rel = g->rel, nr = g->nr;
  double P = (g->f == 3 ? PI : 2 * PI) / fabs(g->a);
  char per[48];
  fmt(per, sizeof per, "%s", kper(P));
  if (rel != 1) { /* inéquation */
    if (iv == 1) { ck_say(o, -2, NULL, "Pour vérifier une inéquation, choisis l'intervalle 2 ou 3."); return; }
    int lc = iv == 2 ? 0 : iv == 3 ? 1 : s[3][0] == '[', hc = iv == 2 ? 1 : iv == 3 ? 0 : s[3][strlen(s[3]) - 1] == ']';
    CkPiece S[8];
    int n = ans_ineq(ans, S, 8, g->lo, g->hi, lc, hc), ok = n == g->np, wr = 0, bd = 0, ej = 2;
    if (n < 0) { ck_say(o, -1, NULL, "π/3<x<=π ; x<-π/3 ou x>π/3"); return; }
    for (int i = 0; i < n && ok; i++)
      for (int e = 0; e < 2 && ok; e++) {
        double want = e ? g->u.t.phi[i] : g->u.t.plo[i], got = e ? S[i].hi : S[i].lo;
        int r = ck_near(got, e ? S[i].dh : S[i].dl, want), root = ck_troot(want, -1, 0) == 2;
        int cl = g->u.t.plo[i] == g->u.t.phi[i] ? 1 : root ? rel == 3 || rel == 5 : fabs(want - g->lo) < 1e-9 ? lc : fabs(want - g->hi) < 1e-9 ? hc : 0;
        if (!r) { ok = 0; break; }
        if (r < ej) ej = r;
        if ((e ? S[i].hc : S[i].lc) != cl) { if (root) wr = cl ? 2 : 1; else bd = 1; }
      }
    if (ok && !wr && !bd) ck_say(o, ej, NULL, NULL);
    else if (ok && wr == 1) ck_say(o, 0, "une borne fermée au lieu d'ouverte", "avec < ou >, les solutions de l'égalité sont exclues : crochet ouvert (< et non <=).");
    else if (ok && wr == 2) ck_say(o, 0, "une borne ouverte au lieu de fermée", "avec ≤ ou ≥, les solutions de l'égalité sont incluses : crochet fermé (<=).");
    else if (ok) ck_say(o, 0, "une borne de l'intervalle d'étude", "regarde si l'intervalle d'étude contient ses bornes ([ ou ]).");
    else ck_say(o, 0, NULL, "coupe l'intervalle aux solutions de l'égalité, puis teste une valeur dans chaque morceau.");
    return;
  }
  Ans A;
  int n = ans_read(ans, &A, 1), fam = 0, bad = 0, miss = 0, ej = 2, r;
  if (n < 0) { ck_say(o, -1, NULL, iv == 1 ? "π/3+2kπ -π/3+2kπ" : "-π/3 π/3"); return; }
  for (int i = 0; i < n; i++) fam |= A.per[i] > 0;
  static const char second[] = "deux familles : cos u = cos α donne u = α ou u = -α ; sin u = sin α donne u = α ou u = π - α.";
  if (nr == 0) { ck_say(o, n ? 0 : 2, NULL, n ? "remplace x par ta valeur : l'égalité doit être vraie." : NULL); return; }
  if (n == 0) { ck_say(o, 0, NULL, "repère k sur le cercle : abscisse pour cos, ordonnée pour sin."); return; }
  if (iv != 1) { /* sur un intervalle : la liste des solutions */
    if (fam) { ck_say(o, -1, NULL, "-π/3 π/3 (les solutions dans l'intervalle, sans k)"); return; }
    int hit, badv, out = 0, degr = 1;
    if ((r = ck_set(&A, g->u.t.r, nr, &hit, &badv))) { ck_say(o, r, NULL, NULL); return; }
    for (int i = 0; i < n; i++) {
      int in = 0;
      for (int j = 0; j < nr; j++) in |= ck_near(A.x[i], A.dec[i], g->u.t.r[j]) > 0;
      if (!in && ck_troot(A.x[i], A.dec[i], P)) out = 1;
      degr &= ck_troot(A.x[i] * PI / 180, A.dec[i] > 0 ? A.dec[i] + 2 : -1, P) > 0 && !strstr(ans, "π");
    }
    if (out) ck_say(o, 0, "une solution hors de l'intervalle", "ajoute ou enlève des tours (2π) pour revenir dans l'intervalle.");
    else if (degr) ck_say(o, 0, "des degrés au lieu de radians", "réponds en radians, avec π.");
    else if (!badv && hit < nr) ck_say(o, 0, "il manque des solutions", g->f != 3 ? second : "tan revient tous les π : regarde tout l'intervalle.");
    else ck_say(o, 0, NULL, "remplace x par ta valeur : l'égalité doit être vraie.");
    return;
  }
  /* sur R : chaque point de la réponse, sur quelques tours, est-il une solution ? et chaque solution est-elle donnée ? */
  double W = fmax(2 * P, 4 * PI), wlo = g->lo - W, whi = g->hi + W;
  for (int i = 0; i < n; i++) {
    if (A.per[i] == 0) { r = ck_troot(A.x[i], A.dec[i], P); if (!r) bad++; else if (r < ej) ej = r; continue; }
    for (double t = ceil((wlo - A.x[i]) / A.per[i]), k = 0; A.x[i] + t * A.per[i] <= whi && k < 400; t++, k++) {
      r = ck_troot(A.x[i] + t * A.per[i], A.dec[i], P);
      if (!r) bad++; else if (r < ej) ej = r;
    }
  }
  for (int j = 0; j < nr; j++)
    for (double m = ceil((wlo - g->u.t.r[j]) / P), k = 0; g->u.t.r[j] + m * P <= whi && k < 400; m++, k++) {
      double e = g->u.t.r[j] + m * P;
      int got = 0;
      for (int i = 0; i < n && !got; i++) got = ck_near(A.per[i] > 0 ? A.x[i] + A.per[i] * round((e - A.x[i]) / A.per[i]) : A.x[i], A.dec[i], e) > 0;
      miss += !got;
    }
  int degr = !fam && !strstr(ans, "π");
  for (int i = 0; i < n && degr; i++) degr = ck_troot(A.x[i] * PI / 180, A.dec[i] > 0 ? A.dec[i] + 2 : -1, P) > 0;
  char h[96];
  if (!bad && !miss) ck_say(o, ej, NULL, NULL);
  else if (!fam && !bad) { fmt(h, sizeof h, "sur R, chaque solution revient : ajoute + %s.", per); ck_say(o, 0, "l'oubli de + 2kπ", h); }
  else if (!bad) ck_say(o, 0, g->f != 3 && nr >= 2 ? "l'oubli de la seconde famille" : "il manque des solutions", g->f != 3 ? second : "tan revient tous les π.");
  else if (!miss) { fmt(h, sizeof h, "des valeurs en trop : la période est %s.", per); ck_say(o, 0, "la période", h); }
  else if (degr) ck_say(o, 0, "des degrés au lieu de radians", "réponds en radians, avec π.");
  else ck_say(o, 0, NULL, "remplace x par ta valeur : l'égalité doit être vraie.");
}
static void run_trigeq_(const double *v, const char *const *s, Out *o);
static void run_trigeq(const double *v, const char *const *s, Out *o) {
  run_trigeq_(v, s, o);
  if (ck_want(o, s[4])) ck_trigeq(o, v, s);
}
static void run_trigeq_(const double *v, const char *const *s, Out *o) {
  TrigExpr T;
  trig_graph.on = 0;
  if (!tx_parse(s[0], &T) && trig_quad(v, s, o)) return;
  NEED(tx_parse(s[0], &T), "Écris une expression en sin, cos ou tan, comme sin²(x), 2cos²(x) + cos(x) - 1 ou 2sin(x) + 1.");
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
  if (!any && rel == 1) outf(W, "Pour tout réel x, -1 ≤ %s ≤ 1 : il n'y a pas de solution.\n", gu);
  else if (!any) /* inéquation sans point frontière : vraie partout, ou nulle part */
    outf(W, "Pour tout réel x, -1 ≤ %s ≤ 1 : l'égalité n'est jamais atteinte, et l'inégalité est %s sur %s.\n", gu,
         np ? "toujours vraie" : "toujours fausse", I_s);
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


/* Degrés et radians, et la mesure principale (dans ]-π ; π]) avec le nombre de tours enlevés. */
/* un angle en degrés écrit en radians exacts : 33° -> 11π/60, 22.5° -> π/8 (sinon pi_frac) */
static const char *degpi(double dg) {
  ll p, q = 1;
  if (fabs(dg - round(dg)) < 1e-9) p = (ll)round(dg);
  else if (!to_frac(dg, &p, &q) || q > 100) return pi_frac(dg * PI / 180);
  if (p == 0) return "0";
  q *= 180;
  ll g = gcdll(p < 0 ? -p : p, q); p /= g; q /= g;
  char *b = tmpbuf(), num[24];
  if (p == 1) fmt(num, sizeof num, "π"); else if (p == -1) fmt(num, sizeof num, "-π"); else fmt(num, sizeof num, "%lldπ", p);
  if (q == 1) fmt(b, 64, "%s", num); else fmt(b, 64, "%s/%lld", num, q);
  return b;
}
#define PF(x) VIRG(deg ? degpi((x) * 180 / PI) : pi_frac(x))
static double princ(double r) { /* mesure principale, dans ]-π ; π] */
  double p = r - round(r / (2 * PI)) * 2 * PI;
  if (p <= -PI + 1e-9) p += 2 * PI;
  if (p > PI + 1e-9) p -= 2 * PI;
  return fabs(p) < 1e-12 ? 0 : p;
}
static int same_pt(double a, double b) { return fabs(remainder(a - b, 2 * PI)) < 1e-7; }
/* « 0 2π π -π » ou « π/2 ; -π/2 » : les angles un par un (0 si un seul) ; -1 si trop ou illisible */
#define TRIG_MAX 12
static int trig_split(const char *s, double *r, char tok[][24]) {
  int n = 0, semi = strchr(s, ';') != NULL;
  while (*s) {
    while (*s == ' ' || *s == ';') s++;
    if (!*s) break;
    size_t k = 0;
    while (*s && *s != ';' && (semi || *s != ' ')) { if (k >= 23 || n >= TRIG_MAX) return -1; tok[n][k++] = *s++; }
    while (k && tok[n][k - 1] == ' ') k--;
    tok[n][k] = 0;
    r[n] = cval(tok[n]);
    if (!isfinite(r[n]) || fabs(r[n]) >= 1e7) return -2 - n;
    n++;
  }
  return n;
}
/* Les symétries du cercle entre deux points images (un réel et son opposé, π - x, π + x) */
static const char *trig_sym(double a, double b) {
  char *t = tmpbuf();
  size_t n = 0;
  t[0] = 0;
  if (same_pt(a, -b)) n += fmt(t + n, 64 - n, "l'axe des abscisses");
  if (same_pt(a, PI - b)) n += fmt(t + n, 64 - n, "%sl'axe des ordonnées", n ? " et à " : "");
  if (same_pt(a, PI + b)) fmt(t + n, 64 - n, "%sO", n ? " et à " : "");
  return t;
}
static void run_trigmulti(int deg, const double *r0, char tok[][24], int n, Out *o) {
  double r[TRIG_MAX], p[TRIG_MAX];
  for (int i = 0; i < n; i++) r[i] = deg ? r0[i] * PI / 180 : r0[i], p[i] = princ(r[i]);
  char A[700];
  size_t na = 0;
  A[0] = 0;
  outf(o, "= Mesures principales\nOn enlève des tours complets (2π) pour arriver dans ]-π ; π] : deux réels qui diffèrent de 2kπ ont le même point image.\n");
  for (int i = 0; i < n; i++) {
    ll kk = (ll)round((r[i] - p[i]) / (2 * PI));
    if (kk) outf(o, "%s%s = %s %s %lld × 2π\n", tok[i], deg ? "°" : "", PF(p[i]), kk > 0 ? "+" : "-", kk > 0 ? kk : -kk);
    else outf(o, "%s%s : déjà dans ]-π ; π]\n", tok[i], deg ? "°" : "");
    na += fmt(A + na, sizeof A - na, "%s%s%s → %s\n", i ? "" : "Mesure principale de chaque angle :\n", tok[i], deg ? "°" : "", PF(p[i]));
    if (na >= sizeof A) na = sizeof A - 1;
  }
  outf(o, "= Sur le cercle\n");
  for (int i = 0; i < n; i++) {
    int j = 0;
    while (j < i && !same_pt(p[j], p[i])) j++;
    if (j < i) continue; /* point déjà décrit */
    double cs = fabs(cos(p[i])) < 1e-12 ? 0 : cos(p[i]), sn = fabs(sin(p[i])) < 1e-12 ? 0 : sin(p[i]);
    const char *nm = fabs(p[i]) < 1e-9 ? " = I" : fabs(p[i] - PI / 2) < 1e-9 ? " = J" : fabs(p[i] - PI) < 1e-9 ? " = I'" : fabs(p[i] + PI / 2) < 1e-9 ? " = J'" : "";
    outf(o, "%s : point (%s ; %s)%s", PF(p[i]), VIRG(kstr(cs)), VIRG(kstr(sn)), nm);
    int same = 0;
    for (int k = i + 1; k < n; k++) if (same_pt(p[k], p[i])) outf(o, "%s%s", same++ ? ", " : ", image aussi de ", tok[k]);
    if (same) { /* les réels qui tombent sur ce point */
      char L[160];
      size_t nl = fmt(L, sizeof L, "Même point image : %s", tok[i]);
      for (int k = i + 1; k < n; k++) if (same_pt(p[k], p[i])) nl += fmt(L + nl, sizeof L - nl, " ; %s", tok[k]);
      if (nl < sizeof L) na += fmt(A + na, sizeof A - na, "%s\n", L);
      if (na >= sizeof A) na = sizeof A - 1;
    }
    outf(o, "\n");
  }
  int first[TRIG_MAX], nf = 0; /* un réel par point image */
  for (int i = 0; i < n; i++) {
    int j = 0;
    while (j < nf && !same_pt(p[first[j]], p[i])) j++;
    if (j == nf) first[nf++] = i;
  }
  int ns = 0;
  for (int fi = 0; fi < nf; fi++)
    for (int fj = fi + 1, i = first[fi], j; fj < nf && ns < 6; fj++) {
      j = first[fj];
      const char *sy = trig_sym(p[i], p[j]);
      if (!*sy) continue;
      if (!ns++) outf(o, "= Symétries\n-x : axe des abscisses ; π - x : axe des ordonnées ; π + x : centre O.\n");
      outf(o, "%s et %s : symétriques par rapport à %s.\n", tok[i], tok[j], sy);
      if (ns <= 3) na += fmt(A + na, sizeof A - na, "! %s et %s : symétriques par rapport à %s\n", tok[i], tok[j], sy);
      if (na >= sizeof A) na = sizeof A - 1;
    }
  outf(o, "= Sur ta feuille (à la main)\nTrace le cercle de centre O et de rayon 1, place I(1 ; 0) et J(0 ; 1). Pour chaque mesure principale, pars de I et tourne dans le sens direct (inverse des aiguilles d'une montre) si elle est positive, dans l'autre sens sinon.\nRepères : π/2 = un quart de tour (J), π = un demi-tour (I'), π/4 = la moitié de l'angle IOJ, π/6 et π/3 = son tiers et ses deux tiers.\n");
  COPIE_BEGIN
  outf(W, "On ramène chaque réel dans ]-π ; π] en enlevant des tours complets (2π) :\n");
  for (int i = 0; i < n; i++) {
    ll kk = (ll)round((r[i] - p[i]) / (2 * PI));
    if (kk) outf(W, "%s%s = %s %s %lld × 2π, donc son point image est celui de %s.\n", VIRG(tok[i]), deg ? "°" : "", PF(p[i]), kk > 0 ? "+" : "-", kk > 0 ? kk : -kk, PF(p[i]));
    else outf(W, "%s%s est déjà dans ]-π ; π].\n", VIRG(tok[i]), deg ? "°" : "");
  }
  for (int fi = 0, ns2 = 0; fi < nf; fi++)
    for (int fj = fi + 1, i = first[fi], j; fj < nf && ns2 < 3; fj++) {
      j = first[fj];
      if (!*trig_sym(p[i], p[j])) continue;
      ns2++;
      if (same_pt(p[i], -p[j])) outf(W, "%s et %s ont des images symétriques par rapport à l'axe des abscisses, car cos(-x) = cos(x) et sin(-x) = -sin(x).\n", VIRG(tok[i]), VIRG(tok[j]));
      else if (same_pt(p[i], PI - p[j])) outf(W, "%s et %s ont des images symétriques par rapport à l'axe des ordonnées, car cos(π - x) = -cos(x) et sin(π - x) = sin(x).\n", VIRG(tok[i]), VIRG(tok[j]));
      else outf(W, "%s et %s ont des images symétriques par rapport à O, car cos(π + x) = -cos(x) et sin(π + x) = -sin(x).\n", VIRG(tok[i]), VIRG(tok[j]));
    }
  COPIE_END
  answers(o, "%s", A);
}
/* Radians, mesure principale : la mesure principale d'un angle (en radians, dans ]-π ; π]), ou sa conversion. */
static void ck_trigconv(Out *o, const double *v, const char *const *s) {
  double rr[TRIG_MAX];
  char tok[TRIG_MAX][24];
  if (trig_split(s[0], rr, tok) >= 2) { ck_say(o, -2, NULL, "Un seul angle à la fois pour vérifier ta réponse."); return; }
  int deg = v[1] == 2, d, r;
  double a = cval(s[0]), x = deg ? a * PI / 180 : a, p = princ(x), pd = p * 180 / PI;
  Ans A;
  if (ans_read(s[2], &A, 0) != 1) { ck_say(o, -1, NULL, "π/6 ; -5π/6 ; 3π/4"); return; }
  double u = A.x[0], tour = strstr(s[2], "π") || !deg ? 2 * PI : 360, pp = tour == 360 ? pd : p;
  d = A.dec[0];
  int pi = strstr(s[2], "π") != NULL;
  if ((r = ck_near(u, d, p))) ck_say(o, r, NULL, NULL);
  else if (!pi && (r = ck_near(u, d, deg ? pd : a * 180 / PI))) ck_say(o, r == 2 ? 2 : 3, NULL, deg ? "En radians, on l'écrit avec π." : "C'est la conversion en degrés.");
  else if (!pi && !deg && ck_near(u, d, pd)) ck_say(o, 0, "des degrés au lieu de radians", "la mesure principale s'écrit en radians, avec π.");
  else if (ck_near(u, d, pp + tour * round((u - pp) / tour)))
    ck_say(o, 0, fabs(u + tour / 2) < 1e-9 ? "la borne -π (exclue)" : "une mesure hors de ]-π ; π]", fabs(u + tour / 2) < 1e-9 ? "]-π ; π] : -π est exclu, π est inclus." : "enlève ou ajoute des tours (2π) jusqu'à être dans ]-π ; π].");
  else ck_say(o, 0, NULL, "enlève des tours complets de 2π : il reste un angle de ]-π ; π].");
}
static void run_trigconv_(const double *v, const char *const *s, Out *o);
static void run_trigconv(const double *v, const char *const *s, Out *o) {
  run_trigconv_(v, s, o);
  if (ck_want(o, s[2])) ck_trigconv(o, v, s);
}
static void run_trigconv_(const double *v, const char *const *s, Out *o) {
  {
    double rr[TRIG_MAX];
    char tok[TRIG_MAX][24];
    int n = trig_split(s[0], rr, tok);
    NEED(n != -1, "12 angles au plus, séparés par des espaces (ex : 0 2π π/4).");
    if (n < -1) { outf(o, "! Angle n° %d non compris : %s (ex : 37π/6, -5π/4, 150).\n", -1 - n, tok[-2 - n]); return; }
    if (n >= 2) {
      NEED(is_int(v[1]) && (v[1] == 1 || v[1] == 2), "Unité : 1 = radians ; 2 = degrés.");
      run_trigmulti(v[1] == 2, rr, tok, n, o);
      return;
    }
  }
  double a = cval(s[0]);
  NEED(isfinite(a) && fabs(a) < 1e7, "Écris l'angle (ex : 37π/6, -5π/4, 150).");
  NEED(is_int(v[1]) && (v[1] == 1 || v[1] == 2), "Unité : 1 = radians ; 2 = degrés.");
  int deg = v[1] == 2;
  double r = deg ? a * PI / 180 : a, d = deg ? a : a * 180 / PI;
  outf(o, "= Conversion\n! π rad = 180°\n");
  if (deg) outf(o, "%s° = %s × π/180 = %s rad %s %s rad\n", CP(a), CP(a), PF(r), EQ(r), VIRG(G(r)));
  else outf(o, "%s rad = %s × 180/π %s %s°\n", PF(r), PF(r), EQ(d), VIRG(G(d)));
  /* mesure principale : r - 2kπ dans ]-π ; π] */
  double k = round(r / (2 * PI)), p = r - k * 2 * PI;
  if (p <= -PI + 1e-9) { p += 2 * PI; k -= 1; }
  if (p > PI + 1e-9) { p -= 2 * PI; k += 1; }
  ll kk = (ll)k;
  outf(o, "= Mesure principale\nOn enlève des tours complets (2π) pour arriver dans ]-π ; π].\n");
  if (kk == 0) outf(o, "%s est déjà dans ]-π ; π].\n", PF(r));
  else outf(o, "%s = %s %s %lld × 2π\n", PF(r), PF(p), kk > 0 ? "+" : "-", kk > 0 ? kk : -kk);
  if ((deg || is_pi_frac(r)) && kk) {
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
  outf(o, "! Mesure principale : %s rad (%s°)\n", PF(p), VIRG(G(p * 180 / PI)));
  double cs = cos(p), sn = sin(p);
  if (fabs(cs) < 1e-12) cs = 0;
  if (fabs(sn) < 1e-12) sn = 0;
  outf(o, "= Sur le cercle\nLe point image M a pour coordonnées M(cos x ; sin x), les mêmes que pour %s :\ncos = %s ; sin = %s\n", PF(p), VIRG(kstr(cs)), VIRG(kstr(sn)));
  {
    int ax = fabs(p) < 1e-9 || fabs(fabs(p) - PI / 2) < 1e-9 || fabs(p - PI) < 1e-9;
    if (fabs(p) < 1e-9) outf(o, "C'est le point I(1 ; 0).\n");
    else if (fabs(p - PI / 2) < 1e-9) outf(o, "C'est le point J(0 ; 1).\n");
    else if (fabs(p + PI / 2) < 1e-9) outf(o, "C'est le point J'(0 ; -1), en bas.\n");
    else if (fabs(p - PI) < 1e-9) outf(o, "C'est le point I'(-1 ; 0), à gauche.\n");
    else outf(o, "Position : %s %s (cos %s 0 et sin %s 0).\n", sn > 0 ? "en haut" : "en bas", cs > 0 ? "à droite" : "à gauche", cs > 0 ? ">" : "<", sn > 0 ? ">" : "<");
    double t = fabs(p) > PI / 2 ? PI - fabs(p) : fabs(p), t12 = t * 12 / PI;
    int rem = fabs(t12 - round(t12)) < 1e-9 && (round(t12) == 2 || round(t12) == 3 || round(t12) == 4); /* π/6, π/4, π/3 */
    if (!ax && !rem) outf(o, strchr(kstr(cs), '.') || strchr(kstr(sn), '.') ? "Ce n'est pas une valeur remarquable : cos et sin sont des valeurs approchées (calculatrice en radians).\n"
                                                         : "Ce n'est pas une valeur remarquable du cours, mais cos et sin ont ici une valeur exacte (hors programme).\n");
    if (!ax && rem) {
      char T[24];
      fmt(T, sizeof T, "%s", PF(t));
      if (p > 0 && p < PI / 2) outf(o, "%s est dans ]0 ; π/2[ : on lit directement les valeurs remarquables.\n", T);
      else if (p > 0) outf(o, "On se ramène à t = %s de ]0 ; π/2[ : %s = π - t, et cos(π - t) = -cos t ; sin(π - t) = sin t.\n", T, PF(p));
      else if (p > -PI / 2) outf(o, "On se ramène à t = %s de ]0 ; π/2[ : %s = -t, et cos(-t) = cos t ; sin(-t) = -sin t.\n", T, PF(p));
      else outf(o, "On se ramène à t = %s de ]0 ; π/2[ : %s = -π + t, et cos(-π + t) = -cos t ; sin(-π + t) = -sin t.\n", T, PF(p));
      outf(o, "Avec cos t = %s et sin t = %s, on retrouve cos = %s et sin = %s.\n", kstr(cos(t)), kstr(sin(t)), kstr(cs), kstr(sn));
    }
    double p1 = p, n1 = p;
    while (p1 <= 1e-9) p1 += 2 * PI;
    while (n1 >= -1e-9) n1 -= 2 * PI;
    outf(o, "= Tous les réels qui ont ce point pour image\nOn enroule la droite des réels autour du cercle : un tour mesure 2π, donc x et x + 2kπ (k entier) tombent sur le même point.\n");
    outf(o, "! %s + 2kπ, k ∈ Z\nDeux réels positifs : %s et %s.\n", PF(p), PF(p1), PF(p1 + 2 * PI));
    outf(o, "Deux réels négatifs : %s et %s.\n", PF(n1), PF(n1 - 2 * PI));
    outf(o, "= Longueur d'arc\nLe cercle a pour rayon 1 et pour périmètre 2π : la longueur de l'arc IM vaut la mesure de l'angle IOM en radians.\nIci : %s %s %s (le plus court chemin de I à M).\n", PF(fabs(p)), EQ(fabs(p)), VIRG(G(fabs(p))));
    outf(o, "= Points symétriques\nImage de -x (%s) : symétrique de M par rapport à l'axe des abscisses.\n", PF(princ(-p)));
    outf(o, "Image de π - x (%s) : symétrique de M par rapport à l'axe des ordonnées.\n", PF(princ(PI - p)));
    outf(o, "Image de π + x (%s) : symétrique de M par rapport à O.\n", PF(princ(PI + p)));
    outf(o, "Plusieurs angles d'un coup : tape-les séparés par des espaces (ex : 0 2π -π 3π/4).\n");
  }
  COPIE_BEGIN
  if (deg) outf(W, "%s° = %s × π / 180 rad = %s rad.\n", VS(N(a)), VS(N(a)), PF(r));
  else outf(W, "%s rad = %s × 180 / π degrés = %s°.\n", PF(r), PF(r), VS(G(d)));
  if (kk) outf(W, "%s = %s %s %lld × 2π, et %s ∈ ]-π ; π], donc la mesure principale est %s.\n", PF(r), PF(p), kk > 0 ? "+" : "-", kk > 0 ? kk : -kk, PF(p), PF(p));
  else outf(W, "%s ∈ ]-π ; π], c'est donc sa mesure principale.\n", PF(r));
  outf(W, "Le point image M(%s ; %s) est aussi l'image de tous les réels %s + 2kπ, k ∈ Z.\n", VS(kstr(cs)), VS(kstr(sn)), PF(p));
  COPIE_END
  if (!(deg || is_pi_frac(r)) && kk) { /* un angle sans π (ex : 2013) : la mesure principale s'écrit 2013 - 640π */
    char e[64];
    fmt(e, sizeof e, "%s %s %lldπ ≈ %s", N(r), kk > 0 ? "-" : "+", 2 * (kk > 0 ? kk : -kk), G(p));
    answers(o, "! %s rad = %s° ; mesure principale %s\n", N(r), G(d), e);
  } else answers(o, "! %s rad = %s° ; mesure principale %s\nMême point que %s + 2kπ ; cos = %s ; sin = %s\n", PF(r), VIRG(G(d)), PF(p), PF(p), VIRG(kstr(cs)), VIRG(kstr(sn)));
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
static void run_trigquad(const double *v, const char *const *s, Out *o) { /* (appelé par trig_quad : v = a, b, c exacts) */
  double a = v[0], b = v[1], c = v[2], lo = 0, hi = 0;
  int f = (int)v[3], lc = 1, hc = 1, custom = iv_parse(s[4], &lo, &hi, &lc, &hc) == 1; /* (vide : R) */
  const char *fn = f == 1 ? "cos" : "sin";
  double D = b * b - 4 * a * c;
  char eq[160]; /* « 2X² + 9X + 4 » */
  {
    size_t m = 0;
    const char *ka = s[0]; /* (écrits exactement par trig_quad : 2√3 - 2, -(√3 + 1)...) */
    m += fmt(eq + m, sizeof eq - m, "%sX²", a == 1 ? "" : a == -1 ? "-" : ka);
    if (b) { const char *kb = s[1] + (s[1][0] == '-'); int par = strchr(kb, ' ') != NULL;
      m += fmt(eq + m, sizeof eq - m, " %s %s%s%sX", b < 0 ? "-" : "+", par ? "(" : "", fabs(b) == 1 ? "" : kb, par ? ")" : ""); }
    if (c) m += fmt(eq + m, sizeof eq - m, " %s %s", c < 0 ? "-" : "+", s[2] + (s[2][0] == '-'));
  }
  outf(o, "= On pose X = %s(x)\nL'équation devient %s = 0, avec X dans [-1 ; 1].\n", fn, eq);
  char Ds[64]; /* Δ exact, même avec des racines : 16 - 8√3 */
  tq_snap(D, Ds, sizeof Ds, 0);
  int Dap = strchr(Ds, '.') != NULL;
  outf(o, "= Le trinôme en X\nΔ = b² - 4ac %s %s\n", Dap ? "≈" : "=", Ds);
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
  outf(W, "Δ %s %s", Dap ? "≈" : "=", VS(Ds));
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
static void run_trigsigne(const double *v, const char *const *s, Out *o) { /* (appelé par trig_quad : v = a, b, c exacts) */
  double a = v[0], b = v[1], c = v[2], lo = 0, hi = 2 * PI;
  int f = (int)v[3], lc = 1, hc = 1;
  const char *fn = f == 1 ? "cos" : "sin";
  iv_parse(s[4], &lo, &hi, &lc, &hc);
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
    char Ds[64];
    tq_snap(D, Ds, sizeof Ds, 0);
    outf(o, "Trinôme en X : Δ = b² - 4ac %s %s\n", strchr(Ds, '.') ? "≈" : "=", Ds);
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
        if (iv_in(xx, lo, hi, lc, hc) && !dup && nz < 46) z[nz++] = xx;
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
  signed char sgs[50];
  outf(o, "= Le tableau de signes\n");
  for (int i = 0; i + 1 < np; i++) {
    double m = (pt[i] + pt[i + 1]) / 2, F = f == 1 ? cos(m) : sin(m), e = a * F * F + b * F + c;
    int sg = e > 0 ? 1 : -1;
    sgs[i] = (signed char)sg;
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
  char S[400] = "";
  if (ts_rel) { /* l'inéquation E(x) < 0, ≤ 0, > 0 ou ≥ 0 : les morceaux du bon signe, les zéros si large */
    int strict = ts_rel == 2 || ts_rel == 4, want = ts_rel <= 3 ? -1 : 1;
    double Elo = a * pow(f == 1 ? cos(lo) : sin(lo), 2) + b * (f == 1 ? cos(lo) : sin(lo)) + c;
    double Ehi = a * pow(f == 1 ? cos(hi) : sin(hi), 2) + b * (f == 1 ? cos(hi) : sin(hi)) + c;
    size_t n = 0;
    int open = 0;
    for (int i = 0; i < np; i++) {
      int L = i > 0 && sgs[i - 1] == want, R = i + 1 < np && sgs[i] == want; /* morceaux à gauche et à droite de pt[i] */
      int zero = i == 0 ? fabs(Elo) < 1e-9 : i == np - 1 ? fabs(Ehi) < 1e-9 : 1;
      int incl = i == 0 ? lc && (!zero || !strict) : i == np - 1 ? hc && (!zero || !strict) : !strict;
      char P[40];
      fmt(P, sizeof P, "%s", pi_frac(pt[i]));
      if (open && L && R && incl && zero) continue; /* le zéro entre deux morceaux gardés (≤, ≥) : on continue */
      if (open && L) { n += fmt(S + n, sizeof S - n, "%s%s", P, incl ? "]" : "["); open = 0; }
      if (R) { n += fmt(S + n, sizeof S - n, "%s%s%s ; ", n ? " ∪ " : "", incl ? "[" : "]", P); open = 1; }
      else if (!L && zero && incl) n += fmt(S + n, sizeof S - n, "%s{%s}", n ? " ∪ " : "", P);
      if (n >= sizeof S - 40) break;
    }
    if (!n) fmt(S, sizeof S, "aucune solution");
    outf(o, "= L'inéquation\nE(x) %s 0 sur %s : %s\n! S = %s\n", (const char *[]){"", "", "<", "≤", ">", "≥"}[ts_rel], ivc,
         want < 0 ? "on garde les signes -" : "on garde les signes +", S);
  }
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
  if (ts_rel) outf(W, "Donc, sur %s : S = %s.\n", ivc, S);
  COPIE_END
  if (ts_rel) answers(o, "! Sur %s : S = %s\nSignes : %s\n", ivc, S, row);
  else answers(o, "! Signes : %s\n%s%s%s%s%s%s", row, lp ? "E(x) > 0 sur " : "", lp ? pos : "", lp ? "\n" : "", ln ? "E(x) < 0 sur " : "", ln ? neg : "", ln ? "\n" : "");
}


/* cos et sin d'un angle qui dépend d'un entier n (2nπ, (2n+1)π, nπ/2...) : on remplace n par 0, 1, 2 pour lire
   θ = aπ + b·nπ, puis on regarde les cas selon le reste de n (le cercle ne tourne que par demi-tours ou quarts de tour). */
/* θ = aπ + b·nπ lu dans le texte (n remplacé par 0, 1, 2) ; renvoie la période P en n (le point revient au même endroit
   tous les P pas), -1 si mal écrit, -2 si n n'est pas au premier degré, 0 si b n'est pas une fraction simple. */

/* Génère une fonction Python avec for et montre son exécution terme par terme.
   Le modèle est u(0)=u0 et u(n+1)=a*u(n)+b. */

/* Étude de la limite d'une suite affine u(n+1)=a*u(n)+b. */

/* ---------- Économie : coûts, recette, bénéfice ----------
   Écrits pour un élève qui débute : chaque résultat est suivi d'une phrase \"En clair\". */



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




static void run_equil(const double *v, const char *const *s, Out *o) {
  (void)s;
  double a = v[0], b = v[1], c = v[2], dd = v[3], pt = v[4];
  NEED(isfinite(a) && isfinite(b) && isfinite(c) && isfinite(dd), "Remplis a, b, c et d (demande Qd = a - b×P, offre Qo = c + d×P).");
  outf(o, "= Les deux courbes\nDemande : Qd = %s\nOffre : Qo = %s\n", lin3(a, -b, 0, "", "P", NULL), lin3(c, dd, 0, "", "P", NULL));
  NEED(b + dd != 0, "b + d = 0 : les deux droites sont parallèles, pas d'équilibre.");
  double P = (a - c) / (b + dd), Q = a - b * P;
  outf(o, "= Prix d'équilibre\nOn cherche P tel que Qd = Qo :\n");
  outf(o, "%s = %s\n", lin3(a, -b, 0, "", "P", NULL), lin3(c, dd, 0, "", "P", NULL));
  outf(o, "%s - %s = (%s + %s) × P\n", N(a), NP(c), N(b), NP(dd));
  outf(o, "P = %s / %s\n", N(a - c), N(b + dd));
  outf(o, "! P* = %s\n", N(P));
  outf(o, "= Quantité d'équilibre\nQ* = %s - %s × %s = %s\n", N(a), N(b), NP(P), N(Q));
  outf(o, "! Q* = %s\n", N(Q));
  if (P < 0 || Q < 0) outf(o, "Attention : un prix ou une quantité négatifs n'ont pas de sens ici. Vérifie les signes de a, b, c, d.\n");
  outf(o, "Vérification : Qd = %s et Qo = %s %s %s × %s = %s : c'est bien la même quantité.\n", N(Q), N(c), dd < 0 ? "-" : "+", N(fabs(dd)), NP(P), N(c + dd * P));
  outf(o, "Dépense des acheteurs = P* × Q* = %s\n", N(P * Q));
  COPIE_BEGIN
  outf(W, "À l'équilibre, la quantité demandée est égale à la quantité offerte :\n%s = %s\n", VS(lin3(a, -b, 0, "", "P", NULL)), VS(lin3(c, dd, 0, "", "P", NULL)));
  outf(W, "⇔ %s = %s ⇔ P* = %s.\n", VS(lin3(b + dd, 0, 0, "P", "", NULL)), CP(a - c), CP(P));
  outf(W, "On remplace dans la demande : Q* = %s - %s × %s = %s.\n", CP(a), CP(b), CPP(P), CP(Q));
  outf(W, "Le prix d'équilibre est %s et la quantité échangée %s.\n", CP(P), CP(Q));
  COPIE_END
  answers(o, P < 0 || Q < 0 ? "! P* = %s ; Q* = %s\nUn prix ou une quantité négatifs : pas d'équilibre réaliste (vérifie les signes).\n"
                            : "! Prix d'équilibre P* = %s ; quantité Q* = %s\nÀ ce prix, offre = demande.\n", N(P), N(Q));
  if (isfinite(pt)) {
    double qd = a - b * pt, qo = c + dd * pt;
    outf(o, "= Au prix P = %s\nQd = %s ; Qo = %s\n", N(pt), N(qd), N(qo));
    if (fabs(qd - qo) < 1e-9) outf(o, "C'est le prix d'équilibre.\n");
    else if (qo > qd) outf(o, "! Excédent d'offre : %s unités en trop.\nLes vendeurs ne vendent pas tout : le prix va baisser.\n", N(qo - qd));
    else outf(o, "! Pénurie (excès de demande) : il manque %s unités.\nTrop d'acheteurs : le prix va monter.\n", N(qd - qo));
  }
}

/* ---------- Bases (Seconde) : pour reprendre confiance ---------- */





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
  outf(o, "= Pour la copie\nValeur réelle = %s / %s%s %s %s.\n", VIRG(M(val)), isfinite(ind) ? VIRG(M(ind)) : VIRG(M(cm)), isfinite(ind) ? " × 100" : "", EQ(r), VIRG(M(r)));
  outf(o, "\"En euros constants, c'est-à-dire une fois la hausse des prix enlevée, %s euros courants valent %s euros de l'année de base.\"\n", VIRG(M(val)), VIRG(M(r)));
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

/* SES : coûts, recette et profit à partir d'un tableau (quantités et coûts totaux), prix de marché donné :
   CT, CF, CV, coût moyen (unitaire), CVM, Cm, RT, Rm, profit et profit marginal, profit maximal (Rm = Cm),
   seuil de rentabilité (minimum du CM) et seuil de fermeture (minimum du CVM). */
static void run_prod(const double *v, const char *const *s, Out *o) {
  double q[16], ct[16];
  int n = parse_list(s[0], q, 16), k = parse_list(s[1], ct, 16);
  double p = v[2], cfin = v[3], ci = v[4];
  NEED(n >= 2, "Quantités : au moins 2 valeurs, séparées par des espaces (ex : 0 1 2 3 4).");
  NEED(k == n, "Il faut autant de coûts totaux que de quantités (une colonne CT pour chaque q).");
  NEED(isfinite(p) && p >= 0 && p < 1e12, "Prix de vente d'une unité : un nombre positif (le prix du marché).");
  NEED(!s[3][0] || (isfinite(cfin) && cfin >= 0 && cfin < 1e12), "Coût fixe : un montant ≥ 0 (ou laisse vide).");
  NEED(!s[4][0] || (isfinite(ci) && ci >= 0 && ci < 1e12), "CI par unité : un nombre positif (ou laisse vide).");
  for (int i = 0; i < n; i++) NEED(isfinite(q[i]) && q[i] >= 0 && isfinite(ct[i]) && ct[i] >= 0 && ct[i] < 1e12, "Quantités et coûts : des nombres positifs.");
  for (int i = 1; i < n; i++) NEED(q[i] > q[i - 1], "Les quantités doivent être rangées dans l'ordre croissant.");
  int has0 = q[0] == 0;
  NEED(!(has0 && s[3][0]) || fabs(cfin - ct[0]) < 1e-9 * fmax(1, ct[0]), "Le coût fixe est déjà le CT pour q = 0 : laisse le champ CF vide, ou corrige-le.");
  double cf = has0 ? ct[0] : s[3][0] ? cfin : NAN;
  int hcf = isfinite(cf);
  if (hcf) for (int i = 0; i < n; i++) NEED(ct[i] >= cf - 1e-9, "Le coût total ne peut pas être plus petit que le coût fixe.");
  int best = 0, cmin = -1, vmin = -1;
  for (int i = 0; i < n; i++) {
    if (p * q[i] - ct[i] > p * q[best] - ct[best] + 1e-9) best = i;
    if (q[i] > 0 && (cmin < 0 || ct[i] / q[i] < ct[cmin] / q[cmin] - 1e-9)) cmin = i;
    if (hcf && q[i] > 0 && (vmin < 0 || (ct[i] - cf) / q[i] < (ct[vmin] - cf) / q[vmin] - 1e-9)) vmin = i;
  }
  double pmax = p * q[best] - ct[best], cmm = cmin >= 0 ? ct[cmin] / q[cmin] : NAN, cvm = vmin >= 0 ? (ct[vmin] - cf) / q[vmin] : NAN;
  int tie = best + 1 < n && fabs((p * q[best + 1] - ct[best + 1]) - pmax) < 1e-9;

  outf(o, "= Le tableau\n");
  for (int i = 0; i < n; i++) {
    outf(o, "q = %s : CT = %s", N(q[i]), M(ct[i]));
    if (hcf) outf(o, " (CF %s, CV %s)", M(cf), M(ct[i] - cf));
    if (q[i] > 0) outf(o, " ; CM = %s", M(ct[i] / q[i]));
    if (hcf && q[i] > 0) outf(o, " ; CVM = %s", M((ct[i] - cf) / q[i]));
    if (i) outf(o, " ; Cm = %s", M((ct[i] - ct[i - 1]) / (q[i] - q[i - 1])));
    outf(o, " ; RT = %s ; profit = %s", M(p * q[i]), M(p * q[i] - ct[i]));
    if (i) outf(o, " ; profit marginal = %s", M(((p * q[i] - ct[i]) - (p * q[i - 1] - ct[i - 1])) / (q[i] - q[i - 1])));
    outf(o, "\n");
  }
  outf(o, "= Les formules\n");
  outf(o, "* Coût total (CT) = coût fixe (CF) + coût variable (CV). Le CF ne dépend pas de q (loyer, machines) : c'est le CT pour q = 0.\n");
  outf(o, "* Coût moyen ou coût unitaire (CM) = CT / q : le coût d'une unité en moyenne.\n");
  outf(o, "* Coût variable moyen (CVM) = CV / q.\n");
  outf(o, "* Coût marginal (Cm) = variation du CT / variation de q : le coût d'une unité de plus.\n");
  outf(o, "* Recette totale (RT) = prix × q. Recette marginale (Rm) : ce que rapporte une unité de plus ; en concurrence, Rm = prix = %s.\n", M(p));
  outf(o, "* Profit = RT - CT. Profit marginal = Rm - Cm : ce que rapporte en plus (ou coûte) une unité de plus.\n");

  outf(o, "= La quantité qui rapporte le plus\n");
  outf(o, "On produit une unité de plus tant qu'elle rapporte au moins ce qu'elle coûte : tant que Rm ≥ Cm (profit marginal ≥ 0).\n");
  for (int i = 1; i < n; i++) {
    double cm = (ct[i] - ct[i - 1]) / (q[i] - q[i - 1]);
    outf(o, "- de %s à %s : Cm = %s %s Rm = %s : %s\n", N(q[i - 1]), N(q[i]), M(cm), cm < p ? "<" : cm > p ? ">" : "=", M(p),
         cm < p ? "on y gagne" : cm > p ? "on y perd" : "ni gain ni perte");
  }
  if (tie) outf(o, "! Profit maximal = %s pour q = %s ou %s (Cm = Rm entre les deux)\n", M(pmax), N(q[best]), N(q[best + 1]));
  else outf(o, "! Profit maximal = %s pour q = %s\n", M(pmax), N(q[best]));
  outf(o, "Calcul : profit = RT - CT = %s × %s - %s = %s.\n", M(p), N(q[best]), M(ct[best]), M(pmax));
  if (pmax < 0) outf(o, "Le profit reste négatif : l'entreprise perd de l'argent même à son meilleur niveau (le prix est trop bas).\n");

  outf(o, "= Seuil de rentabilité\n");
  if (cmin >= 0) {
    outf(o, "L'entreprise fait un profit quand le prix dépasse le coût moyen. Le seuil de rentabilité est le minimum du coût moyen.\n");
    outf(o, "! Seuil de rentabilité : CM minimal = %s (pour q = %s, dans le tableau)\n", M(cmm), N(q[cmin]));
    outf(o, "Au prix de %s : %s\n", M(p), p > cmm + 1e-9 ? "le prix dépasse ce seuil, l'entreprise peut faire un profit." : p < cmm - 1e-9 ? "le prix est sous ce seuil, l'entreprise ne peut pas être rentable." : "le prix est au seuil : profit nul au mieux.");
  } else outf(o, "Il faut au moins une quantité non nulle.\n");
  outf(o, "= Seuil de fermeture\n");
  if (vmin >= 0) {
    outf(o, "À court terme, l'entreprise paie de toute façon ses coûts fixes. Elle continue à produire tant que le prix couvre le coût variable moyen.\n");
    outf(o, "! Seuil de fermeture : CVM minimal = %s (pour q = %s, dans le tableau)\n", M(cvm), N(q[vmin]));
    outf(o, "Au prix de %s : %s\n", M(p),
         p >= cmm - 1e-9 ? "au-dessus des deux seuils, l'entreprise produit et fait un profit."
         : p >= cvm - 1e-9 ? "entre les deux seuils : elle perd de l'argent, mais moins qu'en fermant (elle couvre ses coûts variables et une partie des coûts fixes) ; elle continue à court terme."
                           : "sous le seuil de fermeture : elle ne couvre même pas ses coûts variables, elle a intérêt à arrêter de produire (elle ne perdrait que ses coûts fixes).");
  } else outf(o, "Pour le calculer, il faut le coût fixe : mets q = 0 dans le tableau, ou remplis le champ CF.\n");

  if (isfinite(ci) && s[4][0]) {
    double rt = p * q[best], va = rt - ci * q[best];
    outf(o, "= Valeur ajoutée (pour q = %s)\n! Valeur ajoutée = chiffre d'affaires - consommations intermédiaires\n  = %s - %s × %s = %s\n", N(q[best]), M(rt), M(ci), N(q[best]), M(va));
    outf(o, "* Consommations intermédiaires (CI) : biens et services achetés à d'autres entreprises et détruits dans la production (matières, énergie).\n");
    outf(o, "En clair : la valeur ajoutée, c'est la richesse créée par l'entreprise elle-même.\n");
  }

  COPIE_BEGIN
  if (best > 0) {
    double cmb = (ct[best] - ct[best - 1]) / (q[best] - q[best - 1]);
    outf(W, "Passer de %s à %s unités fait augmenter le coût total de %s euros par unité (coût marginal) et rapporte %s euros par unité (recette marginale, égale au prix en concurrence). Comme la recette marginale est supérieure ou égale au coût marginal, le producteur a intérêt à produire jusqu'à %s unités.\n",
         N(q[best - 1]), N(q[best]), VIRG(M(cmb)), VIRG(M(p)), N(q[best]));
  }
  outf(W, "Pour q = %s, le profit vaut RT - CT = %s × %s - %s = %s euros.\n", N(q[best]), VIRG(M(p)), N(q[best]), VIRG(M(ct[best])), VIRG(M(pmax)));
  if (cmin >= 0) outf(W, "Le seuil de rentabilité correspond au minimum du coût moyen : %s euros (q = %s). Au-dessus de ce prix, l'entreprise peut faire un profit.\n", VIRG(M(cmm)), N(q[cmin]));
  if (vmin >= 0) outf(W, "Le seuil de fermeture correspond au minimum du coût variable moyen : %s euros (q = %s). En dessous de ce prix, l'entreprise a intérêt à cesser de produire à court terme.\n", VIRG(M(cvm)), N(q[vmin]));
  outf(W, "Règle à retenir : le producteur augmente sa production tant que la recette marginale est supérieure ou égale au coût marginal.\n");
  COPIE_END

  char extra[240] = "";
  size_t m = 0;
  if (cmin >= 0) m += fmt(extra + m, sizeof extra - m, "Seuil de rentabilité : CM min = %s (q = %s)\n", M(cmm), N(q[cmin]));
  if (vmin >= 0) m += fmt(extra + m, sizeof extra - m, "Seuil de fermeture : CVM min = %s (q = %s)\n", M(cvm), N(q[vmin]));
  if (cmin >= 0)
    m += fmt(extra + m, sizeof extra - m, "Au prix de %s : %s\n", M(p),
             p > cmm + 1e-9 ? "rentable" : vmin < 0 ? "pas rentable" : p >= cvm - 1e-9 ? "à perte, mais elle continue à court terme" : "elle a intérêt à fermer");
  if (tie) answers(o, "! Profit maximal = %s pour q = %s ou %s\nRègle : on produit tant que Rm (%s) ≥ Cm\n%s", M(pmax), N(q[best]), N(q[best + 1]), M(p), extra);
  else answers(o, "! Profit maximal = %s pour q = %s\nRègle : on produit tant que Rm (%s) ≥ Cm\n%s", M(pmax), N(q[best]), M(p), extra);
}

/* ---------- SES Seconde : parts et répartition, offre et demande en tableau ---------- */
static const char *P1(double x);
static const char *EQ1(double x);
/* Part en % : partie / total × 100 ; plusieurs parties : la répartition ; une part donnée : la partie qu'elle représente. */
static void run_part(const double *v, const char *const *s, Out *o) {
  double x[16];
  int n = parse_list(s[0], x, 16);
  NEED(n >= 1, "Parties : une ou plusieurs valeurs, séparées par des espaces (ex : 120 300 80).");
  double sum = 0;
  for (int i = 0; i < n; i++) {
    NEED(isfinite(x[i]) && fabs(x[i]) < 1e15, "Une partie n'est pas un nombre utilisable.");
    NEED(x[i] >= 0, "Une partie ne peut pas être négative (un effectif, une somme d'argent...).");
    sum += x[i];
  }
  int given = s[1][0] != 0;
  double tot = given ? v[1] : sum, pt = v[2];
  NEED(!given || (isfinite(tot) && fabs(tot) < 1e15), "Total : un nombre (ou laisse vide : la somme des parties).");
  NEED(tot > 0, given ? "Le total doit être strictement positif." : "Les parties valent toutes 0 : pas de part à calculer.");
  for (int i = 0; i < n; i++) NEED(x[i] <= tot * (1 + 1e-12), "Une partie dépasse le total : une part ne peut pas dépasser 100 %.");
  NEED(sum <= tot * (1 + 1e-9), "La somme des parties dépasse le total : vérifie les valeurs.");
  NEED(!s[2][0] || (isfinite(pt) && pt >= 0 && pt <= 100), "Part donnée : un pourcentage entre 0 et 100 (ou laisse vide).");
  outf(o, "= La formule\n! Part (en %%) = partie / total × 100\n");
  outf(o, "En clair : sur 100 éléments du total, combien appartiennent à la partie.\n");
  outf(o, "= Le calcul\nTotal = %s%s\n", N(tot), given ? "" : " (la somme des parties)");
  char ans[600];
  size_t an = 0;
  ans[0] = 0;
  for (int i = 0; i < n; i++) {
    double t = x[i] / tot * 100;
    outf(o, "Partie %d : %s / %s × 100 %s %s %%\n", i + 1, N(x[i]), N(tot), EQ1(t), P1(t));
    if (an < sizeof ans - 60) an += fmt(ans + an, sizeof ans - an, "%sPartie %d : %s %%\n", i == 0 ? "! " : "", i + 1, P1(t));
  }
  if (n > 1 && !given) outf(o, "Somme des parts : 100 %% (les parties forment tout l'ensemble : c'est une répartition).\n");
  else if (sum < tot * (1 - 1e-9)) {
    double r = tot - sum;
    outf(o, "Reste (hors des parties données) : %s, soit %s %%.\n", N(r), P1(r / tot * 100));
  }
  outf(o, "Arrondi au dixième ; vérification : la somme de toutes les parts d'une répartition fait 100 %%.\n");
  if (s[2][0]) {
    double q = pt / 100 * tot;
    outf(o, "= Retrouver une partie\n! Partie = part / 100 × total = %s / 100 × %s = %s\n", N(pt), N(tot), N(q));
    if (an < sizeof ans - 60) an += fmt(ans + an, sizeof ans - an, "%s %% du total : %s\n", N(pt), N(q));
  }
  COPIE_BEGIN
  double t0 = x[0] / tot * 100;
  outf(W, "\"En [date], [la partie 1] représente %s %% de [l'ensemble] (%s sur %s).\"\n", VIRG(P1(t0)), VIRG(N(x[0])), VIRG(N(tot)));
  outf(W, "Autre façon de le dire : sur 100 [éléments de l'ensemble], environ %s sont [de la partie 1].\n", VIRG(P1(t0)));
  outf(W, "Toujours citer la source, la date, le lieu et l'unité.\n");
  COPIE_END
  answers(o, "%s", ans);
}

/* Offre et demande en tableau (Seconde) : à chaque prix, pénurie ou excédent ; le prix d'équilibre où Qd = Qo. */
static void run_offdem(const double *v, const char *const *s, Out *o) {
  (void)v;
  double p[16], d[16], q[16];
  int n = parse_list(s[0], p, 16), nd = parse_list(s[1], d, 16), nq = parse_list(s[2], q, 16);
  NEED(n >= 2, "Prix : au moins 2 valeurs, séparées par des espaces (ex : 1 2 3 4 5).");
  NEED(nd == n && nq == n, "Il faut une quantité demandée et une quantité offerte pour chaque prix.");
  for (int i = 0; i < n; i++) {
    NEED(isfinite(p[i]) && isfinite(d[i]) && isfinite(q[i]) && fabs(p[i]) < 1e15 && fabs(d[i]) < 1e15 && fabs(q[i]) < 1e15,
         "Une valeur n'est pas un nombre utilisable.");
    NEED(p[i] >= 0 && d[i] >= 0 && q[i] >= 0, "Prix et quantités ne peuvent pas être négatifs.");
    NEED(i == 0 || p[i] > p[i - 1], "Range les prix dans l'ordre croissant, sans doublon.");
  }
  outf(o, "= Prix par prix\n");
  int eq = -1, lo = -1;
  for (int i = 0; i < n; i++) {
    double e = q[i] - d[i];
    outf(o, "P = %s : demande %s, offre %s : ", N(p[i]), N(d[i]), N(q[i]));
    if (fabs(e) < 1e-9) { outf(o, "équilibre\n"); if (eq < 0) eq = i; }
    else if (e > 0) outf(o, "excédent de %s (offre > demande)\n", N(e));
    else outf(o, "pénurie de %s (demande > offre)\n", N(-e));
    if (i && lo < 0 && eq < 0 && (d[i - 1] - q[i - 1]) * (d[i] - q[i]) < 0) lo = i - 1;
  }
  outf(o, "= Ce qui se passe\n");
  outf(o, "* Pénurie : des acheteurs ne trouvent rien ; ils acceptent de payer plus : le prix monte.\n");
  outf(o, "* Excédent : des vendeurs ne vendent pas tout ; ils baissent leur prix : le prix baisse.\n");
  outf(o, "Le prix s'arrête là où la quantité demandée égale la quantité offerte : le prix d'équilibre.\n");
  int dec = 1, inc = 1;
  for (int i = 1; i < n; i++) { if (d[i] > d[i - 1]) dec = 0; if (q[i] < q[i - 1]) inc = 0; }
  if (!dec) outf(o, "Attention : la demande devrait baisser quand le prix monte (loi de la demande). Vérifie le tableau.\n");
  if (!inc) outf(o, "Attention : l'offre devrait monter avec le prix (les vendeurs gagnent plus). Vérifie le tableau.\n");
  if (eq >= 0) {
    outf(o, "= L'équilibre\n! P* = %s ; Q* = %s\n", N(p[eq]), N(d[eq]));
    outf(o, "Dépense des acheteurs = recette des vendeurs = P* × Q* = %s\n", N(p[eq] * d[eq]));
    COPIE_BEGIN
    outf(W, "\"Au prix de %s, la quantité demandée (%s) est égale à la quantité offerte (%s) : c'est le prix d'équilibre.\"\n",
         VIRG(N(p[eq])), VIRG(N(d[eq])), VIRG(N(q[eq])));
    int k = eq > 0 ? eq - 1 : eq + 1 < n ? eq + 1 : -1;
    if (k >= 0 && fabs(d[k] - q[k]) > 1e-9) {
      int pen = d[k] > q[k];
      outf(W, "\"Au prix de %s, la demande (%s) %s l'offre (%s) : il y a %s de %s, le prix va %s.\"\n", VIRG(N(p[k])), VIRG(N(d[k])),
           pen ? "dépasse" : "est inférieure à", VIRG(N(q[k])), pen ? "une pénurie" : "un excédent", VIRG(N(fabs(d[k] - q[k]))), pen ? "monter" : "baisser");
    }
    COPIE_END
    answers(o, "! Prix d'équilibre P* = %s ; quantité Q* = %s\nEn dessous : pénurie ; au-dessus : excédent.\n", N(p[eq]), N(d[eq]));
  } else if (lo >= 0) {
    double e0 = d[lo] - q[lo], e1 = d[lo + 1] - q[lo + 1], t = e0 / (e0 - e1);
    double P = p[lo] + t * (p[lo + 1] - p[lo]), Q = d[lo] + t * (d[lo + 1] - d[lo]);
    outf(o, "= L'équilibre\nAucun prix du tableau ne donne demande = offre : l'équilibre est entre %s et %s.\n", N(p[lo]), N(p[lo + 1]));
    outf(o, "En reliant les points par des droites : P* ≈ %s ; Q* ≈ %s\n", M(P), M(Q));
    COPIE_BEGIN
    outf(W, "\"Au prix de %s, il y a %s ; au prix de %s, il y a %s : le prix d'équilibre se situe entre %s et %s.\"\n",
         VIRG(N(p[lo])), e0 > 0 ? "une pénurie" : "un excédent", VIRG(N(p[lo + 1])), e1 > 0 ? "une pénurie" : "un excédent", VIRG(N(p[lo])), VIRG(N(p[lo + 1])));
    COPIE_END
    answers(o, "! Prix d'équilibre entre %s et %s\nEnviron P* ≈ %s ; Q* ≈ %s\n", N(p[lo]), N(p[lo + 1]), M(P), M(Q));
  } else {
    int pen = d[0] > q[0];
    outf(o, "= L'équilibre\nPas de croisement dans le tableau : %s à tous les prix.\n", pen ? "pénurie" : "excédent");
    answers(o, "! Pas d'équilibre dans le tableau\n%s à tous les prix : il faudrait des prix %s.\n", pen ? "Pénurie" : "Excédent", pen ? "plus hauts" : "plus bas");
  }
}

/* ---------- SES Première : surplus et taxe, monopole, dilemme du prisonnier ---------- */
/* Surplus et taxe : demande Qd = a - b×P, offre Qo = c + d×P ; taxe t par unité (négative : subvention). */
static double sp_area(double c, double d, double lo, double hi) { return c * (hi - lo) + d * (hi * hi - lo * lo) / 2; } /* ∫ (c + dP) dP */
static void run_surplus(const double *v, const char *const *s, Out *o) {
  double a = v[0], b = v[1], c = v[2], d = v[3], t = s[4][0] ? v[4] : 0;
  NEED(isfinite(a) && isfinite(b) && isfinite(c) && isfinite(d), "Remplis a, b, c et d (demande Qd = a - b×P, offre Qo = c + d×P).");
  NEED(fabs(a) < 1e9 && fabs(b) < 1e9 && fabs(c) < 1e9 && fabs(d) < 1e9, "Des valeurs plus petites, s'il te plaît (moins d'un milliard).");
  NEED(b > 0, "b doit être positif : la demande baisse quand le prix monte.");
  NEED(d > 0, "d doit être positif : l'offre monte avec le prix.");
  NEED(isfinite(t) && fabs(t) < 1e9, "Taxe par unité : un nombre (négatif pour une subvention), ou laisse vide.");
  double P = (a - c) / (b + d), Q = a - b * P, pmax = a / b, lo = fmax(0, -c / d);
  NEED(P > 0 && Q > 0 && P < pmax && P > lo, "Pas d'équilibre avec un prix et une quantité positifs : vérifie a, b, c, d.");
  double SC = (pmax - P) * Q / 2, SP = sp_area(c, d, lo, P);
  outf(o, "= L'équilibre sans taxe\nQd = Qo : %s = %s\n", lin3(a, -b, 0, "", "P", NULL), lin3(c, d, 0, "", "P", NULL));
  outf(o, "! P* = %s ; Q* = %s\n", M(P), M(Q));
  outf(o, "= Les surplus\n* Surplus du consommateur : ce que les acheteurs étaient prêts à payer en plus du prix. Aire entre la demande et le prix.\n");
  outf(o, "Prix maximal (Qd = 0) : %s / %s = %s\nSC = (%s - %s) × %s / 2 = %s\n", N(a), N(b), M(pmax), M(pmax), M(P), M(Q), M(SC));
  outf(o, "* Surplus du producteur : ce que les vendeurs reçoivent en plus du prix minimal auquel ils auraient vendu. Aire entre le prix et l'offre.\n");
  outf(o, "SP = %s\n! Surplus total = SC + SP = %s\n", M(SP), M(SC + SP));
  outf(o, "En clair : en concurrence, l'équilibre rend le surplus total le plus grand possible.\n");
  char tx[400] = "";
  if (t != 0) {
    int sub = t < 0;
    double Pa = (a - c + d * t) / (b + d), Pv = Pa - t, Qt = a - b * Pa;
    outf(o, "= Avec une %s de %s par unité\n", sub ? "subvention" : "taxe", M(fabs(t)));
    NEED(Qt > 0 && Pv > lo - 1e-9, "Avec cette taxe, plus rien ne s'échange : le marché disparaît.");
    outf(o, "Le vendeur %s %s par unité : il reçoit le prix payé %s %s.\n", sub ? "touche" : "reverse", M(fabs(t)), sub ? "plus" : "moins", M(fabs(t)));
    outf(o, "%s = %s ⇔ prix payé par l'acheteur = %s\n", lin3(a, -b, 0, "", "Pa", NULL), lin3(c - d * t, d, 0, "", "Pa", NULL), M(Pa));
    outf(o, "! Prix payé = %s ; prix reçu par le vendeur = %s ; quantité = %s\n", M(Pa), M(Pv), M(Qt));
    double ga = (Pa - P) / t * 100;
    outf(o, "Part %s par l'acheteur : (%s - %s) / %s = %s %% ; par le vendeur : %s %%\n", sub ? "reçue" : "payée", M(Pa), M(P), M(t), M(ga), M(100 - ga));
    outf(o, "En clair : le côté le moins sensible au prix (le moins élastique) %s la plus grande part.\n", sub ? "en reçoit" : "en paie");
    double R = fabs(t) * Qt, DW = t * (Q - Qt) / 2;
    outf(o, "%s de l'État = %s × %s = %s\n", sub ? "Dépense" : "Recette", M(fabs(t)), M(Qt), M(R));
    outf(o, "! Perte sèche = %s × |%s - %s| / 2 = %s\n", M(fabs(t)), M(Q), M(Qt), M(DW));
    outf(o, "* Perte sèche : les échanges utiles qui %s ; personne ne les récupère.\n", sub ? "n'auraient pas eu lieu sans aide (ils coûtent plus qu'ils ne rapportent)" : "n'ont plus lieu à cause de la taxe");
    fmt(tx, sizeof tx, "%s %s : prix payé %s, reçu %s, Q = %s\nPerte sèche = %s ; %s de l'État = %s\n", sub ? "Subvention" : "Taxe", M(fabs(t)), M(Pa), M(Pv), M(Qt), M(DW), sub ? "dépense" : "recette", M(R));
    COPIE_BEGIN
    outf(W, "Sans %s, l'équilibre s'établit au prix de %s pour une quantité de %s : le surplus total vaut %s.\n", sub ? "subvention" : "taxe", VIRG(M(P)), VIRG(M(Q)), VIRG(M(SC + SP)));
    outf(W, "La %s de %s par unité %s le prix payé par les acheteurs à %s et %s le prix reçu par les vendeurs à %s ; la quantité échangée %s à %s.\n",
         sub ? "subvention" : "taxe", VIRG(M(fabs(t))), sub ? "abaisse" : "élève", VIRG(M(Pa)), sub ? "élève" : "abaisse", VIRG(M(Pv)), sub ? "augmente" : "baisse", VIRG(M(Qt)));
    outf(W, "Il en résulte une perte sèche de %s : une partie du surplus disparaît.\n", VIRG(M(DW)));
    COPIE_END
  } else {
    COPIE_BEGIN
    outf(W, "À l'équilibre (P* = %s, Q* = %s), le surplus du consommateur vaut %s et celui du producteur %s : les gains à l'échange atteignent %s.\n",
         VIRG(M(P)), VIRG(M(Q)), VIRG(M(SC)), VIRG(M(SP)), VIRG(M(SC + SP)));
    COPIE_END
  }
  answers(o, "! P* = %s ; Q* = %s\nSurplus : consommateur %s, producteur %s, total %s\n%s", M(P), M(Q), M(SC), M(SP), M(SC + SP), tx);
}

/* Monopole : demande P = a - b×Q, coût marginal constant ; comparé à la concurrence (P = Cm). */
static void run_monop(const double *v, const char *const *s, Out *o) {
  double a = v[0], b = v[1], cm = v[2], cf = s[3][0] ? v[3] : 0;
  NEED(isfinite(a) && isfinite(b) && isfinite(cm), "Remplis a et b (demande P = a - b×Q) et le coût marginal.");
  NEED(fabs(a) < 1e9 && fabs(b) < 1e9 && fabs(cm) < 1e9, "Des valeurs plus petites, s'il te plaît (moins d'un milliard).");
  NEED(b > 0, "b doit être positif : plus la quantité est grande, plus le prix baisse.");
  NEED(cm >= 0, "Le coût marginal ne peut pas être négatif.");
  NEED(a > cm, "a doit dépasser le coût marginal : sinon personne n'achète à un prix qui couvre le coût.");
  NEED(isfinite(cf) && cf >= 0 && cf < 1e12, "Coûts fixes : un nombre positif, ou laisse vide.");
  double qm = (a - cm) / (2 * b), pm = a - b * qm, qc = (a - cm) / b, pc = cm;
  double pr = (pm - cm) * qm - cf, dw = (pm - cm) * (qc - qm) / 2, sc_m = (a - pm) * qm / 2, sc_c = (a - pc) * qc / 2;
  outf(o, "= Le monopole\nRecette totale RT = P × Q = %s\n", lin3(0, a, -b, "", "Q", "Q²"));
  outf(o, "Recette marginale Rm = %s (la pente de la demande, doublée)\n", lin3(a, -2 * b, 0, "", "Q", NULL));
  outf(o, "Le monopole produit tant que Rm ≥ Cm : %s = %s ⇔ Q = %s\n", lin3(a, -2 * b, 0, "", "Q", NULL), N(cm), M(qm));
  outf(o, "! Q monopole = %s ; prix = %s - %s × %s = %s\n", M(qm), N(a), N(b), M(qm), M(pm));
  outf(o, "Profit = (%s - %s) × %s%s = %s\n", M(pm), M(cm), M(qm), cf > 0 ? " - coûts fixes" : "", M(pr));
  outf(o, "En clair : il fixe le prix sur la courbe de demande ; vendre une unité de plus l'obligerait à baisser le prix de toutes les autres.\n");
  outf(o, "= En concurrence\nChaque vendeur prend le prix ; on produit tant que P ≥ Cm : P = Cm = %s\n", M(pc));
  outf(o, "! Q concurrence = (%s - %s) / %s = %s\n", N(a), N(cm), N(b), M(qc));
  outf(o, "= La comparaison\nPrix : %s (monopole) contre %s ; quantité : %s contre %s\n", M(pm), M(pc), M(qm), M(qc));
  outf(o, "Surplus du consommateur : %s contre %s\n", M(sc_m), M(sc_c));
  outf(o, "! Perte sèche = (%s - %s) × (%s - %s) / 2 = %s\n", M(pm), M(cm), M(qc), M(qm), M(dw));
  outf(o, "Indice de Lerner (pouvoir de marché) = (P - Cm) / P = %s\n", M((pm - cm) / pm));
  COPIE_BEGIN
  outf(W, "Le monopole maximise son profit en égalisant recette marginale et coût marginal : il produit %s unités et les vend au prix de %s.\n", VIRG(M(qm)), VIRG(M(pm)));
  outf(W, "En concurrence, le prix serait égal au coût marginal (%s) et la quantité échangée de %s.\n", VIRG(M(pc)), VIRG(M(qc)));
  outf(W, "Le pouvoir de marché du monopole se traduit donc par un prix plus élevé, une quantité plus faible et une perte sèche de %s pour la collectivité.\n", VIRG(M(dw)));
  COPIE_END
  answers(o, "! Monopole : Q = %s ; P = %s ; profit = %s\nConcurrence : Q = %s ; P = %s\nPerte sèche = %s\n", M(qm), M(pm), M(pr), M(qc), M(pc), M(dw));
}

/* Dilemme du prisonnier : deux joueurs, deux stratégies (1 : coopérer, ex : prix haut ; 2 : trahir, ex : prix bas). */
static void run_jeu(const double *v, const char *const *s, Out *o) {
  (void)v;
  double g[4][2]; /* (A, B) = (1,1), (1,2), (2,1), (2,2) */
  static const char *const cell[4] = {"A:1 B:1", "A:1 B:2", "A:2 B:1", "A:2 B:2"};
  for (int k = 0; k < 4; k++) {
    double x[3];
    int n = parse_list(s[k], x, 3);
    NEED(n == 2, "Chaque case : deux gains, celui de A puis celui de B (ex : 5 5).");
    NEED(isfinite(x[0]) && isfinite(x[1]) && fabs(x[0]) < 1e9 && fabs(x[1]) < 1e9, "Un gain n'est pas un nombre utilisable.");
    g[k][0] = x[0], g[k][1] = x[1];
  }
#define GA(i, j) g[(i) * 2 + (j)][0]
#define GB(i, j) g[(i) * 2 + (j)][1]
  outf(o, "= Le tableau des gains (A, B)\n");
  for (int k = 0; k < 4; k++) outf(o, "%s : A gagne %s, B gagne %s\n", cell[k], N(g[k][0]), N(g[k][1]));
  outf(o, "= Ce que A a intérêt à jouer\n");
  int ba[2], bb[2];
  for (int j = 0; j < 2; j++) {
    ba[j] = GA(0, j) > GA(1, j) ? 0 : GA(1, j) > GA(0, j) ? 1 : -1;
    outf(o, "Si B joue %d : A gagne %s en jouant 1, %s en jouant 2 : %s\n", j + 1, N(GA(0, j)), N(GA(1, j)), ba[j] < 0 ? "égalité" : ba[j] ? "A joue 2" : "A joue 1");
  }
  outf(o, "= Ce que B a intérêt à jouer\n");
  for (int i = 0; i < 2; i++) {
    bb[i] = GB(i, 0) > GB(i, 1) ? 0 : GB(i, 1) > GB(i, 0) ? 1 : -1;
    outf(o, "Si A joue %d : B gagne %s en jouant 1, %s en jouant 2 : %s\n", i + 1, N(GB(i, 0)), N(GB(i, 1)), bb[i] < 0 ? "égalité" : bb[i] ? "B joue 2" : "B joue 1");
  }
  int da = ba[0] >= 0 && ba[0] == ba[1] ? ba[0] : -1, db = bb[0] >= 0 && bb[0] == bb[1] ? bb[0] : -1;
  outf(o, "* Stratégie dominante : la meilleure quoi que fasse l'autre.\n");
  outf(o, "A : %s ; B : %s\n", da < 0 ? "aucune" : da ? "jouer 2" : "jouer 1", db < 0 ? "aucune" : db ? "jouer 2" : "jouer 1");
  int nash[4], nn = 0, opt[4];
  char eq[80] = "";
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 2; j++) {
      int k = i * 2 + j;
      nash[k] = GA(i, j) >= GA(1 - i, j) && GB(i, j) >= GB(i, 1 - j);
      if (nash[k]) { nn++; if (strlen(eq) < 60) fmt(eq + strlen(eq), sizeof eq - strlen(eq), "%s%s", eq[0] ? " ; " : "", cell[k]); }
    }
  for (int k = 0; k < 4; k++) {
    opt[k] = 1;
    for (int m = 0; m < 4; m++)
      if (g[m][0] >= g[k][0] && g[m][1] >= g[k][1] && (g[m][0] > g[k][0] || g[m][1] > g[k][1])) opt[k] = 0;
  }
  outf(o, "= L'issue du jeu\n* Équilibre de Nash : une case où aucun joueur ne gagne à changer seul de stratégie.\n");
  outf(o, nn ? "! Équilibre : %s\n" : "! Pas d'équilibre (en stratégies simples)\n", eq);
  int dil = nn == 1 && !opt[nash[0] ? 0 : nash[1] ? 1 : nash[2] ? 2 : 3];
  int ke = nash[0] ? 0 : nash[1] ? 1 : nash[2] ? 2 : 3, kb = -1;
  for (int k = 0; k < 4; k++) if (opt[k] && g[k][0] >= g[ke][0] && g[k][1] >= g[ke][1] && k != ke) kb = k;
  if (dil && kb >= 0) {
    outf(o, "! Dilemme du prisonnier : en %s, les deux gagneraient plus (%s et %s au lieu de %s et %s)\n", cell[kb], N(g[kb][0]), N(g[kb][1]), N(g[ke][0]), N(g[ke][1]));
    outf(o, "Mais chacun a intérêt à changer seul de stratégie : sans engagement crédible, ils finissent en %s.\n", cell[ke]);
    outf(o, "En clair (oligopole) : une entente sur des prix hauts rapporte à tous, mais chaque entreprise gagne à tricher en baissant ses prix ; l'entente est donc instable, et en plus interdite par le droit de la concurrence.\n");
  } else if (nn == 1) outf(o, "Ici, l'équilibre est aussi la meilleure issue possible pour les deux : pas de dilemme.\n");
  COPIE_BEGIN
  if (dil && kb >= 0) {
    outf(W, "Quelle que soit la stratégie de l'autre, chaque joueur a intérêt à %s : c'est sa stratégie dominante.\n", da >= 0 && db >= 0 ? (da ? "jouer 2" : "jouer 1") : "changer de stratégie");
    outf(W, "L'équilibre (%s) leur rapporte %s et %s, alors qu'en %s ils gagneraient %s et %s : la poursuite par chacun de son intérêt individuel conduit à une situation moins favorable pour tous. C'est un dilemme du prisonnier, qui explique l'instabilité des ententes entre entreprises.\n",
         cell[ke], VIRG(N(g[ke][0])), VIRG(N(g[ke][1])), cell[kb], VIRG(N(g[kb][0])), VIRG(N(g[kb][1])));
  } else if (nn) outf(W, "L'équilibre de Nash est %s : aucun joueur n'a intérêt à changer seul de stratégie.\n", eq);
  else outf(W, "Aucune case n'est stable : un joueur a toujours intérêt à changer de stratégie.\n");
  COPIE_END
  if (dil && kb >= 0) answers(o, "! Équilibre : %s (gains %s et %s)\nDilemme : en %s, les deux gagneraient plus\n", cell[ke], N(g[ke][0]), N(g[ke][1]), cell[kb]);
  else if (nn) answers(o, "! Équilibre : %s\n%s\n", eq, nn == 1 ? "Pas de dilemme : c'est la meilleure issue commune." : "Plusieurs équilibres : il faut se coordonner.");
  else answers(o, "! Pas d'équilibre en stratégies simples\nUn joueur a toujours intérêt à changer.\n");
#undef GA
#undef GB
}

/* ---------- SES : lire des données comme au bac (EC2) ---------- */

/* Points de pourcentage ou pourcentage : le piège classique des taux qui varient. */
/* Points ou pourcentage : l'écart en points (« 2 points ») ou la variation en % (« 25 % »). */
static void ck_points(Out *o, const double *v, const char *ans) {
  double d = v[1] - v[0], t = d / v[0] * 100;
  Ans A;
  if (ans_one(ans, &A) < 0) { ck_say(o, -1, NULL, "2 pts ; 25 pourcent"); return; }
  double u = A.x[0];
  int dec = A.dec[0], pct = strchr(ans, '%') || strstr(ans, "pourcent"), pts = strstr(ans, "pt") || strstr(ans, "point"), r;
  if (!pct && (r = ck_near(u, dec, d))) ck_say(o, r == 2 ? 2 : 3, NULL, pts ? NULL : "Écris l'unité : des points (de pourcentage).");
  else if (!pts && (r = ck_near(u, dec, t))) ck_say(o, r == 2 ? 2 : 3, NULL, pct ? NULL : "Écris l'unité : %.");
  else if (pct && ck_near(u, dec, d)) ck_say(o, 0, "des points confondus avec des %", "l'écart entre deux taux se dit en points ; la variation en % se calcule.");
  else if (pts && ck_near(u, dec, t)) ck_say(o, 0, "un % confondu avec des points", "l'écart en points est une simple soustraction des deux taux.");
  else ck_say(o, 0, NULL, "points : taux 2 - taux 1 ; % : (taux 2 - taux 1) / taux 1 × 100.");
}
static void run_points_(const double *v, const char *const *s, Out *o);
static void run_points(const double *v, const char *const *s, Out *o) {
  run_points_(v, s, o);
  if (ck_want(o, s[2])) ck_points(o, v, s[2]);
}
static void run_points_(const double *v, const char *const *s, Out *o) {
  (void)s;
  double a = v[0], b = v[1];
  NEED(isfinite(a) && isfinite(b), "Donne les deux taux, en % (ex : 8 et 10).");
  NEED(a != 0, "Le premier taux ne peut pas valoir 0 (on ne peut pas calculer une variation en %).");
  double d = b - a, t = d / a * 100;
  const char *pts = fabs(d) < 2 ? "point" : "points";
  outf(o, "= Écart en points\n! Écart = taux 2 - taux 1 = %s - %s = %s%s %s\n", N(b), N(a), d >= 0 ? "+" : "", G(d), pts);
  outf(o, "En clair : c'est une soustraction de deux taux. On parle de points (de pourcentage).\n");
  outf(o, "= Variation en %%\n! Taux de variation = (%s - %s) / %s × 100\n  %s %s%s %%\n", N(b), N(a), N(a), EQ(t), t >= 0 ? "+" : "", G(t));
  outf(o, "= Pour la copie\n\"Entre [date 1] et [date 2], [le taux] est passé de %s %% à %s %% : il a %s de %s %s de pourcentage, soit une %s de %s %%.\"\n",
       VIRG(N(a)), VIRG(N(b)), d >= 0 ? "augmenté" : "baissé", VIRG(G(fabs(d))), pts, d >= 0 ? "hausse" : "baisse", VIRG(G(fabs(t))));
  outf(o, "= Piège\nNe pas écrire \"%s%s %%\" pour l'écart : un taux qui passe de %s %% à %s %% a varié de %s %s, pas de %s %%.\n",
       d >= 0 ? "+" : "-", G(fabs(d)), N(a), N(b), G(fabs(d)), pts, G(fabs(d)));
  answers(o, "! Écart = %s%s %s\nVariation du taux : %s%s %%\n", d >= 0 ? "+" : "", G(d), pts, t >= 0 ? "+" : "", G(t));
}



 /* 0 : pas de hiérarchie claire */


/* ---------- SES : tableaux croisés, mobilité, indices, revenus, inégalités ---------- */
/* Pourcentage au dixième, comme dans les tableaux de SES : 33.333 -> "33.3" (virgule à l'affichage) */
static const char *P1(double x) {
  char *b = tmpbuf();
  if (!isfinite(x)) return N(x);
  double r = round(x * 10) / 10;
  if (fabs(r) < 0.05) r = 0;
  fmt_g(b, r, 12);
  return b;
}
static const char *EQ1(double x) { return fabs(x * 10 - round(x * 10)) < 1e-6 ? "=" : "≈"; }
/* La réponse u (dec décimales tapées) vaut-elle e ? 2 : exacte ; 1 : arrondie ou tronquée (à l'unité si aucune décimale) ; 0 : non. */
static int ses_near(double u, int dec, double e) {
  if (!isfinite(u) || !isfinite(e)) return 0;
  if (fabs(u - e) <= 1e-9 * fmax(1, fabs(e))) return 2;
  double q = pow(10, -(dec > 0 ? dec : 0));
  return fabs(u - e) <= q / 2 * (1 + 1e-9) || (u * e >= 0 && fabs(e) - fabs(u) > 0 && fabs(e) - fabs(u) < q * (1 - 1e-9));
}
static int ses_dec(const char *s) { /* décimales du dernier nombre tapé : "2 3 = 25.5" -> 1 */
  const char *d = strrchr(s, '.');
  int k = 0;
  if (d) while (isdigit((unsigned char)d[k + 1])) k++;
  return k;
}

#define TX 6
typedef struct { int nr, nc, totc, totr; double t[TX][TX], r[TX], c[TX], n; } Tab;
/* Lit le tableau : une ligne d'effectifs par champ (s[0] à s[maxr - 1]). Une colonne ou une ligne Total tapée par
   habitude est reconnue et retirée. Renvoie le message à afficher si la saisie ne va pas, sinon NULL. */
static const char *tab_read(const char *const *s, int maxr, Tab *T) {
  double raw[TX + 1][TX + 2];
  int last = -1, nc = 0;
  memset(T, 0, sizeof *T);
  for (int i = 0; i < maxr; i++) if (s[i][0]) last = i;
  if (last < 1) return "Tape au moins 2 lignes d'effectifs : des nombres séparés par des espaces.";
  for (int i = 0; i <= last; i++) {
    if (!s[i][0]) return "Une ligne est vide au milieu : remplis-la, ou remonte les suivantes.";
    int k = parse_list(s[i], raw[i], TX + 2);
    if (k < 0) return "Une ligne contient autre chose que des nombres : tape seulement les effectifs.";
    if (k < 2) return "Chaque ligne doit avoir au moins 2 cases.";
    if (i && k != nc) return "Toutes les lignes doivent avoir le même nombre de cases.";
    nc = k;
    for (int j = 0; j < k; j++)
      if (!isfinite(raw[i][j]) || raw[i][j] < 0 || raw[i][j] > 1e12) return "Effectifs : des nombres positifs ou nuls (au plus 10^12).";
  }
  int nr = last + 1, tot = nc >= 3;
  for (int i = 0; i < nr && tot; i++) { /* colonne Total ? */
    double z = 0;
    for (int j = 0; j < nc - 1; j++) z += raw[i][j];
    tot = z > 0 && fabs(z - raw[i][nc - 1]) <= 0.005 * z;
  }
  if (tot) T->totc = 1, nc--;
  if (nc > TX) return "Au plus 6 colonnes (sans compter le total).";
  tot = nr >= 3;
  for (int j = 0; j < nc && tot; j++) { /* ligne Total ? */
    double z = 0;
    for (int i = 0; i < nr - 1; i++) z += raw[i][j];
    tot = z > 0 && fabs(z - raw[nr - 1][j]) <= 0.005 * z;
  }
  if (tot) T->totr = 1, nr--;
  T->nr = nr, T->nc = nc;
  for (int i = 0; i < nr; i++)
    for (int j = 0; j < nc; j++) T->t[i][j] = raw[i][j], T->r[i] += raw[i][j], T->c[j] += raw[i][j], T->n += raw[i][j];
  for (int i = 0; i < nr; i++) if (T->r[i] <= 0) return "Une ligne ne contient que des 0 : ses pourcentages ne se calculent pas.";
  for (int j = 0; j < nc; j++) if (T->c[j] <= 0) return "Une colonne ne contient que des 0 : ses pourcentages ne se calculent pas.";
  return NULL;
}
/* Un tableau ligne par ligne. mode 0 : effectifs et totaux ; 1 : % en ligne, puis la ligne Ens. ; 2 : % en colonne,
   puis la colonne Ens. (après |) ; 3 : % du total. */
static void tab_show(Out *o, const Tab *T, int mode, const char *const *ab) {
  for (int i = 0; i <= T->nr; i++) {
    if (i == T->nr && mode == 2) break;
    outf(o, "%s :", i < T->nr ? ab[i] : mode == 1 ? "Ens" : "Tot");
    for (int j = 0; j < T->nc; j++) {
      double x = i < T->nr ? T->t[i][j] : T->c[j];
      if (mode == 0) outf(o, " %s", M(x));
      else outf(o, " %s", P1(100 * x / (mode == 1 ? (i < T->nr ? T->r[i] : T->n) : mode == 2 ? T->c[j] : T->n)));
    }
    double z = i < T->nr ? T->r[i] : T->n;
    if (mode == 0) outf(o, " | %s", M(z));
    else if (mode >= 2) outf(o, " | %s", P1(100 * z / T->n));
    outf(o, "\n");
  }
}
/* Le champ « case » : « 2 3 » (ligne, colonne), suivi ou non de ta réponse : « 2 3 = 25 », « 2 3 25 % ».
   Renvoie 2 (une case), 3 (une case et une réponse), ou -1. */
static int case_read(const char *s, int *i, int *j, double *u) {
  char t[FIELD_LEN + 4];
  size_t k = 0;
  for (; *s && k < sizeof t - 1; s++) t[k++] = *s == '=' || *s == '%' || isalpha((unsigned char)*s) ? ' ' : *s;
  t[k] = 0;
  double x[4];
  int n = parse_list(t, x, 4);
  if ((n != 2 && n != 3) || !is_int(x[0]) || !is_int(x[1])) return -1;
  *i = (int)x[0] - 1, *j = (int)x[1] - 1, *u = n == 3 ? x[2] : NAN;
  return n == 3 && !isfinite(*u) ? -1 : n;
}

static void run_croise(const double *v, const char *const *s, Out *o) {
  (void)v;
  Tab T;
  const char *e = tab_read(s, 5, &T);
  NEED(!e, e);
  int ci = 0, cj = 0, cn = 0;
  double u = NAN;
  if (s[5][0]) {
    cn = case_read(s[5], &ci, &cj, &u);
    NEED(cn > 0, "Case : la ligne puis la colonne, ex : 2 3 (ou 2 3=25 pour vérifier ta réponse).");
    NEED(ci >= 0 && ci < T.nr && cj >= 0 && cj < T.nc, "Cette case n'existe pas dans ton tableau (ligne, puis colonne).");
  }
  static const char *const ab[TX] = {"L1", "L2", "L3", "L4", "L5", "L6"};
  double x = T.t[ci][cj], pl = 100 * x / T.r[ci], pc = 100 * x / T.c[cj], pt = 100 * x / T.n, ens = 100 * T.c[cj] / T.n;
  if (T.totc || T.totr) outf(o, "= Totaux\nJ'ai reconnu %s Total : je ne la compte pas comme des cases.\n", T.totc && T.totr ? "une ligne et une colonne" : T.totc ? "une colonne" : "une ligne");
  outf(o, "= Effectifs\nColonnes C1 à C%d, puis | le total.\n", T.nc);
  tab_show(o, &T, 0, ab);
  outf(o, "= %% en ligne (répartition)\nChaque ligne fait 100 %%. Ens : toutes les lignes ensemble.\nSe lit : sur 100 [ligne], x sont [colonne].\n");
  tab_show(o, &T, 1, ab);
  outf(o, "= %% en colonne (composition)\nChaque colonne fait 100 %%. Après | : toutes les colonnes ensemble.\nSe lit : sur 100 [colonne], x sont [ligne].\n");
  tab_show(o, &T, 2, ab);
  outf(o, "= %% du total\nTout le tableau fait 100 %%.\n");
  tab_show(o, &T, 3, ab);
  outf(o, "= Pièges\n- Avant de lire un %%, cherche où est le 100 %% : au bout de la ligne ou en bas de la colonne. Ce total est le dénominateur.\n");
  outf(o, "- On additionne les %% d'une même ligne (tableau en ligne) ou d'une même colonne (tableau en colonne), jamais dans l'autre sens.\n");
  outf(o, "- Comparer une case à la ligne Ens dit si un groupe est surreprésenté.\n");
  COPIE_BEGIN
  outf(W, "Case ligne %d, colonne %d : %s.\n", ci + 1, cj + 1, CP(x));
  outf(W, "En ligne : %s / %s × 100 %s %s %%.\n\"En [année], selon [source], sur 100 [ligne %d], %s sont [colonne %d].\"\n", CP(x), CP(T.r[ci]), EQ1(pl), P1(pl), ci + 1, P1(pl), cj + 1);
  outf(W, "En colonne : %s / %s × 100 %s %s %%.\n\"Sur 100 [colonne %d], %s sont [ligne %d].\"\n", CP(x), CP(T.c[cj]), EQ1(pc), P1(pc), cj + 1, P1(pc), ci + 1);
  outf(W, "Du total : %s / %s × 100 %s %s %%.\n\"%s %% des personnes sont à la fois [ligne %d] et [colonne %d].\"\n", CP(x), CP(T.n), EQ1(pt), P1(pt), P1(pt), ci + 1, cj + 1);
  if (fabs(pl - ens) >= 0.05)
    outf(W, "Comparer : \"%s %% des [ligne %d] sont [colonne %d], contre %s %% de l'ensemble : ils y sont %s.\"\n", P1(pl), ci + 1, cj + 1, P1(ens), pl > ens ? "surreprésentés" : "sous-représentés");
  COPIE_END
  if (cn) answers(o, "! Case (%d ; %d) = %s\nEn ligne %s %% ; en colonne %s %% ; du total %s %%\n", ci + 1, cj + 1, M(x), P1(pl), P1(pc), P1(pt));
  else answers(o, "! Total = %s (%d lignes, %d colonnes)\nCase (1 ; 1) : en ligne %s %% ; en colonne %s %%\nTape une case (ex : 2 3) pour ses phrases.\n", M(T.n), T.nr, T.nc, P1(pl), P1(pc));
  if (cn != 3) return;
  int d = ses_dec(s[5]), rl = ses_near(u, d, pl), rc = ses_near(u, d, pc), rt = ses_near(u, d, pt);
  outf(o, "= Ta réponse\n");
  if (rl && rc) outf(o, "! Juste : ici le %% en ligne et le %% en colonne sont égaux.\n");
  else if (rl) outf(o, "! %s %% est le %% en ligne : \"sur 100 [ligne %d], %s sont [colonne %d]\".\nJuste si la question part des [ligne %d]. Si elle part des [colonne %d], c'est %s %% : ne lis pas une répartition comme une composition.\n", P1(u), ci + 1, P1(pl), cj + 1, ci + 1, cj + 1, P1(pc));
  else if (rc) outf(o, "! %s %% est le %% en colonne : \"sur 100 [colonne %d], %s sont [ligne %d]\".\nJuste si la question part des [colonne %d]. Si elle part des [ligne %d], c'est %s %% : ne lis pas une composition comme une répartition.\n", P1(u), cj + 1, P1(pc), ci + 1, cj + 1, ci + 1, P1(pl));
  else if (rt) outf(o, "! %s %% est la part du total (parmi tout le monde).\nSi la question part d'une ligne : %s %% ; d'une colonne : %s %%.\n", P1(u), P1(pl), P1(pc));
  else if (ses_near(u, d, pl / 100) || ses_near(u, d, pc / 100) || ses_near(u, d, pt / 100)) outf(o, "Faux. Erreur probable : oubli du × 100 (c'est une proportion, pas un %%).\n");
  else if (x > 0 && (ses_near(u, d, 100 * T.r[ci] / x) || ses_near(u, d, 100 * T.c[cj] / x))) outf(o, "Faux. Erreur probable : division à l'envers (le total va au dénominateur).\n");
  else outf(o, "Faux. Les trois lectures de cette case : en ligne %s %%, en colonne %s %%, du total %s %%.\n", P1(pl), P1(pc), P1(pt));
}

/* Table de mobilité : origine (le père) en ligne, position (l'enfant) en colonne. Tableau carré, 6 × 6 : les groupes de
   l'INSEE dans leur ordre habituel. */
static const char *const PCS_N[TX] = {"agriculteurs", "artisans, commerçants et chefs d'entreprise", "cadres", "professions intermédiaires", "employés", "ouvriers"};
static const char *grp(int six, int k, int de) { /* « cadres », « de cadres », « d'ouvriers » ; sinon « membres du groupe 2 » */
  char *b = tmpbuf();
  if (!six) fmt(b, 64, de ? "du groupe %d" : "membres du groupe %d", k + 1);
  else if (de) fmt(b, 64, strchr("aeiou", PCS_N[k][0]) ? "d'%s" : "de %s", PCS_N[k]);
  else fmt(b, 64, "%s", PCS_N[k]);
  return b;
}
static void run_mobil(const double *v, const char *const *s, Out *o) {
  (void)v;
  Tab T;
  const char *e = tab_read(s, 6, &T);
  NEED(!e, e);
  NEED(T.nr == T.nc, "Une table de mobilité est carrée : autant de groupes en ligne (origine) qu'en colonne (position).");
  int n = T.nr, six = n == 6, a = six ? 2 : 0, b = n - 1;
  static const char *const ab6[TX] = {"Agri", "Arti", "Cadr", "PI", "Empl", "Ouvr"}, *const abg[TX] = {"G1", "G2", "G3", "G4", "G5", "G6"};
  const char *const *ab = six ? ab6 : abg;
  double dg = 0, st = 0;
  for (int k = 0; k < n; k++) dg += T.t[k][k], st += fabs(T.r[k] - T.c[k]);
  double im = 100 * dg / T.n, ob = 100 - im, sm = 50 * st / T.n;
  double orr = T.t[a][b] > 0 && T.t[b][a] > 0 ? (T.t[a][a] / T.t[a][b]) / (T.t[b][a] / T.t[b][b]) : NAN;
  outf(o, "= La table\nEn ligne : l'origine (le groupe du père). En colonne : la position de l'enfant.\n");
  if (six) outf(o, "Ordre de l'INSEE : agriculteurs, artisans-commerçants, cadres, prof. intermédiaires, employés, ouvriers. Si ton tableau suit un autre ordre, change les noms dans les phrases.\n");
  if (T.totc || T.totr) outf(o, "J'ai reconnu les totaux : je ne les compte pas comme des cases.\n");
  outf(o, "= Effectifs\n");
  tab_show(o, &T, 0, ab);
  outf(o, "= Destinée (%% en ligne)\nQue deviennent les enfants de chaque groupe ? Chaque ligne fait 100 %%.\n");
  tab_show(o, &T, 1, ab);
  outf(o, "= Recrutement (%% en colonne)\nD'où viennent les membres de chaque groupe ? Chaque colonne fait 100 %%. Après | : les origines de tous.\n");
  tab_show(o, &T, 2, ab);
  outf(o, "= La diagonale\nCeux qui sont dans le même groupe que leur père : l'immobilité.\n");
  for (int k = 0; k < n; k++) outf(o, "- %s : %s %% des enfants y restent ; %s %% des membres en viennent.\n", ab[k], P1(100 * T.t[k][k] / T.r[k]), P1(100 * T.t[k][k] / T.c[k]));
  outf(o, "= Mobilité observée et structurelle\nImmobilité = diagonale / total = %s / %s %s %s %%.\nMobilité observée = 100 - %s = %s %%.\n", M(dg), M(T.n), EQ1(im), P1(im), P1(im), P1(ob));
  outf(o, "Mobilité structurelle (au moins) = la moitié des écarts entre la structure des pères (totaux en ligne) et celle des enfants (totaux en colonne) = %s %%.\n", P1(sm));
  outf(o, "En clair : même si chacun cherchait à rester dans son groupe, au moins %s %% des personnes auraient dû changer de groupe, parce que les emplois ont changé (moins d'agriculteurs, plus de cadres...).\n", P1(sm));
  if (isfinite(orr)) outf(o, "= Fluidité sociale\nRapport des chances relatives (odds ratio) = (%s / %s) / (%s / %s) %s %s\n1 : fluidité parfaite (l'origine ne joue pas). Plus il est grand, plus l'origine pèse.\n", M(T.t[a][a]), M(T.t[a][b]), M(T.t[b][a]), M(T.t[b][b]), EQ1(orr), P1(orr));
  outf(o, "= Limites des tables\n- On compare souvent au seul père, et des groupes très larges cachent les mobilités à l'intérieur d'un groupe.\n- Le contenu des groupes change d'une génération à l'autre (un employé d'hier n'a pas le même métier qu'aujourd'hui).\n");
  COPIE_BEGIN
  outf(W, "Mobilité observée = (total - diagonale) / total × 100 = (%s - %s) / %s × 100 %s %s %%.\n", CP(T.n), CP(dg), CP(T.n), EQ1(ob), P1(ob));
  outf(W, "\"En [année], selon l'INSEE, %s %% des personnes appartiennent à un autre groupe social que leur père.\"\n", P1(ob));
  outf(W, "Destinée : %s / %s × 100 %s %s %%.\n\"Sur 100 enfants %s, %s sont devenus %s et %s %s.\"\n", CP(T.t[b][b]), CP(T.r[b]), EQ1(100 * T.t[b][b] / T.r[b]), P1(100 * T.t[b][b] / T.r[b]),
       grp(six, b, 1), P1(100 * T.t[b][b] / T.r[b]), grp(six, b, 0), P1(100 * T.t[b][a] / T.r[b]), grp(six, a, 0));
  outf(W, "Recrutement : %s / %s × 100 %s %s %%.\n\"Sur 100 %s, %s sont des enfants %s.\"\n", CP(T.t[a][a]), CP(T.c[a]), EQ1(100 * T.t[a][a] / T.c[a]), P1(100 * T.t[a][a] / T.c[a]), grp(six, a, 0), P1(100 * T.t[a][a] / T.c[a]), grp(six, a, 1));
  if (isfinite(orr)) {
    if (six) outf(W, "\"Un enfant de cadre a %s fois plus de chances qu'un enfant d'ouvrier d'être cadre plutôt qu'ouvrier.\"\n", P1(orr));
    else outf(W, "\"Un enfant du groupe 1 a %s fois plus de chances qu'un enfant du groupe %d d'être dans le groupe 1 plutôt que dans le groupe %d.\"\n", P1(orr), n, n);
  }
  outf(W, "Ne confonds pas : la destinée part de l'origine (les lignes), le recrutement part de la position (les colonnes).\n");
  COPIE_END
  if (isfinite(orr)) answers(o, "! Mobilité observée %s %s %% ; immobilité %s %%\nMobilité structurelle : au moins %s %%\nOdds ratio %s / %s %s %s\n", EQ1(ob), P1(ob), P1(im), P1(sm), ab[a], ab[b], EQ1(orr), P1(orr));
  else answers(o, "! Mobilité observée %s %s %% ; immobilité %s %%\nMobilité structurelle : au moins %s %%\n", EQ1(ob), P1(ob), P1(im), P1(sm));
}

/* Indices base 100 : une série (valeurs ou indices), ses années, l'année de base, une 2e série à comparer. */
static void run_indice(const double *v, const char *const *s, Out *o) {
  double x[16], an[16], y[16], I[16], J[16];
  int n = parse_list(s[0], x, 16), na = s[1][0] ? parse_list(s[1], an, 16) : 0, ny = s[3][0] ? parse_list(s[3], y, 16) : 0, b = 0;
  NEED(n >= 2, "Valeurs : au moins 2 nombres séparés par des espaces (ex : 200 210 225).");
  NEED(na == 0 || na == n, "Années : autant d'années que de valeurs (ou laisse vide).");
  NEED(ny == 0 || ny == n, "Série 2 : autant de valeurs que la série 1 (ou laisse vide).");
  for (int i = 0; i < n; i++) {
    NEED(isfinite(x[i]) && x[i] > 0 && x[i] <= 1e12 && (!ny || (isfinite(y[i]) && y[i] > 0 && y[i] <= 1e12)), "Valeurs : des nombres positifs (un indice compare des grandeurs > 0).");
    NEED(!na || (is_int(an[i]) && fabs(an[i]) < 1e5 && (!i || an[i] > an[i - 1])), "Années : des entiers rangés dans l'ordre (ex : 2015 2018 2022).");
  }
  if (s[2][0]) {
    NEED(isfinite(v[2]), "Base : l'année de base (ou le rang de la valeur de base, sans années).");
    if (na) { b = -1; for (int i = 0; i < n; i++) if (an[i] == v[2]) b = i; NEED(b >= 0, "L'année de base doit être dans la liste des années."); }
    else { NEED(is_int(v[2]) && v[2] >= 1 && v[2] <= n, "Base : le rang de la valeur de base (1 = la première)."); b = (int)v[2] - 1; }
  }
  char dt[16][12];
  for (int i = 0; i < n; i++) if (na) fmt(dt[i], 12, "%lld", (ll)an[i]); else fmt(dt[i], 12, "[date %d]", i + 1);
  for (int i = 0; i < n; i++) I[i] = x[i] / x[b] * 100, J[i] = ny ? y[i] / y[b] * 100 : 0;
  int l = b == n - 1 ? 0 : n - 1; /* la date comparée à la base */
  double per = na ? an[n - 1] - an[0] : n - 1, tg = (x[n - 1] / x[0] - 1) * 100, tc = per >= 2 ? (pow(x[n - 1] / x[0], 1 / per) - 1) * 100 : NAN;
  outf(o, "= Indices base 100 en %s\nIndice = valeur / valeur de l'année de base × 100\n", dt[b]);
  for (int i = 0; i < n; i++) outf(o, "%s : %s -> %s (%s%s %%)\n", dt[i], M(x[i]), P1(I[i]), I[i] >= 100 ? "+" : "", P1(I[i] - 100));
  outf(o, "Entre parenthèses : l'évolution depuis %s = indice - 100.\n", dt[b]);
  outf(o, "Changer de base : chaque indice / l'indice de la nouvelle année de base × 100 (même calcul que ci-dessus).\n");
  int p = n - 2 == b ? -1 : n - 2; /* deux dates hors base : on ne soustrait pas les indices */
  if (p >= 0) outf(o, "= Entre deux dates hors base\nDe %s à %s : (%s / %s - 1) × 100 %s %s %%.\nL'écart %s - %s = %s est en points d'indice : ce n'est pas un %%.\n",
                   dt[p], dt[n - 1], P1(I[n - 1]), P1(I[p]), EQ1((I[n - 1] / I[p] - 1) * 100), P1((I[n - 1] / I[p] - 1) * 100), P1(I[n - 1]), P1(I[p]), P1(I[n - 1] - I[p]));
  if (isfinite(tc)) outf(o, "= Taux annuel moyen\nDe %s à %s (%s %s) : (%s / %s)^(1/%s) - 1 ≈ %s %% par %s.\n", dt[0], dt[n - 1], N(per), na ? "ans" : "périodes", M(x[n - 1]), M(x[0]), N(per), P1(tc), na ? "an" : "période");
  if (ny) {
    outf(o, "= Série 2, base 100 en %s\n", dt[b]);
    for (int i = 0; i < n; i++) outf(o, "%s : %s -> %s\n", dt[i], M(y[i]), P1(J[i]));
    outf(o, "Les indices comparent des évolutions, pas des niveaux : une série peut augmenter plus vite en restant plus petite.\n");
  }
  COPIE_BEGIN
  outf(W, "Indice %s = %s / %s × 100 %s %s.\n", dt[l], CP(x[l]), CP(x[b]), EQ1(I[l]), P1(I[l]));
  if (l > b) outf(W, "\"Base 100 en %s, l'indice vaut %s en %s : [la grandeur] a %s de %s %% entre %s et %s.\"\n", dt[b], P1(I[l]), dt[l], I[l] >= 100 ? "augmenté" : "baissé", P1(fabs(I[l] - 100)), dt[b], dt[l]);
  else outf(W, "\"Base 100 en %s, l'indice vaut %s en %s : [la grandeur] était %s %s %% en %s.\"\n", dt[b], P1(I[l]), dt[l], I[l] >= 100 ? "supérieure de" : "inférieure de", P1(fabs(I[l] - 100)), dt[l]);
  if (p >= 0) outf(W, "Entre %s et %s : (%s / %s - 1) × 100 %s %s %% (et non %s : c'est un écart en points d'indice).\n", dt[p], dt[n - 1], P1(I[n - 1]), P1(I[p]), EQ1((I[n - 1] / I[p] - 1) * 100), P1((I[n - 1] / I[p] - 1) * 100), P1(I[n - 1] - I[p]));
  if (isfinite(tc)) outf(W, "TCAM : (%s / %s)^(1/%s) - 1 ≈ %s %% : \"entre %s et %s, [la grandeur] a %s en moyenne de %s %% par %s.\"\n", CP(x[n - 1]), CP(x[0]), N(per), P1(tc), dt[0], dt[n - 1], tc >= 0 ? "augmenté" : "baissé", P1(fabs(tc)), na ? "an" : "période");
  if (ny && fabs(I[l] - J[l]) >= 0.05) outf(W, "\"En %s, l'indice de la série 1 (%s) est %s à celui de la série 2 (%s) : depuis %s, la série 1 a %s augmenté que la série 2.\"\n", dt[l], P1(I[l]), I[l] > J[l] ? "supérieur" : "inférieur", P1(J[l]), dt[b], I[l] > J[l] ? "plus" : "moins");
  COPIE_END
  if (isfinite(tc)) answers(o, "! Indice %s %s %s (base 100 en %s)\nDe %s à %s : %s%s %% ; TCAM ≈ %s %%\n", dt[l], EQ1(I[l]), P1(I[l]), dt[b], dt[0], dt[n - 1], tg >= 0 ? "+" : "", P1(tg), P1(tc));
  else answers(o, "! Indice %s %s %s (base 100 en %s)\nDe %s à %s : %s%s %%\n", dt[l], EQ1(I[l]), P1(I[l]), dt[b], dt[0], dt[n - 1], tg >= 0 ? "+" : "", P1(tg));
}

/* Taux réel : un taux (intérêt, salaire, PIB en valeur) sans la hausse des prix. */
static void ck_treel(Out *o, double i, double p, const char *ans) {
  Ans A;
  if (ans_one(ans, &A) < 0) { ck_say(o, -1, NULL, "2.5 (pour 2,5 %)"); return; }
  double u = A.x[0], tx = ((1 + i / 100) / (1 + p / 100) - 1) * 100;
  int d = A.dec[0] > 0 ? A.dec[0] : 0, r;
  if ((r = ses_near(u, d, tx))) ck_say(o, r == 2 ? 2 : 3, NULL, NULL);
  else if (ses_near(u, d, i - p)) ck_say(o, 3, NULL, "C'est la valeur approchée (nominal - inflation), acceptée en SES.");
  else if (ses_near(u, d, i + p)) ck_say(o, 0, "l'inflation ajoutée au lieu d'être retirée", "taux réel ≈ taux nominal - inflation.");
  else if (ses_near(u, d, p - i)) ck_say(o, 0, "le sens de la soustraction", "on part du taux nominal et on retire l'inflation.");
  else if (ses_near(u, d, ((1 + i / 100) * (1 + p / 100) - 1) * 100)) ck_say(o, 0, "multiplié au lieu de divisé", "CM réel = CM nominal / CM des prix.");
  else if (p != 0 && ses_near(u, d, i / p)) ck_say(o, 0, "des taux divisés l'un par l'autre", "on soustrait les taux (ou on divise les CM).");
  else ck_say(o, 0, NULL, "taux réel ≈ taux nominal - inflation.");
}
static void run_treel(const double *v, const char *const *s, Out *o) {
  double i = v[0], p = v[1];
  NEED(isfinite(i) && isfinite(p), "Donne le taux nominal et l'inflation, en % (tx : 4 et 1.5).");
  NEED(i > -100 && p > -100 && i <= 1e4 && p <= 1e4, "Un taux en % doit être compris entre -100 et 10 000.");
  double ap = i - p, tx = ((1 + i / 100) / (1 + p / 100) - 1) * 100;
  outf(o, "= Taux réel\nValeur approchée : taux nominal - inflation = %s - %s = %s %%\n", N(i), NP(p), G(ap));
  outf(o, "Formule exacte : (1 + %s/100) / (1 + %s/100) - 1 %s %s %%\n", N(i), N(p), EQ1(tx * 10), M(tx));
  outf(o, "L'écart entre les deux est faible quand les taux sont petits : en SES, la valeur approchée suffit.\n");
  outf(o, "= Ce que ça veut dire\n");
  if (ap > 0) outf(o, "Taux d'intérêt réel positif : le prêteur gagne du pouvoir d'achat ; l'emprunteur rembourse plus, en pouvoir d'achat, qu'il n'a emprunté.\n");
  else if (ap < 0) outf(o, "Taux d'intérêt réel négatif : l'inflation allège la dette de l'emprunteur ; le prêteur perd du pouvoir d'achat. Cela pousse à emprunter et à investir.\n");
  else outf(o, "Taux réel nul : la hausse des prix efface exactement le taux nominal.\n");
  outf(o, "Même calcul pour un salaire (pouvoir d'achat) ou le PIB (croissance en volume) : valeur nominale, moins la hausse des prix.\n");
  outf(o, "* Taux nominal : le taux affiché. Taux réel : ce qu'il reste une fois la hausse des prix (l'inflation) retirée.\n");
  COPIE_BEGIN
  outf(W, "Taux réel ≈ taux nominal - inflation = %s - %s = %s %% (exactement : %s / %s - 1 %s %s %%).\n", CP(i), CPP(p), VIRG(G(ap)), VIRG(G(1 + i / 100)), VIRG(G(1 + p / 100)), EQ1(tx * 10), VIRG(M(tx)));
  outf(W, "\"Avec un taux d'intérêt nominal de %s %% et une inflation de %s %%, le taux d'intérêt réel est d'environ %s %%.\"\n", CP(i), CP(p), VIRG(G(ap)));
  outf(W, "Pour un PIB : \"le PIB a augmenté de %s %% en valeur et les prix de %s %% : la croissance en volume est d'environ %s %%.\"\n", CP(i), CP(p), VIRG(M(tx)));
  COPIE_END
  answers(o, "! Taux réel ≈ %s %% (exact %s %s %%)\n%s\n", G(ap), EQ1(tx * 10), M(tx), ap > 0 ? "Positif : le prêteur gagne du pouvoir d'achat." : ap < 0 ? "Négatif : l'inflation allège les dettes." : "Nul.");
  if (ck_want(o, s[2])) ck_treel(o, i, p, s[2]);
}

/* Valeur ajoutée, partage, productivité. */
static void run_partva(const double *v, const char *const *s, Out *o) {
  double pr = v[0], ci = v[1], sal = v[2], imp = v[3], emp = v[4], h = v[5];
  int hci = s[1][0] != 0, hs = s[2][0] != 0, hi = s[3][0] != 0, he = s[4][0] != 0, hh = s[5][0] != 0;
  NEED(isfinite(pr) && pr > 0, "Production (ou valeur ajoutée) : un nombre positif.");
  NEED(!hci || (isfinite(ci) && ci >= 0 && ci < pr), "CI : un montant positif, plus petit que la production (ou laisse vide).");
  NEED(!hs || (isfinite(sal) && sal >= 0), "Salaires : un montant positif (ou laisse vide).");
  NEED(!hi || (isfinite(imp) && fabs(imp) <= 1e12), "Impôts sur la production : un montant (ou laisse vide).");
  NEED(!he || (isfinite(emp) && emp > 0), "Emplois : un nombre de travailleurs positif (ou laisse vide).");
  NEED(!hh || (isfinite(h) && h > 0), "Heures : le total des heures travaillées, positif (ou laisse vide).");
  NEED(hci || hs || he || hh, "Ajoute au moins les CI, les salaires, les emplois ou les heures.");
  double va = hci ? pr - ci : pr, ebe = va - (hs ? sal : 0) - (hi ? imp : 0);
  const char *w = hci || hs || hi ? "valeur ajoutée" : "production";
  char rep[300];
  size_t k = 0;
  rep[0] = 0;
  if (hci) {
    outf(o, "= Valeur ajoutée\n! VA = production - consommations intermédiaires\n  = %s - %s = %s\n", M(pr), M(ci), M(va));
    outf(o, "* Consommations intermédiaires : biens et services achetés à d'autres entreprises et détruits pendant la production (énergie, matières...).\n");
    k += fmt(rep + k, sizeof rep - k, "! VA = %s\n", M(va));
  }
  if (hs) {
    double ps = 100 * sal / va, pm = 100 * ebe / va;
    outf(o, "= Partage de la valeur ajoutée\nPart des salaires = salaires / VA × 100 = %s / %s × 100 %s %s %%\n", M(sal), M(va), EQ1(ps), P1(ps));
    if (hi) outf(o, "Part des impôts sur la production = %s %%\n", P1(100 * imp / va));
    outf(o, "EBE = VA - salaires%s = %s\nTaux de marge = EBE / VA × 100 %s %s %%\n", hi ? " - impôts sur la production" : "", M(ebe), EQ1(pm), P1(pm));
    outf(o, "* Salaires : salaires bruts + cotisations sociales des employeurs (la rémunération des salariés).\n* EBE (excédent brut d'exploitation) : ce qui reste à l'entreprise ; il sert à investir, rembourser, verser des dividendes.\n");
    if (ebe < 0) outf(o, "! EBE négatif : l'entreprise ne couvre pas ses salaires avec sa valeur ajoutée.\n");
    k += fmt(rep + k, sizeof rep - k, "Salaires %s %% de la VA ; taux de marge %s %%\n", P1(ps), P1(pm));
  }
  if (he || hh) outf(o, "= Productivité du travail\n");
  if (he) { outf(o, "Par travailleur = %s / emplois = %s / %s %s %s\n", w, M(va), M(emp), EQ(va / emp), G(va / emp)); k += fmt(rep + k, sizeof rep - k, "Productivité par tête %s %s\n", EQ(va / emp), G(va / emp)); }
  if (hh) { outf(o, "Horaire = %s / heures travaillées = %s / %s %s %s\n", w, M(va), M(h), EQ(va / h), G(va / h)); k += fmt(rep + k, sizeof rep - k, "Productivité horaire %s %s\n", EQ(va / h), G(va / h)); }
  if (he && hh) outf(o, "Durée moyenne du travail = %s / %s %s %s heures par travailleur.\n", M(h), M(emp), EQ(h / emp), G(h / emp));
  if (he || hh) outf(o, "La productivité horaire compare mieux deux pays : elle ne dépend pas de la durée du travail (temps partiel, congés).\nSon évolution se calcule avec le taux d'évolution.\n");
  COPIE_BEGIN
  if (hci) outf(W, "VA = production - CI = %s - %s = %s.\n", CP(pr), CP(ci), CP(va));
  if (hs) {
    outf(W, "Part des salaires = %s / %s × 100 %s %s %% ; taux de marge = %s / %s × 100 %s %s %%.\n", CP(sal), CP(va), EQ1(100 * sal / va), P1(100 * sal / va), CP(ebe), CP(va), EQ1(100 * ebe / va), P1(100 * ebe / va));
    outf(W, "\"En [année], sur 100 euros de valeur ajoutée, %s vont aux salariés (salaires et cotisations)%s%s%s et %s restent à l'entreprise (taux de marge).\"\n", P1(100 * sal / va), hi ? ", " : "", hi ? P1(100 * imp / va) : "", hi ? " à l'État (impôts sur la production)" : "", P1(100 * ebe / va));
  }
  if (he) outf(W, "Productivité par tête = %s / %s %s %s : \"en moyenne, chaque travailleur produit %s [euros] de %s.\"\n", CP(va), CP(emp), EQ(va / emp), VIRG(G(va / emp)), VIRG(G(va / emp)), w);
  if (hh) outf(W, "Productivité horaire = %s / %s %s %s : \"une heure de travail produit en moyenne %s [euros] de %s.\"\n", CP(va), CP(h), EQ(va / h), VIRG(G(va / h)), VIRG(G(va / h)), w);
  COPIE_END
  answers(o, "%s", rep);
}

/* Revenu disponible : consommation, épargne, coefficient budgétaire, propensions. */
static void run_budget(const double *v, const char *const *s, Out *o) {
  double R = v[0], C = v[1], P = v[2], R2 = v[3], C2 = v[4];
  NEED(isfinite(R) && R > 0, "Revenu disponible : un montant positif.");
  NEED(isfinite(C) && C >= 0, "Consommation : un montant positif ou nul.");
  NEED(!s[2][0] || (isfinite(P) && P >= 0 && P <= C), "Poste : une dépense entre 0 et la consommation totale (ou laisse vide).");
  NEED(!s[3][0] == !s[4][0], "Revenu 2 et consommation 2 vont ensemble (ou laisse les deux vides).");
  NEED(!s[3][0] || (isfinite(R2) && isfinite(C2) && R2 > 0 && C2 >= 0 && R2 != R), "Revenu 2 : un autre revenu positif, avec sa consommation.");
  double S = R - C, te = 100 * S / R, pmc = C / R;
  outf(o, "= Épargne\nÉpargne = revenu disponible - consommation = %s - %s = %s\n", M(R), M(C), M(S));
  outf(o, "Taux d'épargne = épargne / revenu disponible × 100 %s %s %%\n", EQ1(te), P1(te));
  if (S < 0) outf(o, "! Épargne négative : le ménage consomme plus que son revenu (il puise dans son patrimoine ou s'endette).\n");
  outf(o, "= Propensions\nPropension moyenne à consommer = C / R %s %s\nPropension moyenne à épargner = S / R %s %s\nLes deux font 1 : tout revenu est consommé ou épargné.\n", EQ(pmc), G(pmc), EQ(1 - pmc), G(1 - pmc));
  outf(o, "* Revenu disponible : revenus (travail, patrimoine, prestations sociales) moins impôts directs et cotisations.\n");
  double cb = s[2][0] && C > 0 ? 100 * P / C : NAN, pm = s[3][0] ? (C2 - C) / (R2 - R) : NAN;
  if (isfinite(cb)) outf(o, "= Coefficient budgétaire\nPoste / consommation totale × 100 = %s / %s × 100 %s %s %%\nLoi d'Engel : la part de l'alimentation baisse quand le revenu augmente.\n", M(P), M(C), EQ1(cb), P1(cb));
  if (isfinite(pm)) {
    outf(o, "= Propension marginale à consommer\nΔC / ΔR = (%s - %s) / (%s - %s) %s %s\n", M(C2), M(C), M(R2), M(R), EQ(pm), G(pm));
    outf(o, "En clair : sur 100 euros de revenu en plus, %s sont consommés.\n", G(100 * pm));
    if (pm < 0 || pm > 1) outf(o, "Inhabituel : en général, elle est entre 0 et 1.\n");
  }
  COPIE_BEGIN
  outf(W, "Épargne = %s - %s = %s ; taux d'épargne = %s / %s × 100 %s %s %%.\n", CP(R), CP(C), CP(S), CP(S), CP(R), EQ1(te), P1(te));
  outf(W, "\"En [année], selon l'INSEE, les ménages ont épargné %s %% de leur revenu disponible : sur 100 euros, ils en ont consommé %s.\"\n", P1(te), P1(100 * pmc));
  if (isfinite(cb)) outf(W, "Coefficient budgétaire = %s / %s × 100 %s %s %% : \"%s %% des dépenses de consommation vont à ce poste.\"\n", CP(P), CP(C), EQ1(cb), P1(cb), P1(cb));
  if (isfinite(pm)) outf(W, "Propension marginale à consommer = %s / %s %s %s : \"sur 100 euros de revenu supplémentaire, %s sont consommés.\"\n", CP(C2 - C), CP(R2 - R), EQ(pm), VIRG(G(pm)), VIRG(G(100 * pm)));
  COPIE_END
  char t[120] = "";
  size_t k = 0;
  if (isfinite(cb)) k += fmt(t + k, sizeof t - k, "Coefficient budgétaire %s %s %%\n", EQ1(cb), P1(cb));
  if (isfinite(pm)) fmt(t + k, sizeof t - k, "Propension marginale %s %s\n", EQ(pm), G(pm));
  answers(o, "! Taux d'épargne %s %s %% (épargne %s)\nPropension moyenne à consommer %s %s\n%s", EQ1(te), P1(te), M(S), EQ(pmc), G(pmc), t);
}

/* Inégalités. Les points de la courbe de Lorenz (en %) : à partir des parts par groupes égaux (s[1]) ou des revenus un
   par un (s[0]) ; X[0] = Y[0] = 0. Renvoie le nombre de points, 0 si rien d'utilisable. *rev : parts données à l'envers. */
static int lorenz_pts(const char *const *s, double *X, double *Y, int *rev) {
  double q[24];
  int k = s[1][0] ? parse_list(s[1], q, 11) : 0, by = k > 0;
  *rev = 0;
  if (!k) k = s[0][0] ? parse_list(s[0], q, 24) : 0;
  if (k < 2 || (by && k > 10)) return 0;
  double z = 0;
  for (int i = 0; i < k; i++) { if (!isfinite(q[i]) || q[i] < 0 || q[i] > 1e12) return 0; z += q[i]; }
  if (z <= 0 || (by && fabs(z - 100) > 1.5)) return 0;
  for (int i = 1; i < k; i++) for (int j = i; j > 0 && q[j] < q[j - 1]; j--) { double t = q[j]; q[j] = q[j - 1]; q[j - 1] = t; *rev = 1; }
  X[0] = Y[0] = 0;
  for (int i = 0; i < k; i++) X[i + 1] = 100.0 * (i + 1) / k, Y[i + 1] = Y[i] + 100 * q[i] / z;
  return k + 1;
}
static void run_inegal(const double *v, const char *const *s, Out *o) {
  double x[24], X[25], Y[25], d1 = v[2], d9 = v[3];
  int n = s[0][0] ? parse_list(s[0], x, 24) : 0, k = s[1][0] ? parse_list(s[1], X, 11) : 0, hd = s[2][0] || s[3][0], rev = 0;
  NEED(n >= 0, "Revenus : des nombres séparés par des espaces.");
  NEED(k >= 0, "Parts : des pourcentages séparés par des espaces (ex : 8 13 17 23 39).");
  NEED(n || k || hd, "Remplis les revenus, OU les parts par groupe (quintiles, déciles), OU D1 et D9.");
  NEED(!n || n >= 4, "Revenus : au moins 4 valeurs.");
  for (int i = 0; i < n; i++) NEED(isfinite(x[i]) && x[i] >= 0 && x[i] <= 1e12, "Revenus : des montants positifs ou nuls.");
  NEED(!k || (k >= 2 && k <= 10), "Parts : de 2 à 10 groupes de même taille (5 : quintiles, 10 : déciles).");
  if (k) {
    double z = 0;
    for (int i = 0; i < k; i++) { NEED(isfinite(X[i]) && X[i] >= 0 && X[i] <= 100, "Parts : des pourcentages entre 0 et 100."); z += X[i]; }
    NEED(fabs(z - 100) <= 1.5, "Les parts de tous les groupes doivent faire 100 % en tout.");
  }
  NEED(!hd || (isfinite(d1) && isfinite(d9) && d1 > 0 && d9 >= d1 && d9 <= 1e12), "D1 et D9 : deux revenus positifs, avec D9 ≥ D1.");
  char rep[300];
  size_t m = 0;
  rep[0] = 0;
  COPIE_BEGIN
  if (n) {
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && x[j] < x[j - 1]; j--) { double t = x[j]; x[j] = x[j - 1]; x[j - 1] = t; }
    double moy = 0;
    for (int i = 0; i < n; i++) moy += x[i] / n;
    double med = n % 2 ? x[n / 2] : (x[n / 2 - 1] + x[n / 2]) / 2, a1 = x[(int)ceil(n * 0.1 - 1e-9) - 1], a9 = x[(int)ceil(n * 0.9 - 1e-9) - 1];
    outf(o, "= Les revenus (%d valeurs)\nMoyenne %s %s ; médiane = %s\n", n, EQ(moy), G(moy), G(med));
    outf(o, "D1 = %s (au moins 10 %% des valeurs sont ≤ D1) ; D9 = %s (au moins 90 %% sont ≤ D9)\n", G(a1), G(a9));
    if (a1 > 0) outf(o, "D9 / D1 %s %s\n", EQ1(a9 / a1), P1(a9 / a1));
    outf(o, moy > med ? "Moyenne > médiane : quelques hauts revenus tirent la moyenne vers le haut.\n" : "Moyenne ≤ médiane : pas de très hauts revenus isolés.\n");
    if (n < 10) outf(o, "Avec moins de 10 valeurs, les déciles sont peu parlants.\n");
    outf(W, "Médiane = %s : \"la moitié des personnes gagnent moins de %s, l'autre moitié plus.\"\n", VIRG(G(med)), VIRG(G(med)));
    m += fmt(rep + m, sizeof rep - m, "! Médiane = %s ; moyenne %s %s\n", G(med), EQ(moy), G(moy));
    if (a1 > 0) m += fmt(rep + m, sizeof rep - m, "D9 / D1 %s %s\n", EQ1(a9 / a1), P1(a9 / a1));
  }
  int np = lorenz_pts(s, X, Y, &rev);
  if (np) {
    int g = np - 1;
    double gi = 1;
    for (int i = 1; i < np; i++) gi -= (X[i] - X[i - 1]) * (Y[i] + Y[i - 1]) / 1e4;
    outf(o, "= Courbe de Lorenz\n");
    if (rev && k) outf(o, "Parts rangées du groupe le plus pauvre au plus riche (une courbe de Lorenz se lit dans cet ordre).\n");
    for (int i = 1; i < np - 1; i++) outf(o, "Les %s %% les plus pauvres : %s %% du revenu total\n", P1(X[i]), P1(Y[i]));
    outf(o, "Indice de Gini ≈ %s (0 : égalité parfaite ; 1 : une seule personne a tout)\n", VIRG(G(gi)));
    if (k) outf(o, "Calculé avec %d groupes, il sous-estime un peu les inégalités (on suppose l'égalité dans chaque groupe).\n", g);
    double pt = Y[g] - Y[g - 1], p0 = Y[1];
    outf(W, "\"Les %s %% les plus pauvres reçoivent %s %% du revenu total, les %s %% les plus riches %s %%.\"\n", P1(X[1]), P1(p0), P1(100 - X[g - 1]), P1(pt));
    if (k == 5) outf(W, "S80/S20 = %s / %s %s %s : \"les 20 %% les plus riches reçoivent %s fois plus que les 20 %% les plus pauvres.\"\n", P1(pt), P1(p0), EQ1(pt / p0), P1(pt / p0), P1(pt / p0));
    if (k == 10) {
      double r = (Y[10] - Y[8]) / Y[2];
      outf(W, "S80/S20 = %s / %s %s %s.\n", P1(Y[10] - Y[8]), P1(Y[2]), EQ1(r), P1(r));
    }
    outf(W, "Indice de Gini ≈ %s : plus il est proche de 1, plus la répartition est inégalitaire.\n", VIRG(G(gi)));
    m += fmt(rep + m, sizeof rep - m, "%sGini ≈ %s ; les %s %% les plus riches : %s %%\n", m ? "" : "! ", G(gi), P1(100 - X[g - 1]), P1(pt));
  }
  if (hd) {
    double r = d9 / d1;
    outf(o, "= Rapport interdécile\nD9 / D1 = %s / %s %s %s\n* D1 : revenu en dessous duquel se trouvent les 10 %% les plus modestes. D9 : revenu au-dessus duquel se trouvent les 10 %% les plus aisés.\n", M(d9), M(d1), EQ1(r), P1(r));
    outf(o, "Il ne dit rien des écarts à l'intérieur des 10 %% du haut : pour les très hauts revenus, on regarde la part du top 1 %%.\n");
    outf(W, "D9 / D1 = %s / %s %s %s : \"en [année], selon l'INSEE, le revenu minimal des 10 %% les plus aisés est %s fois plus élevé que le revenu maximal des 10 %% les plus modestes.\"\n", CP(d9), CP(d1), EQ1(r), P1(r), P1(r));
    m += fmt(rep + m, sizeof rep - m, "%sD9 / D1 %s %s\n", m ? "" : "! ", EQ1(r), P1(r));
  }
  COPIE_END
  answers(o, "%s", rep);
}

/* Marché du travail : taux de chômage, d'activité, d'emploi (ancien « Taux de chômage », même identifiant). */
static void ck_chomage(Out *o, double ch, double occ, double act, double pop, const char *ans) {
  Ans A;
  if (ans_one(ans, &A) < 0) { ck_say(o, -1, NULL, "7.4 (pour 7,4 %)"); return; }
  double u = A.x[0], t = 100 * ch / act, ta = pop > 0 ? 100 * act / pop : NAN, te = pop > 0 ? 100 * occ / pop : NAN;
  int d = A.dec[0] > 0 ? A.dec[0] : 0, r;
  if ((r = ses_near(u, d, t))) ck_say(o, r == 2 ? 2 : 3, NULL, "(c'est le taux de chômage)");
  else if ((r = ses_near(u, d, ta))) ck_say(o, r == 2 ? 2 : 3, NULL, "(c'est le taux d'activité)");
  else if ((r = ses_near(u, d, te))) ck_say(o, r == 2 ? 2 : 3, NULL, "(c'est le taux d'emploi)");
  else if (occ > 0 && ses_near(u, d, 100 * ch / occ)) ck_say(o, 0, "chômeurs divisés par les seuls actifs en emploi", "le taux de chômage divise par toute la population active, chômeurs compris.");
  else if (pop > 0 && ses_near(u, d, 100 * ch / pop)) ck_say(o, 0, "chômeurs divisés par toute la population", "le taux de chômage divise par les actifs, pas par les 15-64 ans.");
  else if (ses_near(u, d, 100 - t)) ck_say(o, 0, "100 - taux de chômage pris pour le taux d'emploi", "le taux d'emploi divise par les 15-64 ans, pas par les actifs.");
  else if (ses_near(u, d, t / 100)) ck_say(o, 0, "oubli du × 100", "un taux en % : (chômeurs / actifs) × 100.");
  else ck_say(o, 0, NULL, "taux de chômage = chômeurs / population active × 100.");
}
static void run_chomage(const double *v, const char *const *s, Out *o) {
  double ch = v[0], occ = v[1], act = v[2], pop = v[3];
  NEED(isfinite(ch) && ch >= 0, "Nombre de chômeurs : un nombre ≥ 0.");
  NEED(!s[1][0] || (isfinite(occ) && occ >= 0), "Actifs en emploi : un nombre ≥ 0 (ou laisse vide).");
  NEED(!s[2][0] || (isfinite(act) && act > 0), "Population active : un nombre positif (ou laisse vide).");
  NEED(isfinite(occ) || isfinite(act), "Donne les actifs en emploi OU la population active.");
  if (!isfinite(act)) {
    act = occ + ch;
    outf(o, "= Population active\nActifs en emploi + chômeurs = %s + %s = %s\n", M(occ), M(ch), M(act));
  } else if (!isfinite(occ)) occ = act - ch;
  else NEED(fabs(occ + ch - act) <= 1e-6 * act, "Emploi + chômeurs doit égaler la population active : vérifie, ou laisse un des deux vide.");
  NEED(act > 0 && ch <= act, "La population active doit être positive et contenir les chômeurs.");
  NEED(!s[3][0] || (isfinite(pop) && pop >= act && pop <= 1e12), "Population de 15 à 64 ans : elle doit contenir tous les actifs (ou laisse vide).");
  int hp = s[3][0] != 0;
  double t = ch / act * 100, ta = hp ? 100 * act / pop : NAN, te = hp ? 100 * occ / pop : NAN;
  outf(o, "= Taux de chômage\n! Taux = chômeurs / population active × 100\n  = %s / %s × 100 %s %s %%\n", M(ch), M(act), EQ1(t), P1(t));
  if (hp) {
    outf(o, "= Activité et emploi\n! Taux d'activité = actifs / population de 15 à 64 ans × 100\n  = %s / %s × 100 %s %s %%\n", M(act), M(pop), EQ1(ta), P1(ta));
    outf(o, "! Taux d'emploi = actifs en emploi / population de 15 à 64 ans × 100\n  = %s / %s × 100 %s %s %%\n", M(occ), M(pop), EQ1(te), P1(te));
    outf(o, "Inactifs (élèves, retraités, au foyer...) : %s\n", M(pop - act));
  }
  outf(o, "= Définitions\n* Chômeur (BIT) : sans emploi, disponible sous 15 jours, en recherche active.\n* Population active : actifs en emploi + chômeurs.\n");
  outf(o, "* Halo du chômage : sans emploi, veulent travailler, mais ne remplissent pas toutes les conditions du BIT : ils ne sont pas comptés.\n");
  outf(o, "= Piège\nLe taux se calcule sur les actifs, pas sur toute la population : les inactifs (élèves, retraités...) ne comptent pas.\n");
  outf(o, "Le taux de chômage et le taux d'emploi n'ont pas le même dénominateur : 7 %% de chômage ne veut pas dire que 93 %% des 15-64 ans travaillent.\n");
  COPIE_BEGIN
  outf(W, "Taux de chômage = %s / %s × 100 %s %s %%\n", VIRG(M(ch)), VIRG(M(act)), EQ1(t), P1(t));
  outf(W, "\"En [année], en France, selon l'INSEE, %s %% des actifs sont au chômage au sens du BIT.\"\n", P1(t));
  if (hp) {
    outf(W, "Taux d'activité = %s / %s × 100 %s %s %% ; taux d'emploi = %s / %s × 100 %s %s %%.\n", CP(act), CP(pop), EQ1(ta), P1(ta), CP(occ), CP(pop), EQ1(te), P1(te));
    outf(W, "\"%s %% des 15-64 ans sont actifs (en emploi ou au chômage) et %s %% occupent un emploi.\"\n", P1(ta), P1(te));
  }
  COPIE_END
  if (hp) answers(o, "! Taux de chômage %s %s %%\nTaux d'activité %s %s %% ; taux d'emploi %s %s %%\n", EQ1(t), P1(t), EQ1(ta), P1(ta), EQ1(te), P1(te));
  else answers(o, "! Taux de chômage %s %s %%\nPopulation active : %s\n", EQ1(t), P1(t), M(act));
  if (ck_want(o, s[4])) ck_chomage(o, ch, occ, act, hp ? pop : 0, s[4]);
}

/* ---------- Première spé : solveurs généraux ---------- */

/* u(n) = P(n) / Q(n) : u(n+1) - u(n) mis au même dénominateur, comme on le fait à la main.
   Renvoie 0 (rien écrit) si ce n'est pas un quotient de polynômes ou si les signes ne sont pas constants. */

/* Sens de variation d'une suite donnée par u(n) = f(n), rédigé comme sur une copie : u(n+1) - u(n) = ..., son signe,
   la conclusion. Polynôme en n : calcul exact. A×q^n + B : factorisation par q^n. Sinon : la fonction associée f. */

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

/* Tangente en a : y = f'(a)(x - a) + f(a). */
/* Nombre dérivé par la définition (polynômes) : f(a+h) développé, taux de variation, limite quand h tend vers 0. */
static const char *hstr(const double *c) { /* un polynôme écrit en h (tampon tournant) */
  char *b = tmpbuf();
  VAR = 'h';
  fmt(b, 64, "%s", pstr(c));
  VAR = 'x';
  return b;
}
static const char *Q(double x) { /* -1/4 plutôt que -0.25 ; sinon comme N */
  ll p, q;
  return !is_int(x) && to_frac(x, &p, &q) && q <= 1000 ? FR(p, q) : N(x);
}
/* √a écrit « √3 », « √(2/3) », ou sa valeur si a est un carré (√4 = 2). */
static const char *sqrt_txt(double a) {
  char *b = tmpbuf();
  if (is_int(sqrt(a))) fmt(b, 64, "%s", N(sqrt(a)));
  else if (is_int(a)) fmt(b, 64, "√%s", N(a));
  else fmt(b, 64, "√(%s)", N(a));
  return b;
}
/* Nombre dérivé par la définition, pour k/x et k√x (exercices classiques de Première) : même dénominateur pour k/x,
   quantité conjuguée pour k√x. Renvoie 0 si f n'est pas de cette forme. */
static int tauxvar_inv_sqrt(Out *o, int f, double a, double hv) {
  static const double X1[4] = {0.5, 1.5, 3, -2}, X2[4] = {0.5, 2, 3, 7};
  double k = ev(f, 1);
  int inv = isfinite(k) && k != 0, sq = inv;
  for (int i = 0; i < 4; i++) {
    inv &= fabs(ev(f, X1[i]) * X1[i] - k) < 1e-9 * fmax(1, fabs(k));
    sq &= fabs(ev(f, X2[i]) / sqrt(X2[i]) - k) < 1e-9 * fmax(1, fabs(k));
  }
  if (!inv && !sq) return 0;
  char K[32], A[24], ah[40], Ap[32], kk[40];
  fmt(K, sizeof K, "%s", N(k)), fmt(A, sizeof A, "%s", N(a)), fmt(Ap, sizeof Ap, "%s", NP(a));
  if (a == 0) fmt(ah, sizeof ah, "h"); else fmt(ah, sizeof ah, "%s + h", A);
  fmt(kk, sizeof kk, k == 1 ? "" : k == -1 ? "-" : "%s", K); /* k devant √ : « », « - », « 3 » */
  if (inv) {
    if (!(isfinite(a) && a != 0 && fabs(a) <= 1e6)) { outf(o, "! f(x) = %s/x n'est pas définie en 0 : choisis a ≠ 0.\n", K); return 1; }
    double fa = k / a, m = -k / (a * a), tg[PD] = {fa - m * a, m};
    char nh[40]; /* le numérateur -k × h : « -h », « h », « -3h » */
    fmt(nh, sizeof nh, k == 1 ? "-h" : k == -1 ? "h" : "%sh", N(-k));
    outf(o, "= Ce qu'on cherche\nf(x) = %s/x, définie pour x ≠ 0. Le taux de variation entre %s et %s est [f(%s) - f(%s)]/h, avec h ≠ 0 et %s ≠ 0.\n", K, A, ah, ah, A, ah);
    outf(o, "= Étape 1 : f(%s)\nf(%s) = %s/%s = %s.\n", A, A, K, Ap, Q(fa));
    outf(o, "= Étape 2 : f(%s)\nf(%s) = %s/(%s).\n", ah, ah, K, ah);
    outf(o, "= Étape 3 : la différence, au même dénominateur\nf(%s) - f(%s) = %s/(%s) - %s/%s\n  = [%s × %s - %s × (%s)] / [%s(%s)]\n  = %s / [%s(%s)].\n",
         ah, A, K, ah, K, Ap, K, Ap, K, ah, Ap, ah, nh, Ap, ah);
    outf(o, "= Étape 4 : le taux de variation\nOn divise par h (h ≠ 0), h se simplifie :\n[f(%s) - f(%s)]/h = %s / [%s(%s)].\n", ah, A, N(-k), Ap, ah);
    if (isfinite(hv) && hv != 0 && a + hv != 0) outf(o, "Avec h = %s : taux = %s (pente de la sécante).\n", N(hv), Q(-k / (a * (a + hv))));
    outf(o, "= Étape 5 : la limite quand h tend vers 0\n%s(%s) tend vers %s × %s = %s, donc le taux tend vers %s/%s = %s.\n", Ap, ah, Ap, Ap, N(a * a), N(-k), NP(a * a), Q(m));
    outf(o, "Donc f est dérivable en %s et f'(%s) = %s (formule du cours : (1/x)' = -1/x²).\n", A, A, Q(m));
    outf(o, "= Tangente\ny = f'(%s)(x - %s) + f(%s) = %s\n", A, Ap, A, pstr(tg));
    COPIE_BEGIN
    outf(W, "Soit h un réel non nul, avec %s ≠ 0. f(%s) = %s et f(%s) = %s/(%s).\n", ah, A, Q(fa), ah, K, ah);
    outf(W, "f(%s) - f(%s) = %s/(%s) - %s/%s = [%s × %s - %s(%s)] / [%s(%s)] = %s / [%s(%s)].\n", ah, A, K, ah, K, Ap,
         K, Ap, K, ah, Ap, ah, nh, Ap, ah);
    outf(W, "Donc [f(%s) - f(%s)]/h = %s / [%s(%s)].\n", ah, A, N(-k), Ap, ah);
    outf(W, "Quand h tend vers 0, %s(%s) tend vers %s, donc le taux tend vers %s.\n", Ap, ah, N(a * a), Q(m));
    outf(W, "Donc f est dérivable en %s et f'(%s) = %s.\n", A, A, Q(m));
    COPIE_END
    answers(o, "! f'(%s) = %s\nTaux de variation : %s / [%s(%s)]\nTangente en %s : y = %s\n", A, Q(m), N(-k), Ap, ah, A, pstr(tg));
    return 1;
  }
  if (!(isfinite(a) && a >= 0 && a <= 1e6)) { outf(o, "! f(x) = %s√x n'est définie que pour x ≥ 0 : choisis a ≥ 0.\n", kk); return 1; }
  if (a == 0) {
    outf(o, "= En 0\nf(h) - f(0) = %s√h, donc [f(h) - f(0)]/h = %s√h/h = %s/√h (h > 0).\n", kk, kk, K);
    outf(o, "Quand h tend vers 0, √h tend vers 0 : %s/√h n'a pas de limite finie (il tend vers %s∞).\n", K, k > 0 ? "+" : "-");
    outf(o, "Donc f n'est pas dérivable en 0 : la courbe a une tangente verticale.\n");
    COPIE_BEGIN
    outf(W, "Pour h > 0 : [f(h) - f(0)]/h = %s√h/h = %s/√h. Quand h tend vers 0, ce quotient tend vers %s∞ : f n'est pas dérivable en 0.\n", kk, K, k > 0 ? "+" : "-");
    COPIE_END
    answers(o, "! f n'est pas dérivable en 0\nLe taux %s/√h tend vers %s∞ : tangente verticale.\n", K, k > 0 ? "+" : "-");
    return 1;
  }
  char RA[40], RAH[48], M[64], FA[48], KH[40], R2[48];
  fmt(RA, sizeof RA, "%s", sqrt_txt(a)), fmt(RAH, sizeof RAH, "√(%s)", ah), fmt(KH, sizeof KH, "%sh", kk);
  fmt(R2, sizeof R2, is_int(sqrt(a)) ? "2 × %s" : "2%s", RA); /* 2√a */
  double fa = k * sqrt(a), m = k / (2 * sqrt(a)), tg[PD] = {fa - m * a, m};
  if (is_int(sqrt(a))) fmt(FA, sizeof FA, "%s", Q(fa)), fmt(M, sizeof M, "%s", Q(m));
  else if (is_int(k / 2)) fmt(FA, sizeof FA, "%s%s", kk, RA), fmt(M, sizeof M, "%s/%s ≈ %s", N(k / 2), RA, G(m));
  else fmt(FA, sizeof FA, "%s%s", kk, RA), fmt(M, sizeof M, "%s/(%s) ≈ %s", K, R2, G(m));
  outf(o, "= Ce qu'on cherche\nf(x) = %s√x, définie pour x ≥ 0. Le taux de variation entre %s et %s est [f(%s) - f(%s)]/h, avec h ≠ 0 et %s ≥ 0.\n", kk, A, ah, ah, A, ah);
  outf(o, "= Étape 1 : f(%s)\nf(%s) = %s.\n", A, A, FA);
  outf(o, "= Étape 2 : le taux de variation\n[f(%s) - f(%s)]/h = %s[%s - %s]/h.\nOn ne peut pas encore simplifier par h : on multiplie en haut et en bas par la quantité conjuguée %s + %s.\n", ah, A, kk, RAH, RA, RAH, RA);
  outf(o, "= Étape 3 : la quantité conjuguée\n(%s - %s)(%s + %s) = (%s)² - (%s)² = (%s) - %s = h, car (a - b)(a + b) = a² - b².\n", RAH, RA, RAH, RA, RAH, RA, ah, A);
  outf(o, "Donc [f(%s) - f(%s)]/h = %s / [h(%s + %s)] = %s / (%s + %s).\n", ah, A, KH, RAH, RA, K, RAH, RA);
  if (isfinite(hv) && hv != 0 && a + hv >= 0) outf(o, "Avec h = %s : taux ≈ %s (pente de la sécante).\n", N(hv), G(k / (sqrt(a + hv) + sqrt(a))));
  outf(o, "= Étape 4 : la limite quand h tend vers 0\n%s tend vers %s, donc %s + %s tend vers %s et le taux tend vers %s/(%s).\n", RAH, RA, RAH, RA, R2, K, R2);
  outf(o, "Donc f est dérivable en %s et f'(%s) = %s (formule du cours : (√x)' = 1/(2√x)).\n", A, A, M);
  char TG[96]; /* la tangente, arrondie si √a n'est pas entier */
  if (is_int(sqrt(a))) fmt(TG, sizeof TG, "= %s", pstr(tg));
  else fmt(TG, sizeof TG, "≈ %sx %s %s", G(m), tg[0] < 0 ? "-" : "+", G(fabs(tg[0])));
  outf(o, "= Tangente\ny = f'(%s)(x - %s) + f(%s) %s\n", A, Ap, A, TG);
  COPIE_BEGIN
  outf(W, "Soit h un réel non nul, avec %s ≥ 0.\n[f(%s) - f(%s)]/h = %s(%s - %s)/h = %s(%s - %s)(%s + %s) / [h(%s + %s)]\n", ah, ah, A, kk, RAH, RA, kk,
       RAH, RA, RAH, RA, RAH, RA);
  outf(W, "Au numérateur, (a - b)(a + b) = a² - b² donne %s, donc [f(%s) - f(%s)]/h = %s / [h(%s + %s)] = %s / (%s + %s).\n", KH, ah, A, KH, RAH, RA, K, RAH, RA);
  outf(W, "Quand h tend vers 0, %s tend vers %s, donc le taux tend vers %s/(%s).\n", RAH, RA, K, R2);
  outf(W, "Donc f est dérivable en %s et f'(%s) = %s.\n", A, A, M);
  COPIE_END
  answers(o, "! f'(%s) = %s\nTaux de variation : %s / (%s + %s)\nTangente en %s : y %s\n", A, M, K, RAH, RA, A, TG);
  return 1;
}
static void run_tauxvar1(const double *v, const char *const *s, Out *o, char *pL) {
  double a = v[1];
  const char *q1 = s[1];
  while (*q1 == ' ') q1++;
  char DL = def_letter(s[0]), C = *q1 >= 'a' && *q1 <= 'z' && *q1 != 'x' && *q1 != 'e' && q1[1] == '(' ? *q1 : 0;
  NEED(!DL || !C || C == DL, "Le champ a n'utilise pas le même nom que la fonction (ex : g(x) et g(3)).");
  *pL = DL ? DL : C ? C : 'f';
  NEED(*pL != 'h', "Ta fonction s'appelle h, comme l'accroissement h du taux de variation : renomme-la (g par exemple).");
  if (!isfinite(a)) { /* a écrit « f(-3) », « g(-3 + h) » ou « -3 + h » : on garde -3 */
    char t2[FIELD_LEN];
    size_t n = 0;
    const char *q = q1;
    if (C) q += 2;
    for (; *q && n < sizeof t2 - 1; q++) if (*q != ' ') t2[n++] = *q;
    t2[n] = 0;
    if (n && t2[n - 1] == ')' && C) t2[--n] = 0;
    if (n >= 2 && t2[n - 1] == 'h' && t2[n - 2] == '+') t2[n -= 2] = 0;
    else if (n == 1 && t2[0] == 'h') t2[0] = '0';
    a = cval(t2);
  }
  cas_reset();
  int f = cas_parse(s[0]);
  CAS_NEED(f);
  double c[PD], b[PD] = {0}, t[PD] = {0}, hv = v[2];
  int dg = poly(f, c);
  if (dg < 0 && tauxvar_inv_sqrt(o, f, a, hv)) return;
  NEED(dg >= 0, "Ici f doit être un polynôme, k/x ou k√x. Pour e^x ou ln : calculateur Dérivée et variations.");
  NEED(isfinite(a) && fabs(a) <= 1e6, "Donne a, l'abscisse du point (ex : 1).");
  for (int k = 0; k <= dg; k++) /* (a+h)^k = somme des C(k,j) a^(k-j) h^j */
    for (int j = 0, cb = 1; j <= k; j++) { b[j] += c[k] * cb * pow(a, k - j); cb = cb * (k - j) / (j + 1); }
  for (int j = 1; j < PD; j++) t[j - 1] = b[j];
  double fa = b[0], m = b[1], tg[PD] = {fa - m * a, m};
  char A[24], ah[40];
  fmt(A, sizeof A, "%s", N(a));
  if (a == 0) fmt(ah, sizeof ah, "h"); else fmt(ah, sizeof ah, "%s + h", A);
  const char *fs = pstr(c);
  char F[200];
  fmt(F, sizeof F, "%s", fs);
  outf(o, "= Ce qu'on cherche\nf(x) = %s. Le taux de variation de f entre %s et %s est [f(%s) - f(%s)]/h, avec h ≠ 0.\n", F, A, ah, ah, A);
  outf(o, "C'est la pente de la sécante (AM), avec A(%s ; f(%s)) et M(%s ; f(%s)) sur la courbe.\n", A, A, ah, ah);
  outf(o, "Quand h tend vers 0, M se rapproche de A : si ce taux tend vers un nombre m, f est dérivable en %s et f'(%s) = m, la pente de la tangente en A.\n", A, A);
  const char *fx = skip_def(s[0]);
  char SA[200], SH[200];
  fmt(SA, sizeof SA, "%s", fx_show(fx, A));
  fmt(SH, sizeof SH, "%s", fx_show(fx, ah));
  if (SA[0]) outf(o, "= Étape 1 : f(%s)\nOn remplace x par %s : f(%s) = %s = %s.\n", A, A, A, SA, N(fa));
  else outf(o, "= Étape 1 : f(%s)\nOn remplace x par %s : f(%s) = %s.\n", A, A, A, N(fa));
  outf(o, "= Étape 2 : f(%s), développé\nOn remplace chaque x par (%s), puis on développe :\n", ah, ah);
  if (SH[0]) outf(o, "f(%s) = %s\n", ah, SH);
  for (int k = dg; k >= 1; k--) {
    if (fabs(c[k]) < 1e-12) continue;
    double e[PD] = {0};
    for (int j = 0, cb = 1; j <= k; j++) { e[j] = c[k] * cb * pow(a, k - j); cb = cb * (k - j) / (j + 1); }
    char co[24] = "";
    if (c[k] == -1) fmt(co, sizeof co, "-");
    else if (c[k] != 1) fmt(co, sizeof co, "%s × ", N(c[k]));
    if (k == 1) outf(o, "%s(%s) = %s\n", co, ah, hstr(e));
    else outf(o, "%s(%s)^%d = %s\n", co, ah, k, hstr(e));
  }
  if (fabs(c[0]) > 1e-12) outf(o, "Le terme constant %s reste tel quel.\n", N(c[0]));
  outf(o, "En regroupant : f(%s) = %s.\n", ah, hstr(b));
  if (dg >= 2 && a != 0) outf(o, dg == 2 ? "Rappel : (a + h)² = a² + 2ah + h².\n" : "Rappel : (a + h)² = a² + 2ah + h² ; (a + h)³ = a³ + 3a²h + 3ah² + h³.\n");
  double dlt[PD] = {0};
  for (int j = 1; j < PD; j++) dlt[j] = b[j];
  outf(o, "= Étape 3 : la différence\nf(%s) - f(%s) = %s - (%s) = %s.\n", ah, A, hstr(b), N(fa), hstr(dlt));
  outf(o, "Le terme constant f(%s) s'élimine toujours : chaque terme restant contient h.\n", A);
  outf(o, "= Étape 4 : le taux de variation\nOn divise par h (h ≠ 0) : chaque puissance de h baisse de 1.\n[f(%s) - f(%s)]/h = %s.\n", ah, A, hstr(t));
  if (isfinite(hv) && hv != 0) {
    double r = 0;
    for (int j = PD - 1; j >= 0; j--) r = r * hv + t[j];
    outf(o, "Avec h = %s : taux = %s (pente de la sécante entre %s et %s).\n", N(hv), N(r), A, N(a + hv));
  }
  outf(o, "= Étape 5 : la limite quand h tend vers 0\n");
  if (dg >= 2) outf(o, "Les termes en h, h², ... tendent vers 0 ; il reste le terme sans h : %s.\n", N(m));
  else outf(o, "Le taux ne dépend pas de h : il vaut %s (une droite a la même pente partout).\n", N(m));
  outf(o, "Donc f est dérivable en %s et f'(%s) = %s.\n", A, A, N(m));
  char xa[40];
  if (a == 0) fmt(xa, sizeof xa, "x"); else fmt(xa, sizeof xa, "x %s %s", a < 0 ? "+" : "-", N(fabs(a)));
  outf(o, "= Tangente en A(%s ; %s)\ny = f'(%s)(%s) + f(%s) = %s(%s) %s %s\ny = %s\n", A, N(fa), A, xa, A, N(m), xa, fa < 0 ? "-" : "+", N(fabs(fa)), pstr(tg));
  outf(o, "= Vérification\nAvec les formules du cours, f'(x) se dérive terme à terme ; en x = %s on retrouve bien %s (calculateur Dérivée et variations).\n", A, N(m));
  char T[80], D[80], B[80];
  fmt(T, sizeof T, "%s", hstr(t));
  fmt(D, sizeof D, "%s", hstr(dlt));
  fmt(B, sizeof B, "%s", hstr(b));
  COPIE_BEGIN
  if (SA[0] && SH[0] && strcmp(SH, B)) outf(W, "Soit h un réel non nul. f(%s) = %s = %s et\nf(%s) = %s = %s.\n", VIRG(A), VS(SA), CP(fa), VIRG(ah), VS(SH), VS(B));
  else outf(W, "Soit h un réel non nul. f(%s) = %s et\nf(%s) = %s.\n", VIRG(A), CP(fa), VIRG(ah), VS(B));
  outf(W, "Donc f(%s) - f(%s) = %s, et\n[f(%s) - f(%s)]/h = %s.\n", VIRG(ah), VIRG(A), VS(D), VIRG(ah), VIRG(A), VS(T));
  outf(W, "Quand h tend vers 0, %s tend vers %s.\n", VS(T), CP(m));
  outf(W, "Donc f est dérivable en %s et f'(%s) = %s.\n", VIRG(A), VIRG(A), CP(m));
  outf(W, "La tangente en A a pour équation y = f'(%s)(%s) + f(%s), soit y = %s.\n", VIRG(A), VIRG(xa), VIRG(A), VS(pstr(tg)));
  COPIE_END
  answers(o, "! f'(%s) = %s\nTaux de variation : %s\nf(%s) = %s ; f(%s) = %s\nTangente en %s : y = %s\n", A, N(m), T, A, N(fa), ah, B, A, pstr(tg));
}
static void run_tauxvar(const double *v, const char *const *s, Out *o) {
  char L = 'f';
  run_tauxvar1(v, s, o, &L);
  fn_rename(o, L);
}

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
  char tg[120]; /* y = 4(x - 2) + 5, y = -(x + 1) - 3, y = (1/2)x + 1 */
  {
    const char *k = N(dfa);
    fmt(tg, sizeof tg, "%s%s%s%s %s", strchr(k, '/') ? "(" : "", !strcmp(k, "1") ? "" : !strcmp(k, "-1") ? "-" : k, strchr(k, '/') ? ")" : "", xminus(a), PMV(fa));
  }
  outf(o, "= Tangente\n! y = f'(a)(x - a) + f(a)\ny = %s\n", VS(tg));
  double p = fa - dfa * a;
  outf(o, "! y = %s\n", lin3(dfa, p, 0, "x", "", NULL));
  outf(o, "En clair : c'est la droite qui touche la courbe au point (%s ; %s) avec la même pente.\n", N(a), N(fa));
  if (dfa == 0) outf(o, "f'(a) = 0 : la tangente est horizontale (souvent un maximum ou un minimum).\n");
  COPIE_BEGIN
  outf(W, "f est dérivable en a = %s, avec f'(x) = ", CP(a)); prv(W, df);
  outf(W, ".\nf(%s) = %s et f'(%s) = %s.\n", CP(a), CP(fa), CP(a), CP(dfa));
  outf(W, "La tangente à Cf au point d'abscisse %s a pour équation y = f'(a)(x - a) + f(a),\n", CP(a));
  if (a == 0) outf(W, "soit y = %s.\n", VS(lin3(dfa, p, 0, "x", "", NULL)));
  else outf(W, "soit y = %s, c'est-à-dire y = %s.\n", VS(tg), VS(lin3(dfa, p, 0, "x", "", NULL)));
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
    if (fabs(ps) < 1e-12) outf(W, "%s·%s = 0, donc %s et %s sont orthogonaux.\n", U, V, U, V);
    else if (n1 > 0 && n2 > 0) {
      outf(W, "‖%s‖ = √(%s² + %s²) = %s ; ", U, CPP(x), CPP(y), VS(root_str(x * x + y * y)));
      outf(W, "‖%s‖ = √(%s² + %s²) = %s.\n", V, CPP(x2), CPP(y2), VS(root_str(x2 * x2 + y2 * y2)));
      double cc = fmax(-1, fmin(1, ps / (n1 * n2)));
      outf(W, "cos(%s, %s) = %s·%s / (‖%s‖ × ‖%s‖) %s %s, donc l'angle mesure environ %s°.\n", U, V, U, V, U, V, EQ(cc), VIRG(G(cc)), VIRG(M(acos(cc) * 180 / PI)));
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
  static const char th[] = "= Théorème d'Al-Kashi\n! a² = b² + c² - 2bc × cos(Â)\nC'est Pythagore pour tous les triangles (si Â = 90°, cos Â = 0).\n";
  if (isfinite(A)) {
    double a2 = b * b + c * c - 2 * b * c * cos(A * PI / 180);
    NEED(A > 0 && A < 180, "L'angle Â d'un triangle est entre 0° et 180°.");
    outf(o, th);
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
  NEED(a < b + c && b < a + c && c < a + b, "Ces trois longueurs ne forment pas un triangle : le plus grand côté doit être plus petit que la somme des deux autres.");
  outf(o, th);
  double cA = (b * b + c * c - a * a) / (2 * b * c), cB = (a * a + c * c - b * b) / (2 * a * c);
  double Ad = acos(cA) * 180 / PI, Bd = acos(cB) * 180 / PI;
  outf(o, "= Les angles\ncos(Â) = (b² + c² - a²) / (2bc) ≈ %s, Â ≈ %s°\n", M(cA), M(Ad));
  outf(o, "cos(B̂) = (a² + c² - b²) / (2ac) ≈ %s, B̂ ≈ %s°\nĈ = 180° - Â - B̂ ≈ %s°\n", M(cB), M(Bd), M(180 - Ad - Bd));
  outf(o, "Vérification : Â + B̂ + Ĉ = 180°.\n");
  COPIE_BEGIN
  outf(W, "D'après le théorème d'Al-Kashi, a² = b² + c² - 2bc × cos(Â), donc cos(Â) = (b² + c² - a²) / (2bc).\n");
  outf(W, "cos(Â) = (%s² + %s² - %s²) / (2 × %s × %s)", CP(b), CP(c), CP(a), CP(b), CP(c));
  outf(W, " %s %s, donc Â %s %s°.\n", EQ(cA), VIRG(G(cA)), EQ(Ad), VIRG(M(Ad)));
  outf(W, "De même, cos(B̂) = (a² + c² - b²) / (2ac) %s %s, donc B̂ %s %s°.\n", EQ(cB), VIRG(G(cB)), EQ(Bd), VIRG(M(Bd)));
  outf(W, "La somme des angles d'un triangle vaut 180°, donc Ĉ = 180° - Â - B̂ %s %s°.\n", EQ(180 - Ad - Bd), VIRG(M(180 - Ad - Bd)));
  COPIE_END
  answers(o, "! Â %s %s° ; B̂ %s %s° ; Ĉ %s %s°\n%s\n", EQ(Ad), M(Ad), EQ(Bd), M(Bd), EQ(180 - Ad - Bd), M(180 - Ad - Bd),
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
    outf(o, "! P_B(A) %s%s%s %s\n", fr[0] ? "= " : "", fr, fr[0] ? " ≈" : "≈", N(round(pab / pb * 10000) / 10000));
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


/* Suites : un seul calculateur. Champs : u(0) ou des termes, a, b (u(n+1) = a u(n) + b), rang n, seuil, signe.
   Sans a : des termes donnés, je trouve la règle (« u1=3 6 12 » : premier rang 1) ; avec a et un seuil : boucle
   while et tableur ; avec a seul : formule explicite, termes, limite. */
static const char *suite_route(const double *v, const char *const *s, double *v2, const char **s2) {
  for (int i = 0; i < 6; i++) v2[i] = NAN, s2[i] = "";
  if (!s[1][0]) {
    const char *t = s[0];
    while (*t == ' ') t++;
    int rk = 0;
    if (t[0] == 'u' && t[1] >= '0' && t[1] <= '9' && t[2] == '=' && !strchr(t + 3, '=')) rk = t[1] - '0', t += 3;
    static char r[2];
    r[0] = (char)('0' + rk), r[1] = 0;
    s2[0] = t, s2[1] = r, s2[2] = s[3], s2[3] = s[4], s2[4] = s[5];
    v2[0] = parse_number(t), v2[1] = rk, v2[2] = v[3], v2[3] = v[4];
    return "suite_auto";
  }
  if (s[4][0]) {
    s2[0] = s[0], s2[1] = s[1], s2[2] = s[2], s2[3] = s[4], s2[4] = s[5], s2[5] = v[3] >= 1000 ? s[3] : ""; /* rang ≥ 1000 : l'année de u(0) */
    v2[0] = v[0], v2[1] = v[1], v2[2] = s[2][0] ? v[2] : 0, v2[3] = v[4], v2[5] = v[3] >= 1000 ? v[3] : NAN;
    return "algo_suite";
  }
  s2[0] = s[0], s2[1] = s[1], s2[2] = "0", s2[3] = "0", s2[4] = s[2], s2[5] = s[3];
  v2[0] = v[0], v2[1] = v[1], v2[2] = 0, v2[3] = 0, v2[4] = s[2][0] ? v[2] : 0, v2[5] = s[3][0] ? v[3] : 10;
  return "suite_rec";
}
static void run_suites(const double *v, const char *const *s, Out *o) {
  double v2[6];
  const char *s2[6];
  const char *id = suite_route(v, s, v2, s2);
  if (id[6] == 'a') run_suite_auto(v2, s2, o);
  else if (id[0] == 'a') run_algo_suite(v2, s2, o);
  else run_suite(v2, s2, o);
}

/* ---------- Vérifier ma réponse : fonctions, droites ----------
   Une expression de l'élève est comparée à celle attendue en quelques points (égales partout : même fonction) ; une
   erreur connue est reconnue quand l'expression refaite avec l'erreur redonne exactement la sienne. */
static const double CK_X[6] = {-2.7, -1.3, 0.35, 0.6, 1.9, 3.4};
/* Les valeurs du nœud st aux points CK_X valent-elles R (NAN : point ignoré) ? 1 oui, 0 non, -1 trop peu de points. */
static int ck_vals(int st, const double *R) {
  int ok = 0;
  for (int k = 0; k < 6; k++) {
    if (!isfinite(R[k])) continue;
    double y = ev(st, CK_X[k]);
    if (!isfinite(y) || fabs(y - R[k]) > 1e-7 * fmax(1, fabs(R[k]))) return 0;
    ok++;
  }
  return ok >= 3 ? 1 : -1;
}
static void ck_fill(int i, double *R) { for (int k = 0; k < 6; k++) R[k] = ev(i, CK_X[k]); }
static const char *ck_after_eq(const char *s) { const char *e = strrchr(s, '='); return e ? e + 1 : s; }
/* (u ± v)^2 refait sans le double produit : (u)^2 + (v)^2, ou (u)^2 ± (v)^2 avec sign. 0 s'il n'y a pas de carré d'une somme. */
static int ck_naive_sq(const char *in, char *out, size_t cap, int sign) {
  size_t n = 0;
  int done = 0;
  for (const char *p = in; *p && n + 1 < cap;) {
    if (*p == '(' && (p == in || !isalpha((unsigned char)p[-1]))) {
      const char *q = p, *sp = NULL;
      int dep = 0, nsp = 0;
      do { if (*q == '(') dep++; else if (*q == ')') dep--; q++; } while (*q && dep);
      int sq = !dep && ((q[0] == '^' && q[1] == '2' && !isdigit((unsigned char)q[2])) || !strncmp(q, "²", strlen("²")));
      for (const char *c = p + 2; sq && c < q - 1; c++) {
        if (*c == '(') dep++; else if (*c == ')') dep--;
        else if (!dep && (*c == '+' || *c == '-') && !strchr("^*/(", c[-1])) sp = c, nsp++;
      }
      if (sq && nsp == 1) {
        char u[FIELD_LEN], w[FIELD_LEN];
        size_t lu = (size_t)(sp - p - 1), lw = (size_t)(q - 2 - sp);
        if (lu >= sizeof u || lw >= sizeof w) return 0;
        memcpy(u, p + 1, lu), u[lu] = 0, memcpy(w, sp + 1, lw), w[lw] = 0;
        n += fmt(out + n, cap - n, "((%s)^2%c(%s)^2)", u, sign ? *sp : '+', w);
        p = q + 2, done = 1;
        continue;
      }
    }
    out[n++] = *p++;
  }
  out[n] = 0;
  return done && n + 1 < cap;
}
/* Une parenthèse qui contient la variable et qui n'est pas celle d'une fonction (ln, e^, √) : pas encore développé. */
static int ck_paren(const char *s) {
  for (const char *p = s; *p; p++)
    if (*p == '(' && (p == s || (!isalpha((unsigned char)p[-1]) && p[-1] != '^' && (unsigned char)p[-1] != 0x9A))) {
      int dep = 0;
      for (const char *q = p; *q; q++) { if (*q == '(') dep++; else if (*q == ')' && !--dep) break; else if (*q == 'x' || *q == 'h') return 1; }
    }
  return 0;
}
/* Développer : l'expression développée (ou la valeur de f(3), g(-2)...). */
static void ck_dev(Out *o, const char *const *s0) {
  const char *s[2] = {skip_def(s0[0]), skip_def(s0[1])}, *ans = ck_after_eq(s0[2]);
  char in[256], alt[300], L = call_letter(s[0], s[1][0] != 0, 0);
  if (L ? !dev_subst(s[0], s[1], in, sizeof in, 0, L) : fmt(in, sizeof in, "%s", s[0]) >= sizeof in) return;
  VAR = strchr(in, 'h') ? 'h' : 'x';
  double R[6];
  cas_reset();
  int ref = cas_parse(in), st = cas_parse(ans), r = -1;
  if (ref >= 0) ck_fill(ref, R);
  if (ref >= 0 && st >= 0) r = ck_vals(st, R);
  if (r == 1) ck_say(o, ck_paren(ans) ? 4 : 2, "c'est égal, mais il reste des parenthèses", ck_paren(ans) ? "développe-les, puis réduis." : NULL);
  else if (r < 0) ck_say(o, -1, NULL, VAR == 'h' ? "2h^2 + 3h - 5" : "x^2 - x + 7");
  else {
    int m = 0;
    for (int sign = 0; sign < 2 && !m; sign++)
      if (ck_naive_sq(in, alt, sizeof alt, sign)) {
        cas_reset();
        int a = cas_parse(alt);
        st = cas_parse(ans);
        if (a >= 0 && st >= 0) { ck_fill(a, R); m = ck_vals(st, R) == 1; }
      }
    if (m) ck_say(o, 0, "(a + b)² sans le double produit", "(a + b)² = a² + 2ab + b² et (a - b)² = a² - 2ab + b².");
    else ck_say(o, 0, NULL, "développe chaque produit, attention aux signes devant les parenthèses, puis réduis.");
  }
  VAR = 'x';
}
static void vr_dev(const double *v, const char *const *s, Out *o) { run_dev(v, s, o); if (ck_want(o, s[2])) ck_dev(o, s); }
/* Dérivée : f'(x). Erreurs connues : (uv)' = u'v', (u/v)' = u'/v' ou sans le v², (e^u)' et (u^n)' sans u'. */
static void ck_deriv(Out *o, const char *const *s) {
  const char *ans = ck_after_eq(s[3]);
  double R[6];
  cas_reset();
  int f = cas_parse(s[0]);
  if (f < 0) return;
  int df = d(f), st = cas_parse(ans), r;
  if (perr || st < 0) { ck_say(o, -1, NULL, "2x*e^x + x^2*e^x"); return; }
  ck_fill(df, R);
  if ((r = ck_vals(st, R)) != 0) { ck_say(o, r > 0 ? 2 : -2, NULL, r > 0 ? NULL : "f n'existe qu'en trop peu de points testés."); return; }
  E e = ex[f];
  int alt[3] = {-1, -1, -1};
  const char *err[3] = {0}, *hint[3] = {0};
  if (e.op == '*' && !cst(e.a) && !cst(e.b))
    alt[0] = mk('*', d(e.a), d(e.b)), err[0] = "(uv)' pris comme u'v'", hint[0] = "(uv)' = u'v + uv'.";
  if (e.op == '/' && !cst(e.b)) {
    int u = e.a, w = e.b, du = d(u), dw = d(w), num_ = mk('-', mk('*', du, w), mk('*', u, dw));
    if (!cst(u)) alt[0] = mk('/', du, dw), err[0] = "(u/v)' pris comme u'/v'", hint[0] = "(u/v)' = (u'v - uv')/v².";
    alt[1] = mk('/', num_, w), err[1] = "l'oubli du carré de v", hint[1] = "(u/v)' = (u'v - uv')/v² : le dénominateur est au carré.";
    alt[2] = mk('/', mk('-', mk('*', u, dw), mk('*', du, w)), mk('*', w, w)), err[2] = "le signe du numérateur", hint[2] = "(u/v)' = (u'v - uv')/v², dans cet ordre.";
  }
  if (e.op == 'E' && ex[e.a].op != 'x' && !cst(e.a)) alt[0] = f, err[0] = "l'oubli de u'", hint[0] = "(e^u)' = u' × e^u.";
  if (e.op == '^' && cst(e.b) && ex[e.a].op != 'x' && !cst(e.a))
    alt[0] = mk('*', e.b, mk('^', e.a, mk('-', e.b, num(1)))), err[0] = "l'oubli de u'", hint[0] = "(u^n)' = n × u' × u^(n-1).";
  for (int k = 0; k < 3; k++) {
    if (alt[k] < 0 || perr) continue;
    ck_fill(alt[k], R);
    if (ck_vals(st, R) == 1) { ck_say(o, 0, err[k], hint[k]); return; }
  }
  ck_say(o, 0, NULL, "dérive terme à terme ; pour un produit, (uv)' = u'v + uv'.");
}
static void vr_deriv(const double *v, const char *const *s, Out *o) { run_deriv(v, s, o); if (ck_want(o, s[3])) ck_deriv(o, s); }
/* Nombre dérivé : f'(a) (un nombre), ou le taux de variation en fonction de h (« 4 + 2h »). */
static void ck_tauxvar(Out *o, const double *v, const char *const *s) {
  double a = v[1], R[6];
  if (!isfinite(a)) { /* « f(-3) », « g(-3 + h) », « -3 + h » : on garde -3 */
    char t[FIELD_LEN];
    size_t n = 0;
    const char *q = s[1];
    while (*q == ' ') q++;
    if (isalpha((unsigned char)*q) && q[1] == '(') q += 2;
    for (; *q && *q != ')' && n < sizeof t - 1; q++) if (*q != ' ') t[n++] = *q;
    t[n] = 0;
    char *hp = strstr(t, "+h");
    if (hp) *hp = 0;
    a = cval(t);
  }
  if (!isfinite(a)) return;
  const char *ans = ck_after_eq(s[3]);
  cas_reset();
  int f = cas_parse(s[0]);
  if (f < 0) return;
  double fa = ev(f, a), dfa = ev(d(f), a);
  if (strchr(ans, 'h')) { /* le taux (f(a + h) - f(a)) / h */
    VAR = 'h';
    int st = cas_parse(ans);
    VAR = 'x';
    if (st < 0) { ck_say(o, -1, NULL, "4 + 2h"); return; }
    for (int k = 0; k < 6; k++) R[k] = (ev(f, a + CK_X[k]) - fa) / CK_X[k];
    int r = ck_vals(st, R);
    int fin = isfinite(ev(st, 0)); /* simplifié par h : il existe en h = 0 */
    if (r) { ck_say(o, r > 0 ? (fin ? 2 : 4) : -1, "c'est égal, mais h n'est pas encore simplifié", r > 0 ? (fin ? NULL : "développe, puis simplifie par h.") : "4 + 2h"); return; }
    for (int k = 0; k < 6; k++) R[k] = ev(f, a + CK_X[k]) - fa;
    if (ck_vals(st, R) == 1) ck_say(o, 0, "l'oubli de la division par h", "le taux de variation est (f(a + h) - f(a)) / h.");
    else ck_say(o, 0, NULL, "développe f(a + h), retire f(a), puis simplifie par h.");
    return;
  }
  Ans A;
  if (ans_read(ans, &A, 0) != 1) { ck_say(o, -1, NULL, "3 (le nombre f'(a)), ou 4 + 2h (le taux)"); return; }
  double h = s[2][0] ? v[2] : NAN, sec = (ev(f, a + h) - fa) / h;
  int r;
  if ((r = ck_near(A.x[0], A.dec[0], dfa))) ck_say(o, r, NULL, NULL);
  else if (isfinite(sec) && (r = ck_near(A.x[0], A.dec[0], sec))) ck_say(o, r, NULL, "C'est la pente de la sécante, pour ce h.");
  else if (ck_near(A.x[0], A.dec[0], fa) && fa != dfa) ck_say(o, 0, "f(a) au lieu de f'(a)", "f'(a) est la limite du taux de variation quand h tend vers 0.");
  else ck_say(o, 0, NULL, "calcule le taux (f(a + h) - f(a)) / h, simplifie par h, puis fais tendre h vers 0.");
}
static void vr_tauxvar(const double *v, const char *const *s, Out *o) { run_tauxvar(v, s, o); if (ck_want(o, s[3])) ck_tauxvar(o, v, s); }
/* Une droite écrite par l'élève (« y = 2x + 3 », « 2x - y + 3 = 0 », « x = 4 ») : pente m et ordonnée p (vert : x = p).
   dec : le plus de décimales tapées (les nombres arrondis sont acceptés à cette précision). 0 si ce n'est pas une droite. */
static int ck_line(const char *ans, double *m, double *p, int *vert, int *dec) {
  double a, b, c;
  if (!strchr(ans, '=') || !line_parse(ans, &a, &b, &c)) return 0;
  *dec = -1;
  for (const char *q = strchr(ans, '.'); q; q = strchr(q + 1, '.')) { int k = 0; while (isdigit((unsigned char)q[k + 1])) k++; if (k > *dec) *dec = k; }
  if (*dec == 0) *dec = -1;
  *vert = b == 0;
  if (*vert) *m = 0, *p = -c / a; else *m = -a / b, *p = -c / b;
  return 1;
}
/* Tangente : y = f'(a)(x - a) + f(a), sous n'importe quelle forme. */
static void ck_tangente(Out *o, const double *v, const char *const *s) {
  if (!isfinite(v[1])) { ck_say(o, -2, NULL, "Je vérifie la tangente en un point a donné."); return; }
  double a = v[1], sm, sp;
  int vert, dec;
  cas_reset();
  int f = cas_parse(s[0]);
  if (f < 0) return;
  double fa = ev(f, a), m = ev(d(f), a), p = fa - m * a;
  if (!ck_line(s[3], &sm, &sp, &vert, &dec)) { ck_say(o, -1, NULL, "y = 4x - 3"); return; }
  int rm = vert ? 0 : ck_near(sm, dec, m), rp = vert ? 0 : ck_near(sp, dec, p);
  if (rm && rp) ck_say(o, rm < rp ? rm : rp, NULL, NULL);
  else if (rm && a && ck_near(sp, dec, fa + m * a)) ck_say(o, 0, "le signe dans (x - a)", "y = f'(a)(x - a) + f(a) : c'est x moins a.");
  else if (rm && a && ck_near(sp, dec, fa)) ck_say(o, 0, "l'oubli du (x - a)", "y = f'(a)(x - a) + f(a) : développe f'(a)(x - a).");
  else if (!vert && ck_near(sm, dec, fa) && ck_near(sp, dec, m - fa * a) && fa != m) ck_say(o, 0, "f(a) et f'(a) échangés", "la pente est f'(a), le point est (a ; f(a)).");
  else if (rm) ck_say(o, 0, NULL, "la pente est juste ; revois la suite : y = f'(a)(x - a) + f(a).");
  else ck_say(o, 0, NULL, "la pente de la tangente est f'(a) : calcule f'(x), puis remplace x par a.");
}
static void vr_tangente(const double *v, const char *const *s, Out *o) { run_tangente(v, s, o); if (ck_want(o, s[3])) ck_tangente(o, v, s); }
/* Droite par deux points : son équation (toute forme), ou sa pente m (un nombre). */
static void ck_droite(Out *o, const double *v, const char *const *s) {
  if (s[4][0] || !(isfinite(v[0]) && isfinite(v[1]) && isfinite(v[2]) && isfinite(v[3]))) { ck_say(o, -2, NULL, "Je vérifie la droite donnée par deux points A et B."); return; }
  double xa = v[0], ya = v[1], dx = v[2] - xa, dy = v[3] - ya, m = dx ? dy / dx : NAN, p = ya - m * xa, sm, sp;
  int vert, dec, rm, rp;
  if (!strchr(s[5], '=')) { /* la pente seule */
    Ans A;
    if (ans_read(s[5], &A, 0) != 1) { ck_say(o, -1, NULL, "y = 2x + 3, ou la pente : 2"); return; }
    sm = A.x[0], dec = A.dec[0];
    if (!dx) ck_say(o, 0, NULL, "A et B ont la même abscisse : la droite est verticale, sans pente.");
    else if ((rm = ck_near(sm, dec, m))) ck_say(o, rm, NULL, NULL);
    else if (dy && ck_near(sm, dec, dx / dy)) ck_say(o, 0, "Δx/Δy au lieu de Δy/Δx", "m = (yB - yA)/(xB - xA) : les ordonnées en haut.");
    else if (ck_near(sm, dec, -m)) ck_say(o, 0, "le signe de la pente", "m = (yB - yA)/(xB - xA) : le même ordre en haut et en bas.");
    else ck_say(o, 0, NULL, "m = (yB - yA)/(xB - xA).");
    return;
  }
  if (!ck_line(s[5], &sm, &sp, &vert, &dec)) { ck_say(o, -1, NULL, "y = 2x + 3 ; 2x - y + 3 = 0 ; x = 4"); return; }
  if (!dx) { rp = vert ? ck_near(sp, dec, xa) : 0; ck_say(o, rp, NULL, rp ? NULL : "A et B ont la même abscisse : la droite est verticale, x = cette abscisse."); return; }
  rm = vert ? 0 : ck_near(sm, dec, m), rp = vert ? 0 : ck_near(sp, dec, p);
  if (rm && rp) ck_say(o, rm < rp ? rm : rp, NULL, NULL);
  else if (!vert && dy && ck_near(sm, dec, dx / dy)) ck_say(o, 0, "Δx/Δy au lieu de Δy/Δx", "m = (yB - yA)/(xB - xA) : les ordonnées en haut.");
  else if (!vert && ck_near(sm, dec, -m)) ck_say(o, 0, "le signe de la pente", "m = (yB - yA)/(xB - xA) : le même ordre en haut et en bas.");
  else if (rm && xa && ck_near(sp, dec, ya + m * xa)) ck_say(o, 0, "le signe de p", "p = yA - m × xA.");
  else if (rm) ck_say(o, 0, NULL, "la pente est juste ; pour p, remplace x et y par les coordonnées de A.");
  else ck_say(o, 0, NULL, "m = (yB - yA)/(xB - xA), puis p avec un des deux points.");
}
static void vr_droite(const double *v, const char *const *s, Out *o) { run_droite(v, s, o); if (ck_want(o, s[5])) ck_droite(o, v, s); }

/* ---------- Vérifier ma réponse : probabilités, suites ---------- */
/* Une probabilité de l'élève parmi plusieurs possibles : juste en disant laquelle (« C'est P(X ≤ 2). »). 0 : aucune. */
static int ck_probas(Out *o, const Ans *A, const double *val, const char *const *name, int n) {
  for (int i = 0; i < n; i++) {
    int r = ck_near(A->x[0], A->dec[0], val[i]);
    if (!r) continue;
    char h[48];
    fmt(h, sizeof h, "C'est %s.", name[i]);
    ck_say(o, r == 2 ? 2 : 3, NULL, h);
    return 1;
  }
  return 0;
}
static double ck_binom_pmf(double n, double p, double k) {
  if (k < 0 || k > n) return 0;
  if (p == 0 || p == 1) return (p == 0) == (k == 0) && (p == 1) == (k == n) ? 1 : 0;
  return exp(lgamma(n + 1) - lgamma(k + 1) - lgamma(n - k + 1) + k * log(p) + (n - k) * log(1 - p));
}
/* Loi binomiale : P(X = k), P(X ≤ k), P(X ≥ k)... ou E, V, σ sans k. */
static void ck_binom(Out *o, const double *v, const char *const *s) {
  double n = v[0], p = v[1], k = v[2];
  Ans A;
  if (ans_read(s[3], &A, 0) != 1) { ck_say(o, -1, NULL, "0.2907"); return; }
  if (A.x[0] < 0 || (A.x[0] > 1 && s[2][0])) { ck_say(o, 0, "une probabilité hors de [0 ; 1]", "une probabilité est toujours entre 0 et 1."); return; }
  if (!s[2][0]) {
    double val[3] = {n * p, n * p * (1 - p), sqrt(n * p * (1 - p))};
    static const char *const nm[3] = {"E(X) = np", "V(X) = np(1 - p)", "σ(X) = √V(X)"};
    if (!ck_probas(o, &A, val, nm, 3)) ck_say(o, 0, NULL, "E(X) = np ; V(X) = np(1 - p) ; σ(X) = √V(X).");
    return;
  }
  double le = 0;
  for (double j = 0; j <= k && j <= n; j++) le += ck_binom_pmf(n, p, j);
  double eq = ck_binom_pmf(n, p, k), val[5] = {eq, le, 1 - le + eq, le - eq, 1 - le};
  char nm_[5][24];
  const char *nm[5];
  static const char *const rel[5] = {"=", "≤", "≥", "<", ">"};
  for (int i = 0; i < 5; i++) fmt(nm_[i], sizeof nm_[i], "P(X %s %s)", rel[i], N(k)), nm[i] = nm_[i];
  if (ck_probas(o, &A, val, nm, 5)) return;
  double c = eq / (pow(p, k) * pow(1 - p, n - k)), w1 = pow(p, k) * pow(1 - p, n - k), w2 = c * pow(p, n - k) * pow(1 - p, k);
  if (k > 0 && k < n && ck_near(A.x[0], A.dec[0], w1)) ck_say(o, 0, "l'oubli du coefficient binomial", "P(X = k) = (k parmi n) × p^k × (1 - p)^(n - k).");
  else if (p != 0.5 && 2 * k != n && ck_near(A.x[0], A.dec[0], w2)) ck_say(o, 0, "les exposants échangés", "p à la puissance k (les succès), 1 - p à la puissance n - k.");
  else ck_say(o, 0, NULL, "P(X = k) = (k parmi n) × p^k × (1 - p)^(n - k) ; pour P(X ≤ k), on additionne.");
}
static void vr_binom(const double *v, const char *const *s, Out *o) { run_binom(v, s, o); if (ck_want(o, s[3])) ck_binom(o, v, s); }
/* Arbre de probabilités : P(B), P(A ∩ B), P_B(A)... */
static void ck_probacond(Out *o, const double *v, const char *const *s) {
  double pa = v[0], pba = v[1], pbna = v[2], pbk = v[3];
  if (isfinite(pbk) && pa > 0 && pa < 1) {
    if (!isfinite(pbna) && isfinite(pba)) pbna = (pbk - pa * pba) / (1 - pa);
    else if (!isfinite(pba) && isfinite(pbna)) pba = (pbk - (1 - pa) * pbna) / pa;
  }
  double pab = pa * pba, pnab = (1 - pa) * pbna, pb = pab + pnab;
  Ans A;
  if (ans_read(s[4], &A, 0) != 1) { ck_say(o, -1, NULL, "0.0293"); return; }
  if (A.x[0] < 0 || A.x[0] > 1) { ck_say(o, 0, "une probabilité hors de [0 ; 1]", pb > 0 && ck_near(A.x[0], A.dec[0], pb / pab) ? "P_B(A) = P(A ∩ B) / P(B) : le quotient est à l'envers." : "une probabilité est toujours entre 0 et 1."); return; }
  double val[8] = {pb, pab, pnab, pb > 0 ? pab / pb : NAN, pb > 0 ? pnab / pb : NAN, pa * (1 - pba), (1 - pa) * (1 - pbna), 1 - pb};
  static const char *const nm[8] = {"P(B)", "P(A ∩ B)", "P(Ā ∩ B)", "P_B(A)", "P_B(Ā)", "P(A ∩ B̄)", "P(Ā ∩ B̄)", "P(B̄)"};
  if (ck_probas(o, &A, val, nm, 8)) return;
  if (ck_near(A.x[0], A.dec[0], pba + pbna)) ck_say(o, 0, "les probabilités totales sans les poids", "P(B) = P(A) × P_A(B) + P(Ā) × P_Ā(B).");
  else if (ck_near(A.x[0], A.dec[0], pab / pa) && pa != 1) ck_say(o, 0, "P_A(B) au lieu de P_B(A)", "P_B(A) = P(A ∩ B) / P(B) : on divise par P(B).");
  else ck_say(o, 0, NULL, "on multiplie le long d'une branche, on additionne les chemins qui mènent à B.");
}
static void vr_probacond(const double *v, const char *const *s, Out *o) { run_probacond(v, s, o); if (ck_want(o, s[4])) ck_probacond(o, v, s); }
/* Suites u(n+1) = a×u(n) + b : u(n) au rang demandé, ou le premier rang du seuil. */
static void ck_suite(Out *o, const double *v, const char *const *s, const char *ans) {
  if (!s[1][0] || !isfinite(v[0]) || !isfinite(v[1])) { ck_say(o, -2, NULL, "Je vérifie les suites u(n+1) = a×u(n) + b."); return; }
  double u0 = v[0], a = v[1], b = s[2][0] && isfinite(v[2]) ? v[2] : 0, x;
  Ans A;
  if (ans_read(ans, &A, 0) != 1) { ck_say(o, -1, NULL, s[4][0] ? "7 (le premier rang)" : "348.68 (la valeur de u(n))"); return; }
  x = A.x[0];
  int d = A.dec[0], r;
  if (s[4][0] && isfinite(v[4])) { /* le seuil */
    const char *op = s[5][0] ? s[5] : ">";
    int ge = strchr(op, '>') != NULL, lt = strchr(op, '<') != NULL, eq = strchr(op, '=') != NULL, k = -1, y0 = isfinite(v[3]) && v[3] >= 1000 ? (int)v[3] : 0;
    double S = v[4], u = u0;
    for (int n = 0; n <= 100000 && isfinite(u) && fabs(u) < 1e300; n++) {
      if (ge ? (eq ? u >= S : u > S) : lt ? (eq ? u <= S : u < S) : fabs(u - S) < 1e-9) { k = n; break; }
      u = a * u + b;
    }
    if (k < 0) { ck_say(o, -2, NULL, "La condition n'est jamais vraie dans la limite de recherche."); return; }
    if (x != floor(x)) ck_say(o, 0, NULL, "le rang est un entier n.");
    else if (x == k || (y0 && x == y0 + k)) ck_say(o, 2, NULL, NULL);
    else if (fabs(x - k) == 1 || (y0 && fabs(x - y0 - k) == 1)) ck_say(o, 0, "un rang décalé de 1", "le premier rang n où la condition est vraie : vérifie u(n - 1) et u(n).");
    else ck_say(o, 0, NULL, "calcule les termes un par un jusqu'à ce que la condition soit vraie (boucle while).");
    return;
  }
  if (!isfinite(v[3]) || v[3] < 0 || v[3] >= 1000 || v[3] != floor(v[3])) { ck_say(o, -2, NULL, "Donne le rang n pour vérifier u(n)."); return; }
  int N = (int)v[3];
  double u = u0, prev = NAN;
  for (int n = 0; n < N; n++) prev = u, u = a * u + b;
  double next = a * u + b;
  if ((r = ck_near(x, d, u))) ck_say(o, r == 2 ? 2 : 3, NULL, NULL);
  else if (ck_near(x, d, prev) || ck_near(x, d, next)) ck_say(o, 0, "un rang décalé de 1", "u(0) est le premier terme : u(n) arrive après n étapes.");
  else if (b == 0 && a != 1 && ck_near(x, d, u0 + N * a)) ck_say(o, 0, "une suite géométrique prise pour arithmétique", "géométrique : on multiplie par a à chaque étape, u(n) = u(0) × a^n.");
  else if (a == 1 && b != 0 && ck_near(x, d, u0 * pow(b, N))) ck_say(o, 0, "une suite arithmétique prise pour géométrique", "arithmétique : on ajoute b à chaque étape, u(n) = u(0) + n × b.");
  else ck_say(o, 0, NULL, "u(n+1) = a × u(n) + b : calcule terme après terme, ou avec la formule explicite.");
}
/* Le seuil porte son signe (« >500 », « >=500 », « <0.1 ») : le 6e champ est libre pour « ta réponse ». Un 6e champ
   qui ne contient qu'un signe (ancien champ « signe » d'un favori ou de l'historique) reste le signe. */
static void vr_suite(const double *v, const char *const *s, Out *o) {
  double v2[6];
  const char *s2[6], *ans = s[5], *t = s[4];
  char op[3] = "";
  for (int i = 0; i < 6; i++) v2[i] = v[i], s2[i] = s[i];
  while (*t == ' ') t++;
  size_t k = strspn(t, "<>="), ko = strspn(s[5], "<>= ");
  if (s[5][0] && !s[5][ko]) ans = "";
  else s2[5] = "";
  if (k && k < 3) memcpy(op, t, k), op[k] = 0, s2[4] = t + k, v2[4] = parse_number(t + k), s2[5] = op;
  run_suites(v2, s2, o);
  if (ck_want(o, ans)) ck_suite(o, v2, s2, ans);
}

const Solver solvers[] = {
  {"suite", "Suites : termes, seuil", "Formule, terme, limite, seuil.", 6, {"u0/termes", "a", "b", "rang n", "seuil", "ta réponse"},
   {"1000", "0.9", "50", "10", "", ""},
   {"u(0), ou des termes : 5 8 11 ; u2=50 u6=51", "u(n+1) = a×u(n) + b (vide : termes)", "Le nombre ajouté (0 si vide)",
    "u(n) à calculer (avec seuil : année de u0)", "Facultatif : 500 (dépasser), >=500, <0.1", "Facultatif : u(n), ou le rang du seuil"}, vr_suite},
  /* id, titre, phrase d'intro (une ligne), champs, valeurs d'exemple, aide du champ (une ligne), calcul */
  {"angles", "Angles associés", "Simplifie en cos(x) et sin(x).", 1, {"A(x)"}, {"cos(π-x)+sin(π+x)-cos(-x)"},
   {"Ex : cos(π-x) + sin(π/2-x) - 2sin(-x)"}, run_angles_assoc},
  {"trigeq", "Équation, inéquation trigo", "Résout cos x = k, sin x < k...", 5, {"f(x)", "signe", "k", "intervalle", "ta réponse"}, {"sin²(x)", "1", "1/2", "3", ""},
   {"Ex : sin²(x), 2cos²(x)+cos(x)-1", "1 =  2 <  3 ≤  4 >  5 ≥", "Ex : 1/2, √(3)/2, -√(2)/2 (touche √)", "1 = R ; 2 = ]-π;π] ; 3 = [0;2π[ ; ou [π;5π]",
    "Facultatif : π/3+2kπ -π/3+2kπ, π/3<x<=π"}, run_trigeq},
  {"trigconv", "Radians, mesure principale", "Degrés, radians, mesure principale", 3, {"angle", "unité", "ta réponse"}, {"37π/6", "1", ""},
   {"Ex : 37π/6, ou plusieurs : 0 π/4 -3π/4", "1 = radians ; 2 = degrés", "Facultatif : la mesure principale, ex : π/6"}, run_trigconv},
  {"relative", "Position de deux courbes", "Cf au-dessus ou en dessous de Cg ?", 2, {"f(x)", "g(x)"}, {"x^2", "2x"},
   {"La 1re fonction (x : touche x,n,t)", "La 2e fonction"}, run_relative},
  {"deriv", "Dérivée et variations", "f'(x), variations, extremums.", 4, {"f(x)", "de", "à", "ta réponse"}, {"x^2*e^x", "", "", ""},
   {"x : touche x,n,t ; e^x ln √ : leurs touches", "Début de l'intervalle (vide : -10)", "Fin de l'intervalle (vide : 10)", "Facultatif : ta dérivée f'(x)"}, vr_deriv},
  {"equa", "Équation pas à pas", "Résout une équation d'inconnue x.", 3, {"gauche", "droite", "ta réponse"}, {"x^2+2x", "3", ""},
   {"x : touche x,n,t ; puissance : touche ^", "Vide = 0", "Facultatif : x=1 ou x=-3, aucune, tout"}, run_equa},
  {"dev", "Développer, réduire", "Développe, réduit ; f(3 + h)...", 3, {"A", "f(x)", "ta réponse"}, {"(x+1)^2-3(x-2)", "", ""},
   {"Ex : (x+1)^2, 2(3+h)-5, f(3+h), g(3)", "Facultatif : f(x) = ... ou g(x) = ...", "Facultatif : ta forme développée"}, vr_dev},
  {"trinome", "Second degré ax²+bx+c", "Δ, racines, signe, variations.", 4, {"a", "b", "c", "ta réponse"}, {"1", "-5", "6", ""},
   {"Le nombre devant x² (0 permis)", "Le nombre devant x", "Le nombre tout seul", "Facultatif : x=2 ou x=3, 2 3, ou D=49"}, run_trinome},
  {"sys2", "Système de 2 équations", "Résout ax + by = c et dx + ey = f", 6, {"a", "b", "c", "d", "e", "f"}, {"2", "1", "5", "1", "-1", "1"},
   {"1re équation : devant x", "1re équation : devant y", "1re équation : après le =",
    "2e équation : devant x", "2e équation : devant y", "2e équation : après le ="}, run_sys2},
  {"droite", "Droite : équation, pente", "Par 2 points ou par son équation.", 6, {"xA", "yA", "xB", "yB", "ou équation", "ta réponse"}, {"1", "2", "3", "6", "", ""},
   {"Abscisse de A (le x)", "Ordonnée de A (le y)", "Abscisse de B", "Ordonnée de B", "Ou : 2x - y + 3 = 0, y = 2x + 3 (y : alpha)",
    "Facultatif : y = 2x + 3, ou la pente"}, vr_droite},
  {"binom", "Loi binomiale", "X compte les succès sur n essais.", 4, {"n", "p", "k", "ta réponse"}, {"10", "1/6", "2", ""},
   {"Nombre d'essais", "Chance d'un succès (ex : 1/6)", "Nombre de succès voulu", "Facultatif : ta probabilité, ex : 0.29"}, vr_binom},
  {"pgcd", "PGCD et PPCM", "Avec les étapes d'Euclide.", 2, {"a", "b"}, {"252", "198"},
   {"Premier nombre entier", "Deuxième nombre entier"}, run_pgcd},
  {"vect", "Vecteurs de l'espace", "Produit scalaire, normes, angle.", 6, {"ux", "uy", "uz", "vx", "vy", "vz"}, {"1", "2", "2", "2", "-1", "0"},
   {"x du vecteur u", "y du vecteur u", "z du vecteur u", "x du vecteur v", "y du vecteur v", "z du vecteur v"}, run_vect},
  {"frac", "Fractions exactes", "Simplifie, ou calcule + - × ÷.", 4, {"nombre 1", "opération", "nombre 2", "ta réponse"}, {"3/4", "+", "5/6", ""},
   {"Ex : 3/4, 0.75 ou -2", "+ - × ÷ (vide = simplifier)", "Ex : 5/6", "Facultatif : ta fraction, ex : 19/12"}, run_frac},
  {"conv", "Binaire, hexa, décimal", "Bases 2, 10, 16 ; complément à 2.", 4, {"nombre", "base", "n bits", "ta réponse"}, {"42", "10", "", ""},
   {"Ex : 42, -42, 1011, FF (lettres : alpha)", "Base du nombre : 10, 2 ou 16", "Facultatif : complément à 2 sur n bits", "Facultatif : ex : 101010, 2A, 42"}, run_conv},
  {"ip", "Adresse IP et masque", "Réseau, diffusion, machines.", 3, {"adresse IP", "masque", "autre IP"}, {"192.168.1.37", "/24", ""},
   {"Ex : 192.168.1.37", "/24, 24 ou 255.255.255.0", "Facultatif : est-elle sur le même réseau ?"}, run_ip},
  {"evol", "Taux d'évolution, TCAM", "Taux, CM, valeur cherchée, taux successifs.", 5, {"départ", "arrivée", "taux %", "années", "ta réponse"}, {"200", "250", "", "", ""},
   {"Valeur au début (vide : à trouver)", "Valeur à la fin (vide : à trouver)", "Ex : 20 ; ou 20 -10 (successifs)", "Facultatif : nombre d'années", "Facultatif : 25 (en %), 4.56, ou cm=1.25"}, run_evol},
  {"elast", "Élasticité-prix", "Les achats suivent-ils le prix ?", 2, {"prix %", "quantité %"}, {"10", "-15"},
   {"Variation du prix en % (ex : 10)", "Variation des achats en % (ex : -15)"}, run_elast},
  {"prod", "Coûts, recette, profit", "Profit max, seuils de rentabilité, fermeture", 5, {"q", "CT", "prix", "CF", "CI/unité"},
   {"0 1 2 3 4 5 6", "40 70 90 115 150 200 270", "50", "", ""},
   {"Quantités produites", "Coûts totaux (un par quantité)", "Prix de vente d'une unité", "Facultatif : coût fixe (si pas de q = 0)", "Facultatif : consommations interm."}, run_prod},
  {"equil", "Équilibre de marché", "Le prix où offre = demande.", 5, {"a", "b", "c", "d", "prix testé"}, {"100", "2", "10", "1", ""},
   {"Demande Qd = a - b×P : a", "Demande Qd = a - b×P : b", "Offre Qo = c + d×P : c", "Offre Qo = c + d×P : d", "Facultatif : un prix à tester"}, run_equil},
  {"part", "Part et répartition", "Part en %, répartition, phrase de lecture.", 3, {"parties", "total", "part %"}, {"120 300 80", "", ""},
   {"Une ou plusieurs valeurs, ex : 120 300 80", "Facultatif : vide = somme des parties", "Facultatif : une part en %, ex : 20"}, run_part},
  {"offdem", "Offre et demande (tableau)", "Équilibre, pénurie ou excédent par prix.", 3, {"prix", "demande", "offre"},
   {"1 2 3 4 5", "50 40 30 20 10", "10 20 30 40 50"},
   {"Prix, du plus bas au plus haut", "Quantités demandées, une par prix", "Quantités offertes, une par prix"}, run_offdem},
  {"surplus", "Surplus et taxe", "Surplus, taxe ou subvention, perte sèche.", 5, {"a", "b", "c", "d", "taxe"}, {"100", "2", "10", "1", "6"},
   {"Demande Qd = a - b×P : a", "Demande Qd = a - b×P : b", "Offre Qo = c + d×P : c", "Offre Qo = c + d×P : d", "Par unité ; négatif : subvention ; ou vide"}, run_surplus},
  {"monop", "Monopole ou concurrence", "Rm = Cm, prix, perte sèche, Lerner.", 4, {"a", "b", "Cm", "CF"}, {"100", "1", "20", ""},
   {"Demande P = a - b×Q : a", "Demande P = a - b×Q : b", "Coût marginal (constant)", "Facultatif : coûts fixes"}, run_monop},
  {"jeu", "Dilemme du prisonnier", "Oligopole : équilibre, entente instable.", 4, {"A1 B1", "A1 B2", "A2 B1", "A2 B2"}, {"5 5", "0 8", "8 0", "2 2"},
   {"A joue 1, B joue 1 : gains de A puis B", "A joue 1, B joue 2 : gains de A puis B", "A joue 2, B joue 1 : gains de A puis B", "A joue 2, B joue 2 : gains de A puis B"}, run_jeu},
  {"stats", "Moyenne, médiane", "Moyenne, médiane, quartiles, σ.", 2, {"valeurs", "effectifs"}, {"12 15 9 10 14", ""},
   {"Séparer par espace (touche virgule ok)", "Facultatif : combien de fois chacune"}, run_stats},
  {"tauxvar", "Nombre dérivé (définition)", "f'(a) avec le taux de variation.", 4, {"f(x)", "a", "h (facultatif)", "ta réponse"}, {"2x^2-x+3", "1", "", ""},
   {"Polynôme, k/x ou k√(x) ; x : touche x,n,t", "Ex : 1, f(-3), g(-3 + h)", "Facultatif : pente de la sécante", "Facultatif : f'(a), ou le taux : 4 + 2h"}, vr_tauxvar},
  {"tangente", "Tangente en un point", "y = f'(a)(x - a) + f(a)", 4, {"f(x)", "a", "ou pente m", "ta réponse"}, {"x^2+1", "2", "", ""},
   {"x : touche x,n,t", "Abscisse du point (vide si pente m)", "Parallèle à y = mx + p ; 0 : horizontale", "Facultatif : y = 4x - 3"}, vr_tangente},
  {"scal", "Produit scalaire", "u·v ou AB·AC : longueurs, angle.", 6, {"x de u ou xA", "y de u ou yA", "x de v ou xB", "y de v ou yB", "xC", "yC"}, {"3", "4", "-4", "3", "", ""},
   {"Vecteur u (ou le point A si C est rempli)", "Vecteur u (ou le point A)", "Vecteur v (ou le point B)", "Vecteur v (ou le point B)",
    "Facultatif : avec C, calcule AB·AC", "Facultatif : ordonnée de C"}, run_scal},
  {"cercle", "Équation de cercle", "Centre et rayon <-> équation.", 6, {"xΩ", "yΩ", "R", "a", "b", "c"}, {"2", "-1", "3", "", "", ""},
   {"Centre : abscisse (ou vide)", "Centre : ordonnée", "Rayon", "Ou bien : x² + y² + ax + by + c = 0, a", "b", "c"}, run_cercle},
  {"alkashi", "Al-Kashi", "Côté ou angles d'un triangle.", 4, {"a", "b", "c", "Â (°)"}, {"", "5", "7", "60"},
   {"Côté en face de Â (vide si inconnu)", "Côté b", "Côté c", "Angle Â en degrés (vide si inconnu)"}, run_alkashi},
  {"probacond", "Arbre de probabilités", "Probabilités totales, P_B(A).", 5, {"P(A)", "P_A(B)", "P_Ā(B)", "P(B)", "ta réponse"}, {"0.01", "0.95", "0.02", "", ""},
   {"Probabilité de A (ex : 0.3 ou 3/10)", "Probabilité de B quand A est arrivé", "B si A n'est pas arrivé (vide : inconnue)",
    "Facultatif : P(B), trouve la branche vide", "Facultatif : ta probabilité, ex : 0.029"}, vr_probacond},
  {"va", "Variable aléatoire", "Espérance, variance, écart-type.", 2, {"valeurs", "probas"}, {"-2 0 5", "0.5 0.3 0.2"},
   {"Valeurs de X, séparées par des espaces", "Leurs probabilités, dans le même ordre"}, run_va},
  {"reel", "Volume, pouvoir d'achat", "Enlève la hausse des prix.", 3, {"valeur", "CM prix", "indice"}, {"2000", "", "110"},
   {"Production ou revenu, en euros", "Ex : 1.05 (ou laisse vide)", "Ex : 105 (ou laisse vide)"}, run_reel},
  {"pib", "PIB par la demande", "PIB = C + FBCF + stocks + X - M", 5, {"C", "FBCF", "stocks", "X", "M"}, {"1200", "500", "10", "700", "750"},
   {"Consommation finale des ménages", "Investissement (FBCF)", "Variation des stocks (0 si vide)", "Exportations", "Importations"}, run_pib},
  {"salaire", "Salaire et coût du travail", "Du brut au net, coût employeur.", 3, {"brut", "cot. sal.", "cot. patr."}, {"2000", "440", "900"},
   {"Salaire brut, en euros", "Cotisations salariales, en euros", "Facultatif : cotisations patronales"}, run_salaire},
  {"chomage", "Marché du travail", "Taux de chômage, d'activité, d'emploi.", 5, {"chômeurs", "en emploi", "actifs", "pop. 15-64", "ta réponse"}, {"2.3", "28", "", "41", ""},
   {"Nombre de chômeurs (ex : en millions)", "Actifs qui ont un emploi", "Ou : population active totale",
    "Facultatif : population de 15 à 64 ans", "Facultatif : ton taux, ex : 7.6"}, run_chomage},
  {"croise", "Tableau croisé", "% en ligne, en colonne, phrases de lecture.", 6, {"ligne 1", "ligne 2", "ligne 3", "ligne 4", "ligne 5", "case"},
   {"120 200 80", "30 120 150", "", "", "", ""},
   {"Effectifs de la ligne, séparés par espace", "Effectifs de la ligne 2", "Facultatif : ligne 3", "Facultatif : ligne 4", "Facultatif : ligne 5",
    "Facultatif : 2 3 (ligne, colonne), ou 2 3=25"}, run_croise},
  {"mobil", "Table de mobilité", "Destinée, recrutement, mobilité.", 6, {"origine 1", "origine 2", "origine 3", "origine 4", "origine 5", "origine 6"},
   {"275 110 110 187 88 330", "24 264 264 264 108 276", "11 88 517 297 88 99", "13 117 429 377 130 234", "9 72 225 243 135 216", "33 264 363 726 396 1518"},
   {"Père agriculteur : enfants par groupe", "Père artisan, commerçant, chef d'ent.", "Père cadre", "Père de profession intermédiaire",
    "Père employé", "Père ouvrier (ou laisse vide)"}, run_mobil},
  {"indice", "Indices base 100", "Indice, évolution, changement de base.", 4, {"valeurs", "années", "base", "série 2"}, {"200 210 225 240", "2015 2018 2020 2022", "", ""},
   {"Valeurs (ou indices), séparées par espace", "Facultatif : années, ex : 2015 2020", "Facultatif : année de base (vide : 1re)",
    "Facultatif : 2e série, pour comparer"}, run_indice},
  {"treel", "Taux réel, inflation", "Intérêt, salaire ou PIB sans l'inflation.", 3, {"nominal %", "inflation %", "ta réponse"}, {"4", "1.5", ""},
   {"Taux nominal (affiché), en %", "Hausse des prix, en %", "Facultatif : ton taux réel, ex : 2.5"}, run_treel},
  {"partva", "Valeur ajoutée, productivité", "VA, partage, taux de marge, productivité.", 6, {"prod. ou VA", "CI", "salaires", "impôts prod.", "emplois", "heures"},
   {"500000", "200000", "195000", "15000", "6", "9600"},
   {"Production ; ou la VA si CI est vide", "Facultatif : consommations intermédiaires", "Facultatif : salaires + cotisations",
    "Facultatif : impôts sur la production", "Facultatif : nombre de travailleurs", "Facultatif : total des heures travaillées"}, run_partva},
  {"budget", "Consommation, épargne", "Taux d'épargne, coefficient budgétaire.", 5, {"revenu dispo.", "consommation", "un poste", "revenu 2", "conso. 2"},
   {"2000", "1700", "340", "", ""},
   {"Revenu disponible, en euros", "Dépenses de consommation", "Facultatif : dépense d'un poste (alim...)",
    "Facultatif : un autre revenu", "Facultatif : la consommation avec ce revenu"}, run_budget},
  {"inegal", "Inégalités : D9/D1, Lorenz", "Médiane, déciles, Gini, courbe de Lorenz.", 4, {"revenus", "parts %", "D1", "D9"}, {"", "8 13 17 23 39", "", ""},
   {"Facultatif : revenus un par un", "Ou : part de chaque groupe en % (quintiles)", "Ou : 1er décile (revenu)", "et 9e décile (revenu)"}, run_inegal},
  {"points", "Points ou pourcentage ?", "Écart en points et en %.", 3, {"taux 1 %", "taux 2 %", "ta réponse"}, {"8", "10", ""},
   {"Le taux de départ, en % (ex : 8)", "Le taux d'arrivée, en % (ex : 10)", "Facultatif : 2 pts, ou 25 pourcent"}, run_points},
};
const int solver_count = sizeof solvers / sizeof solvers[0];

const Solver *solver_find(const char *id) {
  /* anciens calculateurs fusionnés : les fiches, favoris et historiques qui les citent ouvrent le nouveau */
  static const char *const old[][2] = {{"bases", "conv"}, {"todec", "conv"}, {"comp2", "conv"}, {"etude", "deriv"}, {"suite_auto", "suite"}, {"algo_suite", "suite"}, {"droite_cart", "droite"}};
  for (unsigned k = 0; k < sizeof old / sizeof *old; k++)
    if (!strcmp(id, old[k][0])) id = old[k][1];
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
  for (int i = 0; i < g->u.c.nm; i++) if (fabs(g->u.c.mx[i] - x) < 1e-6 && fabs(g->u.c.my[i] - y) < 1e-6) return; /* (déjà marqué) */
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
  } else if (!strcmp(id, "inegal")) { /* courbe de Lorenz et droite d'égalité */
    double X[25], Y[25];
    int rev, np = lorenz_pts(s, X, Y, &rev), j = 1;
    if (!np) return;
    gr_begin(GR_COURBES, 0, 100);
    for (int k = 0; k < GR_N; k++) {
      double x = gr_x(k);
      while (j < np - 1 && x > X[j]) j++;
      trig_graph.u.c.y[0][k] = (float)(Y[j - 1] + (Y[j] - Y[j - 1]) * (x - X[j - 1]) / (X[j] - X[j - 1]));
      trig_graph.u.c.y[1][k] = (float)x;
    }
    trig_graph.u.c.nc = 2;
    for (int i = 1; i < np - 1; i += np > 9 ? 2 : 1) gr_mark(X[i], Y[i]);
    gr_fit(0);
    fmt(leg, sizeof leg, "En couleur la courbe de Lorenz, dans l'autre couleur l'égalité parfaite : plus la courbe s'en éloigne, plus c'est inégal.");
    gr_out(o, leg);
  } else if (!strcmp(id, "tangente") || !strcmp(id, "deriv")) {
    double lo = -5, hi = 5, a = 0;
    int tg = !strcmp(id, "tangente");
    if (tg) { a = cval(s[1]); if (!isfinite(a)) return; lo = a - 4, hi = a + 4; }
    else {
      double l = s[1][0] ? cval(s[1]) : -5, h = s[2][0] ? cval(s[2]) : 5;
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
      fmt(leg, sizeof leg, "En couleur la courbe de f, dans l'autre couleur sa tangente au point (%s ; %s).", G(a), G(fa));
    } else {
      cas_reset();
      int i = cas_parse(s[0]);
      for (int k = 0; k < GR_N && i >= 0; k++) { double x = gr_x(k); trig_graph.u.c.y[1][k] = (float)((ev(i, x + 1e-5) - ev(i, x - 1e-5)) / 2e-5); }
      trig_graph.u.c.nc = 2;
      const float *y = trig_graph.u.c.y[0];
      for (int k = 1; k + 1 < GR_N; k++) /* les extremums : là où la courbe change de sens */
        if (isfinite(y[k - 1]) && isfinite(y[k + 1]) && ((y[k] > y[k - 1] && y[k] >= y[k + 1]) || (y[k] < y[k - 1] && y[k] <= y[k + 1]))) gr_mark(gr_x(k), y[k]);
      fmt(leg, sizeof leg, "En couleur f, dans l'autre couleur f' : f monte là où f' est au-dessus de l'axe. Les points : extremums.");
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
    gr_out(o, "En couleur Cf, dans l'autre couleur Cg ; les points : là où elles se coupent.");
  } else if (!strcmp(id, "trigsigne")) {
    double lo = 0, hi = 2 * PI, a = v[0], b = v[1], c = v[2];
    int lc = 1, hc = 1;
    if (iv_parse(s[4], &lo, &hi, &lc, &hc) != 1) lo = 0, hi = 2 * PI;
    gr_begin(GR_COURBES, lo, hi);
    for (int k = 0; k < GR_N; k++) { double X = v[3] == 2 ? sin(gr_x(k)) : cos(gr_x(k)); trig_graph.u.c.y[0][k] = (float)(a * X * X + b * X + c); }
    trig_graph.u.c.nc = 1;
    const float *y = trig_graph.u.c.y[0];
    (void)y;
    double D = b * b - 4 * a * c, X[2] = {a ? (-b - sqrt(fmax(D, 0))) / (2 * a) : -c / b, a ? (-b + sqrt(fmax(D, 0))) / (2 * a) : -c / b};
    for (int i = 0; i < (a && D > 0 ? 2 : 1) && D >= -1e-12; i++) { /* les zéros, même là où la courbe touche l'axe sans le traverser */
      if (X[i] < -1 - 1e-9 || X[i] > 1 + 1e-9) continue;
      double al = v[3] == 2 ? asin(fmax(-1, fmin(1, X[i]))) : acos(fmax(-1, fmin(1, X[i]))), fam[2] = {al, v[3] == 2 ? PI - al : -al};
      for (int j = 0; j < 2; j++)
        for (int t = (int)floor((lo - fam[j]) / (2 * PI)) - 1; t <= (int)ceil((hi - fam[j]) / (2 * PI)) + 1; t++) {
          double xx = fam[j] + 2 * PI * t;
          if (iv_in(xx, lo, hi, lc, hc)) gr_mark(xx, 0);
        }
    }
    trig_graph.f = 1; /* (graduations en π) */
    gr_fit(1);
    gr_out(o, "La courbe de E(x) : positif au-dessus de l'axe, négatif en dessous ; les points : les zéros.");
  } else if (!strcmp(id, "suite")) {
    double v2[6];
    const char *s2[6];
    id = suite_route(v, s, v2, s2), v = v2, s = s2;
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
      fmt(leg, sizeof leg, g->u.s.hasL ? (alg ? "Les points (n ; u(n)) ; dans l'autre couleur, le seuil." : "Les points (n ; u(n)) ; dans l'autre couleur, la limite.") : "Les points (n ; u(n)).");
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
  } else if (!strcmp(id, "trigconv")) {
    double rr[TRIG_MAX];
    char tok[TRIG_MAX][24];
    int n = trig_split(s[0], rr, tok);
    if (n >= 2) {
      gr_trig_circle();
      for (int i = 0; i < n; i++) gr_angle(princ(v[1] == 2 ? rr[i] * PI / 180 : rr[i]));
      fmt(leg, sizeof leg, "Les points images sur le cercle trigonométrique, repérés par leur mesure principale.");
      gr_out(o, leg);
      return;
    }
    double a = cval(s[0]);
    if (!isfinite(a)) return;
    int deg = v[1] == 2;
    double pd = deg ? remainder(a, 360) : 0;
    if (deg && pd <= -180 + 1e-9) pd += 360;
    if (deg) a = a * PI / 180;
    gr_trig_circle();
    double p = remainder(a, 2 * PI);
    if (p <= -PI + 1e-9) p += 2 * PI;
    gr_angle(p);
    fmt(leg, sizeof leg, "Le point du cercle trigonométrique repéré par %s : cos en abscisse, sin en ordonnée.", VIRG(deg ? degpi(pd) : pi_frac(p)));
    gr_out(o, leg);
  } else if (!strcmp(id, "trigquad")) {
    double a = v[0], b = v[1], c = v[2], D = b * b - 4 * a * c;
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
