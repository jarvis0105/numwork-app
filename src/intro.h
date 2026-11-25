#ifndef INTRO_H
#define INTRO_H
#include <stddef.h>
/* L'intro de NumR (intro.c) : la chrysalide qui s'ouvre et le papillon qui s'envole. Une touche la passe. */
void intro_play(void);
/* (aperçu PC) : une image au temps t (ms) ; 0 quand c'est fini */
size_t intro_scratch_size(void);
void intro_init(void *scratch);
int intro_frame(void *scratch, float t);
#endif
