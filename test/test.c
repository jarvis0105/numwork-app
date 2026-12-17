#include <ctype.h>
/* Tests PC : ./build.sh test  (ajoute "v" pour afficher les sorties : output/test.exe v) */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../src/content.h"
#include "../src/solvers.h"
#include "../src/wrap.h"

static char buf[8000];
static int verbose;

/* Largeur à l'écran (caractères UTF-8, accents combinants exclus) */
static int uwidth(const char *s) {
  int n = 0;
  for (; *s; s++) n += ((unsigned char)*s & 0xC0) != 0x80 && (unsigned char)*s != 0xCC && (unsigned char)*s != 0xCD;
  return n;
}

static const char *run(const char *id, const char *a, const char *b, const char *c, const char *d, const char *e, const char *f) {
  const Solver *sv = solver_find(id);
  assert(sv);
  const char *s[6] = {a, b, c, d, e, f};
  double v[6];
  for (int i = 0; i < 6; i++) { if (!s[i]) s[i] = ""; v[i] = parse_number(s[i]); }
  Out o = {buf, sizeof buf, 0};
  buf[0] = 0;
  trig_graph.on = 0;
  sv->run(v, s, &o);
  solver_graph(id, v, s, &o);
  copie_reorder(&o);
  if (verbose) printf("----- %s\n%s\n", id, buf);
  return buf;
}

/* Vérifier ma réponse : le verdict (la rubrique « Ta réponse », tout en haut) contient want ; avec want = "", pas de verdict. */
static int verdict(const char *want, const char *id, const char *a, const char *b, const char *c, const char *d, const char *e, const char *f) {
  const char *r = run(id, a, b, c, d, e, f), *h = "= Ta réponse\n";
  const char *end = strstr(r + 1, "\n= ");
  int top = !strncmp(r, h, strlen(h)), len = end ? (int)(end - r) : (int)strlen(r);
  if (!*want ? !top : top && strstr(r, want) && strstr(r, want) < r + len && !(want[0] == '!' && strstr(r, "Faux") && strstr(r, "Faux") < r + len)) return 0;
  printf("ECHEC verdict %s : \"%s\" attendu en tête de :\n%.*s\n", id, want, len > 600 ? 600 : len, r);
  return 1;
}
#define VERD(want, id, ...) (fails += verdict(want, id, __VA_ARGS__))
#define HAS(id, ...) do { const char *r_ = run(id, __VA_ARGS__); for (const char *const *w_ = want; *w_; w_++) \
  if (!strstr(r_, *w_)) { printf("ECHEC %s : \"%s\" absent de :\n%s\n", id, *w_, r_); fails++; } } while (0)

