#ifndef SOLVERS_H
#define SOLVERS_H
#include <stddef.h>

#define SOLVER_MAX_FIELDS 6
#define FIELD_LEN 96 /* une liste de 16 valeurs tient dans un champ */
/* Calcul formel sur la calculatrice : place de son arbre dans rn_arena (main.c vérifie que tout tient) */
#define CAS_ARENA_OFFSET 16384
#define CAS_ARENA_BYTES 17408
/* Données de l'appli qui n'ont pas à survivre à un jeu : dans rn_arena (la zone des jeux), loin après ce que l'appli y
   met déjà (lecteur, calcul formel, texte des fiches : moins de 43 000 octets). main.c le vérifie,
   les remet à zéro au lancement et au retour d'un jeu. Arène trop petite (jeux plus légers) : de simples statiques. */
#define SCR_BASE 110000
#define SCR_TRIG SCR_BASE           /* trig_graph (1 016 o) ; multiples de 8 : il contient des double */
#define SCR_VSLOT (SCR_TRIG + 1024) /* valeurs retenues des calculateurs (3 480 o) */
#define SCR_SAVE (SCR_VSLOT + 3488) /* liste des fichiers de l'écran Mémoire (40 x 44 o) */
#define SCR_NUM (SCR_SAVE + 1760)   /* 12 chaînes de 64 o (tmpbuf) */
#define SCR_TXT (SCR_NUM + 12 * 64) /* 4 chaînes de 220 o (VS) */
#define SCR_TAB (SCR_TXT + 4 * 220) /* table de saisie : 2 x 16 x 12 o */
#define SCR_END (SCR_TAB + 2 * 16 * 12)

typedef struct {
  char *buf;
  size_t cap;
  size_t len;
} Out;

void outf(Out *o, const char *fmt, ...);
size_t fmt(char *b, size_t cap, const char *f, ...); /* voir fmt.c */
void fmt_g(char *out, double x, int sig);

typedef struct {
  const char *id;    /* referenced from content files as "!id" */
  const char *title;
  const char *intro; /* one line shown above the fields */
  int nfields;
  const char *labels[SOLVER_MAX_FIELDS];
  const char *defaults[SOLVER_MAX_FIELDS];
  const char *hints[SOLVER_MAX_FIELDS]; /* aide du champ actif, en bas d'écran */
  /* v[i] = parsed number of field i (NAN if not a number), s[i] = raw text */
  void (*run)(const double *v, const char *const *s, Out *o);
} Solver;

extern const Solver solvers[];
extern const int solver_count;
const Solver *solver_find(const char *id);
void copie_reorder(Out *o); /* place « Pour la copie » juste après « Les réponses » */
double parse_number(const char *s);

/* Le graphique du dernier calcul (la ligne « @@G » de la sortie), fenêtre [lo ; hi] x [ylo ; yhi], graduations xstep, ystep :
   - GR_TRIG : f(x) = A·g(ax + b)^p + B, g = cos (1), sin (2) ou tan (3), comparé à K ; racines et morceaux solutions ;
   - GR_COURBES : une ou deux courbes échantillonnées (97 points de lo à hi), et des points marqués (racines, sommet...) ;
   - GR_SUITE : les points (n ; u(n)) de n0 à n0 + n - 1, et une droite y = L si hasL ;
   - GR_CERCLE : repère orthonormé, un cercle (centre, rayon) et des points ; trig : points repérés par leur angle,
     droite x = k (line 1) ou y = k (line 2). */
enum { GR_TRIG = 1, GR_COURBES, GR_SUITE, GR_CERCLE };
#define GR_N 97
typedef struct {
  int on, kind, f, p, rel, nr, np;
  double A, a, b, B, K, lo, hi, ylo, yhi, xstep, ystep;
  union {
    struct { double r[48], plo[32], phi[32]; } t;
    struct { int nc, nm, nl; float y[2][GR_N], mx[8], my[8], lm, lp[3]; } c; /* nl droites y = lm·x + lp (tangentes parallèles) */
    struct { int n0, n, hasL; float u[64], L; } s;
    struct { int np, trig, line; float cx, cy, R, k, px[12], py[12]; double ang[12]; } k;
  } u;
} TrigGraph;
#if defined(PLATFORM_DEVICE) && !defined(REVIA_SIM) && !defined(REVIA_WEB)
#include "../games/arena.h"
extern char rn_arena[];
#if RN_ARENA >= SCR_END
#define SCRATCH_ON 1
#endif
#endif
#ifdef SCRATCH_ON
_Static_assert(sizeof(TrigGraph) <= SCR_VSLOT - SCR_TRIG, "trig_graph déborde de sa place dans l'arène");
#define trig_graph (*(TrigGraph *)(void *)(rn_arena + SCR_TRIG))
#else
extern TrigGraph trig_graph;
#endif
/* Tableaux dessinés (lignes « @@V0 » à « @@V2 » de la sortie) : kind 1 = variations (x, signe de f'(x), flèches de f),
   kind 2 = signes (x, signe de l'expression). n points (bornes, racines, valeurs interdites), n - 1 morceaux :
   s = 1 / -1 (croissante ou +, décroissante ou -), 2 constante (f' = 0), 0 non définie (hachuré) ;
   z : 0 sous le point ; hole : double barre (valeur interdite) ; y : valeur de f au point (variations). */
#define VT_PTS 8
#define VT_MAX 3
typedef struct {
  int on, kind, n;
  char lab[2][10], x[VT_PTS][12], y[VT_PTS][12];
  signed char s[VT_PTS - 1];
  unsigned char z[VT_PTS], hole[VT_PTS];
} VarTab;
extern VarTab var_tab[VT_MAX];
void var_tab_reset(void);
/* Après un calcul : le graphique de la réponse quand il aide (parabole, courbes, suite, cercle), ajouté à la sortie. */
void solver_graph(const char *id, const double *v, const char *const *s, Out *o);
const char *trig_pi(double x); /* π/6, -5π/6, ou un décimal */ /* "3", "-2.5", "1/3", "2e-3" -> double, NAN if invalid */

#endif
