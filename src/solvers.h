#ifndef SOLVERS_H
#define SOLVERS_H
#include <stddef.h>

#define SOLVER_MAX_FIELDS 6
#define FIELD_LEN 96 /* une liste de 16 valeurs tient dans un champ */
/* Calcul formel sur la calculatrice : place de son arbre dans rn_arena (main.c vérifie que tout tient) */
#define CAS_ARENA_OFFSET 16384
#define CAS_ARENA_BYTES 17408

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
double parse_number(const char *s); /* "3", "-2.5", "1/3", "2e-3" -> double, NAN if invalid */

#endif
