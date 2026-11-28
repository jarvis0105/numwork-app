#ifndef INTRO_H
#define INTRO_H
#include <stddef.h>
#include <stdint.h>
/* L'intro de Nova (intro.c) : « Butterfly » d'Edward Jones (licence MIT), 10 s, une touche la passe.
   mem : intro_scratch_size() octets prêtés (la zone des jeux, libre au lancement). */
void intro_play(void *mem);
#define INTRO_NSCENES 7
void intro_set_scene(int s); /* 0 papillon, 1 méduse, 2 galaxie, 3 cœur, 4 planète, 5 ADN, 6 carpe koï */
/* (aperçu PC) : une image au temps t (ms) ; 0 quand c'est fini */
size_t intro_scratch_size(void);
void intro_init(void *scratch);
int intro_frame(void *scratch, float t);
const uint8_t *intro_glyph(char c); /* un caractère 5 x 7 (une ligne par octet), ou NULL */
#endif
