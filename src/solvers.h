#ifndef SOLVERS_H
#define SOLVERS_H
#include <stddef.h>

#define SOLVER_MAX_FIELDS 6
#define FIELD_LEN 96 /* une liste de 16 valeurs tient dans un champ */
/* Calcul formel sur la calculatrice : place de son arbre dans rn_arena (main.c vérifie que tout tient) */
#define CAS_ARENA_OFFSET 16384
#define CAS_ARENA_BYTES 17408
/* Données de l'appli qui n'ont pas besoin de survivre à un jeu : dans rn_arena, au-delà du tampon du verre (110 000
   octets, le plus loin que vont l'accueil, le lecteur et le calcul formel). Sans cette place dans l'arène (arena.h),
   elles restent des statiques (de la RAM en plus). main.c les remet à zéro au retour d'un jeu. */
#define SCR_TRIG 110000  /* trig_graph (1 016 o) */
#define SCR_VSLOT 111024 /* valeurs retenues des calculateurs (3 480 o) */
#define SCR_SAVE 114512  /* liste des fichiers de l'écran Mémoire (1 760 o) */
#define SCR_NUM 116280   /* 12 chaînes de 64 o (tmpbuf) */
#define SCR_TXT 117048   /* 4 chaînes de 220 o */
#define SCR_TAB 117928   /* table de saisie : 2 x 16 x 12 o */
#define SCR_END 118312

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
    struct { int nc, nm; float y[2][GR_N], mx[8], my[8]; } c;
    struct { int n0, n, hasL; float u[64], L; } s;
    struct { int np, trig, line; float cx, cy, R, k, px[12], py[12]; double ang[12]; } k;
  } u;
} TrigGraph;
#if defined(PLATFORM_DEVICE) && !defined(REVIA_SIM) && !defined(RN_NO_GAMES)
#include "../games/arena.h"
extern char rn_arena[] __attribute__((aligned(8)));
#if RN_ARENA >= SCR_END
#define SCRATCH_ON 1
#endif
#endif
#ifdef SCRATCH_ON
_Static_assert(sizeof(TrigGraph) <= SCR_VSLOT - SCR_TRIG, "trig_graph trop grand pour sa place");
#define trig_graph (*(TrigGraph *)(void *)(rn_arena + SCR_TRIG))
#else
extern TrigGraph trig_graph;
#endif
/* Après un calcul : le graphique de la réponse quand il aide (parabole, courbes, suite, cercle), ajouté à la sortie. */
void solver_graph(const char *id, const double *v, const char *const *s, Out *o);
const char *trig_pi(double x); /* π/6, -5π/6, ou un décimal */ /* "3", "-2.5", "1/3", "2e-3" -> double, NAN if invalid */

#endif
