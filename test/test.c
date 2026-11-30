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

  assert(solver_find("trigo1")->nfields == 2);
  assert(solver_find("trinome")->nfields == 3);
  assert(solver_find("secdeg") == NULL);
  assert(solver_find("ineq") == NULL);
  assert(solver_find("relative")->nfields == 2);
  assert(solver_find("algo_suite")->nfields == 6);
  assert(solver_find("python_for")->nfields == 4);
  assert(solver_find("recur_n") == NULL);

  { const char *want[] = {"= Les réponses\n! cos(a) = 1/2 ; sin(a) = √3/2 ; tan(a) = √3", "a = π/3 rad = 60°", "sin(a) ≈ 0.866", "x = π/3 + 2kπ ou x = -π/3 + 2kπ, k entier", NULL}; HAS("trigo1", "1.0471975512", "1", 0, 0, 0, 0); }
  { const char *want[] = {"! cos(a) = 1/2 ; sin(a) = √3/2", NULL}; HAS("trigo1", "π/3", "1", 0, 0, 0, 0); }
  { const char *want[] = {"! cos(a) = -√2/2 ; sin(a) = √2/2 ; tan(a) = -1", NULL}; HAS("trigo1", "3π/4", "1", 0, 0, 0, 0); }
  { const char *want[] = {"x = π + 2kπ, k entier (a et -a sont le même point)", NULL}; HAS("trigo1", "π", "1", 0, 0, 0, 0); }
  { const char *want[] = {"tan(a) est non définie", "tan(a) n'est pas définie", NULL}; HAS("trigo1", "1.57079632679", "3", 0, 0, 0, 0); }
  { const char *want[] = {"x = π/6 + 2kπ ou x = 5π/6 + 2kπ, k entier", NULL}; HAS("trigo1", "0.5235987756", "2", 0, 0, 0, 0); }
  { const char *want[] = {"Choisis 1 pour cos, 2 pour sin ou 3 pour tan", NULL}; HAS("trigo1", "1", "4", 0, 0, 0, 0); }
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
  { const char *want[] = {"α = arccos(2/5) ≈ 1.159", NULL}; HAS("trigeq", "1", "1", "0.4", "1", 0, 0); }
  /* expressions : sin(2x), carrés, A·f + B, décalages */
  { const char *want[] = {"S = {π/12 ; 5π/12 ; 13π/12 ; 17π/12}", "2x = π/6 + 2kπ ⇔ x = π/12 + kπ", "@@G", NULL}; HAS("trigeq", "sin(2x)", "1", "1/2", "3", 0, 0); }
  { const char *want[] = {"x = π/6 + kπ ou x = -π/6 + kπ, k entier", "sin(x) = 1/2 ou sin(x) = -1/2", NULL}; HAS("trigeq", "sin(x)^2", "1", "1/4", "1", 0, 0); }
  { const char *want[] = {"x = π/4 + kπ/2, k entier", NULL}; HAS("trigeq", "cos(x)^2", "1", "1/2", "1", 0, 0); }
  { const char *want[] = {"x = π/4 + kπ/2, k entier", NULL}; HAS("trigeq", "sin^2(x)", "1", "1/2", "1", 0, 0); }
  { const char *want[] = {"S = {-2π/3 ; 2π/3}", "cos(x) = (0 - 1) / 2 = -1/2", NULL}; HAS("trigeq", "2cos(x)+1", "1", "0", "2", 0, 0); }
  { const char *want[] = {"S = [π/12 ; 5π/12] ∪ [13π/12 ; 17π/12]", NULL}; HAS("trigeq", "sin(2x)", "5", "1/2", "3", 0, 0); }
  { const char *want[] = {"x = π/4 + 2kπ, k entier", NULL}; HAS("trigeq", "cos(x-π/4)", "1", "1", "1", 0, 0); }
  { const char *want[] = {"S = ]-π ; -5π/6[ ∪ ]-π/6 ; π]", "le sens de l'inégalité change", NULL}; HAS("trigeq", "-2sin(x)", "2", "1", "2", 0, 0); }
  { const char *want[] = {"S = {0 ; π}", "en pointillés y = 1.", NULL}; HAS("trigeq", "cos(x)^2", "1", "1", "2", 0, 0); }
  { const char *want[] = {"= Pour la copie\n", "= Le graphique\n@@G\nLa parabole.", NULL}; HAS("trinome", "1", "-5", "6", 0, 0, 0); }
  { const char *want[] = {"= Le graphique\n@@G\n", NULL}; HAS("cossin", "1/2", "-√(3)/2", "", 0, 0, 0); }
  { const char *want[] = {"Les 4 points du cercle", NULL}; HAS("anglen", "nπ/2", 0, 0, 0, 0, 0); }
  /* annales de l'épreuve anticipée 2026 : une seule saisie donne la réponse */
  { const char *want[] = {"! f'(x) = (-2x + 6)e^(-0.5x)", "f(3) = 8e^(-1.5) + 5", NULL}; HAS("etude", "(4x-4)*e^(-0.5x)+5", "", "", 0, 0, 0); }
  { const char *want[] = {"! f'(x) = (2x + 3)(2x - 3)/x^2", "x = 3/2", NULL}; HAS("etude", "(4x^2+7x+9)/x", "0", "10", 0, 0, 0); }
  { const char *want[] = {"! f'(x) = (-4x + 3)/e^x", NULL}; HAS("etude", "(4x+1)/e^x", "0", "5", 0, 0, 0); }
  { const char *want[] = {"Factorisée : f'(x) = (3x + 2)e^x", NULL}; HAS("deriv", "(3x-1)*e^x", "", "", 0, 0, 0); }
  { const char *want[] = {"En x = 3 : f(3) = 22, tangente y = 3x + 13", NULL}; HAS("tangente", "(4x^2+7x+9)/x", "", "3", 0, 0, 0); }
  { const char *want[] = {"P_Ā(B) = 0.125 = 1/8 (déduite de P(B) = 0.2)", "P_B(A) = 3/4", NULL}; HAS("probacond", "0.6", "0.25", "", "0.2", 0, 0); }
  { const char *want[] = {"P_B(A) = 7/13", NULL}; HAS("probacond", "0.7", "0.2", "0.4", "", 0, 0); }
  { const char *want[] = {"AB·AC = 20 ; AB = 4 ; AC = 5√2 ; angle = π/4 rad", NULL}; HAS("scal", "-1", "5", "3", "5", "4", "0"); }
  { const char *want[] = {"! u(26) = 56", NULL}; HAS("suite_auto", "u2=50 u6=51", "0", "26", "", "", 0); }
  { const char *want[] = {"! Seuil : premier rang n = 20", NULL}; HAS("suite_auto", "1 1.4 1.8", "0", "", "9", ">=", 0); }
  { const char *want[] = {"= 4094", NULL}; HAS("suite", "2", "2", "0", "0", "0", "10"); }
  { const char *want[] = {"= 37/4", "rayon √37/2", NULL}; HAS("cercle", "3", "1", "√(37)/2", "", "", ""); }
  { const char *want[] = {"Un carré n'est jamais négatif", NULL}; HAS("trigeq", "sin(x)^2", "1", "-1", "1", 0, 0); }
  { const char *want[] = {"un seul sin, cos ou tan", NULL}; HAS("trigeq", "sin(x)+cos(x)", "1", "0", "1", 0, 0); }
  { const char *want[] = {"! sin(a) = 4/5 ; tan(a) = -4/3", NULL}; HAS("trigpyth", "1", "-3/5", "2", 0, 0, 0); }
  { const char *want[] = {"! cos(a) = -2√6/5", NULL}; HAS("trigpyth", "2", "1/5", "2", 0, 0, 0); }
  { const char *want[] = {"! cos(a) = √2/2 ; tan(a) = -1", NULL}; HAS("trigpyth", "2", "-√(2)/2", "3", 0, 0, 0); }
  { const char *want[] = {"Impossible", NULL}; HAS("trigpyth", "1", "-3/5", "1", 0, 0, 0); }
  { const char *want[] = {"37π/6 = π/6 + 3 × 2π", "Mesure principale : π/6", NULL}; HAS("trigconv", "37π/6", "1", 0, 0, 0, 0); }
  { const char *want[] = {"150° = 150 × π/180 = 5π/6 rad", "mesure principale 5π/6", NULL}; HAS("trigconv", "150", "2", 0, 0, 0, 0); }
  { const char *want[] = {"-15π/4 = π/4 + 2 × 2π", "-15π/4 = π/4 - 2 × 2π", NULL}; const char *r_ = run("trigconv", "-15π/4", "1", 0, 0, 0, 0); if (!strstr(r_, "π/4 - 2 × 2π")) { printf("ECHEC trigconv -15π/4\n%s\n", r_); fails++; } (void)want; }
  { const char *want[] = {"T = 2π / |b| = 2π / 2 = π", "! maximum 4 ; minimum -2", "! f'(x) = -6sin(2x)", "paire", NULL}; HAS("trigfn", "1", "3", "2", "0", "1", 0); }
  { const char *want[] = {"impaire", "! f'(x) = cos(x)", NULL}; HAS("trigfn", "2", "1", "1", "0", "0", 0); }
  { const char *want[] = {"x π/2 ; x 3π/2", NULL}; HAS("trigfn", "1", "1", "1", "0", "0", 0); }
  { const char *want[] = {"cos(π - a) = -cos a = -1/2 ; sin(π - a) = sin a = √3/2", NULL}; HAS("trigo1", "π/3", "1", 0, 0, 0, 0); }

  { const char *want[] = {"x = 1 ou x = 2", "f(x) = (x - 1)(x - 2)", "= Tableau de signes", "Sommet S(1.5 ; -0.25)", "= x² - 3x + 2", NULL}; HAS("trinome", "1", "-3", "2", 0, 0, 0); }
  { const char *want[] = {"Df = R", "f'(x) = 2ax + b", "minimum", "Variations", "décroît sur", NULL}; HAS("trinome", "1", "-4", "3", 0, 0, 0); }
  { const char *want[] = {"f'(x) = 3", "strictement croissante", "x = -c/b", NULL}; HAS("trinome", "0", "3", "6", 0, 0, 0); }
  { const char *want[] = {"f est constante égale à 7", "S = ensemble vide", NULL}; HAS("trinome", "0", "0", "7", 0, 0, 0); }
  { const char *want[] = {"while u < seuil", "Premier rang :", "n = 2", NULL}; HAS("algo_suite", "2", "2", "0", "8", ">=", 0); }
  { const char *want[] = {"def suite(n):", "for i in range(1, n + 1):", "u = 3*u - 5", "u(3) = 3 × 43 - 5 = 124", NULL}; HAS("python_for", "7", "3", "-5", "3", 0, 0); }
  { const char *want[] = {"u(0) = 7", "u(0) = 7", "la boucle ne fait aucun tour", NULL}; HAS("python_for", "7", "3", "-5", "0", 0, 0); }
  { const char *want[] = {"rang n doit être un entier entre 0 et 500", NULL}; HAS("python_for", "7", "3", "-5", "-1", 0, 0); }
  { const char *want[] = {"abs(u - seuil) > 1e-9 * max(1, abs(seuil))", "if abs(u - seuil) <= 1e-9 * max(1, abs(seuil))", NULL}; HAS("algo_suite", "2", "2", "0", "8", "=", 0); }
  /* Version 10 : chaque calculateur commence par sa carte « Les réponses » */
  { const char *want[] = {"! Premier rang : n = 6, avec u(6) = 5.9375", NULL}; HAS("algo_suite", "2", "0.5", "3", "5.9", ">", 0); }
  { const char *want[] = {"Aucun rang ne convient", "se rapprochent de L = b/(1-a) = 6", NULL}; HAS("algo_suite", "2", "0.5", "3", "10", ">", 0); }
  { const char *want[] = {"= Les réponses\n! u(4) = 56.4685125\nStrictement croissante", "u(n) = L + (u(0)-L)×a^n = 120 - 78×0.95^n", NULL}; HAS("suite", "42", "0.95", "0", "0", "6", "4"); }
  { const char *want[] = {"= Les réponses\n! (AB) : y = 2x", "Vérification avec B", NULL}; HAS("droite", "1", "2", "3", "6", 0, 0); }
  { const char *want[] = {"= Les réponses\n! PGCD(252 ; 198) = 18 ; PPCM = 2772", NULL}; HAS("pgcd", "252", "198", 0, 0, 0, 0); }
  { const char *want[] = {"= Les réponses\n! Prix d'équilibre P* = 30", "Vérification : Qd = 40 et Qo = 10 + 1 × 30 = 40", NULL}; HAS("equil", "100", "2", "10", "1", 0, 0); }
  { const char *want[] = {"= Les réponses\n! e = -1.5 : demande élastique", "la quantité demandée baisse d'environ 1.5 %", NULL}; HAS("elast", "10", "-15", 0, 0, 0, 0); }
  { const char *want[] = {"! c = 5\n", "exactement 5", NULL}; HAS("pythag", "3", "4", 0, 0, 0, 0); }
  { const char *want[] = {"c doit être le plus grand côté", NULL}; HAS("pythag", "5", "4", "3", 0, 0, 0); }
  { const char *want[] = {"= Les réponses\n! x = 4", "En x = 4 : gauche = 9 et droite = 9", NULL}; HAS("equa", "2x+1", "9", 0, 0, 0, 0); }
  { const char *want[] = {"Les cotisations salariales sont prises sur le brut", NULL}; HAS("salaire", "1000", "1200", "0", 0, 0, 0); }
  { const char *want[] = {"! Cf est toujours au-dessus de Cg", NULL}; HAS("relative", "x^2+1", "0", 0, 0, 0, 0); }
  { const char *want[] = {"! Centre Ω(1 ; -2) ; rayon R = 3", NULL}; HAS("cercle", "", "", "", "-2", "4", "-4"); }


  { const char *want[] = {"x = ±√2", NULL}; HAS("trinome", "1", "0", "-2", 0, 0, 0); }
  { const char *want[] = {"x = (1 ± √5)/2", NULL}; HAS("trinome", "1", "-1", "-1", 0, 0, 0); }
  { const char *want[] = {"z = -1 ± 2i", "z = -1 ± 2i", NULL}; HAS("trinome", "1", "2", "5", 0, 0, 0); }
  { const char *want[] = {"racine double", "x0 = -b/(2a) = -0.5", "= Tableau de signes", "f(x) = 4(x + 0.5)²\n", NULL}; HAS("trinome", "4", "4", "1", 0, 0, 0); }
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
  { const char *want[] = {"x ≈ 0.5671432", "1 solution", NULL}; HAS("equa", "e^(-x)", "x", 0, 0, 0, 0); }
  { const char *want[] = {"x ≈ -1\n", "x ≈ 2\n", NULL}; HAS("equa", "x^3-3x", "2", 0, 0, 0, 0); }
  { const char *want[] = {"x1 = (-b - √Δ)/(2a)", "x2 = (-b + √Δ)/(2a)", "= Forme canonique", "S = [2 ; 3]" , NULL}; HAS("trinome", "1", "-5", "6", "2", "2", 0); }
  { const char *want[] = {"f(x) < 0 : S = ]2 ; 3[", "x       -∞ | x1 | x2 | +∞", "f(x)    + | 0 | - | 0 | +", "Lecture : le signe est positif", NULL}; HAS("trinome", "1", "-5", "6", "2", "1", 0); }
  { const char *want[] = {"S = ]-∞ ; 2[ U ]3 ; +∞[", NULL}; HAS("trinome", "1", "-5", "6", "2", "3", 0); }
  { const char *want[] = {"S = ]-∞ ; 2] U [3 ; +∞[", NULL}; HAS("trinome", "-1", "5", "-6", "2", "2", 0); }
  { const char *want[] = {"S = {1}", "racine double", NULL}; HAS("trinome", "1", "-2", "1", "2", "2", 0); }
  { const char *want[] = {"S = ensemble vide", "aucune racine réelle", NULL}; HAS("trinome", "1", "0", "1", "2", "2", 0); }
  { const char *want[] = {"f(x) est négatif à l'extérieur des racines et positif entre elles", "f(x) > 0 : S = ]2 ; 3[", NULL}; HAS("trinome", "-1", "5", "-6", 0, 0, 0); }
  { const char *want[] = {"S = ]-∞ ; 7/3]", NULL}; HAS("trinome", "0", "3", "-7", "2", "2", 0); }
  { const char *want[] = {"A = x^2 - x + 7", NULL}; HAS("dev", "(x+1)^2-3(x-2)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"Seulement les polynômes", NULL}; HAS("dev", "ln(x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"2x + y = 5", "x - y = 1", "/(-3) = 2", "/(-3) = 1", "! x = 2 ; y = 1", "(on attendait 5)", NULL}; HAS("sys2", "2", "1", "5", "1", "-1", "1"); }
  { const char *want[] = {"infinité", NULL}; HAS("sys2", "1", "1", "2", "2", "2", "4"); }
  { const char *want[] = {"y = 2x\n", "2x - y = 0", "Milieu I(2 ; 4)", NULL}; HAS("droite", "1", "2", "3", "6", 0, 0); }
  { const char *want[] = {"! P(X = 2) ≈ 0.2907 ; P(X ≤ 2) ≈ 0.7752", "C(10 ; 2) = 45", "45 × (1/6)^2 × (5/6)^8", "E(X) = np = 5/3", NULL}; HAS("binom", "10", "1/6", "2", 0, 0, 0); }
  { const char *want[] = {"PGCD(252 ; 198) = 18", "PPCM = |a×b|/PGCD = 2772", "252 = 2^2 × 3^2 × 7", "198 = 2 × 3^2 × 11", NULL}; HAS("pgcd", "252", "198", 0, 0, 0, 0); }
  { const char *want[] = {"orthogonaux.", "‖u‖ = 3", NULL}; HAS("vect", "1", "2", "2", "2", "-1", "0"); }
  { const char *want[] = {"Binaire : -10 1010", "1101 0110", NULL}; HAS("bases", "-42", 0, 0, 0, 0, 0); }
  { const char *want[] = {"Décimal : 11", NULL}; HAS("todec", "1011", "2", 0, 0, 0, 0); }
  { const char *want[] = {"Décimal : 255", NULL}; HAS("todec", "FF", "16", 0, 0, 0, 0); }
  { const char *want[] = {"0010 1010\n2) Inverser", "1101 0101\n3) Ajouter 1 :\n1101 0110", "Hexa : D6", "2^8 - 42 = 214", NULL}; HAS("comp2", "-42", "", "8", 0, 0, 0); }
  { const char *want[] = {"Décimal : -42", "négatif", NULL}; HAS("comp2", "", "11010110", "8", 0, 0, 0); }
  { const char *want[] = {"Décimal : 5", NULL}; HAS("comp2", "", "0101", "8", 0, 0, 0); }
  { const char *want[] = {"dépassement", NULL}; HAS("comp2", "200", "", "8", 0, 0, 0); }
  { const char *want[] = {"= 25 %", "CM = VA/VD = 1.25", "≈ 4.56 % par période", "! +25 % (CM = 1.25)", NULL}; HAS("evol", "200", "250", "5", 0, 0, 0); }
  { const char *want[] = {"Même dénominateur 12", "= 19/12", "Forme mixte : 1 + 7/12", NULL}; HAS("frac", "3/4", "+", "5/6", 0, 0, 0); }
  { const char *want[] = {"h(x) = x^2 - 2x", "x = 0", "x = 2", "f(x)-g(x) = 0", "au-dessus de Cg", "en dessous de Cg", NULL}; HAS("relative", "x^2", "2x", 0, 0, 0, 0); }
  { const char *want[] = {"h(x) = -x + 1", "x = 1", "Tableau de signes de h(x)", "en dessous de Cg", NULL}; HAS("relative", "1", "x", 0, 0, 0, 0); }
  { const char *want[] = {"aucune intersection réelle", "signe de a", "au-dessus de Cg", NULL}; HAS("relative", "x^2+1", "0", 0, 0, 0, 0); }
  { const char *want[] = {"une racine double", "se touchent", "sans se traverser", NULL}; HAS("relative", "x^2", "0", 0, 0, 0, 0); }
  { const char *want[] = {"h(x) = -5x^2 + 4x + 1", "x1 = -0.2", "x2 = 1", "Cf est au-dessus de Cg", NULL}; HAS("relative", "3x^3-5x^2+2", "3x^3-4x+1", 0, 0, 0, 0); }
  { const char *want[] = {"while u <= seuil and n < n_max:", "= Tableur", "Conclusion : le premier rang recherché est n = 14", NULL}; HAS("algo_suite", "20000", "1.03", "0", "30000", 0, 0); }
  { const char *want[] = {"0.75 = 3/4", NULL}; HAS("frac", "0.75", "", "", 0, 0, 0); }
  { const char *want[] = {"inverse 2/3", "-8/9 ≈", NULL}; HAS("frac", "-4/3", "/", "3/2", 0, 0, 0); }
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
  { const char *want[] = {"Δ = 9", "x = 1 ou x = 4", "f(x) = (x - 1)(x - 4)", "Sommet S(2.5", "minimum de f", NULL};
    HAS("trinome", "1", "-5", "4", 0, 0, 0); }
  /* Sujet 2025 : an = 2n-4, suite arithmétique de raison 2. */

  /* Suites arithmétiques : raison négative/nulle, limite et seuil inclusif. */

  /* Seuil arithmétique à partir d'un terme initial de rang p non nul. */
  /* Formule d'une suite géométrique connue au rang p, puis calcul en arrière. */

  /* Annale E3C 2020 : retrouver u2 à partir de u10 et de la raison. */

  /* Suites géométriques : q=1 (somme sans division par zéro), q=0 et q négatif. */
  { const char *want[] = {"while u < seuil", "Premier rang :", "n = 2", NULL}; HAS("algo_suite", "2", "2", "0", "8", ">=", 0); }
  { const char *want[] = {"def suite(n):", "for i in range(1, n + 1):", "u = 3*u - 5", "u(3) = 3 × 43 - 5 = 124", NULL}; HAS("python_for", "7", "3", "-5", "3", 0, 0); }
  { const char *want[] = {"u(0) = 7", "u(0) = 7", "la boucle ne fait aucun tour", NULL}; HAS("python_for", "7", "3", "-5", "0", 0, 0); }
  { const char *want[] = {"rang n doit être un entier entre 0 et 500", NULL}; HAS("python_for", "7", "3", "-5", "-1", 0, 0); }
  { const char *want[] = {"abs(u - seuil) > 1e-9 * max(1, abs(seuil))", "if abs(u - seuil) <= 1e-9 * max(1, abs(seuil))", NULL}; HAS("algo_suite", "2", "2", "0", "8", "=", 0); }


  /* Annale officielle 2026 : dépréciation de 10 %, seuil strict inférieur. */

  /* Seuil géométrique à partir du rang p=2. */
  /* Suites récurrentes : limites des cas arithmétique, géométrique et affine. */

  /* Annale E3C : U(n+1)=0.8 U(n)+1, point fixe 5. */
  /* Seuil sur une suite affine croissante vers son point fixe (annales de suites). */
  /* Récurrence dépendant de n non exposée dans ce build. */

  /* Comparaison d'égalité tolérante aux arrondis flottants. */
  { const char *want[] = {"while abs(u - seuil) > 1e-9 * max(1, abs(seuil)) and n < n_max:", "if abs(u - seuil) <= 1e-9 * max(1, abs(seuil)):", NULL};
    HAS("algo_suite", "1", "0.1", "0", "0.01", "=", 0); }

  /* Annale officielle 2026 : le programme s'arrête dès que u(n) < A. */
  { const char *want[] = {"while u >= seuil and n < n_max:", "if u < seuil:", "n = 7", NULL};
    HAS("algo_suite", "10000", "0.9", "0", "5000", "<", 0); }

  /* Python : comparateur inclusif, condition inversée dans le while. */
  { const char *want[] = {"while u < seuil and n < n_max:", "if u >= seuil:", "n = 2", NULL}; HAS("algo_suite", "2", "2", "1", "7", ">=", 0); }
  { const char *want[] = {"while u > seuil and n < n_max:", "if u <= seuil:", NULL}; HAS("algo_suite", "8", "0.5", "0", "2", "<=", 0); }

  /* Audit approfondi DS : cas limites du second degré. */
  { const char *want[] = {"Δ < 0", "f(x) < 0 : S = R", "f(x) ≥ 0 : S = ensemble vide", NULL}; HAS("trinome", "-1", "0", "-1", 0, 0, 0); }
  { const char *want[] = {"racine réelle double", "f(x) ≤ 0 : S = R", "f(x) ≥ 0 : S = {1}", NULL}; HAS("trinome", "-1", "2", "-1", 0, 0, 0); }
  { const char *want[] = {"x = -c/b", "S = {2}", "f(x) < 0 : S = ]2 ; +∞[", "f(x) ≥ 0 : S = ]-∞ ; 2]", NULL}; HAS("trinome", "0", "-2", "4", 0, 0, 0); }
  { const char *want[] = {"0 = 0 : tous les réels sont solutions", "S = R", "f(x) < 0 : S = ensemble vide", "f(x) ≥ 0 : S = R", NULL}; HAS("trinome", "0", "0", "0", 0, 0, 0); }

  /* Audit approfondi DS : rang initial non nul, sens inverse et raisons particulières. */

  /* Audit approfondi DS : boucle while, comparateurs stricts/inclusifs et départ déjà atteint. */
  { const char *want[] = {"while u <= seuil and n < n_max:", "if u > seuil:", "Premier rang :", "n = 0", NULL}; HAS("algo_suite", "10", "0.5", "0", "5", ">", 0); }
  { const char *want[] = {"while u >= seuil and n < n_max:", "if u < seuil:", "Premier rang :", "n = 0", NULL}; HAS("algo_suite", "1", "0.5", "0", "5", "<", 0); }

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
  { const char *want[] = {"C(20) = 1000", "CM(20) = 1000 / 20 = 50", "C'(q) = 2q + 10", "Cm(20) = C'(20) = 50", "C(21) - C(20) = 1051 - 1000 = 51",
                          "Cm = CM", "q ≈ 20", NULL}; HAS("cmarg", "q^2+10q+400", "20", "", 0, 0, 0); }
  { const char *want[] = {"Cm = 30 < CM = 50", "BAISSER", "Bénéfice : B(q) = R(q) - C(q) = 600 - 500 = 100", "pour q ≈ 25 : B ≈ 325", "Cm = p", NULL};
    HAS("cmarg", "q^2+10q+300", "10", "60", 0, 0, 0); } /* B(q) = 60q - q² - 10q - 300 : max en q = 25 */
  { const char *want[] = {"Cm = 70 > CM = 53.33", "MONTER", NULL}; HAS("cmarg", "x^2+10x+400", "30", "", 0, 0, 0); }
  { const char *want[] = {"Je ne comprends pas C(q)", NULL}; HAS("cmarg", "q^^", "20", "", 0, 0, 0); }
  { const char *want[] = {"B(q) = 60q - (q^2 + 10q + 400)", "-q^2 + 50q - 400", "B'(q) = 60 - (2q + 10)", "B est le plus grand pour q ≈ 25 : B ≈ 225",
                          "B(q) = 0 pour q ≈ 10", "B(q) = 0 pour q ≈ 40", "Rentable pour q entre 10 et 40", "augmente", "diminue", NULL};
    HAS("benef", "q^2+10q+400", "60", "0", "50", 0, 0); }
  { const char *want[] = {"jamais rentable", NULL}; HAS("benef", "q^2+400", "10", "0", "50", 0, 0); }
  { const char *want[] = {"P* = 30", "Q* = 40", "Excédent d'offre : 15 unités", NULL}; HAS("equil", "100", "2", "10", "1", "35", 0); }
  { const char *want[] = {"Pénurie", "il manque 30 unités", NULL}; HAS("equil", "100", "2", "10", "1", "20", 0); }
  { const char *want[] = {"? = 15", "k = b / a = 1.5", NULL}; HAS("regle3", "4", "6", "10", 0, 0, 0); }
  { const char *want[] = {"25 % de 80, c'est 20", "80 → 100", "80 → 60", NULL}; HAS("pourc", "80", "25", "", 0, 0, 0); }
  { const char *want[] = {"= 20 / 80 × 100 = 25 %", NULL}; HAS("pourc", "80", "", "20", 0, 0, 0); }
  { const char *want[] = {"total = partie × 100 / t", "= 20 × 100 / 25 = 80", NULL}; HAS("pourc", "", "25", "20", 0, 0, 0); }
  { const char *want[] = {"Remplis 2 cases sur 3", NULL}; HAS("pourc", "80", "", "", 0, 0, 0); }
  { const char *want[] = {"c² = a² + b² = 9 + 16 = 25", "c = 5", NULL}; HAS("pythag", "3", "4", "", 0, 0, 0); }
  { const char *want[] = {"c = 5√2", NULL}; HAS("pythag", "5", "5", "", 0, 0, 0); }
  { const char *want[] = {"côté = 12", NULL}; HAS("pythag", "", "5", "13", 0, 0, 0); }
  { const char *want[] = {"EST rectangle", NULL}; HAS("pythag", "5", "12", "13", 0, 0, 0); }
  { const char *want[] = {"N'EST PAS rectangle", NULL}; HAS("pythag", "5", "6", "7", 0, 0, 0); }
  { const char *want[] = {"plus grand que l'autre côté", NULL}; HAS("pythag", "", "13", "5", 0, 0, 0); }
  { const char *want[] = {"= 2200 / 1.1 = 2000", "= 2200 / 110 × 100 = 2000", "fait perdre 200", NULL}; HAS("reel", "2200", "1.1", "110", 0, 0, 0); }
  { const char *want[] = {"Donne le coefficient", NULL}; HAS("reel", "2200", "", "", 0, 0, 0); }
  /* Sens de variation d'une suite, rédigé */
  { const char *want[] = {"u(n+1) - u(n) = n^2 - 2n - 2 - (n^2 - 4n + 1)", "= 2n - 3", "n ≥ 1.5", "croissante à partir du rang 2", NULL}; HAS("suitevar", "n^2-4n+1", "0", 0, 0, 0, 0); }
  { const char *want[] = {"-2n + 2 ≤ 0", "n ≥ 1 (on divise par un nombre négatif", "décroissante à partir du rang 1", NULL}; HAS("suitevar", "-n^2+3n+10", "", 0, 0, 0, 0); }
  { const char *want[] = {"= 3 × 2^n", "strictement croissante", NULL}; HAS("suitevar", "3*2^n", "", 0, 0, 0, 0); }
  { const char *want[] = {"(-2) × 0.5^(n+1) - (-2) × 0.5^n", "strictement croissante", NULL}; HAS("suitevar", "5-2*0.5^n", "", 0, 0, 0, 0); }
  { const char *want[] = {"ni croissante ni décroissante", NULL}; HAS("suitevar", "(-2)^n", "", 0, 0, 0, 0); }
  { const char *want[] = {"u(n+1) - u(n) = (n + 1)/(n + 2) - n/(n + 1)", "= 1 / [(n + 1) × (n + 2)]", "La suite (u(n)) est strictement croissante.", NULL}; HAS("suitevar", "n/(n+1)", "", 0, 0, 0, 0); }
  { const char *want[] = {"= -1 / [(n + 1) × (n + 2)]", "n + 1 et n + 2 sont strictement positifs", "strictement décroissante", NULL}; HAS("suitevar", "(n+2)/(n+1)", "0", 0, 0, 0, 0); }
  { const char *want[] = {"2n + 5 ≥ 5 > 0", "strictement croissante", NULL}; HAS("suitevar", "n^2+4n-3", "0", 0, 0, 0, 0); }
  { const char *want[] = {"Pas monotone : décroissante à partir du rang 4.", NULL}; HAS("suite", "2", "1", "-1", "5", "-4", "2"); }
  { const char *want[] = {"! u(n+1) = 0.95 × u(n) + 6", "Retirer 5 %, c'est multiplier par 1 - 5/100 = 0,95.", "u(n) = 120 - 78 × 0,95^n", "u(4) = 56.4685125 (en 2030)", NULL}; HAS("enonce", "42", "-5", "6", "4", "2026", 0); }
  { const char *want[] = {"! Premier rang : n = 27", "Et tous les rangs n ≥ 27 conviennent.", "! Année : 2026 + 27 = 2053", NULL}; HAS("algo_suite", "42", "0.95", "6", "100", ">", "2026"); }
  { const char *want[] = {"! 50 représente 250 % de 20", NULL}; HAS("pourc", "20", "", "50", 0, 0, 0); }
  { const char *want[] = {"! A(x) = -2cos(x) - sin(x)", "cos(π - x) = -cos(x)", "sin(π + x) = -sin(x)", "cos(-x) = cos(x)", NULL}; HAS("angles", "cos(π-x)+sin(π+x)-cos(-x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! A(x) = 2cos(x)", NULL}; HAS("angles", "sin(π/2-x)+cos(-x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! Signes : 0 (-) π/6 (+) 2π/3 (-) 4π/3 (+) 11π/6 (-) 2π", "-4(cos(x) + 1/2)(cos(x) - √3/2)", NULL}; HAS("trigsigne", "-4", "2√(3)-2", "√(3)", "1", "[0 ; 2π]", 0); }
  { const char *want[] = {"! Signes : 0 (+) 2π/3 (-) 4π/3 (+) 2π", NULL}; HAS("trigsigne", "0", "2", "1", "1", "", 0); }
  { const char *want[] = {"! x = -π/3", NULL}; HAS("cossin", "1/2", "-√(3)/2", "", 0, 0, 0); }
  { const char *want[] = {"x = -π/2 ou x = 3π/2", NULL}; HAS("cossin", "0", "-1", "[-2π ; 3π]", 0, 0, 0); }
  { const char *want[] = {"Aucune solution", NULL}; HAS("cossin", "1", "1", "", 0, 0, 0); }
  { const char *want[] = {"! cos(θ) = (-1)ⁿ ; sin(θ) = 0", NULL}; HAS("anglen", "nπ", 0, 0, 0, 0, 0); }
  { const char *want[] = {"cos(θ) = 0 et sin(θ) = 1, pour tout n", NULL}; HAS("anglen", "-π/2+(2n+1)π", 0, 0, 0, 0, 0); }
  { const char *want[] = {"n = 4k + 3 : cos = 0, sin = -1", NULL}; HAS("anglen", "nπ/2", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! A = 2 + √3", NULL}; HAS("angles", "sin(π/6)+sin(π/3)+sin(π/2)+sin(2π/3)+sin(5π/6)+sin(π)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! A = 0", NULL}; HAS("angles", "cos(0)+cos(π/4)+cos(π/2)+cos(3π/4)+cos(π)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! A(x) = sin(x)", NULL}; HAS("angles", "cos(5π/2-x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! A(x) = -4cos(x) + 6sin(x)", NULL}; HAS("angles", "cos(π/2-x)+4sin(-x-π/2)-5sin(π+x)", 0, 0, 0, 0, 0); }
  { const char *want[] = {"! cos(a) = (√6 + √2)/4", "1 - (2 - √3)/4 = (2 + √3)/4", NULL}; HAS("trigpyth", "2", "(√2-√6)/4", "3", 0, 0, 0); }
  { const char *want[] = {"! sin(a) = -√(10 - 2√5)/4", NULL}; HAS("trigpyth", "1", "(√5+1)/4", "3", 0, 0, 0); }
  { const char *want[] = {"! S = {π ; 2π ; 3π ; 4π ; 5π}", NULL}; HAS("trigeq", "cos(2x)", "1", "1", "[π;5π]", 0, 0); }
  { const char *want[] = {"! S = {-17π/15 ; -8π/15 ; 13π/15 ; 22π/15}", NULL}; HAS("trigeq", "sin(x-2π/3)", "1", "sin(π/5)", "[-2π;2π]", 0, 0); }
  { const char *want[] = {"! S = ]-π/4 ; π/4[", "]7π/4 ; 9π/4[", NULL}; HAS("trigeq", "cos(x)", "4", "1/√2", "[-π;3π]", 0, 0); }
  { const char *want[] = {"! S = {2π/3 + 2kπ ; -2π/3 + 2kπ, k entier}", "2X² + 9X + 4 = 0", "cos(x) = -4 est impossible", NULL}; HAS("trigquad", "2", "9", "4", "1", "", 0); }
  { const char *want[] = {"! S = {π/6 + 2kπ ; 5π/6 + 2kπ ; π/3 + 2kπ ; 2π/3 + 2kπ, k entier}", NULL}; HAS("trigquad", "4", "-2(1+√3)", "√3", "2", "", 0); }
  { const char *want[] = {"! S = {π/6 ; 2π/3 ; 4π/3 ; 11π/6}", NULL}; HAS("trigquad", "-4", "2√3-2", "√3", "1", "[0;2π]", 0); }
  { const char *want[] = {"! x = 3π/4 + 2kπ ou x = -3π/4 + 2kπ, k entier", "! Dans [-π ; π] : S = {-3π/4 ; 3π/4}", "k = 0 donne 3π/4", NULL}; HAS("trigeq", "cos(x)", "1", "-√2/2", "1", 0, 0); }
  { const char *want[] = {"Pour tout entier n, u(n+1) - u(n) = 3.", "strictement croissante", NULL}; HAS("suite_auto", "5 8 11 14", "0", "", 0, 0, 0); }
  { const char *want[] = {"= 0.5 × u(n)", "strictement croissante", NULL}; HAS("suite_auto", "4 6 9 13.5", "0", "", 0, 0, 0); }
  /* SES : coûts, recette, profit (tableau) */
  { const char *want[] = {"! Profit maximal = 50 pour q = 4 ou 5", "Coût moyen minimal pour q = 4", "q = 3 : CT = 115 (CF 40, CV 75) ; CM = 38.33 ; Cm = 25 ; RT = 150 ; profit = 35",
                          "de 5 à 6 : Cm = 70 > Rm = 50 : on y perd", "Passer de 3 à 4 unités", NULL}; HAS("prod", "0 1 2 3 4 5 6", "40 70 90 115 150 200 270", "50", "", 0, 0); }
  { const char *want[] = {"! Profit maximal = -200 pour q = 20", "reste négatif", "Valeur ajoutée = chiffre d'affaires - consommations intermédiaires", "= 800 - 12 × 20 = 560", NULL};
    HAS("prod", "0 10 20 30", "500 800 1000 1500", "40", "12", 0, 0); }
  { const char *want[] = {"autant de coûts totaux", NULL}; HAS("prod", "0 1 2", "10 20", "5", "", 0, 0); }
  { const char *want[] = {"ordre croissant", NULL}; HAS("prod", "0 2 1", "10 20 30", "5", "", 0, 0); }
  /* NSI : adresse IP */
  { const char *want[] = {"! Réseau : 192.168.1.0/24", "254 machines possibles : de 192.168.1.1 à 192.168.1.254", "11111111.11111111.11111111.00000000",
                          "Adresse réseau = 192.168.1.0", "La partie machine mise à 1 : 192.168.1.255", NULL}; HAS("ip", "192.168.1.37", "/24", "", 0, 0, 0); }
  { const char *want[] = {"! Réseau : 10.0.0.0/8", "16777214 machines", "10.200.3.4 est sur le même réseau", NULL}; HAS("ip", "10.1.2.3", "255.0.0.0", "10.200.3.4", 0, 0, 0); }
  { const char *want[] = {"! Réseau : 172.16.4.0/22", "1022 machines", "172.16.8.1 est sur un autre réseau", NULL}; HAS("ip", "172.16.5.9", "22", "172.16.8.1", 0, 0, 0); }
  { const char *want[] = {"bits à 1 doivent être tous à gauche", NULL}; HAS("ip", "192.168.1.37", "255.0.255.0", "", 0, 0, 0); }
  { const char *want[] = {"4 nombres de 0 à 255", NULL}; HAS("ip", "192.168.1.300", "/24", "", 0, 0, 0); }
  { const char *want[] = {"de 0 à 32 bits", NULL}; HAS("ip", "192.168.1.3", "/33", "", 0, 0, 0); }
  /* Sens de variation */
  { const char *want[] = {"f croissante sur [-10 ; -2], décroissante sur [-2 ; 0], croissante sur [0 ; 10]", "Maximum local en x = -2", "Minimum local en x = 0 : f(x) = 0", NULL}; HAS("deriv", "x^2*e^x", "", "", 0, 0, 0); }
  { const char *want[] = {"f décroissante sur [-3 ; 0[, décroissante sur ]0 ; 10]", NULL}; HAS("deriv", "1/x", "-3", "10", 0, 0, 0); }
  { const char *want[] = {"f croissante sur ]0 ; 10]", NULL}; HAS("deriv", "ln(x)", "", "", 0, 0, 0); }
  { const char *want[] = {"f croissante sur [0 ; 10]", NULL}; HAS("deriv", "√x", "-3", "10", 0, 0, 0); }
  { const char *want[] = {"Maximum local en x = -1 : f(x) = -2", "Minimum local en x = 1 : f(x) = 2", NULL}; HAS("deriv", "x+1/x", "", "", 0, 0, 0); }
  { const char *want[] = {"borne de droite", NULL}; HAS("deriv", "x^2", "5", "1", 0, 0, 0); }
  { const char *want[] = {"f décroissante sur ]-∞ ; 2.5], puis croissante sur [2.5 ; +∞[", NULL}; HAS("trinome", "1", "-5", "6", 0, 0, 0); }
  { const char *want[] = {"Suite croissante (r > 0)", NULL}; HAS("suite_auto", "5 8 11 14", "0", "10", 0, 0, 0); }
  { const char *want[] = {"Suite décroissante (q < 1 et u(0) > 0)", NULL}; HAS("suite_auto", "80 40 20 10", "0", "", 0, 0, 0); }
  { const char *want[] = {"Ni croissante ni décroissante", NULL}; HAS("suite_auto", "1 -2 4 -8", "0", "", 0, 0, 0); }
  /* SES : phrases de lecture (EC2) */
  { const char *want[] = {"! Écart = +2 points", "= +25 %", "augmenté de 2 points de pourcentage, soit une hausse de 25 %", NULL}; HAS("points", "8", "10", 0, 0, 0, 0); }
  { const char *want[] = {"! Écart = -1 points", "= -12.5 %", NULL}; HAS("points", "8", "7", 0, 0, 0, 0); }
  { const char *want[] = {"! Part = 25 %", "environ 1 sur 4", "représente 25 % de", NULL}; HAS("part", "300", "1200", 0, 0, 0, 0); }
  { const char *want[] = {"entre 0 et l'ensemble", NULL}; HAS("part", "1300", "1200", 0, 0, 0, 0); }
  { const char *want[] = {"! D9/D1 = 4", "4 fois plus élevé", NULL}; HAS("interdec", "10000", "", "40000", 0, 0, 0); }
  { const char *want[] = {"D9/D5 = 2 ; D5/D1 = 2", "de façon égale", NULL}; HAS("interdec", "10", "20", "40", 0, 0, 0); }
  { const char *want[] = {"dont le père était cadre, 50 sont eux-mêmes cadres", "diagonale", NULL}; HAS("mobil", "50", "1", "3", "3", "2015", 0); }
  { const char *want[] = {"sur 100 hommes cadres de 35 à 59 ans, 12 ont un père ouvrier", "Mobilité ascendante", NULL}; HAS("mobil", "12", "2", "6", "3", "", 0); }
  { const char *want[] = {"PCS de 1 à 6", NULL}; HAS("mobil", "12", "2", "7", "3", "", 0); }
  { const char *want[] = {"! OR = 22.5", "22,5 fois plus de chances", NULL}; HAS("odds", "50", "10", "10", "45", 0, 0); }
  { const char *want[] = {"! OR = 1", "parfaite fluidité", NULL}; HAS("odds", "20", "20", "30", "30", 0, 0); }
  { const char *want[] = {"elle a été multipliée par 1,25", "l'indice vaut 125", NULL}; HAS("evol", "200", "250", "1", 0, 0, 0); }
  { const char *want[] = {"des actifs sont au chômage au sens du BIT", NULL}; HAS("chomage", "3", "", "30", 0, 0, 0); }
  { const char *want[] = {"PIB = 1660", "Solde commercial = X - M = -50", "déficit commercial", "Ressources : PIB + M = 2410", "Emplois : C + FBCF + stocks + X = 2410", NULL}; HAS("pib", "1200", "500", "10", "700", "750", 0); }
  { const char *want[] = {"= 2000 - 440 = 1560", "= 1560 + 440 + 900 = 2900", "85.9 % de plus", NULL}; HAS("salaire", "2000", "440", "900", 0, 0, 0); }
  { const char *want[] = {"28 + 2 = 30", "= 2 / 30 × 100 = 6.67 %", NULL}; HAS("chomage", "2", "28", "", 0, 0, 0); }
  { const char *want[] = {"= 3 / 30 × 100 = 10 %", NULL}; HAS("chomage", "3", "", "30", 0, 0, 0); }
  /* Première : solveurs généraux */
  { const char *want[] = {"On multiplie toujours par 0.9", "le premier rang recherché est n = 5", NULL}; HAS("suite_auto", "1000 900 810", "0", "", "600", "<", 0); }
  { const char *want[] = {"le premier rang recherché est n = 3", NULL}; HAS("suite_auto", "2 4 6", "0", "", "8", ">=", 0); }
  { const char *want[] = {"le premier rang recherché est n = 4", NULL}; HAS("suite_auto", "2 4 6", "0", "", "8", ">", 0); }
  { const char *want[] = {"vérifie déjà la condition", NULL}; HAS("suite_auto", "10 5 2.5", "0", "", "20", "<", 0); }
  { const char *want[] = {"q < 0", NULL}; HAS("suite_auto", "4 -2 1", "0", "", "", ">", 0); }
  { const char *want[] = {"On ajoute toujours 3", "u(10) = 5 + 10 × 3 = 35", "= 11 × (5 + 35) / 2 = 220", "la suite augmente", NULL}; HAS("suite_auto", "5 8 11 14", "0", "10", "", ">", 0); }
  { const char *want[] = {"On multiplie toujours par 2", "u(5) = 3 × 2^4 = 48", "= 3 × (1 - 2^5) / (1 - 2) = 93", "le premier rang recherché est n = 7", NULL}; HAS("suite_auto", "3 6 12", "1", "5", "100", ">", 0); }
  { const char *want[] = {"u(n+1) = 0.5 × u(n) + 3", "Point fixe L = b / (1 - a) = 6", "se rapproche de L = 6", NULL}; HAS("suite_auto", "2 4 5 5.5", "0", "", "", ">", 0); }
  { const char *want[] = {"Je ne reconnais pas", NULL}; HAS("suite_auto", "1 2 4 7 11", "0", "", "", ">", 0); }
  { const char *want[] = {"au moins 3 termes", NULL}; HAS("suite_auto", "1 2", "0", "", "", ">", 0); }
  { const char *want[] = {"f'(x) = 3x^2 - 3", "f'(x) = 0 pour x ≈ -1", "f'(x) = 0 pour x ≈ 1", "maximum local, f(x) ≈ 3", "minimum local, f(x) ≈ -1", "croissante", NULL}; HAS("etude", "x^3-3x+1", "-3", "3", 0, 0, 0); }
  { const char *want[] = {"f(2) = 5", "f'(2) = 4", "y = 4x - 3", NULL}; HAS("tangente", "x^2+1", "2", 0, 0, 0, 0); }
  { const char *want[] = {"= 3 × (-4) + 4 × 3 = 0", "orthogonaux", NULL}; HAS("scal", "3", "4", "-4", "3", 0, 0); }
  { const char *want[] = {"x² + y² - 4x + 2y - 4 = 0", NULL}; HAS("cercle", "2", "-1", "3", "", "", ""); }
  { const char *want[] = {"centre Ω(2 ; -1) et de rayon R = 3", NULL}; HAS("cercle", "", "", "", "-4", "2", "-4"); }
  { const char *want[] = {"a = √39 ≈ 6.245", NULL}; HAS("alkashi", "", "5", "7", "60", 0, 0); }
  { const char *want[] = {"Â ≈ 90°", NULL}; HAS("alkashi", "5", "3", "4", "", 0, 0); }
  { const char *want[] = {"P(B) = P(A ∩ B) + P(Ā ∩ B) = 0.0293", "P_B(A) = P(A ∩ B) / P(B)", "ne sont pas indépendants", NULL}; HAS("probacond", "0.01", "0.95", "0.02", 0, 0, 0); }
  { const char *want[] = {"A et B sont indépendants", NULL}; HAS("probacond", "0.5", "0.3", "0.3", 0, 0, 0); }
  { const char *want[] = {"E(X) = 0", "équitable", "V(X) = E(X²) - E(X)² = 7 - 0² = 7", NULL}; HAS("va", "-2 0 5", "0.5 0.3 0.2", 0, 0, 0, 0); }
  { const char *want[] = {"La somme doit faire 1", NULL}; HAS("va", "1 2", "0.5 0.6", 0, 0, 0, 0); }
  { const char *want[] = {"Vecteur directeur : u(-b ; a) = (1 ; 2)", "y = 2x + 3", NULL}; HAS("droite_cart", "2", "-1", "3", 0, 0, 0); }
  { const char *want[] = {"L = [12, 7, 15, 9]", "s = 43 ; moyenne", "m = 15", "[24, 14, 30, 18]", NULL}; HAS("liste", "12 7 15 9", 0, 0, 0, 0, 0); }
  { const char *want[] = {"9 ; 10 ; 12 ; 14 ; 15", "= 60 / 5 = 12", "Médiane = 12", "Q1 = 10", "Q3 = 14", "étendue = 6", NULL}; HAS("stats", "12 15 9 10 14", "", 0, 0, 0, 0); }
  { const char *want[] = {"N = 4 est pair", "(2 + 3)/2", "Médiane = 2.5", NULL}; HAS("stats", "4;1;3;2", "", 0, 0, 0, 0); }
  { const char *want[] = {"Effectif total N = 10", "= 28 / 10 = 2.8", "Médiane = 3", NULL}; HAS("stats", "1 2 3 4", "1 3 3 3", 0, 0, 0, 0); }
  { const char *want[] = {"autant d'effectifs", NULL}; HAS("stats", "1 2 3", "1 2", 0, 0, 0, 0); }
  for (int i = 0; i < solver_count; i++) {
    const Solver *sv = &solvers[i];
    run(sv->id, sv->defaults[0], sv->defaults[1], sv->defaults[2], sv->defaults[3], sv->defaults[4], sv->defaults[5]);
    assert(strlen(buf) > 10 && strlen(buf) < sizeof buf - 1);
    run(sv->id, "", "", "", "", "", "");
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
  {
    const char *want[] = {"Aperçu arrêté", "Premier rang : n = 0", NULL};
    HAS("algo_suite", "1e308", "2", "0", "1e308", ">=", 0);
  }
  printf("%s : %d fiches, %d calculateurs, %d rubriques\n", fails ? "ECHECS" : "Tests OK", fiches, solver_count, node_count);
  return fails != 0;
}