int main(int argc, char **argv) {
  (void)argv;
  verbose = argc > 1;
  int fails = 0;
  char t[64];
  fmt_g(t, 0.1 + 0.2, 10); assert(!strcmp(t, "0.3"));
  fmt_g(t, 123456.0, 10); assert(!strcmp(t, "123456"));
  fmt_g(t, 1.0 / 3, 6); assert(!strcmp(t, "0.333333"));
  fmt_g(t, 2.5e-9, 6); assert(!strcmp(t, "2.5×10^-9"));
  fmt_g(t, -9.9999999, 3); assert(!strcmp(t, "-10"));
  fmt(t, sizeof t, "%lld|%llX|%d|%s", -1234567890123LL, 255ULL, -7, "ok"); assert(!strcmp(t, "-1234567890123|FF|-7|ok"));
  assert(parse_number("1/6") == 1.0 / 6 && parse_number("-2.5") == -2.5 && isnan(parse_number("3x")) && isnan(parse_number("")));
  assert(fabs(parse_number("π/3") - 1.0471975511965976) < 1e-12 && fabs(parse_number("-3π/4") + 2.356194490192345) < 1e-12 && fabs(parse_number("2π") - 6.283185307179586) < 1e-12 && isnan(parse_number("π/0")));

  assert(isnan(parse_number("1e30")) && isnan(parse_number("-1e16")) && parse_number("1e14") == 1e14); /* trop grand : refusé */
  assert(solver_find("trinome")->nfields == 4); /* a, b, c, ta réponse */
  assert(solver_find("secdeg") == NULL);
  assert(solver_find("ineq") == NULL);
  assert(solver_find("relative")->nfields == 2);
  assert(solver_find("algo_suite") == solver_find("suite") && solver_find("suite")->nfields == 6);
  assert(solver_find("recur_n") == NULL);

  /* trigonométrie : équations, inéquations, cos² + sin², conversions, fonctions */
  { const char *want[] = {"x = π/3 + 2kπ ou x = -π/3 + 2kπ, k entier", NULL}; HAS("trigeq", "1", "1", "1/2", "1", 0, 0); }
  { const char *want[] = {"S = {-π/3 ; π/3}", NULL}; HAS("trigeq", "1", "1", "1/2", "2", 0, 0); }
  { const char *want[] = {"S = {π/6 ; 5π/6}", NULL}; HAS("trigeq", "2", "1", "1/2", "3", 0, 0); }
  { const char *want[] = {"S = {-3π/4 ; -π/4}", NULL}; HAS("trigeq", "2", "1", "-√(2)/2", "2", 0, 0); }
  { const char *want[] = {"S = [-π/3 ; π/3]", NULL}; HAS("trigeq", "1", "5", "1/2", "2", 0, 0); }
  { const char *want[] = {"S = ]-π ; -π/3[ ∪ ]π/3 ; π]", NULL}; HAS("trigeq", "1", "2", "1/2", "2", 0, 0); }
  { const char *want[] = {"S = [0 ; π/6[ ∪ ]5π/6 ; 2π[", NULL}; HAS("trigeq", "2", "2", "1/2", "3", 0, 0); }
  { const char *want[] = {"S = {0}", NULL}; HAS("trigeq", "1", "5", "1", "2", 0, 0); }
  { const char *want[] = {"x = π/4 + kπ, k entier", NULL}; HAS("trigeq", "3", "1", "1", "1", 0, 0); }
  { const char *want[] = {"S = [π/4 ; π/2[", NULL}; HAS("trigeq", "3", "5", "1", "1", 0, 0); }
  { const char *want[] = {"n'a pas de solution", "Aucune solution", NULL}; HAS("trigeq", "1", "1", "2", "1", 0, 0); }
  { const char *want[] = {"α = arccos(2/5) ≈ 1,159", NULL}; HAS("trigeq", "1", "1", "0.4", "1", 0, 0); }
  /* expressions : sin(2x), carrés, A·f + B, décalages */
  { const char *want[] = {"S = {π/12 ; 5π/12 ; 13π/12 ; 17π/12}", "2x = π/6 + 2kπ ⇔ x = π/12 + kπ", "@@G", NULL}; HAS("trigeq", "sin(2x)", "1", "1/2", "3", 0, 0); }
  { const char *want[] = {"x = π/6 + kπ ou x = -π/6 + kπ, k entier", "sin(x) = 1/2 ou sin(x) = -1/2", NULL}; HAS("trigeq", "sin(x)^2", "1", "1/4", "1", 0, 0); }
  { const char *want[] = {"x = π/4 + kπ/2, k entier", NULL}; HAS("trigeq", "cos(x)^2", "1", "1/2", "1", 0, 0); }
  { const char *want[] = {"x = π/4 + kπ/2, k entier", NULL}; HAS("trigeq", "sin^2(x)", "1", "1/2", "1", 0, 0); }
  { const char *want[] = {"x = π/4 + kπ/2, k entier", NULL}; HAS("trigeq", "sin²(x)", "1", "1/2", "1", 0, 0); }
  { /* inéquation sans point frontière : la copie ne dit plus « pas de solution » quand S est tout l'intervalle */
    const char *want[] = {"l'inégalité est toujours vraie", "S = [0 ; 2π[", NULL}; HAS("trigeq", "sin²(x)", "2", "3", "3", 0, 0);
    const char *r = run("trigeq", "sin²(x)", "2", "3", "3", 0, 0);
    if (strstr(r, "il n'y a pas de solution")) { printf("ECHEC trigeq : pas de solution alors que S = [0 ; 2π[ :\n%s\n", r); fails++; }
    const char *want2[] = {"l'inégalité est toujours fausse", NULL};
    { const char *const *want = want2; HAS("trigeq", "sin²(x)", "4", "3", "3", 0, 0); } }
  { const char *want[] = {"S = {-2π/3 ; 2π/3}", "cos(x) = (0 - 1) / 2 = -1/2", NULL}; HAS("trigeq", "2cos(x)+1", "1", "0", "2", 0, 0); }
  { const char *want[] = {"S = [π/12 ; 5π/12] ∪ [13π/12 ; 17π/12]", NULL}; HAS("trigeq", "sin(2x)", "5", "1/2", "3", 0, 0); }
  { const char *want[] = {"x = π/4 + 2kπ, k entier", NULL}; HAS("trigeq", "cos(x-π/4)", "1", "1", "1", 0, 0); }
  { const char *want[] = {"S = ]-π ; -5π/6[ ∪ ]-π/6 ; π]", "le sens de l'inégalité change", NULL}; HAS("trigeq", "-2sin(x)", "2", "1", "2", 0, 0); }
  { const char *want[] = {"S = {0 ; π}", "en pointillés y = 1.", NULL}; HAS("trigeq", "cos(x)^2", "1", "1", "2", 0, 0); }
  { const char *want[] = {"= Pour la copie\n", "= Le graphique\n@@G\nLa parabole.", NULL}; HAS("trinome", "1", "-5", "6", 0, 0, 0); }
  { const char *want[] = {"f(x) > 0 sur ]-∞ ; -1[ ∪ ]3 ; +∞[\nf(x) < 0 sur ]-1 ; 3[", "x1 = (-b - √Δ)/(2a) = (4 - 8)/4 = -1", "Δ = (-4)^2 - 4 × 2 × (-6)", "= 2 × 1^2 + (-4) × 1 + (-6)", NULL}; HAS("trinome", "2", "-4", "-6", 0, 0, 0); }
  { const char *want[] = {"! f(x) = 0 pour x = (3 - √13)/2 ou x = (3 + √13)/2", "f(x) = -(x - (3 - √13)/2)(x - (3 + √13)/2)", "x1 = (-b + √Δ)/(2a) = (-3 + √13)/(-2) = (3 - √13)/2", NULL}; HAS("trinome", "-1", "3", "1", 0, 0, 0); }
  /* annales de l'épreuve anticipée 2026 : une seule saisie donne la réponse */
  { const char *want[] = {"! f'(x) = (-2x + 6)e^(-0,5x)", "f(3) = 8e^(-1,5) + 5", NULL}; HAS("etude", "(4x-4)*e^(-0.5x)+5", "", "", 0, 0, 0); }
  { const char *want[] = {"! f'(x) = (2x + 3)(2x - 3)/x^2", "x = 3/2", NULL}; HAS("etude", "(4x^2+7x+9)/x", "0", "10", 0, 0, 0); }
  { const char *want[] = {"! f'(x) = (-4x + 3)/e^x", NULL}; HAS("etude", "(4x+1)/e^x", "0", "5", 0, 0, 0); }
  { const char *want[] = {"! f'(x) = (3x + 2)e^x", NULL}; HAS("deriv", "(3x-1)*e^x", "", "", 0, 0, 0); }
  { const char *want[] = {"En x = 3 : f(3) = 22, tangente y = 3x + 13", NULL}; HAS("tangente", "(4x^2+7x+9)/x", "", "3", 0, 0, 0); }
  { const char *want[] = {"P_Ā(B) = 0,125 = 1/8 (déduite de P(B) = 0,2)", "P_B(A) = 3/4", NULL}; HAS("probacond", "0.6", "0.25", "", "0.2", 0, 0); }
  { const char *want[] = {"P_B(A) = 7/13", NULL}; HAS("probacond", "0.7", "0.2", "0.4", "", 0, 0); }
  { const char *want[] = {"AB·AC = 20 ; AB = 4 ; AC = 5√2 ; angle = π/4 rad", NULL}; HAS("scal", "-1", "5", "3", "5", "4", "0"); }
  { const char *want[] = {"! u(26) = 56", NULL}; HAS("suite", "u2=50 u6=51", "", "", "26", "", ""); }
  { const char *want[] = {"! Seuil : premier rang n = 20", NULL}; HAS("suite", "1 1.4 1.8", "", "", "", "9", ">="); }
  { const char *want[] = {"= 4094", NULL}; HAS("suite", "2", "2", "0", "10", "", ""); }
  { const char *want[] = {"= 37/4", "rayon √37/2", NULL}; HAS("cercle", "3", "1", "√(37)/2", "", "", ""); }
  { const char *want[] = {"Un carré n'est jamais négatif", NULL}; HAS("trigeq", "sin(x)^2", "1", "-1", "1", 0, 0); }
  { const char *want[] = {"Écris une expression en sin, cos ou tan", NULL}; HAS("trigeq", "sin(x)+cos(x)", "1", "0", "1", 0, 0); }
  { const char *want[] = {"37π/6 = π/6 + 3 × 2π", "Mesure principale : π/6", NULL}; HAS("trigconv", "37π/6", "1", 0, 0, 0, 0); }
  { const char *want[] = {"! 11π/60 rad = 33°", "Ce n'est pas une valeur remarquable", NULL}; HAS("trigconv", "33", "2", 0, 0, 0, 0); }
  { const char *want[] = {"repéré par 11π/60 :", NULL}; HAS("trigconv", "33", "2", 0, 0, 0, 0); }
  { const char *want[] = {"repéré par π/6 :", NULL}; HAS("trigconv", "390", "2", 0, 0, 0, 0); }
  { const char *want[] = {"valeur exacte (hors programme)", "Mesure principale : 3π/8 rad (67,5°)", NULL}; HAS("trigconv", "3π/8", "1", 0, 0, 0, 0); }
  { const char *want[] = {"Milieu I(3,5 ; -9)", "≈ 12,369", NULL}; HAS("droite", "2", "-3", "5", "-15", 0, 0); }
  { const char *want[] = {"! f(-3) = -11", "f(-3) = 2 × (-3) - 5", NULL}; HAS("dev", "f(-3)", "2x-5", 0, 0, 0, 0); }
  { const char *want[] = {"! f(3 + h) = 2h + 1", "f(3 + h) = 2(3 + h) - 5", NULL}; HAS("dev", "f(3+h)", "2x-5", 0, 0, 0, 0); }
  { const char *want[] = {"! f(-2 + h) = h^2 - 7h + 11", NULL}; HAS("dev", "f(-2+h)", "x^2-3x+1", 0, 0, 0, 0); }
  { const char *want[] = {"! A = 2h + 1", NULL}; HAS("dev", "2(3+h)-5", "", 0, 0, 0, 0); }
  { const char *want[] = {"! f(1 + h) - f(1) = 2h^2 + 3h", "(2(1 + h)² - (1 + h) + 3) - (2 × 1² - 1 + 3)", NULL}; HAS("dev", "f(1+h)-f(1)", "2x^2-x+3", 0, 0, 0, 0); }
  { const char *want[] = {"donne f(x) dans le 2e champ", NULL}; HAS("dev", "f(2)", "", 0, 0, 0, 0); }
  { const char *want[] = {"Une seule lettre", NULL}; HAS("dev", "x+h", "", 0, 0, 0, 0); }
  { const char *want[] = {"! f'(1) = 3", "f(1) = 4 ; f(1 + h) = 2h^2 + 3h + 4", "f(1) = 2 × 1^2 - 1 + 3 = 4", "f(1 + h) = 2(1 + h)^2 - (1 + h) + 3 = 2h^2 + 3h + 4", NULL}; HAS("tauxvar", "f(x)=2x^2-x+3", "1", 0, 0, 0, 0); }
  { const char *want[] = {"f(-3) = 2 × (-3) - 5 = -11", NULL}; HAS("tauxvar", "2x-5", "-3", 0, 0, 0, 0); }
  { const char *want[] = {"f(-3) = 2 × (-3) - 5 = -11", NULL}; HAS("tauxvar", "2x-5", "f(-3)", 0, 0, 0, 0); }
  { const char *want[] = {"f(-3 + h) = 2(-3 + h) - 5 = 2h - 11", NULL}; HAS("tauxvar", "2x-5", "f(-3 + h)", 0, 0, 0, 0); }
  { const char *want[] = {"f'(-3) = 2", NULL}; HAS("tauxvar", "2x-5", "-3+h", 0, 0, 0, 0); }
  { const char *want[] = {"Donne a", NULL}; HAS("tauxvar", "2x-5", "f(", 0, 0, 0, 0); }
  { const char *want[] = {"Donne a", NULL}; HAS("tauxvar", "2x-5", "f(x)", 0, 0, 0, 0); }
  { /* recherche : des mots d'énoncé mènent au bon calculateur (mots « ? » de content/90-calculateurs.txt) */
    static const char *const qs[][2] = {{"taux de variation", "tauxvar"}, {"fah", "tauxvar"}, {"nombre derive", "tauxvar"}, {"tangente", "tangente"},
      {"mesure principale", "trigconv"}, {"point image", "trigconv"}, {"placer sur le cercle", "trigconv"}, {"equation reduite", "droite"},
      {"second degre", "trinome"}, {"discriminant", "trinome"}, {"suite geometrique", "suite"}, {"seuil", "suite"}, {"pourcentage", "evol"}};
    for (int i = 0; i < 13; i++) {
      int ok = 0;
      for (int j = 0; j < notion_count && !ok; j++)
        ok = notions[j].kind == 3 && strstr(notions[j].name, qs[i][0]) && nodes[notions[j].node].solver && !strcmp(nodes[notions[j].node].solver, qs[i][1]);
      if (!ok) { printf("ECHEC recherche : %s ne mène pas à %s\n", qs[i][0], qs[i][1]); fails++; }
    }
  }
  /* lettre de fonction de l'énoncé : g, h... */
  { const char *want[] = {"! g(-2 + h) = h^2 - 7h + 11", "g(x) = x^2 - 3x + 1", NULL}; HAS("dev", "g(-2+h)", "g(x) = x^2-3x+1", 0, 0, 0, 0); }
  { const char *want[] = {"! g(3) = 1", NULL}; HAS("dev", "g(3)", "x^2-3x+1", 0, 0, 0, 0); }
  { const char *want[] = {"! h(3) = 1", NULL}; HAS("dev", "h(3)", "h(x)=x^2-3x+1", 0, 0, 0, 0); }
  { const char *want[] = {"accroissement h", NULL}; HAS("dev", "h(2+h)", "x^2", 0, 0, 0, 0); }
  { const char *want[] = {"! A = h^2 + 2h", NULL}; HAS("dev", "h(2+h)", "", 0, 0, 0, 0); }
  { const char *want[] = {"donne g(x) dans le 2e champ", NULL}; HAS("dev", "g(3)", "", 0, 0, 0, 0); }
  { const char *want[] = {"même nom", NULL}; HAS("dev", "f(3)", "g(x)=x^2", 0, 0, 0, 0); }
  { const char *want[] = {"! g'(-3) = 2", "g(-3 + h) = 2(-3 + h) - 5 = 2h - 11", "g est dérivable", NULL}; HAS("tauxvar", "g(x) = 2x-5", "g(-3 + h)", 0, 0, 0, 0); }
  { const char *want[] = {"! g'(1) = 3", NULL}; HAS("tauxvar", "2x^2-x+3", "g(1)", 0, 0, 0, 0); }
  { const char *want[] = {"accroissement h", NULL}; HAS("tauxvar", "h(x)=x^2", "1", 0, 0, 0, 0); }
  { const char *want[] = {"même nom", NULL}; HAS("tauxvar", "g(x)=x^2", "f(1)", 0, 0, 0, 0); }
  { const char *const in[][2] = {{"g(", "x^2"}, {"g(3", "g(x)=x^2"}, {"g(10^30)", "x^2"}, {"g(abc)", "x^2"}, {"g()", "x^2"}, {"g(3)", "g(x)="}, {"", "g(x)=x"}};
    for (int i = 0; i < 7; i++) { const char *r_ = run("dev", in[i][0], in[i][1], 0, 0, 0, 0); if (!strstr(r_, "! ")) { printf("ECHEC dev piège %d\n%s\n", i, r_); fails++; } }
    for (int i = 0; i < 7; i++) { const char *r_ = run("tauxvar", in[i][1], in[i][0], 0, 0, 0, 0); if (!strstr(r_, "! ")) { printf("ECHEC tauxvar piège %d\n%s\n", i, r_); fails++; } } }
  { const char *r_ = run("tauxvar", "g(x)=2x^2-x+3", "1", 0, 0, 0, 0); if (strstr(r_, "f(") || strstr(r_, "f'")) { printf("ECHEC tauxvar : f au lieu de g\n%s\n", r_); fails++; } }
  { const char *want[] = {"! f(1 + h) = 2h^2 + 3h + 4", NULL}; HAS("dev", "f(1+h)", "f(x)=2x^2-x+3", 0, 0, 0, 0); }
  { const char *want[] = {"! A = x^2 - x + 7", NULL}; HAS("dev", "y=(x+1)^2-3(x-2)", "", 0, 0, 0, 0); }
  { const char *want[] = {"! A = x^2 - x + 7", NULL}; HAS("dev", "(x+1)^2-3(x-2)", "", 0, 0, 0, 0); }
  { const char *want[] = {"cos = -√3/2 ; sin = -1/2", "-5π/6 = -π + t", "Deux réels positifs : 7π/6 et 19π/6.", "Deux réels négatifs : -5π/6 et -17π/6.", NULL}; HAS("trigconv", "-17π/6", "1", 0, 0, 0, 0); }
  /* plusieurs angles sur le même cercle, et les symétries */
  { const char *want[] = {"2π → 0", "-5π → π", "11π/4 → 3π/4", "Même point image : 0 ; 2π", "Même point image : π ; -π ; 3π ; -5π", "@@G", NULL};
    HAS("trigconv", "0 2π π -π 3π -5π π/4 -3π/4 11π/4", "1", 0, 0, 0, 0); }
  { const char *want[] = {"! π/2 et -π/2 : symétriques par rapport à l'axe des abscisses et à O", "cos(-x) = cos(x)", NULL}; HAS("trigconv", "π/2 ; -π/2", "1", 0, 0, 0, 0); }
  { const char *want[] = {"π/4 et 3π/4 : symétriques par rapport à l'axe des ordonnées", "π/4 et -3π/4 : symétriques par rapport à O", NULL}; HAS("trigconv", "π/4 3π/4 -3π/4", "1", 0, 0, 0, 0); }
  { const char *want[] = {"Image de -x (-π/6)", "Image de π - x (5π/6)", "Image de π + x (-5π/6)", NULL}; HAS("trigconv", "π/6", "1", 0, 0, 0, 0); }
  { const char *want[] = {"390° → π/6", NULL}; HAS("trigconv", "30 390", "2", 0, 0, 0, 0); }
  { const char *want[] = {"Angle n° 2 non compris : abc", NULL}; HAS("trigconv", "π abc", "1", 0, 0, 0, 0); }
  { const char *want[] = {"12 angles au plus", NULL}; HAS("trigconv", "1 2 3 4 5 6 7 8 9 10 11 12 13", "1", 0, 0, 0, 0); }
  { const char *want[] = {"! ", NULL}; HAS("trigconv", "π 10^30", "1", 0, 0, 0, 0); { const char *r_ = run("trigconv", "π (2", "1", 0, 0, 0, 0); if (!strstr(r_, "Mesure principale")) { printf("ECHEC trigconv (2\n"); fails++; } } HAS("trigconv", " ", "1", 0, 0, 0, 0); HAS("trigconv", "π π", "", 0, 0, 0, 0); }
  { const char *want[] = {"C'est le point J(0 ; 1).", "Deux réels négatifs : -3π/2 et -7π/2.", NULL}; HAS("trigconv", "π/2", "1", 0, 0, 0, 0); }
  { const char *want[] = {"150° = 150 × π/180 = 5π/6 rad", "mesure principale 5π/6", NULL}; HAS("trigconv", "150", "2", 0, 0, 0, 0); }
  { const char *want[] = {"-15π/4 = π/4 + 2 × 2π", "-15π/4 = π/4 - 2 × 2π", NULL}; const char *r_ = run("trigconv", "-15π/4", "1", 0, 0, 0, 0); if (!strstr(r_, "π/4 - 2 × 2π")) { printf("ECHEC trigconv -15π/4\n%s\n", r_); fails++; } (void)want; }

  { const char *want[] = {"x = 1 ou x = 2", "f(x) = (x - 1)(x - 2)", "= Tableau de signes", "Sommet S(1,5 ; -0,25)", "= x² - 3x + 2", NULL}; HAS("trinome", "1", "-3", "2", 0, 0, 0); }
  { const char *want[] = {"Df = R", "f'(x) = 2ax + b", "minimum", "Variations", "décroît sur", NULL}; HAS("trinome", "1", "-4", "3", 0, 0, 0); }
  { const char *want[] = {"f'(x) = 3", "strictement croissante", "x = -c/b", NULL}; HAS("trinome", "0", "3", "6", 0, 0, 0); }
  { const char *want[] = {"f est constante égale à 7", "S = ensemble vide", NULL}; HAS("trinome", "0", "0", "7", 0, 0, 0); }
  { const char *want[] = {"while u < seuil", "Premier rang :", "n = 2", NULL}; HAS("suite", "2", "2", "0", "", "8", ">="); }
  { const char *want[] = {"abs(u - seuil) > 1e-9 * max(1, abs(seuil))", "if abs(u - seuil) <= 1e-9 * max(1, abs(seuil))", NULL}; HAS("suite", "2", "2", "0", "", "8", "="); }
  /* Version 10 : chaque calculateur commence par sa carte « Les réponses » */
  { const char *want[] = {"! Premier rang : n = 6, avec u(6) = 5,9375", NULL}; HAS("suite", "2", "0.5", "3", "", "5.9", ">"); }
  { const char *want[] = {"Aucun rang ne convient", "se rapprochent de L = b/(1-a) = 6", NULL}; HAS("suite", "2", "0.5", "3", "", "10", ">"); }
  { const char *want[] = {"= Les réponses\n! u(4) = 56,4685125\nStrictement croissante", "u(n) = L + (u(0)-L)×a^n = 120 - 78×0,95^n", NULL}; HAS("suite", "42", "0.95", "6", "4", "", ""); }
  /* nombre dérivé par la définition (cours de dérivation, activité et exercice 3) */
  { const char *want[] = {"! f'(1) = 3\nTaux de variation : 2h + 3", "(1 + h)^2 = 2h^2 + 4h + 2", "y = 3x + 1", NULL}; HAS("tauxvar", "2x^2-x+3", "1", "", 0, 0, 0); }
  { const char *want[] = {"f(-2 + h) = h^2 - 7h + 11", "! f'(-2) = -7", "f'(-2)(x + 2)", NULL}; HAS("tauxvar", "x^2-3x+1", "-2", "", 0, 0, 0); }
  { const char *want[] = {"! f'(1) = -4", "taux = -3,5", NULL}; HAS("tauxvar", "x^2-6x", "1", "0.5", 0, 0, 0); }
  { const char *want[] = {"! Ici f doit être un polynôme", NULL}; HAS("tauxvar", "ln(x)", "1", "", 0, 0, 0); }
  { const char *want[] = {"! u(5) = 3228,53\nStrictement croissante.\nu(n) = 5000 - 3000×0,9^n\nLimite", "une baisse de 10 %", "compense exactement l'ajout de 500", "u(n) = v(n) + 5000 = 5000 - 3000 × 0,9^n", NULL}; HAS("suite", "2000", "0.9", "500", "5", "", ""); }
  { const char *want[] = {"= Les réponses\n! (AB) : y = 2x", "Vérification avec B", NULL}; HAS("droite", "1", "2", "3", "6", 0, 0); }
  { const char *want[] = {"= Les réponses\n! PGCD(252 ; 198) = 18 ; PPCM = 2772", NULL}; HAS("pgcd", "252", "198", 0, 0, 0, 0); }
  { const char *want[] = {"= Les réponses\n! Prix d'équilibre P* = 30", "Vérification : Qd = 40 et Qo = 10 + 1 × 30 = 40", NULL}; HAS("equil", "100", "2", "10", "1", 0, 0); }
  { const char *want[] = {"= Les réponses\n! e = -1,5 : demande élastique", "la quantité demandée baisse d'environ 1,5 %", NULL}; HAS("elast", "10", "-15", 0, 0, 0, 0); }
  { const char *want[] = {"= Les réponses\n! x = 4", "En x = 4 : gauche = 9 et droite = 9", NULL}; HAS("equa", "2x+1", "9", 0, 0, 0, 0); }
  { const char *want[] = {"Les cotisations salariales sont prises sur le brut", NULL}; HAS("salaire", "1000", "1200", "0", 0, 0, 0); }
  { const char *want[] = {"! Cf est toujours au-dessus de Cg", NULL}; HAS("relative", "x^2+1", "0", 0, 0, 0, 0); }
  { const char *want[] = {"! Centre Ω(1 ; -2) ; rayon R = 3", NULL}; HAS("cercle", "", "", "", "-2", "4", "-4"); }


  { const char *want[] = {"x = ±√2", NULL}; HAS("trinome", "1", "0", "-2", 0, 0, 0); }
  { const char *want[] = {"x = (1 ± √5)/2", NULL}; HAS("trinome", "1", "-1", "-1", 0, 0, 0); }
  { const char *want[] = {"z = -1 ± 2i", "z = -1 ± 2i", NULL}; HAS("trinome", "1", "2", "5", 0, 0, 0); }
  { const char *want[] = {"racine double", "x0 = -b/(2a) = -4/(2 × 4) = -0,5", "= Tableau de signes", "f(x) = 4(x + 0,5)²\n", NULL}; HAS("trinome", "4", "4", "1", 0, 0, 0); }
  /* calcul formel : saisies tordues, sans planter et toujours une réponse */
  { static const char *const odd[] = {"x^x", "((((x", "tan(x)", "e^(x^2)", "x^2^3", "ln(ln(x))", "2^x", "1/x", "√(x+1)", "π x", "-", "x)", "3..2x",
      "ln(", "sin(cos(tan(e^(√(x)))))", "(x+1)^8", "(x+1)^9", "x/0", "0/0", "e", "x^-1", "((((((((((x+1)^2)^2)^2)^2)^2)", NULL};
    for (const char *const *q = odd; *q; q++)
      for (int k = 0; k < 3; k++) {
        const char *r = run(k == 0 ? "deriv" : k == 1 ? "equa" : "dev", *q, "1", 0, 0, 0, 0);
        if (!*r) { printf("ECHEC calcul formel : rien pour %s\n", *q); fails++; }
      } }
  /* calcul formel */
  { const char *want[] = {"f'(x) = 6x + 2", "(-5)' = 0", NULL}; HAS("deriv", "3x^2+2x-5", 0, 0, 0, 0, 0); }
  { const char *want[] = {"Produit", "f'(x) = 2x×e^x + x^2×e^x", "Factorisé : f'(x) = (x^2 + 2x)e^x", NULL}; HAS("deriv", "x^2*e^x", 0, 0, 0, 0, 0); }
  { const char *want[] = {"Logarithme", "u' = 2x", "f'(x) = 2x/(x^2 + 1)", NULL}; HAS("deriv", "ln(x^2+1)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"Quotient", "Réduit : f'(x) = -2/(x - 1)^2", NULL}; HAS("deriv", "(x+1)/(x-1)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"f'(x) = 3(x + 1)^2", "Développé : f'(x) = 3x^2 + 6x + 3", NULL}; HAS("deriv", "(x+1)^3", 0, 0, 0, 0, 0); }
  { const char *want[] = {"f'(x) = 2cos(2x)", NULL}; HAS("deriv", "sin(2x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"Saisie non comprise", NULL}; HAS("deriv", "3x+(", 0, 0, 0, 0, 0); }
  { const char *want[] = {"x^2 + 2x - 3 = 0", "x = -3 ou x = 1", NULL}; HAS("equa", "x^2+2x", "3", 0, 0, 0, 0); }
  { const char *r_ = run("equa", "x^2+2x", "3", 0, 0, 0, 0); if (strncmp(r_, "= Les réponses\n", 16)) { printf("ECHEC equa : les réponses ne sont pas en tête\n%s\n", r_); fails++; } }
  { const char *want[] = {"x = 7/3", NULL}; HAS("equa", "3x-2", "5", 0, 0, 0, 0); }
  { const char *want[] = {"aucune solution", NULL}; HAS("equa", "2x+1", "2x", 0, 0, 0, 0); }
  { const char *want[] = {"x ≈ 0,5671432", "1 solution", NULL}; HAS("equa", "e^(-x)", "x", 0, 0, 0, 0); }
  { const char *want[] = {"! x = -1 ; x = 2\n", NULL}; HAS("equa", "x^3-3x", "2", 0, 0, 0, 0); }
  { const char *want[] = {"x1 = (-b - √Δ)/(2a)", "x2 = (-b + √Δ)/(2a)", "= Forme canonique", "S = [2 ; 3]" , NULL}; HAS("trinome", "1", "-5", "6", 0, 0, 0); }
  { const char *want[] = {"f(x) < 0 : S = ]2 ; 3[", "x       -∞ | x1 | x2 | +∞", "f(x)    + | 0 | - | 0 | +", "Lecture : le signe est positif", NULL}; HAS("trinome", "1", "-5", "6", 0, 0, 0); }
  { const char *want[] = {"S = ]-∞ ; 2[ ∪ ]3 ; +∞[", NULL}; HAS("trinome", "1", "-5", "6", 0, 0, 0); }
  { const char *want[] = {"S = ]-∞ ; 2] ∪ [3 ; +∞[", NULL}; HAS("trinome", "-1", "5", "-6", 0, 0, 0); }
  { const char *want[] = {"S = {1}", "racine double", NULL}; HAS("trinome", "1", "-2", "1", 0, 0, 0); }
  { const char *want[] = {"S = ensemble vide", "aucune racine réelle", NULL}; HAS("trinome", "1", "0", "1", 0, 0, 0); }
  { const char *want[] = {"f(x) est négatif à l'extérieur des racines et positif entre elles", "f(x) > 0 : S = ]2 ; 3[", NULL}; HAS("trinome", "-1", "5", "-6", 0, 0, 0); }
  { const char *want[] = {"S = ]-∞ ; 7/3]", NULL}; HAS("trinome", "0", "3", "-7", 0, 0, 0); }
  { const char *want[] = {"A = x^2 - x + 7", NULL}; HAS("dev", "(x+1)^2-3(x-2)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"Seulement les polynômes", NULL}; HAS("dev", "ln(x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"2x + y = 5", "x - y = 1", "= -6/(-3) = 2", "= -3/(-3) = 1", "! x = 2 ; y = 1", "(on attendait 5)", NULL}; HAS("sys2", "2", "1", "5", "1", "-1", "1"); }
  { const char *want[] = {"3 × (L2) + 2 × (L1) : 7y = 14, donc y = 2", "On remplace dans (L1) : 3x + 4 = 7, donc x = 1", NULL}; HAS("sys2", "3", "2", "7", "-2", "1", "0"); }
  { const char *want[] = {"(L1) donne y = 5.\n", "x - 5 = 1, donc x = 6", NULL}; HAS("sys2", "0", "1", "5", "1", "-1", "1"); }
  { const char *want[] = {"infinité", NULL}; HAS("sys2", "1", "1", "2", "2", "2", "4"); }
  { const char *want[] = {"y = 2x\n", "2x - y = 0", "Milieu I(2 ; 4)", "(6 - 2)/(3 - 1) = 2", "AB = √((3 - 1)² + (6 - 2)²) = √20 = 2√5", NULL}; HAS("droite", "1", "2", "3", "6", 0, 0); }
  { const char *want[] = {"! P(X = 2) ≈ 0,2907 ; P(X ≤ 2) ≈ 0,7752", "C(10 ; 2) = 45", "45 × (1/6)^2 × (5/6)^8", "E(X) = np = 5/3", NULL}; HAS("binom", "10", "1/6", "2", 0, 0, 0); }
  { const char *want[] = {"PGCD(252 ; 198) = 18", "PPCM = 252 × 198 / 18 = 2772", "36 = 18 × 2 + 0", "252 = 2^2 × 3^2 × 7", "198 = 2 × 3^2 × 11", NULL}; HAS("pgcd", "252", "198", 0, 0, 0, 0); }
  { const char *want[] = {"orthogonaux.", "‖u‖ = 3", NULL}; HAS("vect", "1", "2", "2", "2", "-1", "0"); }
  /* NSI : bases et complément à 2, un seul calculateur (les anciens identifiants y mènent) */
  assert(solver_find("bases") == solver_find("conv") && solver_find("comp2") == solver_find("conv"));
  { const char *want[] = {"! 42 = 0010 1010 en binaire", "! 42 = 2A en hexadécimal", "21 = 2 × 10 + 1", "2 × 16^1 + 10 × 16^0 = 42", NULL}; HAS("conv", "42", "10", "", 0, 0, 0); }
  { const char *want[] = {"! -42 sur 8 bits : 1101 0110", "On inverse les bits : 1101 0101\nOn ajoute 1 : 1101 0110", "2^8 - 42 = 214", "D6", NULL}; HAS("conv", "-42", "", "", 0, 0, 0); }
  { const char *want[] = {"= 11 en décimal", NULL}; HAS("conv", "1011", "2", "", 0, 0, 0); }
  { const char *want[] = {"= 255 en décimal", NULL}; HAS("conv", "FF", "16", "", 0, 0, 0); }
  { const char *want[] = {"= -42 en décimal", "214 - 2^8 = -42", NULL}; HAS("conv", "11010110", "2", "8", 0, 0, 0); }
  { const char *want[] = {"= 5 en décimal", NULL}; HAS("conv", "0101", "2", "8", 0, 0, 0); }
  { const char *want[] = {"dépassement", NULL}; HAS("conv", "200", "10", "8", 0, 0, 0); }
  { const char *want[] = {"Base : 10, 2 ou 16", NULL}; HAS("conv", "12", "40", "", 0, 0, 0); }
  { const char *want[] = {"= 25 %", "CM = VA/VD = 1,25", "≈ 4,56 % par an", "! +25 % (CM = 1,25)", NULL}; HAS("evol", "200", "250", "", "5", 0, 0); }
  { const char *want[] = {"3/4 + 5/6 = 9/12 + 10/12 = 19/12", "Forme mixte : 1 + 7/12", NULL}; HAS("frac", "3/4", "+", "5/6", 0, 0, 0); }
  { const char *want[] = {"! 3/4 - (-1) = 7/4", NULL}; HAS("frac", "3/4", "-", "-1", 0, 0, 0); } /* bug : « 3/4 - -1 » */
  { const char *want[] = {"PGCD, 2 : 6/4 = 3/2", NULL}; HAS("frac", "6/4", "", "", 0, 0, 0); } /* bug : 6/4 annoncée irréductible */
  { const char *want[] = {"7 ÷ 2 = 7/2\n", NULL}; HAS("frac", "7", "/", "2", 0, 0, 0); }
  { const char *want[] = {"3/4 × 5/6 = (3 × 5)/(4 × 6) = 15/24 = 5/8", NULL}; HAS("frac", "3/4", "*", "5/6", 0, 0, 0); }
  { const char *want[] = {"h(x) = x^2 - 2x", "x = 0", "x = 2", "f(x)-g(x) = 0", "au-dessus de Cg", "en dessous de Cg", NULL}; HAS("relative", "x^2", "2x", 0, 0, 0, 0); }
  { const char *want[] = {"h(x) = -x + 1", "x = 1", "Tableau de signes de h(x)", "en dessous de Cg", NULL}; HAS("relative", "1", "x", 0, 0, 0, 0); }
  { const char *want[] = {"aucune intersection réelle", "signe de a", "au-dessus de Cg", NULL}; HAS("relative", "x^2+1", "0", 0, 0, 0, 0); }
  { const char *want[] = {"une racine double", "se touchent", "sans se traverser", NULL}; HAS("relative", "x^2", "0", 0, 0, 0, 0); }
  { const char *want[] = {"h(x) = -5x^2 + 4x + 1", "x1 = -0,2", "x2 = 1", "Cf est au-dessus de Cg", NULL}; HAS("relative", "3x^3-5x^2+2", "3x^3-4x+1", 0, 0, 0, 0); }
  { const char *want[] = {"while u <= seuil and n < n_max:", "= Tableur", "Conclusion : le premier rang recherché est n = 14", NULL}; HAS("suite", "20000", "1.03", "0", "", "30000", 0); }
  { const char *want[] = {"0,75 = 3/4", NULL}; HAS("frac", "0.75", "", "", 0, 0, 0); }
  { const char *want[] = {"-4/3 ÷ 3/2 = -4/3 × 2/3 = (-4 × 2)/(3 × 3) = -8/9", NULL}; HAS("frac", "-4/3", "/", "3/2", 0, 0, 0); }
  { const char *want[] = {"Division par 0", NULL}; HAS("frac", "1", "/", "0", 0, 0, 0); }
  { const char *want[] = {"demande élastique", NULL}; HAS("elast", "10", "-15", 0, 0, 0, 0); }
  { const char *want[] = {"!", NULL}; HAS("binom", "10", "2", "1", 0, 0, 0); } /* p > 1 refusé */


  /* Audit annales : discriminant, factorisation, sommet et cas dégénérés. */
  { const char *want[] = {"Δ = 0", "racine réelle double", "f(x) = 2(x - 1)²", "Sommet S(1 ; 0) : minimum", NULL}; HAS("trinome", "2", "-4", "2", 0, 0, 0); }
  { const char *want[] = {"Sommet S(-1 ; -4) : minimum", "= (x + 1)² - 4", NULL}; HAS("trinome", "1", "2", "-3", 0, 0, 0); }
  { const char *want[] = {"Δ < 0", "aucune racine réelle", "f(x) > 0 : S = R", "Sommet S(0 ; 1) : minimum", NULL}; HAS("trinome", "1", "0", "1", 0, 0, 0); }
  { const char *want[] = {"a = 0", "x = -c/b", "S = {2}", NULL}; HAS("trinome", "0", "3", "-6", 0, 0, 0); }
  { const char *want[] = {"S = R", "f(x)    0", NULL}; HAS("trinome", "0", "0", "0", 0, 0, 0); }

  /* Position relative : paraboles tournées vers le bas, tangence et courbes confondues. */
  { const char *want[] = {"h(x) = -x^2 + 4", "deux intersections", "Cf est en dessous de Cg", "Cf est au-dessus de Cg", NULL}; HAS("relative", "-x^2+4", "0", 0, 0, 0, 0); }
  { const char *want[] = {"courbes sont confondues", "h(x)    0", NULL}; HAS("relative", "x^3+2x", "x^3+2x", 0, 0, 0, 0); }


  /* Annale de position relative : différence cubique, trois intersections réelles. */
  { const char *want[] = {"h(x) = 2x^3 - 3x^2 - 4x + 5", "Trois racines réelles distinctes", "x = 1", "Cf est au-dessus", "Cf est en dessous", NULL};
    HAS("relative", "2x^3-4x^2-3x+2", "-x^2+x-3", 0, 0, 0, 0); }
  /* Annale 2026 Antilles : parabole et droite, deux intersections. */
  { const char *want[] = {"h(x) = x^2 + x - 6", "x1 = -3", "x2 = 2", "Cf est au-dessus de Cg", "Cf est en dessous de Cg", NULL};
    HAS("relative", "x^2+2x-3", "x+3", 0, 0, 0, 0); }
  /* Cubique avec racine double : les courbes se touchent sans traverser. */
  { const char *want[] = {"Deux racines réelles distinctes", "multiplicité 2", "se touchent sans se traverser", NULL};
    HAS("relative", "x^3-3x+2", "0", 0, 0, 0, 0); }
  /* Cubique avec une seule racine réelle. */
  { const char *want[] = {"Une racine réelle", "Tableau de signes de h(x)", NULL};
    HAS("relative", "x^3+x+1", "0", 0, 0, 0, 0); }

  /* Sujet 2025 : g(x)=x²-5x+4, racines 1 et 4, factorisation et minimum. */
  { const char *want[] = {"Δ = 9", "x = 1 ou x = 4", "f(x) = (x - 1)(x - 4)", "Sommet S(2,5", "minimum de f", NULL};
    HAS("trinome", "1", "-5", "4", 0, 0, 0); }
  /* Sujet 2025 : an = 2n-4, suite arithmétique de raison 2. */

  /* Suites arithmétiques : raison négative/nulle, limite et seuil inclusif. */

  /* Seuil arithmétique à partir d'un terme initial de rang p non nul. */
  /* Formule d'une suite géométrique connue au rang p, puis calcul en arrière. */

  /* Annale E3C 2020 : retrouver u2 à partir de u10 et de la raison. */

  /* Suites géométriques : q=1 (somme sans division par zéro), q=0 et q négatif. */
  { const char *want[] = {"while u < seuil", "Premier rang :", "n = 2", NULL}; HAS("suite", "2", "2", "0", "", "8", ">="); }
  { const char *want[] = {"abs(u - seuil) > 1e-9 * max(1, abs(seuil))", "if abs(u - seuil) <= 1e-9 * max(1, abs(seuil))", NULL}; HAS("suite", "2", "2", "0", "", "8", "="); }


  /* Annale officielle 2026 : dépréciation de 10 %, seuil strict inférieur. */

  /* Seuil géométrique à partir du rang p=2. */
  /* Suites récurrentes : limites des cas arithmétique, géométrique et affine. */

  /* Annale E3C : U(n+1)=0.8 U(n)+1, point fixe 5. */
  /* Seuil sur une suite affine croissante vers son point fixe (annales de suites). */
  /* Récurrence dépendant de n non exposée dans ce build. */

  /* Comparaison d'égalité tolérante aux arrondis flottants. */
  { const char *want[] = {"while abs(u - seuil) > 1e-9 * max(1, abs(seuil)) and n < n_max:", "if abs(u - seuil) <= 1e-9 * max(1, abs(seuil)):", NULL};
    HAS("suite", "1", "0.1", "0", "", "0.01", "="); }

  /* Annale officielle 2026 : le programme s'arrête dès que u(n) < A. */
  { const char *want[] = {"while u >= seuil and n < n_max:", "if u < seuil:", "n = 7", NULL};
    HAS("suite", "10000", "0.9", "0", "", "5000", "<"); }

  /* Python : comparateur inclusif, condition inversée dans le while. */
  { const char *want[] = {"while u < seuil and n < n_max:", "if u >= seuil:", "n = 2", NULL}; HAS("suite", "2", "2", "1", "", "7", ">="); }
  { const char *want[] = {"while u > seuil and n < n_max:", "if u <= seuil:", NULL}; HAS("suite", "8", "0.5", "0", "", "2", "<="); }

  /* Audit approfondi DS : cas limites du second degré. */
  { const char *want[] = {"Δ < 0", "f(x) < 0 : S = R", "f(x) ≥ 0 : S = ensemble vide", NULL}; HAS("trinome", "-1", "0", "-1", 0, 0, 0); }
  { const char *want[] = {"racine réelle double", "f(x) ≤ 0 : S = R", "f(x) ≥ 0 : S = {1}", NULL}; HAS("trinome", "-1", "2", "-1", 0, 0, 0); }
  { const char *want[] = {"x = -c/b", "S = {2}", "f(x) < 0 : S = ]2 ; +∞[", "f(x) ≥ 0 : S = ]-∞ ; 2]", NULL}; HAS("trinome", "0", "-2", "4", 0, 0, 0); }
  { const char *want[] = {"0 = 0 : tous les réels sont solutions", "S = R", "f(x) < 0 : S = ensemble vide", "f(x) ≥ 0 : S = R", NULL}; HAS("trinome", "0", "0", "0", 0, 0, 0); }

  /* Audit approfondi DS : rang initial non nul, sens inverse et raisons particulières. */

  /* Audit approfondi DS : boucle while, comparateurs stricts/inclusifs et départ déjà atteint. */
  { const char *want[] = {"while u <= seuil and n < n_max:", "if u > seuil:", "Premier rang :", "n = 0", NULL}; HAS("suite", "10", "0.5", "0", "", "5", ">"); }
  { const char *want[] = {"while u >= seuil and n < n_max:", "if u < seuil:", "Premier rang :", "n = 0", NULL}; HAS("suite", "1", "0.5", "0", "", "5", "<"); }

  /* Virgule décimale aussi dans le détail du second degré ; « - 7 » et non « + -7 » ; Les réponses d'une équation parlent de l'équation */
  { const char *want[] = {"S = {6,749519176 ; 193,2504808}", NULL}; HAS("trinome", "-0.23", "46", "-300", 0, 0, 0); }
  { const char *want[] = {"= 2 u(n) - 7 - 7 = 2 (u(n) - 7)", "v(0) = -4 - 7 = -11", NULL}; HAS("suite", "-4", "2", "-7", "2", "", ""); }
  { const char *want[] = {"= Les réponses\n! x = 50 ou x = 150\n", NULL}; HAS("equa", "-0.23x^2+46x-300", "1425", 0, 0, 0, 0); }
  /* Chaque calculateur tourne avec ses valeurs par défaut et des champs vides */
  /* chaque calculateur, avec ses valeurs d'exemple : « Les réponses » sur la première page */
  for (int i = 0; i < solver_count; i++) {
    const Solver *sv = &solvers[i];
    const char *d[6] = {0};
    for (int k = 0; k < sv->nfields; k++) d[k] = sv->defaults[k];
    const char *r_ = run(sv->id, d[0], d[1], d[2], d[3], d[4], d[5]);
    const char *a_ = strstr(r_, "= Les réponses\n"); /* (au plus un court rappel des données avant) */
    if (a_ && a_ - r_ > 220) { printf("ECHEC %s : les réponses arrivent trop loin (%d caractères)\n", sv->id, (int)(a_ - r_)); fails++; }
  }
  /* Les valeurs saisies sont gardées dans 6 emplacements (main.c) : plus de limite de nombre de calculateurs.
     Chaque texte d'écran tient sur une ligne : intro et aides <= 44 caractères, titre <= 28. */
  for (int i = 0; i < solver_count; i++) {
    const Solver *sv = &solvers[i];
    if (uwidth(sv->intro) > 44) { printf("ECHEC : intro trop longue (%s) : %s\n", sv->id, sv->intro); fails++; }
    if (uwidth(sv->title) > 28) { printf("ECHEC : titre trop long (%s) : %s\n", sv->id, sv->title); fails++; }
    for (int k = 0; k < sv->nfields; k++)
      if (sv->hints[k] && uwidth(sv->hints[k]) > 44) { printf("ECHEC : aide trop longue (%s, %d) : %s\n", sv->id, k, sv->hints[k]); fails++; }
    for (int j = 0; j < i; j++) if (!strcmp(solvers[j].id, sv->id)) { printf("ECHEC : id en double %s\n", sv->id); fails++; }
  }

  /* Nouveaux solveurs : économie et bases */
  { const char *want[] = {"P* = 30", "Q* = 40", "Excédent d'offre : 15 unités", NULL}; HAS("equil", "100", "2", "10", "1", "35", 0); }
  { const char *want[] = {"! Partie 1 : 24 %", "Partie 2 : 60 %", "Partie 3 : 16 %", "représente 24 % de", NULL}; HAS("part", "120 300 80", "", "", 0, 0, 0); }
  { const char *want[] = {"Partie 1 : 12 %", "Reste (hors des parties données) : 880", "20 % du total : 200", NULL}; HAS("part", "120", "1000", "20", 0, 0, 0); }
  { const char *want[] = {"! Une partie dépasse le total", NULL}; HAS("part", "120 300", "200", "", 0, 0, 0); }
  { const char *want[] = {"! Prix d'équilibre P* = 3 ; quantité Q* = 30", "P = 1 : demande 50, offre 10 : pénurie de 40", "P = 5 : demande 10, offre 50 : excédent de 40", NULL}; HAS("offdem", "1 2 3 4 5", "50 40 30 20 10", "10 20 30 40 50", 0, 0, 0); }
  { const char *want[] = {"! Prix d'équilibre entre 2 et 3", "P* ≈ 2,25 ; Q* ≈ 35", NULL}; HAS("offdem", "1 2 3", "50 40 20", "10 30 50", 0, 0, 0); }
  { const char *want[] = {"! Pas d'équilibre dans le tableau", NULL}; HAS("offdem", "1 2", "50 40", "10 20", 0, 0, 0); }
  { const char *want[] = {"! Il faut une quantité demandée", NULL}; HAS("offdem", "1 2 3", "50 40", "10 20 30", 0, 0, 0); }
  { const char *want[] = {"! P* = 30 ; Q* = 40", "consommateur 400, producteur 750, total 1150", "prix payé 32, reçu 26, Q = 36", "Perte sèche = 12 ; recette de l'État = 216", NULL}; HAS("surplus", "100", "2", "10", "1", "6", 0); }
  { const char *want[] = {"Subvention 6", "prix payé 28, reçu 34, Q = 44", "Perte sèche = 12 ; dépense de l'État = 264", NULL}; HAS("surplus", "100", "2", "10", "1", "-6", 0); }
  { const char *want[] = {"! Avec cette taxe, plus rien ne s'échange", NULL}; HAS("surplus", "100", "2", "10", "1", "200", 0); }
  { const char *want[] = {"! Monopole : Q = 40 ; P = 60 ; profit = 1600", "Concurrence : Q = 80 ; P = 20", "Perte sèche = 800", "Indice de Lerner (pouvoir de marché) = (P - Cm) / P = 0,67", NULL}; HAS("monop", "100", "1", "20", "", 0, 0); }
  { const char *want[] = {"! a doit dépasser le coût marginal", NULL}; HAS("monop", "10", "1", "20", "", 0, 0); }
  { const char *want[] = {"! Équilibre : A:2 B:2 (gains 2 et 2)", "Dilemme : en A:1 B:1, les deux gagneraient plus", "A : jouer 2 ; B : jouer 2", NULL}; HAS("jeu", "5 5", "0 8", "8 0", "2 2", 0, 0); }
  { const char *want[] = {"Plusieurs équilibres", NULL}; HAS("jeu", "3 3", "0 0", "0 0", "1 1", 0, 0); }
  { const char *want[] = {"! Pas d'équilibre en stratégies simples", NULL}; HAS("jeu", "1 0", "0 1", "0 1", "1 0", 0, 0); }
  { const char *want[] = {"Pénurie", "il manque 30 unités", NULL}; HAS("equil", "100", "2", "10", "1", "20", 0); }
  { const char *want[] = {"= 2200 / 1,1 = 2000", "= 2200 / 110 × 100 = 2000", "fait perdre 200", NULL}; HAS("reel", "2200", "1.1", "110", 0, 0, 0); }
  { const char *want[] = {"Donne le coefficient", NULL}; HAS("reel", "2200", "", "", 0, 0, 0); }
  /* Sens de variation d'une suite, rédigé */
  /* (supprimé : u(n+1) = a u(n) + c2 n² + c1 n + d, hors programme, retiré du calculateur) */
  { const char *want[] = {"! Premier rang : n = 27", "Et tous les rangs n ≥ 27 conviennent.", "! Année : 2026 + 27 = 2053", NULL}; HAS("suite", "42", "0.95", "6", "2026", "100", ">"); }
  { const char *want[] = {"! A(x) = -2cos(x) - sin(x)", "cos(π - x) = -cos(x)", "sin(π + x) = -sin(x)", "cos(-x) = cos(x)", NULL}; HAS("angles", "cos(π-x)+sin(π+x)-cos(-x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! A(x) = 2cos(x)", NULL}; HAS("angles", "sin(π/2-x)+cos(-x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"Signes : 0 (-) π/6 (+) 2π/3 (-) 4π/3 (+) 11π/6 (-) 2π", "-4(cos(x) + 1/2)(cos(x) - √3/2)", NULL}; HAS("trigeq", "-4cos(x)^2+(2√(3)-2)cos(x)+√(3)", "4", "0", "[0 ; 2π]", 0, 0); }
  { const char *want[] = {"S = ]π/6 ; 2π/3[ ∪ ]4π/3 ; 11π/6[", NULL}; HAS("trigeq", "-4cos(x)^2+(2√(3)-2)cos(x)+√(3)", "4", "0", "[0 ; 2π]", 0, 0); }
  { const char *want[] = {"Sur ]-π ; π] : S = [-π/3 ; π/3] ∪ {π}", NULL}; HAS("trigeq", "2cos(x)^2+cos(x)-1", "5", "0", "1", 0, 0); }
  { const char *want[] = {"S = ]π/3 ; π[ ∪ ]π ; 5π/3[", NULL}; HAS("trigeq", "2cos(x)^2+cos(x)", "2", "1", "3", 0, 0); }
  { const char *want[] = {"! A = 2 + √3", NULL}; HAS("angles", "sin(π/6)+sin(π/3)+sin(π/2)+sin(2π/3)+sin(5π/6)+sin(π)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! A = 0", NULL}; HAS("angles", "cos(0)+cos(π/4)+cos(π/2)+cos(3π/4)+cos(π)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! A(x) = sin(x)", NULL}; HAS("angles", "cos(5π/2-x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! A(x) = -4cos(x) + 6sin(x)", NULL}; HAS("angles", "cos(π/2-x)+4sin(-x-π/2)-5sin(π+x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! S = {π ; 2π ; 3π ; 4π ; 5π}", NULL}; HAS("trigeq", "cos(2x)", "1", "1", "[π;5π]", 0, 0); }
  { const char *want[] = {"! S = {-17π/15 ; -8π/15 ; 13π/15 ; 22π/15}", NULL}; HAS("trigeq", "sin(x-2π/3)", "1", "sin(π/5)", "[-2π;2π]", 0, 0); }
  { const char *want[] = {"! S = ]-π/4 ; π/4[", "]7π/4 ; 9π/4[", NULL}; HAS("trigeq", "cos(x)", "4", "1/√2", "[-π;3π]", 0, 0); }
  { const char *want[] = {"! S = {2π/3 + 2kπ ; -2π/3 + 2kπ, k entier}", "2X² + 9X + 4 = 0", "cos(x) = -4 est impossible", NULL}; HAS("trigeq", "2cos(x)^2+9cos(x)+4", "1", "0", "1", 0, 0); }
  { const char *want[] = {"! S = {π/6 + 2kπ ; 5π/6 + 2kπ ; π/3 + 2kπ ; 2π/3 + 2kπ, k entier}", NULL}; HAS("trigeq", "4sin(x)^2-2(1+√(3))sin(x)+√(3)", "1", "0", "1", 0, 0); }
  { const char *want[] = {"Sur ]-π ; π] : S = [-π/3 ; π/3] ∪ {π}", NULL}; HAS("trigeq", "2cos^2(x)+cos(x)-1", "5", "0", "1", 0, 0); }
  { const char *want[] = {"deux bornes", NULL}; HAS("trigeq", "2cos(x)^2+cos(x)-1", "1", "0", "[3;1]", 0, 0); }
  { const char *want[] = {"Δ = 16 - 8√3", "4X^2 - (2√3 + 2)X + √3 = 0", NULL}; HAS("trigeq", "4sin(x)^2-2(1+√(3))sin(x)+√(3)", "1", "0", "1", 0, 0); }
  { const char *want[] = {"! S = {π/6 ; 2π/3 ; 4π/3 ; 11π/6}", NULL}; HAS("trigeq", "-4cos(x)^2+(2√(3)-2)cos(x)+√(3)", "1", "0", "[0;2π]", 0, 0); }
  { const char *want[] = {"! x = 3π/4 + 2kπ ou x = -3π/4 + 2kπ, k entier", "! Dans [-π ; π] : S = {-3π/4 ; 3π/4}", "k = 0 donne 3π/4", NULL}; HAS("trigeq", "cos(x)", "1", "-√2/2", "1", 0, 0); }
  { const char *want[] = {"Pour tout entier n, u(n+1) - u(n) = 3.", "strictement croissante", NULL}; HAS("suite", "5 8 11 14", "", "", "", 0, 0); }
  { const char *want[] = {"= 0,5 × u(n)", "strictement croissante", NULL}; HAS("suite", "4 6 9 13.5", "", "", "", 0, 0); }
  /* SES : coûts, recette, profit (tableau) */
  { const char *want[] = {"! Profit maximal = 50 pour q = 4 ou 5", "Seuil de rentabilité : CM min = 37,5 (q = 4)", "q = 3 : CT = 115 (CF 40, CV 75) ; CM = 38,33 ; CVM = 25 ; Cm = 25 ; RT = 150 ; profit = 35 ; profit marginal = 25",
                          "de 5 à 6 : Cm = 70 > Rm = 50 : on y perd", "Passer de 3 à 4 unités", NULL}; HAS("prod", "0 1 2 3 4 5 6", "40 70 90 115 150 200 270", "50", "", 0, 0); }
  { const char *want[] = {"! Profit maximal = -200 pour q = 20", "reste négatif", "Valeur ajoutée = chiffre d'affaires - consommations intermédiaires", "= 800 - 12 × 20 = 560", NULL};
    HAS("prod", "0 10 20 30", "500 800 1000 1500", "40", "", "12", 0); }
  { const char *want[] = {"autant de coûts totaux", NULL}; HAS("prod", "0 1 2", "10 20", "5", "", 0, 0); }
  { const char *want[] = {"ordre croissant", NULL}; HAS("prod", "0 2 1", "10 20 30", "5", "", 0, 0); }
  { const char *want[] = {"Seuil de fermeture : CVM min = 25 (q = 2)", "entre les deux seuils", NULL}; HAS("prod", "0 1 2 3 4 5 6", "40 70 90 115 150 200 270", "30", "", "", 0); }
  { const char *want[] = {"sous le seuil de fermeture", NULL}; HAS("prod", "0 1 2 3 4 5 6", "40 70 90 115 150 200 270", "20", "", "", 0); }
  { const char *want[] = {"Seuil de fermeture : CVM min = 25 (q = 2)", NULL}; HAS("prod", "1 2 3 4", "70 90 115 150", "50", "40", "", 0); }
  { const char *want[] = {"il faut le coût fixe", NULL}; HAS("prod", "1 2 3 4", "70 90 115 150", "50", "", "", 0); }
  { const char *want[] = {"laisse le champ CF vide", NULL}; HAS("prod", "0 1 2", "40 70 90", "50", "30", "", 0); }
  { const char *want[] = {"plus petit que le coût fixe", NULL}; HAS("prod", "1 2", "20 90", "50", "40", "", 0); }
  /* NSI : adresse IP */
  { const char *want[] = {"! Réseau : 192.168.1.0/24", "254 machines possibles : de 192.168.1.1 à 192.168.1.254", "11111111.11111111.11111111.00000000",
                          "Adresse réseau = 192.168.1.0", "La partie machine mise à 1 : 192.168.1.255", NULL}; HAS("ip", "192.168.1.37", "/24", "", 0, 0, 0); }
  { const char *want[] = {"! Réseau : 10.0.0.0/8", "16777214 machines", "10.200.3.4 est sur le même réseau", NULL}; HAS("ip", "10.1.2.3", "255.0.0.0", "10.200.3.4", 0, 0, 0); }
  { const char *want[] = {"! Réseau : 172.16.4.0/22", "1022 machines", "172.16.8.1 est sur un autre réseau", NULL}; HAS("ip", "172.16.5.9", "22", "172.16.8.1", 0, 0, 0); }
  { const char *want[] = {"bits à 1 doivent être tous à gauche", NULL}; HAS("ip", "192.168.1.37", "255.0.255.0", "", 0, 0, 0); }
  { const char *want[] = {"4 nombres de 0 à 255", NULL}; HAS("ip", "192.168.1.300", "/24", "", 0, 0, 0); }
  { const char *want[] = {"de 0 à 32 bits", NULL}; HAS("ip", "192.168.1.3", "/33", "", 0, 0, 0); }
  /* Sens de variation */
  { const char *want[] = {"f croissante sur ]-∞ ; -2], décroissante sur [-2 ; 0], croissante sur [0 ; +∞[", "Maximum local en x = -2", "Minimum local en x = 0 : f(x) = 0", NULL}; HAS("deriv", "x^2*e^x", "", "", 0, 0, 0); }
  { const char *want[] = {"f décroissante sur [-3 ; 0[, décroissante sur ]0 ; 10]", NULL}; HAS("deriv", "1/x", "-3", "10", 0, 0, 0); }
  { const char *want[] = {"f croissante sur ]0 ; +∞[", NULL}; HAS("deriv", "ln(x)", "", "", 0, 0, 0); }
  { const char *want[] = {"f croissante sur [0 ; 10]", NULL}; HAS("deriv", "√x", "-3", "10", 0, 0, 0); }
  { const char *want[] = {"Maximum local en x = -1 : f(x) = -2", "Minimum local en x = 1 : f(x) = 2", NULL}; HAS("deriv", "x+1/x", "", "", 0, 0, 0); }
  { const char *want[] = {"borne de droite", NULL}; HAS("deriv", "x^2", "5", "1", 0, 0, 0); }
  { const char *want[] = {"f décroissante sur ]-∞ ; 2,5], puis croissante sur [2,5 ; +∞[", NULL}; HAS("trinome", "1", "-5", "6", 0, 0, 0); }
  { const char *want[] = {"Suite croissante (r > 0)", NULL}; HAS("suite", "5 8 11 14", "", "", "10", 0, 0); }
  { const char *want[] = {"Suite décroissante (q < 1 et u(0) > 0)", NULL}; HAS("suite", "80 40 20 10", "", "", "", 0, 0); }
  { const char *want[] = {"Ni croissante ni décroissante", NULL}; HAS("suite", "1 -2 4 -8", "", "", "", 0, 0); }
  /* SES : phrases de lecture (EC2) */
  { const char *want[] = {"! Écart = +2 points", "= +25 %", "augmenté de 2 points de pourcentage, soit une hausse de 25 %", NULL}; HAS("points", "8", "10", 0, 0, 0, 0); }
  { const char *want[] = {"! Écart = -1 point\n", "= -12,5 %", NULL}; HAS("points", "8", "7", 0, 0, 0, 0); }
  { const char *want[] = {"elle a été multipliée par 1,25", "l'indice vaut 125", NULL}; HAS("evol", "200", "250", "", "1", 0, 0); }
  { const char *want[] = {"t = (250 - 200)/200 × 100 = 25 %", "1,25^(1/5) - 1 ≈ 0,04564", NULL}; HAS("evol", "200", "250", "", "5", 0, 0); }
  { const char *want[] = {"t = (60 - 80)/80 × 100 = -25 %", NULL}; HAS("evol", "80", "60", "", "", 0, 0); } /* périodes vide : 1 */
  { const char *want[] = {"Q* = 0 - 2 × (-10/3)", "pas d'équilibre réaliste", NULL}; HAS("equil", "0", "2", "10", "1", "", 0); } /* bug : « 2 × -10/3 » */
  { const char *want[] = {"Valeur réelle = 2000 / 110 × 100 ≈ 1818,18", NULL}; HAS("reel", "2000", "", "110", 0, 0, 0); }
  { const char *want[] = {"des actifs sont au chômage au sens du BIT", NULL}; HAS("chomage", "3", "", "30", 0, 0, 0); }
  { const char *want[] = {"PIB = 1660", "Solde commercial = X - M = -50", "déficit commercial", "Ressources : PIB + M = 2410", "Emplois : C + FBCF + stocks + X = 2410", NULL}; HAS("pib", "1200", "500", "10", "700", "750", 0); }
  { const char *want[] = {"= 2000 - 440 = 1560", "= 1560 + 440 + 900 = 2900", "85,9 % de plus", NULL}; HAS("salaire", "2000", "440", "900", 0, 0, 0); }
  { const char *want[] = {"28 + 2 = 30", "Taux de chômage = 2 / 30 × 100 ≈ 6,7 %", NULL}; HAS("chomage", "2", "28", "", 0, 0, 0); }
  { const char *want[] = {"Taux de chômage = 3 / 30 × 100 = 10 %", NULL}; HAS("chomage", "3", "", "30", 0, 0, 0); }
  /* SES : tableau croisé (lectures, totaux reconnus, réponse de l'élève lue comme répartition ou composition) */
  { const char *want[] = {"! Case (2 ; 3) = 150", "En ligne 50 % ; en colonne 65,2 % ; du total 21,4 %", "sur 100 [ligne 2], 50 sont [colonne 3]", "\"Sur 100 [colonne 3], 65,2 sont [ligne 2].\"", "ils y sont surreprésentés", NULL};
    HAS("croise", "120 200 80", "30 120 150", "", "", "", "2 3"); }
  { const char *want[] = {"une ligne et une colonne Total", "! Total = 700 (2 lignes, 3 colonnes)", NULL}; HAS("croise", "120 200 80 400", "30 120 150 300", "150 320 230 700", "", "", ""); }
  { const char *want[] = {"même nombre de cases", NULL}; HAS("croise", "120 200", "30 120 150", "", "", "", ""); }
  { const char *want[] = {"au moins 2 lignes", NULL}; HAS("croise", "120 200", "", "", "", "", ""); }
  { const char *want[] = {"vide au milieu", NULL}; HAS("croise", "120 200", "", "30 1", "", "", ""); }
  { const char *want[] = {"n'existe pas", NULL}; HAS("croise", "120 200 80", "30 120 150", "", "", "", "3 1"); }
  { const char *want[] = {"autre chose que des nombres", NULL}; HAS("croise", "120 abc", "30 120", "", "", "", ""); }
  { const char *want[] = {"au plus 10^12", NULL}; HAS("croise", "1e30 2", "30 120", "", "", "", ""); }
  { const char *want[] = {"que des 0", NULL}; HAS("croise", "0 0", "30 120", "", "", "", ""); }
  { const char *want[] = {"Case : la ligne puis la colonne", NULL}; HAS("croise", "1 2", "3 4", "", "", "", "deux"); }
  VERD("est le % en colonne", "croise", "120 200 80", "30 120 150", "", "", "", "2 3=65.2");
  VERD("ne lis pas une composition comme une répartition", "croise", "120 200 80", "30 120 150", "", "", "", "2 3=65");
  VERD("est le % en ligne", "croise", "120 200 80", "30 120 150", "", "", "", "2 3 = 50");
  VERD("part du total", "croise", "120 200 80", "30 120 150", "", "", "", "2 3 21.4 %");
  VERD("oubli du × 100", "croise", "120 200 80", "30 120 150", "", "", "", "2 3=0.5");
  VERD("division à l'envers", "croise", "120 200 80", "30 120 150", "", "", "", "2 3=200");
  VERD("Les trois lectures", "croise", "120 200 80", "30 120 150", "", "", "", "2 3=33");
  VERD("", "croise", "120 200 80", "30 120 150", "", "", "", "2 3");
  /* SES : table de mobilité (exemple 6 × 6 par défaut), tableau non carré, 2 × 2 sans noms */
  { const char *want[] = {"! Mobilité observée ≈ 65,3 % ; immobilité 34,7 %", "au moins 18,5 %", "Odds ratio Cadr / Ouvr ≈ 21,8",
                          "\"Sur 100 enfants d'ouvriers, 46 sont devenus ouvriers et 11 cadres.\"", "\"Sur 100 cadres, 27,1 sont des enfants de cadres.\"",
                          "Un enfant de cadre a 21,8 fois plus de chances", "(8900 - 3086) / 8900 × 100 ≈ 65,3 %", NULL};
    HAS("mobil", "275 110 110 187 88 330", "24 264 264 264 108 276", "11 88 517 297 88 99", "13 117 429 377 130 234", "9 72 225 243 135 216", "33 264 363 726 396 1518"); }
  { const char *want[] = {"est carrée", NULL}; HAS("mobil", "1 2 3", "4 5 6", "", "", "", ""); }
  { const char *want[] = {"Sur 100 enfants du groupe 2, 80 sont devenus membres du groupe 2", "! Mobilité observée = 30 %", "odds ratio) = (60 / 40) / (20 / 80) = 6", NULL}; HAS("mobil", "60 40", "20 80", "", "", "", ""); }
  /* SES : indices base 100 (changement de base, deux dates hors base, comparaison de deux séries) */
  { const char *want[] = {"! Indice 2022 = 120 (base 100 en 2015)", "De 2015 à 2022 : +20 % ; TCAM ≈ 2,6 %", "(et non 7,5 : c'est un écart en points d'indice)", "a augmenté de 20 % entre 2015 et 2022", NULL};
    HAS("indice", "200 210 225 240", "2015 2018 2020 2022", "", "", 0, 0); }
  { const char *want[] = {"! Indice 2022 ≈ 106,7 (base 100 en 2020)", "2015 : 100 -> 88,9", NULL}; HAS("indice", "100 105 112.5 120", "2015 2018 2020 2022", "2020", "", 0, 0); }
  { const char *want[] = {"est inférieur à celui de la série 2 (108)", "la série 1 a moins augmenté", NULL}; HAS("indice", "200 210 225 210", "2015 2018 2020 2022", "", "50 51 53 54", 0, 0); }
  { const char *want[] = {"! Indice [date 3] ≈ 107,1 (base 100 en [date 2])", NULL}; HAS("indice", "200 210 225", "", "2", "", 0, 0); }
  { const char *want[] = {"doit être dans la liste", NULL}; HAS("indice", "200 210", "2015 2018", "2019", "", 0, 0); }
  { const char *want[] = {"autant d'années", NULL}; HAS("indice", "200 210 220", "2015 2018", "", "", 0, 0); }
  { const char *want[] = {"des nombres positifs", NULL}; HAS("indice", "200 0 220", "", "", "", 0, 0); }
  { const char *want[] = {"le rang de la valeur de base", NULL}; HAS("indice", "200 210", "", "9", "", 0, 0); }
  /* SES : taux réel (approché et exact) et erreurs typiques */
  { const char *want[] = {"! Taux réel ≈ 2,5 % (exact ≈ 2,46 %)", "la croissance en volume est d'environ 2,46 %", NULL}; HAS("treel", "4", "1.5", "", 0, 0, 0); }
  { const char *want[] = {"Taux d'intérêt réel négatif", NULL}; HAS("treel", "1", "3", "", 0, 0, 0); }
  { const char *want[] = {"entre -100 et 10 000", NULL}; HAS("treel", "4", "-150", "", 0, 0, 0); }
  VERD("! Juste", "treel", "4", "1.5", "2.5", 0, 0, 0);
  VERD("! Juste", "treel", "4", "1.5", "2.46", 0, 0, 0);
  VERD("l'inflation ajoutée", "treel", "4", "1.5", "5.5", 0, 0, 0);
  VERD("le sens de la soustraction", "treel", "4", "1.5", "-2.5", 0, 0, 0);
  VERD("multiplié au lieu de divisé", "treel", "4", "1.5", "5.56", 0, 0, 0);
  VERD("des taux divisés", "treel", "4", "1.5", "2.67", 0, 0, 0);
  /* SES : valeur ajoutée, partage, productivité */
  { const char *want[] = {"! VA = 300000", "Salaires 65 % de la VA ; taux de marge 30 %", "Productivité horaire = 31,25", "5 à l'État", "1600 heures par travailleur", NULL};
    HAS("partva", "500000", "200000", "195000", "15000", "6", "9600"); }
  { const char *want[] = {"Productivité par tête = 20", "production / emplois", NULL}; HAS("partva", "1000", "", "", "", "50", ""); }
  { const char *want[] = {"plus petit que la production", NULL}; HAS("partva", "1000", "1200", "", "", "", ""); }
  { const char *want[] = {"Ajoute au moins", NULL}; HAS("partva", "1000", "", "", "", "", ""); }
  { const char *want[] = {"EBE négatif", NULL}; HAS("partva", "1000", "400", "700", "", "", ""); }
  /* SES : consommation, épargne */
  { const char *want[] = {"! Taux d'épargne = 15 % (épargne 300)", "Coefficient budgétaire = 20 %", "sur 100 euros, ils en ont consommé 85", NULL}; HAS("budget", "2000", "1700", "340", "", "", 0); }
  { const char *want[] = {"Propension marginale = 0,6", "sur 100 euros de revenu en plus, 60 sont consommés", NULL}; HAS("budget", "2000", "1700", "", "2500", "2000", 0); }
  { const char *want[] = {"Épargne négative", NULL}; HAS("budget", "2000", "2200", "", "", "", 0); }
  { const char *want[] = {"vont ensemble", NULL}; HAS("budget", "2000", "1700", "", "2500", "", 0); }
  { const char *want[] = {"entre 0 et la consommation", NULL}; HAS("budget", "2000", "1700", "1800", "", "", 0); }
  /* SES : inégalités (parts par quintile, revenus un par un, D9/D1) */
  { const char *want[] = {"Gini ≈ 0,288", "S80/S20 = 39 / 8 ≈ 4,9", "Les 40 % les plus pauvres : 21 % du revenu total", "= Le graphique\n@@G", NULL}; HAS("inegal", "", "8 13 17 23 39", "", "", 0, 0); }
  { const char *want[] = {"Parts rangées", NULL}; HAS("inegal", "", "39 23 17 13 8", "", "", 0, 0); }
  { const char *want[] = {"! Médiane = 2350 ; moyenne = 2990", "D9 / D1 = 3,5", "Moyenne > médiane", NULL}; HAS("inegal", "1200 1500 1800 2000 2200 2500 3000 3500 4200 8000", "", "", "", 0, 0); }
  { const char *want[] = {"! D9 / D1 ≈ 3,4", "fois plus élevé que le revenu maximal des 10 % les plus modestes", NULL}; HAS("inegal", "", "", "1100", "3700", 0, 0); }
  { const char *want[] = {"100 % en tout", NULL}; HAS("inegal", "", "8 13 17 23 29", "", "", 0, 0); }
  { const char *want[] = {"D9 ≥ D1", NULL}; HAS("inegal", "", "", "3700", "1100", 0, 0); }
  { const char *want[] = {"au moins 4 valeurs", NULL}; HAS("inegal", "1 2 3", "", "", "", 0, 0); }
  /* SES : marché du travail (ancien « Taux de chômage ») : activité, emploi, réponse de l'élève */
  { const char *want[] = {"! Taux de chômage ≈ 7,6 %", "Taux d'activité ≈ 73,9 % ; taux d'emploi ≈ 68,3 %", "73,9 % des 15-64 ans sont actifs", NULL}; HAS("chomage", "2.3", "28", "", "41", "", 0); }
  { const char *want[] = {"doit égaler la population active", NULL}; HAS("chomage", "2", "28", "31", "", "", 0); }
  { const char *want[] = {"doit contenir tous les actifs", NULL}; HAS("chomage", "2", "28", "", "20", "", 0); }
  VERD("(c'est le taux de chômage)", "chomage", "2.3", "28", "", "41", "7.6", 0);
  VERD("(c'est le taux d'emploi)", "chomage", "2.3", "28", "", "41", "68.3", 0);
  VERD("seuls actifs en emploi", "chomage", "2.3", "28", "", "41", "8.2", 0);
  VERD("toute la population", "chomage", "2.3", "28", "", "41", "5.6", 0);
  VERD("100 - taux de chômage", "chomage", "2.3", "28", "", "41", "92.4", 0);
  VERD("oubli du × 100", "chomage", "2.3", "28", "", "41", "0.076", 0);
  assert(solver_find("chomage")->nfields == 5);
  { const char *want[] = {"Ce n'est pas 25 / 5 = 5 %", "= Sur 5 ans : le TCAM", NULL}; HAS("evol", "200", "250", "", "5", 0, 0); }
  /* Première : solveurs généraux */
  { const char *want[] = {"On multiplie toujours par 0,9", "le premier rang recherché est n = 5", NULL}; HAS("suite", "1000 900 810", "", "", "", "600", "<"); }
  { const char *want[] = {"le premier rang recherché est n = 3", NULL}; HAS("suite", "2 4 6", "", "", "", "8", ">="); }
  { const char *want[] = {"le premier rang recherché est n = 4", NULL}; HAS("suite", "2 4 6", "", "", "", "8", ">"); }
  { const char *want[] = {"vérifie déjà la condition", NULL}; HAS("suite", "10 5 2.5", "", "", "", "20", "<"); }
  { const char *want[] = {"q < 0", NULL}; HAS("suite", "4 -2 1", "", "", "", "", ">"); }
  { const char *want[] = {"On ajoute toujours 3", "u(10) = 5 + 10 × 3 = 35", "= 11 × (5 + 35) / 2 = 220", "la suite augmente", NULL}; HAS("suite", "5 8 11 14", "", "", "10", "", ">"); }
  { const char *want[] = {"On multiplie toujours par 2", "u(5) = 3 × 2^4 = 48", "= 3 × (1 - 2^5) / (1 - 2) = 93", "le premier rang recherché est n = 7", NULL}; HAS("suite", "u1=3 6 12", "", "", "5", "100", ">"); }
  { const char *want[] = {"u(n+1) = 0,5 × u(n) + 3", "Point fixe L = b / (1 - a) = 6", "se rapproche de L = 6", NULL}; HAS("suite", "2 4 5 5.5", "", "", "", "", ">"); }
  { const char *want[] = {"Je ne reconnais pas", NULL}; HAS("suite", "1 2 4 7 11", "", "", "", "", ">"); }
  { const char *want[] = {"au moins 3 termes", NULL}; HAS("suite", "1 2", "", "", "", "", ">"); }
  { const char *want[] = {"! f'(x) = 3(x + 1)(x - 1)", "! Maximum local en x = -1 : f(-1) = 3", "! Minimum local en x = 1 : f(1) = -1", "f'(x) = 3x^2 - 3.\nDonc f'(x) = 3(x + 1)(x - 1).", NULL}; HAS("etude", "x^3-3x+1", "-3", "3", 0, 0, 0); }
  /* sans bornes : -∞ et +∞ quand f' garde son signe au-delà de [-10 ; 10] ; sin : pas de ±∞ */
  { const char *want[] = {"f croissante sur ]-∞ ; -1], décroissante sur [-1 ; 1], croissante sur [1 ; +∞[", NULL}; HAS("deriv", "x^3-3x+1", "", "", 0, 0, 0); }
  { const char *want[] = {"f décroissante sur [-10 ; -7,85]", NULL}; HAS("deriv", "sin(x)", "", "", 0, 0, 0); }
  assert(solver_find("etude") == solver_find("deriv"));
  { const char *want[] = {"f(2) = 5", "f'(2) = 4", "y = 4x - 3", NULL}; HAS("tangente", "x^2+1", "2", 0, 0, 0, 0); }
  { const char *want[] = {"= 3 × (-4) + 4 × 3 = 0", "orthogonaux", NULL}; HAS("scal", "3", "4", "-4", "3", 0, 0); }
  { const char *want[] = {"x² + y² - 4x + 2y - 4 = 0", NULL}; HAS("cercle", "2", "-1", "3", "", "", ""); }
  { const char *want[] = {"centre Ω(2 ; -1) et de rayon R = 3", NULL}; HAS("cercle", "", "", "", "-4", "2", "-4"); }
  { const char *want[] = {"a = √39 ≈ 6,245", NULL}; HAS("alkashi", "", "5", "7", "60", 0, 0); }
  { const char *want[] = {"soit y = 0(x - 2) - 1, c'est-à-dire y = -1.", NULL}; HAS("tangente", "-1", "2", "", 0, 0, 0); } /* bug : « + -1 » */
  { const char *want[] = {"! (AB) : y = -x + 3", NULL}; HAS("droite", "1", "2", "3", "1e-9", 0, 0); } /* bug : « -1x » */
  { const char *want[] = {"(1 - (-0,5)^6) / (1 - (-0,5)) ≈ 1,97", NULL}; HAS("suite", "3", "-0.5", "", "5", "", ""); } /* bug : « 1 - -0,5^6 » */
  { const char *want[] = {"⇔ 2x = 0\n⇔ x = 0 / 2", NULL}; HAS("equa", "2x+3", "3", 0, 0, 0, 0); } /* bug : « 2x = 0 » deux fois */
  { const char *want[] = {"Le champ b est vide", NULL}; HAS("trinome", "1", "", "2", 0, 0, 0); }
  /* Développer : l'étape développée terme par terme avant de réduire */
  { const char *want[] = {"A = (x + 1)^2 - 3(x - 2)\nA = x^2 + 2x + 1 - 3x + 6\nA = x^2 - x + 7\n", NULL}; HAS("dev", "(x+1)^2-3(x-2)", "", 0, 0, 0, 0); }
  { const char *want[] = {"A = x^2 - 2x + 1 - x^2 + 4\n", NULL}; HAS("dev", "(x-1)^2-(x+2)(x-2)", "", 0, 0, 0, 0); }
  /* Position de deux courbes : cas général (e^x, 1/x, degré 3 et plus) ; avant : refusé, ou « le tableau donne la suite » */
  { const char *want[] = {"! Cf au-dessus de Cg sur ]-∞ ; 0[ ∪ ]0 ; +∞[", "Intersections en x = 0\n", NULL}; HAS("relative", "e^x", "x+1", 0, 0, 0, 0); }
  { const char *want[] = {"! Cf au-dessus de Cg sur ]-1 ; 0[ ∪ ]1 ; +∞[", "! Cf en dessous de Cg sur ]-∞ ; -1[ ∪ ]0 ; 1[", NULL}; HAS("relative", "x^3", "x", 0, 0, 0, 0); }
  { const char *want[] = {"! Cf au-dessus de Cg sur ]-∞ ; -1[ ∪ ]0 ; 1[", NULL}; HAS("relative", "1/x", "x", 0, 0, 0, 0); }
  /* Équations : réponses = les solutions seules ; solutions exactes reconnues après la dichotomie */
  { const char *want[] = {"= Les réponses\n! x = -3 ou x = 1\n= Pour la copie", NULL}; HAS("equa", "x^2+2x", "3", 0, 0, 0, 0); }
  { const char *want[] = {"! x = -1 ; x = 0 ; x = 1\n", NULL}; HAS("equa", "x^3-x", "0", 0, 0, 0, 0); }
  { const char *want[] = {"! x = ln(3)/2", NULL}; HAS("equa", "e^(2x)", "3", 0, 0, 0, 0); }
  { const char *want[] = {"! x = e\n", NULL}; HAS("equa", "ln(x)", "1", 0, 0, 0, 0); }
  { const char *want[] = {"! x = -√2 ; x = 0 ; x = √2", NULL}; HAS("equa", "x^3-2x", "0", 0, 0, 0, 0); }
  { const char *want[] = {"! x ≈ 0,6823", "valeurs approchées", NULL}; HAS("equa", "x^3+x", "1", 0, 0, 0, 0); }
  { const char *want[] = {"! Â = 90° ; B̂ ≈ 36,87°", NULL}; HAS("alkashi", "5", "3", "4", "", 0, 0); }
  { const char *want[] = {"! Ces trois longueurs ne forment pas un triangle", NULL}; HAS("alkashi", "1", "1", "5", "", 0, 0); } /* bug : message caché en bas */
  { const char *want[] = {"! E(X) = 15 ; V(X) = 10,5 ; σ(X) ≈ 3,24", "σ(X) = √V(X) ≈ 3,24", NULL}; HAS("binom", "50", "0.3", "", 0, 0, 0); } /* k vide ; bug : σ ≈ 50 */
  { const char *want[] = {"‖AB‖ = √(2² + 2²) = 2√2 ; ‖AC‖ = √(4² + 5²) = √41", NULL}; HAS("scal", "1", "2", "3", "4", "5", "7"); }
  { const char *want[] = {"P(B) = P(A ∩ B) + P(Ā ∩ B) = 0,0293", "P_B(A) = P(A ∩ B) / P(B)", "ne sont pas indépendants", NULL}; HAS("probacond", "0.01", "0.95", "0.02", 0, 0, 0); }
  { const char *want[] = {"A et B sont indépendants", NULL}; HAS("probacond", "0.5", "0.3", "0.3", 0, 0, 0); }
  { const char *want[] = {"E(X) = 0", "équitable", "V(X) = E(X²) - E(X)² = 7 - 0² = 7", NULL}; HAS("va", "-2 0 5", "0.5 0.3 0.2", 0, 0, 0, 0); }
  { const char *want[] = {"La somme doit faire 1", NULL}; HAS("va", "1 2", "0.5 0.6", 0, 0, 0, 0); }
  { const char *want[] = {"Vecteur directeur : u(-b ; a) = (1 ; 2)", "y = 2x + 3", NULL}; HAS("droite", "", "", "", "", "2x-y+3=0", 0); }
  { const char *want[] = {"! y = 2x + 3", "2 × 1 + (-1) × 5 + 3 = 0, donc A appartient à la droite.", NULL}; HAS("droite", "1", "5", "", "", "y=2x+3", 0); }
  { const char *want[] = {"! Droite verticale x = 4", NULL}; HAS("droite", "", "", "", "", "x=4", 0); }
  { const char *want[] = {"pas l'équation d'une droite", NULL}; HAS("droite", "", "", "", "", "x^2+y=0", 0); }
  { const char *want[] = {"pas l'équation d'une droite", NULL}; HAS("droite", "", "", "", "", "xy=1", 0); }
  assert(solver_find("droite_cart") == solver_find("droite"));
  { const char *want[] = {"9 ; 10 ; 12 ; 14 ; 15", "= 60 / 5 = 12", "Médiane = 12", "Q1 = 10", "Q3 = 14", "étendue = 6", NULL}; HAS("stats", "12 15 9 10 14", "", 0, 0, 0, 0); }
  { const char *want[] = {"N = 4 est pair", "(2 + 3)/2", "Médiane = 2,5", NULL}; HAS("stats", "4;1;3;2", "", 0, 0, 0, 0); }
  { const char *want[] = {"Effectif total N = 10", "= 28 / 10 = 2,8", "Médiane = 3", NULL}; HAS("stats", "1 2 3 4", "1 3 3 3", 0, 0, 0, 0); }
  { const char *want[] = {"autant d'effectifs", NULL}; HAS("stats", "1 2 3", "1 2", 0, 0, 0, 0); }
  for (int i = 0; i < solver_count; i++) {
    const Solver *sv = &solvers[i];
    run(sv->id, sv->defaults[0], sv->defaults[1], sv->defaults[2], sv->defaults[3], sv->defaults[4], sv->defaults[5]);
    assert(strlen(buf) > 10 && strlen(buf) < sizeof buf - 1);
    run(sv->id, "", "", "", "", "", "");
  }
  /* Saisies pièges (CLAUDE.md), un champ à la fois, les autres à leur valeur d'exemple : ni plantage, ni débordement,
     ni « nan » / « inf » affiché brut. */
  static const char *const traps[] = {"", "0", "-1", "-0.5", "abc", "1e30", "-1e30", "10^30", "1/0", "((", "x", "999999999"};
  for (int i = 0; i < solver_count; i++) {
    const Solver *sv = &solvers[i];
    for (int k = 0; k < sv->nfields; k++)
      for (unsigned t = 0; t < sizeof traps / sizeof traps[0]; t++) {
        const char *d[6];
        for (int j = 0; j < 6; j++) d[j] = j < sv->nfields ? sv->defaults[j] : "";
        d[k] = traps[t];
        const char *r_ = run(sv->id, d[0], d[1], d[2], d[3], d[4], d[5]);
        if (strlen(r_) >= sizeof buf - 1) { printf("ECHEC piège %s champ %d [%s] : texte trop long\n", sv->id, k + 1, traps[t]); fails++; }
        for (const char *q = r_; *q; q++)
          if ((!strncmp(q, "nan", 3) || !strncmp(q, "inf", 3) || !strncmp(q, "NaN", 3)) && (q == r_ || !isalpha((unsigned char)q[-1])) && !isalpha((unsigned char)q[3])) {
            printf("ECHEC piège %s champ %d [%s] : %.40s\n", sv->id, k + 1, traps[t], q > r_ + 20 ? q - 20 : r_); fails++;
            break;
          }
      }
  }

  /* Contenu : ids valides, menus non vides, lignes à la bonne largeur */
  static Line lines[900];
  int fiches = 0;
  for (int i = 0; i < node_count; i++) {
    const Node *n = &nodes[i];
    int quiz = n->solver && !strcmp(n->solver, "quiz");
    if (n->solver && strcmp(n->solver, "search") && strcmp(n->solver, "settings") && strcmp(n->solver, "historique") && strncmp(n->solver, "g_", 2) && !quiz && !solver_find(n->solver)) { printf("ECHEC : calculateur inconnu !%s\n", n->solver); fails++; }
    if (!n->solver && !n->count && !node_body(n)) { printf("ECHEC : fiche vide \"%s\"\n", n->title); fails++; }
    if (quiz) { /* même découpage que l'écran de quiz (main.c) */
      int nq = 0, nopt = 0, good = 0;
      char qtitle[200] = "";
      const char *b = node_body(n);
      for (;;) {
        const char *e = b;
        while (*e && *e != '\n') e++;
        int len = (int)(e - b), w = 0;
        for (const char *p = b + 2; p < e; p++) w += (*p & 0xC0) != 0x80 && (unsigned char)*p != 0xCC && (unsigned char)*p != 0xCD;
        static char tmp[400];
        static Line ql[12];
        if (!*b || b[0] == '?') {
          if (nq && (nopt < 2 || nopt > 4 || good != 1)) { printf("ECHEC quiz \"%s\" : %d choix, %d bonne(s) : %s\n", n->title, nopt, good, qtitle); fails++; }
          if (!*b) break;
          nq++, nopt = 0, good = 0;
          snprintf(qtitle, sizeof qtitle, "%.*s", len, b);
          snprintf(tmp, sizeof tmp, "%.*s", len - 2, b + 2);
          if (wrap_text(tmp, 42, ql, 12) > 3) { printf("ECHEC quiz : question trop longue : %s\n", tmp); fails++; }
        } else if (b[0] == '+' || b[0] == '-') {
          nopt++, good += b[0] == '+';
          if (w > 38) { printf("ECHEC quiz : réponse trop longue : %.*s\n", len, b); fails++; }
        } else if (b[0] == '>') {
          snprintf(tmp, sizeof tmp, "%.*s", len - 2, b + 2);
          if (wrap_text(tmp, 42, ql, 12) > 2) { printf("ECHEC quiz : explication trop longue : %s\n", tmp); fails++; }
        }
        b = *e ? e + 1 : e;
      }
      assert(nq > 0);
    }
    if (node_body(n)) {
      fiches++;
      int k = wrap_text(node_body(n), 43, lines, 900);
      assert(k < 900);
      for (int j = 0; j < k; j++) {
        int cnt = 0;
        for (int b = 0; b < lines[j].len; b++) cnt += (lines[j].p[b] & 0xC0) != 0x80 && (unsigned char)lines[j].p[b] != 0xCC && (unsigned char)lines[j].p[b] != 0xCD;
        assert(cnt <= 43);
      }
    }
  }
  /* Vérifier ma réponse : second degré (2x² - 4x - 6 : racines -1 et 3, Δ = 64) */
  VERD("", "trinome", "2", "-4", "-6", "", 0, 0);
  VERD("! Juste.", "trinome", "2", "-4", "-6", "x = -1 ou x = 3", 0, 0);
  VERD("! Juste.", "trinome", "2", "-4", "-6", "S = {3 ; -1}", 0, 0);
  VERD("! Juste.", "trinome", "2", "-4", "-6", "x1=-1 x2=3", 0, 0);
  VERD("! Juste.", "trinome", "2", "-4", "-6", "-1 et 3", 0, 0);
  VERD("! Juste.", "trinome", "2", "-4", "-6", "Δ = 64", 0, 0);
  VERD("le dénominateur 2a", "trinome", "2", "-4", "-6", "x = -2 ou x = 6", 0, 0);
  VERD("le dénominateur 2a", "trinome", "3", "-6", "-9", "x = -3 ou x = 9", 0, 0); /* (6 ± 12)/2 au lieu de /6 */
  VERD("le signe de -b", "trinome", "2", "-4", "-6", "x = -3 ou x = 1", 0, 0);
  VERD("le signe dans Δ", "trinome", "2", "-4", "-6", "aucune solution", 0, 0);
  VERD("le signe dans Δ", "trinome", "2", "-4", "-6", "Δ = -32", 0, 0);
  VERD("le carré de b", "trinome", "2", "-4", "-6", "Δ = 32", 0, 0);
  VERD("le carré de b", "trinome", "2", "-4", "-6", "x ≈ 2,414 ou x ≈ -0,414", 0, 0);
  VERD("l'oubli de la racine carrée", "trinome", "2", "-4", "-6", "x = -15 ou x = 17", 0, 0);
  VERD("une seule des deux solutions", "trinome", "2", "-4", "-6", "x = 3", 0, 0);
  VERD("une de tes valeurs est juste", "trinome", "2", "-4", "-6", "x = 3 ou x = 5", 0, 0);
  VERD("Faux.\nPiste : remplace x", "trinome", "2", "-4", "-6", "x = 7", 0, 0);
  VERD("Faux.\nPiste : remplace x", "trinome", "2", "-4", "-6", "10^30", 0, 0);
  VERD("Je ne peux pas vérifier", "trinome", "2", "-4", "-6", "x > 2", 0, 0);
  VERD("Je ne peux pas vérifier", "trinome", "2", "-4", "-6", "bonjour", 0, 0);
  VERD("! Juste.", "trinome", "2", "-4", "-6", "3 -1", 0, 0); /* (touche virgule : une espace) */
  VERD("! Juste.", "trinome", "1", "-1", "-1", "(1 - √5)/2 (1+√5)/2", 0, 0);
  VERD("Je ne peux pas vérifier", "trinome", "2", "-4", "-6", "x1=-1=3", 0, 0);
  VERD("! Juste (valeur approchée)", "trinome", "1", "-1", "-1", "x ≈ 1,618 ou x ≈ -0,618", 0, 0);
  VERD("! Juste (valeur approchée)", "trinome", "1", "-1", "-1", "1,61 ; -0,61", 0, 0); /* (tronquées) */
  VERD("Faux", "trinome", "1", "-1", "-1", "1,6 ; -0,7", 0, 0);
  VERD("! Juste.", "trinome", "1", "-1", "-1", "(1+√5)/2 ; (1-√(5))/2", 0, 0);
  VERD("! Juste.", "trinome", "1", "0", "-2.25", "x = 1,5 ou x = -1,5", 0, 0);
  VERD("! Juste.", "trinome", "1", "0", "1", "S = {}", 0, 0);
  VERD("! Juste.", "trinome", "1", "-2", "1", "x = 1", 0, 0);
  VERD("calcule Δ", "trinome", "1", "0", "1", "x = 1", 0, 0);
  VERD("l'oubli du ±", "trinome", "1", "0", "-9", "x = 3", 0, 0);
  /* équation pas à pas */
  VERD("", "equa", "x^2+2x", "3", "", 0, 0, 0);
  VERD("! Juste.", "equa", "x^2+2x", "3", "x = 1 ou x = -3", 0, 0, 0);
  VERD("une seule des deux solutions", "equa", "x^2+2x", "3", "x = 1", 0, 0, 0);
  VERD("les deux membres doivent être égaux", "equa", "x^2+2x", "3", "x = 5", 0, 0, 0);
  VERD("l'oubli du ±", "equa", "x^2", "9", "3", 0, 0, 0);
  VERD("! Juste.", "equa", "x^2", "9", "-3 3", 0, 0, 0);
  VERD("! Juste.", "equa", "3x-2", "5", "x = 7/3", 0, 0, 0);
  VERD("! Juste (valeur approchée)", "equa", "3x-2", "5", "x ≈ 2,33", 0, 0, 0);
  VERD("le signe en changeant de membre", "equa", "3x-2", "5", "-7/3", 0, 0, 0);
  VERD("la division à l'envers", "equa", "3x-2", "5", "3/7", 0, 0, 0);
  VERD("une soustraction au lieu d'une division", "equa", "3x-2", "5", "4", 0, 0, 0);
  VERD("Faux", "equa", "3x-2", "5", "10^30", 0, 0, 0);
  VERD("Je ne peux pas vérifier", "equa", "3x-2", "5", "x>2", 0, 0, 0);
  VERD("! Juste.", "equa", "2x+1", "2x", "aucune solution", 0, 0, 0);
  VERD("Faux", "equa", "2x+1", "2x", "x = 0", 0, 0, 0);
  VERD("! Juste.", "equa", "2x+1", "2x+1", "S = R", 0, 0, 0);
  VERD("Faux", "equa", "2x+1", "2x+1", "aucune", 0, 0, 0);
  VERD("! Juste (valeur approchée)", "equa", "e^(-x)", "x", "x ≈ 0,567", 0, 0, 0);
  VERD("Faux", "equa", "e^(-x)", "x", "x ≈ 0,4", 0, 0, 0);
  VERD("il manque des solutions", "equa", "x^3-3x", "2", "x = 2", 0, 0, 0);
  VERD("! Juste.", "equa", "x^3-3x", "2", "-1 2", 0, 0, 0);
  VERD("Faux", "equa", "1/x", "0", "x = 0", 0, 0, 0);
  VERD("! Juste.", "trinome", "2", "-4", "-6", "D=64", 0, 0);
  VERD("! Juste.", "equa", "2x+1", "2x+1", "tout", 0, 0, 0);
  /* fractions : 3/4 + 5/6 = 19/12 */
  VERD("! Juste.", "frac", "3/4", "+", "5/6", "19/12", 0, 0);
  VERD("Simplifie encore", "frac", "3/4", "+", "5/6", "38/24", 0, 0);
  VERD("! Juste (valeur approchée)", "frac", "3/4", "+", "5/6", "1.583", 0, 0);
  VERD("numérateurs et dénominateurs additionnés", "frac", "3/4", "+", "5/6", "8/10", 0, 0);
  VERD("des numérateurs non multipliés", "frac", "3/4", "+", "5/6", "8/12", 0, 0);
  VERD("l'oubli de l'inverse", "frac", "3/4", "/", "5/6", "15/24", 0, 0);
  VERD("la mauvaise fraction inversée", "frac", "3/4", "/", "5/6", "10/9", 0, 0);
  VERD("! Juste.", "frac", "3/4", "/", "5/6", "9/10", 0, 0);
  VERD("une division au lieu d'une multiplication", "frac", "3/4", "*", "5/6", "9/10", 0, 0);
  VERD("! Juste.", "frac", "12/18", "", "", "2/3", 0, 0);
  VERD("Simplifie encore", "frac", "12/18", "", "", "4/6", 0, 0);
  VERD("Faux", "frac", "12/18", "", "", "3/4", 0, 0);
  VERD("Faux", "frac", "12/18", "", "", "10^30", 0, 0);
  VERD("Je ne peux pas vérifier", "frac", "12/18", "", "", "deux tiers", 0, 0);
  /* binaire, hexa, décimal */
  VERD("! Juste.", "conv", "42", "10", "", "101010", 0, 0);
  VERD("! Juste.", "conv", "42", "10", "", "0010 1010", 0, 0);
  VERD("! Juste.", "conv", "42", "10", "", "2A", 0, 0);
  VERD("les restes lus dans le mauvais sens", "conv", "42", "10", "", "010101", 0, 0);
  VERD("Faux", "conv", "42", "10", "", "101011", 0, 0);
  VERD("Je ne peux pas vérifier", "conv", "42", "10", "", "quarante", 0, 0);
  VERD("! Juste.", "conv", "-42", "10", "", "1101 0110", 0, 0);
  VERD("l'oubli du +1", "conv", "-42", "10", "", "11010101", 0, 0);
  VERD("bit de signe + valeur absolue", "conv", "-42", "10", "", "10101010", 0, 0);
  VERD("le signe oublié", "conv", "-42", "10", "", "00101010", 0, 0);
  VERD("exactement 8 bits", "conv", "-42", "10", "", "110101", 0, 0);
  VERD("! Juste.", "conv", "11010110", "2", "8", "-42", 0, 0);
  VERD("lu sans le complément à 2", "conv", "11010110", "2", "8", "214", 0, 0);
  VERD("! Juste.", "conv", "1011", "2", "", "11", 0, 0);
  VERD("les rangs comptés à l'envers", "conv", "1011", "2", "", "13", 0, 0);
  VERD("! Juste.", "conv", "FF", "16", "", "255", 0, 0);
  VERD("Faux", "conv", "FF", "16", "", "10^30", 0, 0);
  /* taux d'évolution : 200 -> 250 en 5 ans */
  VERD("! Juste.", "evol", "200", "250", "", "5", "25", 0);
  VERD("! Juste.", "evol", "200", "250", "", "5", "+25", 0);
  { const char *want[] = {"! Valeur d'arrivée : 50,4", "CM = 0,7 × 0,9 = 0,63", "-37 %", NULL}; HAS("evol", "80", "", "-30 -10", "", 0, 0); }
  { const char *want[] = {"! Valeur de départ : 50", "VD = VA / CM = 60 / 1,2 = 50", "ce n'est pas 60 - 20 % de 60 = 48", NULL}; HAS("evol", "", "60", "20", "", 0, 0); }
  { const char *want[] = {"! Taux global : +8 % (CM = 1,08)", "ce n'est pas +10 %", NULL}; HAS("evol", "", "", "20 -10", "", 0, 0); }
  { const char *want[] = {"CM = 1,03^10", "≈ 268,78", NULL}; HAS("evol", "200", "", "3", "10", 0, 0); }
  { const char *want[] = {"laisse vide la valeur à trouver", NULL}; HAS("evol", "200", "250", "20", "", 0, 0); }
  { const char *want[] = {"ne peut pas dépasser 100 %", NULL}; HAS("evol", "200", "", "-150", "", 0, 0); }
  { const char *want[] = {"Taux en %", NULL}; HAS("evol", "200", "", "abc", "", 0, 0); }
  VERD("le pourcentage appliqué à la valeur d'arrivée", "evol", "", "60", "20", "", "48", 0);
  VERD("taux additionnés au lieu de multipliés", "evol", "", "", "20 -10", "", "10", 0);
  VERD("! Juste.", "evol", "80", "", "-30 -10", "", "50.4", 0);
  VERD("! Juste.", "evol", "200", "250", "", "5", "0.25", 0);
  VERD("! Juste (valeur arrondie)", "evol", "200", "250", "", "5", "4.56", 0);
  VERD("! Juste.", "evol", "200", "250", "", "5", "cm=1.25", 0);
  VERD("taux additionnés au lieu de multipliés", "evol", "200", "250", "", "5", "5", 0);
  VERD("la mauvaise base", "evol", "200", "250", "", "5", "20", 0);
  VERD("l'indice au lieu du taux", "evol", "200", "250", "", "5", "125", 0);
  VERD("le CM au lieu du taux", "evol", "200", "250", "", "5", "1.25", 0);
  VERD("le sens de la variation", "evol", "200", "250", "", "5", "-25", 0);
  VERD("la variation absolue", "evol", "200", "250", "", "5", "50", 0);
  VERD("Faux.\nPiste", "evol", "200", "250", "", "5", "30", 0);
  VERD("", "evol", "200", "250", "", "5", "", 0);
  VERD("Je ne peux pas vérifier", "evol", "200", "250", "", "5", "25 30", 0);
  /* points ou % : 8 % -> 10 % */
  VERD("! Juste.", "points", "8", "10", "2 pts", 0, 0, 0);
  VERD("Écris l'unité", "points", "8", "10", "2", 0, 0, 0);
  VERD("! Juste.", "points", "8", "10", "25 pourcent", 0, 0, 0);
  VERD("des points confondus avec des %", "points", "8", "10", "2 pourcent", 0, 0, 0);
  VERD("un % confondu avec des points", "points", "8", "10", "25 pts", 0, 0, 0);
  VERD("Faux", "points", "8", "10", "3", 0, 0, 0);
  /* radians, mesure principale : 37π/6 -> π/6 */
  VERD("! Juste.", "trigconv", "37π/6", "1", "π/6", 0, 0, 0);
  VERD("! Juste (valeur approchée)", "trigconv", "37π/6", "1", "0.5236", 0, 0, 0);
  VERD("une mesure hors de ]-π ; π]", "trigconv", "37π/6", "1", "13π/6", 0, 0, 0);
  VERD("des degrés au lieu de radians", "trigconv", "37π/6", "1", "30", 0, 0, 0);
  VERD("C'est la conversion en degrés", "trigconv", "37π/6", "1", "1110", 0, 0, 0);
  VERD("la borne -π", "trigconv", "3π", "1", "-π", 0, 0, 0);
  VERD("! Juste.", "trigconv", "3π", "1", "π", 0, 0, 0);
  VERD("! Juste.", "trigconv", "750", "2", "π/6", 0, 0, 0);
  VERD("En radians, on l'écrit avec π", "trigconv", "750", "2", "30", 0, 0, 0);
  VERD("une mesure hors de ]-π ; π]", "trigconv", "750", "2", "390", 0, 0, 0);
  VERD("Faux", "trigconv", "37π/6", "1", "π/3", 0, 0, 0);
  VERD("Je ne vérifie pas encore", "trigconv", "0 π/4", "1", "π/3", 0, 0, 0);
  VERD("Je ne peux pas vérifier", "trigconv", "37π/6", "1", "pi sur 6", 0, 0, 0);
  /* équation trigo : cos x = 1/2 sur R, sur ]-π ; π] ; sin x = 1/2 sur [0 ; 2π[ */
  VERD("! Juste.", "trigeq", "1", "1", "1/2", "1", "x = π/3 + 2kπ ou x = -π/3 + 2kπ", 0);
  VERD("! Juste.", "trigeq", "1", "1", "1/2", "1", "-π/3+2kπ π/3+2kπ k entier", 0);
  VERD("! Juste.", "trigeq", "1", "1", "1/2", "1", "π/3+2kπ 5π/3+2kπ", 0);
  VERD("! Juste (valeur approchée)", "trigeq", "1", "1", "1/2", "1", "1.047+2kπ -1.047+2kπ", 0);
  VERD("l'oubli de + 2kπ", "trigeq", "1", "1", "1/2", "1", "π/3 -π/3", 0);
  VERD("l'oubli de la seconde famille", "trigeq", "1", "1", "1/2", "1", "π/3+2kπ", 0);
  VERD("la période", "trigeq", "1", "1", "1/2", "1", "π/3+kπ -π/3+kπ", 0);
  VERD("Faux", "trigeq", "1", "1", "1/2", "1", "π/6+2kπ -π/6+2kπ", 0);
  VERD("! Juste.", "trigeq", "1", "1", "1/2", "2", "-π/3 π/3", 0);
  VERD("une solution hors de l'intervalle", "trigeq", "1", "1", "1/2", "2", "π/3 5π/3", 0);
  VERD("il manque des solutions", "trigeq", "1", "1", "1/2", "2", "π/3", 0);
  VERD("des degrés au lieu de radians", "trigeq", "1", "1", "1/2", "2", "60 -60", 0);
  VERD("Je ne peux pas vérifier", "trigeq", "1", "1", "1/2", "2", "π/3+2kπ", 0);
  VERD("! Juste.", "trigeq", "2", "1", "1/2", "3", "π/6 5π/6", 0);
  VERD("l'oubli de la seconde famille", "trigeq", "2", "1", "1/2", "1", "π/6+2kπ", 0);
  VERD("! Juste.", "trigeq", "sin(2x)", "1", "1/2", "3", "π/12 5π/12 13π/12 17π/12", 0);
  VERD("il manque des solutions", "trigeq", "sin(2x)", "1", "1/2", "3", "π/12 5π/12", 0);
  VERD("! Juste.", "trigeq", "1", "1", "2", "1", "aucune", 0);
  VERD("Faux", "trigeq", "1", "1", "1/2", "1", "10^30", 0);
  /* inéquation : cos x < 1/2 sur ]-π ; π] : S = ]-π ; -π/3[ ∪ ]π/3 ; π] */
  VERD("! Juste.", "trigeq", "1", "2", "1/2", "2", "x<-π/3 ou x>π/3", 0);
  VERD("! Juste.", "trigeq", "1", "2", "1/2", "2", "-π<x<-π/3 π/3<x<=π", 0);
  VERD("une borne fermée au lieu d'ouverte", "trigeq", "1", "2", "1/2", "2", "x<-π/3 ou x>=π/3", 0);
  VERD("une borne de l'intervalle d'étude", "trigeq", "1", "2", "1/2", "2", "-π<=x<-π/3 ou x>π/3", 0);
  VERD("une borne ouverte au lieu de fermée", "trigeq", "1", "5", "1/2", "2", "-π/3<x<π/3", 0);
  VERD("! Juste.", "trigeq", "1", "5", "1/2", "2", "-π/3<=x<=π/3", 0);
  VERD("! Juste.", "trigeq", "1", "5", "1", "2", "x=0", 0);
  VERD("Faux", "trigeq", "1", "2", "1/2", "2", "-π/3<x<π/3", 0);
  VERD("Je ne peux pas vérifier", "trigeq", "1", "2", "1/2", "2", "x<<1", 0);
  VERD("Je ne vérifie pas encore", "trigeq", "1", "2", "1/2", "1", "x<1", 0);
  /* développer */
  VERD("! Juste.", "dev", "(x+1)^2-3(x-2)", "", "x^2-x+7", 0, 0, 0);
  VERD("! Juste.", "dev", "(x+1)^2-3(x-2)", "", "A = 7 - x + x^2", 0, 0, 0);
  VERD("Pas fini", "dev", "(x+1)^2-3(x-2)", "", "(x+1)^2-3x+6", 0, 0, 0);
  VERD("(a + b)² sans le double produit", "dev", "(x+1)^2-3(x-2)", "", "x^2+1-3x+6", 0, 0, 0);
  VERD("Faux.\nPiste", "dev", "(x+1)^2-3(x-2)", "", "x^2+2x+1-3x-6", 0, 0, 0);
  VERD("(a + b)² sans le double produit", "dev", "(x-3)^2", "", "x^2-9", 0, 0, 0);
  VERD("(a + b)² sans le double produit", "dev", "(x-3)^2", "", "x^2+9", 0, 0, 0);
  VERD("! Juste.", "dev", "f(3+h)", "x^2", "h^2+6h+9", 0, 0, 0);
  VERD("(a + b)² sans le double produit", "dev", "f(3+h)", "x^2", "9+h^2", 0, 0, 0);
  VERD("! Juste.", "dev", "g(3)", "g(x)=2x-5", "1", 0, 0, 0);
  VERD("Faux", "dev", "g(3)", "g(x)=2x-5", "10^30", 0, 0, 0);
  VERD("Je ne peux pas vérifier", "dev", "(x+1)^2", "", "x+", 0, 0, 0);
  /* dérivée */
  VERD("! Juste.", "deriv", "x^2*e^x", "", "", "2x*e^x+x^2*e^x", 0, 0);
  VERD("! Juste.", "deriv", "x^2*e^x", "", "", "f'(x)=(x^2+2x)e^x", 0, 0);
  VERD("(uv)' pris comme u'v'", "deriv", "x^2*e^x", "", "", "2x*e^x", 0, 0);
  VERD("l'oubli de u'", "deriv", "e^(2x)", "", "", "e^(2x)", 0, 0);
  VERD("! Juste.", "deriv", "e^(2x)", "", "", "2e^(2x)", 0, 0);
  VERD("(u/v)' pris comme u'/v'", "deriv", "(x+1)/(x-1)", "", "", "1", 0, 0);
  VERD("l'oubli du carré de v", "deriv", "(x+1)/(x-1)", "", "", "-2/(x-1)", 0, 0);
  VERD("le signe du numérateur", "deriv", "(x+1)/(x-1)", "", "", "2/(x-1)^2", 0, 0);
  VERD("l'oubli de u'", "deriv", "(2x+1)^3", "", "", "3(2x+1)^2", 0, 0);
  VERD("Faux.\nPiste", "deriv", "x^3", "", "", "3x", 0, 0);
  VERD("Je ne peux pas vérifier", "deriv", "x^3", "", "", "3x^2+", 0, 0);
  /* nombre dérivé : f(x) = 2x² - x + 3 en 1 : f'(1) = 3, taux 3 + 2h */
  VERD("! Juste.", "tauxvar", "2x^2-x+3", "1", "", "3", 0, 0);
  VERD("f(a) au lieu de f'(a)", "tauxvar", "2x^2-x+3", "1", "", "4", 0, 0);
  VERD("! Juste.", "tauxvar", "2x^2-x+3", "1", "", "3+2h", 0, 0);
  VERD("l'oubli de la division par h", "tauxvar", "2x^2-x+3", "1", "", "3h+2h^2", 0, 0);
  VERD("Faux", "tauxvar", "2x^2-x+3", "1", "", "2h+4", 0, 0);
  VERD("! Juste.", "tauxvar", "2x^2-x+3", "f(1)", "", "3", 0, 0);
  /* tangente : f(x) = x² + 1 en 2 : y = 4x - 3 */
  VERD("! Juste.", "tangente", "x^2+1", "2", "", "y=4x-3", 0, 0);
  VERD("! Juste.", "tangente", "x^2+1", "2", "", "4x-y-3=0", 0, 0);
  VERD("! Juste.", "tangente", "x^2+1", "2", "", "y=4(x-2)+5", 0, 0);
  VERD("le signe dans (x - a)", "tangente", "x^2+1", "2", "", "y=4x+13", 0, 0);
  VERD("l'oubli du (x - a)", "tangente", "x^2+1", "2", "", "y=4x+5", 0, 0);
  VERD("f(a) et f'(a) échangés", "tangente", "x^2+1", "2", "", "y=5x-6", 0, 0);
  VERD("la pente est juste", "tangente", "x^2+1", "2", "", "y=4x", 0, 0);
  VERD("Je ne peux pas vérifier", "tangente", "x^2+1", "2", "", "4x-3", 0, 0);
  /* droite : A(1 ; 2), B(3 ; 6) : y = 2x */
  VERD("! Juste.", "droite", "1", "2", "3", "6", "", "y=2x");
  VERD("! Juste.", "droite", "1", "2", "3", "6", "", "2x-y=0");
  VERD("! Juste.", "droite", "1", "2", "3", "6", "", "2");
  VERD("Δx/Δy au lieu de Δy/Δx", "droite", "1", "2", "3", "6", "", "0.5");
  VERD("le signe de la pente", "droite", "1", "2", "3", "6", "", "y=-2x+4");
  VERD("le signe de p", "droite", "1", "2", "3", "6", "", "y=2x+4");
  VERD("la pente est juste", "droite", "1", "2", "3", "6", "", "y=2x+1");
  VERD("! Juste.", "droite", "1", "2", "1", "5", "", "x=1");
  VERD("Faux", "droite", "1", "2", "3", "6", "", "10^30");
  /* loi binomiale B(10 ; 1/6), k = 2 */
  VERD("! Juste", "binom", "10", "1/6", "2", "0.29071", 0, 0);
  VERD("! Juste (valeur arrondie).\nC'est P(X = 2)", "binom", "10", "1/6", "2", "0.29", 0, 0);
  VERD("C'est P(X ≤ 2)", "binom", "10", "1/6", "2", "0.7752", 0, 0);
  VERD("l'oubli du coefficient binomial", "binom", "10", "1/6", "2", "0.00646", 0, 0);
  VERD("les exposants échangés", "binom", "10", "1/6", "2", "0.0000186", 0, 0);
  VERD("une probabilité hors de [0 ; 1]", "binom", "10", "1/6", "2", "1.5", 0, 0);
  VERD("Faux.\nPiste", "binom", "10", "1/6", "2", "0.6", 0, 0);
  VERD("C'est E(X)", "binom", "10", "1/6", "", "1.67", 0, 0);
  /* arbre : P(A) = 0,01 ; P_A(B) = 0,95 ; P_Ā(B) = 0,02 */
  VERD("C'est P(B)", "probacond", "0.01", "0.95", "0.02", "", "0.0293", 0);
  VERD("C'est P_B(A)", "probacond", "0.01", "0.95", "0.02", "", "0.324", 0);
  VERD("les probabilités totales sans les poids", "probacond", "0.01", "0.95", "0.03", "", "0.98", 0);
  VERD("P_A(B) au lieu de P_B(A)", "probacond", "0.01", "0.95", "0.02", "", "0.95", 0);
  VERD("le quotient est à l'envers", "probacond", "0.01", "0.95", "0.02", "", "3.084", 0);
  VERD("Je ne peux pas vérifier", "probacond", "0.01", "0.95", "0.02", "", "p", 0);
  /* suites : u(n+1) = 0,9 u(n) + 50, u(0) = 1000 */
  VERD("! Juste (valeur arrondie)", "suite", "1000", "0.9", "50", "10", "", "674.34");
  VERD("un rang décalé de 1", "suite", "1000", "0.9", "50", "10", "", "693.71");
  VERD("! Juste.", "suite", "1000", "0.9", "50", "", "<600", "16");
  VERD("un rang décalé de 1", "suite", "1000", "0.9", "50", "", "<600", "15");
  VERD("un rang décalé de 1", "suite", "1000", "0.9", "50", "", "<600", "17");
  VERD("Faux", "suite", "1000", "0.9", "50", "", "<600", "3");
  VERD("", "suite", "1000", "0.9", "50", "", "600", "<");
  VERD("! Juste.", "suite", "1000", "0.9", "50", "2020", "<600", "2036");
  VERD("! Juste.", "suite", "3", "2", "", "5", "", "96");
  VERD("une suite géométrique prise pour arithmétique", "suite", "3", "2", "", "5", "", "13");
  VERD("une suite arithmétique prise pour géométrique", "suite", "3", "1", "2", "5", "", "96");
  VERD("Je ne vérifie pas encore", "suite", "5 8 11", "", "", "4", "", "17");
  VERD("Faux", "suite", "3", "2", "", "5", "", "10^30");
  { const char *want[] = {"Premier rang : n = 16", NULL}; HAS("suite", "1000", "0.9", "50", "", "<600", ""); }
  /* nombre dérivé par la définition : 1/x (même dénominateur) et √x (quantité conjuguée) */
  { const char *want[] = {"! f'(2) = -1/4", "= -h / [2(2 + h)]", "Taux de variation : -1 / [2(2 + h)]", "= [1 × 2 - 1(2 + h)] / [2(2 + h)] = -h / [2(2 + h)]", "= Pour la copie", NULL}; HAS("tauxvar", "1/x", "2", "", 0, 0, 0); }
  { const char *want[] = {"! f'(-1) = -3", "[3 × (-1) - 3 × (-1 + h)] / [(-1)(-1 + h)]", NULL}; HAS("tauxvar", "3/x", "-1", "", 0, 0, 0); }
  { const char *want[] = {"n'est pas définie en 0", NULL}; HAS("tauxvar", "1/x", "0", "", 0, 0, 0); }
  { const char *want[] = {"! f'(4) = 1/4", "quantité conjuguée √(4 + h) + 2", "= 1 / (√(4 + h) + 2)", "le taux tend vers 1/(2 × 2)", NULL}; HAS("tauxvar", "√(x)", "4", "", 0, 0, 0); }
  { const char *want[] = {"! f'(3) = 1/√3 ≈ 0,5774", "f(3) = 2√3.", "= 2h / [h(√(3 + h) + √3)]", NULL}; HAS("tauxvar", "2√(x)", "3", "", 0, 0, 0); }
  { const char *want[] = {"! f n'est pas dérivable en 0", "tangente verticale", NULL}; HAS("tauxvar", "√(x)", "0", "", 0, 0, 0); }
  { const char *want[] = {"n'est définie que pour x ≥ 0", NULL}; HAS("tauxvar", "√(x)", "-1", "", 0, 0, 0); }
  { const char *want[] = {"Ici f doit être un polynôme, k/x ou k√x", NULL}; HAS("tauxvar", "e^x", "1", "", 0, 0, 0); }
  VERD("! Juste.", "tauxvar", "1/x", "2", "", "-1/4", 0, 0);
  VERD("! Juste.", "tauxvar", "1/x", "2", "", "-1/(2(2+h))", 0, 0);
  VERD("! Juste.", "tauxvar", "√(x)", "4", "", "1/(√(4+h)+2)", 0, 0);
  VERD("f(a) au lieu de f'(a)", "tauxvar", "√(x)", "4", "", "2", 0, 0);
  VERD("Pas fini : c'est égal, mais h n'est pas encore simplifié", "tauxvar", "2x^2-x+3", "1", "", "(3h+2h^2)/h", 0, 0);
  { const char *r_ = run("trinome", "2", "-4", "-6", "x = 3", 0, 0); if (!strstr(r_, "= Ta réponse\n") || strstr(r_, "= Les réponses\n") < strstr(r_, "= Ta réponse\n") || !strstr(r_, "= Pour la copie")) { printf("ECHEC verdict : ordre des rubriques\n%s\n", r_); fails++; } }
  {
    const char *want[] = {"Premier rang : n = 1, avec u(1) = 1×10^28", NULL};
    HAS("suite", "1e14", "1e14", "0", "", "1e14", ">");
  }
  printf("%s : %d fiches, %d calculateurs, %d rubriques\n", fails ? "ECHECS" : "Tests OK", fiches, solver_count, node_count);
  return fails != 0;
}
