#ifndef WRAP_H
#define WRAP_H

enum { WRAP_TEXT, WRAP_HEAD, WRAP_IMPORTANT, WRAP_BULLET, WRAP_DEF, WRAP_EX,
       WRAP_HERO, WRAP_PLOT, WRAP_TABLE }; /* posés par l'appli (pas par wrap_text) : HERO sur le résultat unique de « Les réponses »,
                               PLOT sur la ligne « @@G » (le graphique d'un calcul),
                               TABLE sur « @@V0 » à « @@V2 » (tableau de variations ou de signes dessiné) */

typedef struct {
  const char *p;
  unsigned short len;
  unsigned char style, indent;
} Line;

int wrap_text(const char *text, int width, Line *lines, int max);
/* Facultatif : dit si un titre de len octets tient sur une ligne (police des titres, à largeur variable).
   NULL : on compte les caractères, comme pour la grande police. */
extern int (*wrap_head_fits)(const char *s, int len);
/* Facultatif : police à largeur variable pour le texte courant. wrap_adv donne la largeur en pixels du caractère en q ;
   width est alors en pixels. wrap_mono dit si la ligne du texte source (son début) garde la police NumWorks (code
   aligné) : on y compte alors les caractères (width / 7). NULL : on compte les caractères partout. */
extern int (*wrap_adv)(const char *q, const char *end);
extern int (*wrap_mono)(const char *line);

#endif
