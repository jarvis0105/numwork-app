#ifndef INTRO_H
#define INTRO_H
#include <stddef.h>
/* L'intro de NumR (intro.c) : « Butterfly » d'Edward Jones (licence MIT), 10 s, une touche la passe.
   mem : intro_scratch_size() octets prêtés (la zone des jeux, libre au lancement). */
void intro_play(void *mem);
/* (aperçu PC) : une image au temps t (ms) ; 0 quand c'est fini */
size_t intro_scratch_size(void);
void intro_init(void *scratch);
int intro_frame(void *scratch, float t);
#endif
