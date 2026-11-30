/* Audit du solveur de trigo : expressions au hasard, contrôle numérique des solutions. */
/* Audit de « Équation, inéquation trigo » : 6000 expressions au hasard, contrôle numérique (./build.sh test) */
#include "solvers.c"
#include <stdlib.h>
#include <stdio.h>
static char buf[16000];
static int fails, n_cases;
static double Ev(const TrigExpr *t, double x) { return tx_eval(t, x); }
static int sat(int rel, double y, double K) {
  double e = 1e-9;
  return rel == 1 ? fabs(y - K) < e : rel == 2 ? y < K - e : rel == 3 ? y <= K + e : rel == 4 ? y > K + e : y >= K - e;
}
static void fail(const char *ex, int rel, const char *k, int iv, const char *why, double x) {
  if (fails < 25) printf("ÉCHEC %s  rel=%d k=%s iv=%d : %s (x=%g)\n", ex, rel, k, iv, why, x);
  fails++;
}
int main(void) {
  srand(7);
  const char *fs[] = {"cos", "sin", "tan"};
  const char *as[] = {"", "2", "3", "-", "1/2", "-2"}; const double av[] = {1, 2, 3, -1, 0.5, -2};
  const char *bs[] = {"", "+π/3", "-π/4", "+π/6", "+1", "-2π/3"}; const double bv[] = {0, PI / 3, -PI / 4, PI / 6, 1, -2 * PI / 3};
  const char *As[] = {"", "2", "-", "-3", "1/2"}; const double Av[] = {1, 2, -1, -3, 0.5};
  const char *Bs[] = {"", "+1", "-1"}; const double Bv[] = {0, 1, -1};
  const char *Ks[] = {"0", "1/2", "-1/2", "√(2)/2", "√(3)/2", "1", "-1", "2", "0.3", "1/4", "-√(3)/2", "3/4"};
  for (int it = 0; it < 6000; it++) {
    int f = rand() % 3, p = 1 + rand() % 2, ia = rand() % 6, ib = rand() % 6, iA = rand() % 5, iB = rand() % 3, iK = rand() % 12;
    int rel = 1 + rand() % 5, iv = 1 + rand() % 3;
    char ex_s[96], rs[4], ivs[4];
    if (p == 2) snprintf(ex_s, sizeof ex_s, "%s%s(%sx%s)^2%s", As[iA], fs[f], as[ia], bs[ib], Bs[iB]);
    else snprintf(ex_s, sizeof ex_s, "%s%s(%sx%s)%s", As[iA], fs[f], as[ia], bs[ib], Bs[iB]);
    snprintf(rs, sizeof rs, "%d", rel); snprintf(ivs, sizeof ivs, "%d", iv);
    const char *s[6] = {ex_s, rs, Ks[iK], ivs, "", ""};
    double v[6]; for (int i = 0; i < 6; i++) v[i] = parse_number(s[i]);
    Out o = {buf, sizeof buf, 0}; buf[0] = 0;
    run_trigeq(v, s, &o);
    n_cases++;
    TrigExpr T;
    if (!tx_parse(ex_s, &T)) { fail(ex_s, rel, Ks[iK], iv, "expression refusée", 0); continue; }
    /* l'expression a-t-elle été bien lue ? */
    if (T.f != f + 1 || T.p != p || fabs(T.a - av[ia]) > 1e-9 || fabs(T.b - bv[ib]) > 1e-9 || fabs(T.A - Av[iA]) > 1e-9 || fabs(T.B - Bv[iB]) > 1e-9) {
      fail(ex_s, rel, Ks[iK], iv, "mauvaise lecture", 0); continue;
    }
    const TrigGraph *g = &trig_graph;
    if (!g->on) { fail(ex_s, rel, Ks[iK], iv, "pas de graphique", 0); continue; }
    double K = cval(Ks[iK]), lo = g->lo, hi = g->hi;
    /* les racines trouvées vérifient l'équation */
    for (int i = 0; i < g->nr; i++) if (fabs(Ev(&T, g->u.t.r[i]) - K) > 1e-7) fail(ex_s, rel, Ks[iK], iv, "racine fausse", g->u.t.r[i]);
    /* les racines numériques sont toutes trouvées (changement de signe, ou contact) */
    int N = 6000;
    for (int i = 0; i < N; i++) {
      double x0 = lo + (hi - lo) * i / N, x1 = lo + (hi - lo) * (i + 1) / N;
      double y0 = Ev(&T, x0) - K, y1 = Ev(&T, x1) - K;
      if (!isfinite(y0) || !isfinite(y1) || fabs(y0) > 50 || fabs(y1) > 50) continue;
      if (f == 2 && fabs(y1 - y0) > 1) continue; /* (saut de tan) */
      int sc = (y0 < 0) != (y1 < 0) && fabs(y0 - y1) < 1;
      if (!sc) continue;
      int ok = 0;
      for (int j = 0; j < g->nr; j++) ok |= g->u.t.r[j] >= x0 - 1e-6 && g->u.t.r[j] <= x1 + 1e-6;
      /* (une racine sur une borne exclue de l'intervalle ne compte pas) */
      if (!ok && (i == 0 || i == N - 1) && (fabs(Ev(&T, i == 0 ? lo : hi) - K) < 1e-6)) ok = 1;
      if (!ok) { fail(ex_s, rel, Ks[iK], iv, "racine oubliée", (x0 + x1) / 2); break; }
    }
    if (rel == 1) {
      /* la réponse dit « Aucune solution » seulement s'il n'y en a pas */
      int none = strstr(buf, "! Aucune solution") != NULL;
      if (none && g->nr) fail(ex_s, rel, Ks[iK], iv, "aucune solution annoncée à tort", 0);
      if (!none && !g->nr && iv != 1) fail(ex_s, rel, Ks[iK], iv, "solutions annoncées à tort", 0);
      continue;
    }
    { /* la réponse écrite contient tous les morceaux (pas de coupure) */
      const char *a = strstr(buf, "! S = ");
      if (a && g->np) {
        int cnt = 1;
        for (const char *c = a; *c && *c != '\n'; c++) if (!strncmp(c, "∪", 3) || *c == 3) cnt++;
        if (cnt != g->np) fail(ex_s, rel, Ks[iK], iv, "réponse coupée", cnt);
      }
    }
    /* inéquation : un point (loin des racines et des bords) est solution ⇔ il est dans un morceau */
    for (int i = 1; i < 1500; i++) {
      double x = lo + (hi - lo) * (i + 0.37) / 1500;
      int near = 0;
      for (int j = 0; j < g->nr; j++) near |= fabs(x - g->u.t.r[j]) < 1e-4;
      double y = Ev(&T, x);
      if (near || !isfinite(y) || fabs(y - K) < 1e-6 || (f == 2 && fabs(cos(T.a * x + T.b)) < 1e-4)) continue;
      int in = 0;
      for (int j = 0; j < g->np; j++) in |= x >= g->u.t.plo[j] && x <= g->u.t.phi[j];
      if (in != sat(rel, y, K)) { fail(ex_s, rel, Ks[iK], iv, in ? "point compté à tort" : "point oublié", x); break; }
    }
    if (g->np == 12 || g->nr == 16) {} /* (limite du graphique : rien à vérifier) */
  }
  printf("%d cas, %d échecs\n", n_cases, fails);
  return fails != 0;
}
