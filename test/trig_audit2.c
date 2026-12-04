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
  while (p[n] && p[n] != ' ' && p[n] != ';' && p[n] != '\n' && p[n] != '(' && n < 63) { t[n] = p[n] == ',' ? '.' : p[n]; n++; } /* virgule décimale */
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
  printf("%d échecs\n", fails);
  return fails != 0;
}
