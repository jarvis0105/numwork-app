/* Audit des calculateurs cos² + sin² = 1, mesure principale, a·cos(bx + c) + d (./build.sh test) */
#include "solvers.c"
#include <stdlib.h>
#include <stdio.h>
static char buf[16000];
static int fails;
static void run(void (*f)(const double *, const char *const *, Out *), const char *a, const char *b, const char *c, const char *d, const char *e) {
  const char *s[6] = {a, b, c ? c : "", d ? d : "", e ? e : "", ""};
  double v[6]; for (int i = 0; i < 6; i++) v[i] = parse_number(s[i]);
  Out o = {buf, sizeof buf, 0}; buf[0] = 0; f(v, s, &o);
}
/* valeur après « clé = » dans les réponses ; NAN si absente */
static double after(const char *key) {
  const char *p = strstr(buf, key);
  if (!p) return NAN;
  p += strlen(key);
  char t[64]; int n = 0;
  while (p[n] && p[n] != ' ' && p[n] != ';' && p[n] != '\n' && p[n] != '(' && n < 63) { t[n] = p[n]; n++; }
  t[n] = 0;
  /* « 2√6/5 » : mettre les parenthèses que le calcul formel attend */
  char u[80]; int m = 0;
  for (int i = 0; t[i]; i++) {
    if (!strncmp(t + i, "√", 2)) { u[m++] = (char)0xE2; u[m++] = (char)0x88; u[m++] = (char)0x9A; u[m++] = '('; i += 2; while (t[i + 1] >= '0' && t[i + 1] <= '9') u[m++] = t[++i]; u[m++] = ')'; continue; }
    u[m++] = t[i];
  }
  u[m] = 0;
  return cval(u);
}
int main(void) {
  srand(3);
  const char *vals[] = {"3/5", "-3/5", "1/2", "-1/2", "1/5", "-4/5", "0", "1", "-1", "√(2)/2", "-√(3)/2", "2/3", "0.6", "5/13"};
  for (int it = 0; it < 2000; it++) { /* cos² + sin² = 1 */
    int known = 1 + rand() % 2, q = 1 + rand() % 4; const char *vs = vals[rand() % 14];
    char ks[4], qs[4]; snprintf(ks, 4, "%d", known); snprintf(qs, 4, "%d", q);
    run(run_trigpyth, ks, vs, qs, 0, 0);
    double c = cval(vs);
    int cpos[] = {0, 1, -1, 1, -1}, spos[] = {0, 1, 1, -1, -1};
    int ksign = known == 1 ? cpos[q] : spos[q], osign = known == 1 ? spos[q] : cpos[q];
    if (fabs(c) > 1e-12 && (c > 0) != (ksign > 0)) { if (!strstr(buf, "Impossible")) { printf("ÉCHEC pyth refus %s %s %s\n", ks, vs, qs); fails++; } continue; }
    double expect = osign * sqrt(1 - c * c), got = after(known == 1 ? "! sin(a) = " : "! cos(a) = ");
    if (!(fabs(got - expect) < 1e-6)) { printf("ÉCHEC pyth %s %s %s : %g au lieu de %g\n%s\n", ks, vs, qs, got, expect, buf); fails++; }
  }
  const char *angs[] = {"37π/6", "-15π/4", "π/3", "7π", "-π", "π", "100π/3", "150", "-210", "720", "45", "-1000", "11π/6", "2"};
  for (int i = 0; i < 14; i++) for (int u = 1; u <= 2; u++) { /* mesure principale */
    char us[4]; snprintf(us, 4, "%d", u);
    if (u == 1 && !strchr(angs[i], 0xCF) && i > 6 && i < 13) continue;
    run(run_trigconv, angs[i], us, 0, 0, 0);
    double a = cval(angs[i]), r = u == 2 ? a * PI / 180 : a;
    double p = r - 2 * PI * round(r / (2 * PI)); if (p <= -PI + 1e-9) p += 2 * PI;
    double got = after("mesure principale ");
    if (!(fabs(got - p) < 1e-3 * fmax(1, fabs(p)))) { printf("ÉCHEC conv %s %s : %g au lieu de %g\n%s\n", angs[i], us, got, p, buf); fails++; }
  }
  const char *as[] = {"1", "3", "-2", "1/2"}, *bs[] = {"1", "2", "-3", "1/2"}, *cs[] = {"0", "π/3", "-π/4"}, *ds[] = {"0", "1", "-2"};
  for (int f = 1; f <= 2; f++) for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) for (int k = 0; k < 3; k++) for (int l = 0; l < 3; l++) {
    char fs[4]; snprintf(fs, 4, "%d", f);
    run(run_trigfn, fs, as[i], bs[j], cs[k], ds[l]);
    double A = cval(as[i]), B = cval(bs[j]), D = cval(ds[l]);
    double T = 2 * PI / fabs(B), got = after("riode ");
    double mx = after("max "), mn = after("min ");
    if (!(fabs(got - T) < 1e-6) || !(fabs(mx - (D + fabs(A))) < 1e-9) || !(fabs(mn - (D - fabs(A))) < 1e-9)) { printf("ÉCHEC fn %s %s %s %s %s : T %g/%g max %g/%g min %g/%g\n", fs, as[i], bs[j], cs[k], ds[l], got, T, mx, D + fabs(A), mn, D - fabs(A)); fails++; }
  }
  printf("%d échecs\n", fails);
  return fails != 0;
}
