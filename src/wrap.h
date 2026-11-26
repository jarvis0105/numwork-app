#ifndef WRAP_H
#define WRAP_H

enum { WRAP_TEXT, WRAP_HEAD, WRAP_IMPORTANT, WRAP_BULLET, WRAP_DEF, WRAP_EX,
       WRAP_HERO, WRAP_PLOT }; /* posés par l'appli (pas par wrap_text) : HERO sur le résultat unique de « Les réponses »,
                               PLOT sur la ligne « @@G » (le graphique d'un calcul de trigonométrie) */

typedef struct {
  const char *p;
  unsigned short len;
  unsigned char style, indent;
} Line;

int wrap_text(const char *text, int width, Line *lines, int max);
/* Facultatif : dit si un titre de len octets tient sur une ligne (police des titres, à largeur variable).
   NULL : on compte les caractères, comme pour la grande police. */
extern int (*wrap_head_fits)(const char *s, int len);

#endif
