#ifndef CONTENT_H
#define CONTENT_H
#include <stddef.h>

/* Les textes des fiches sont compressés (tools/lz.js) : node_body() les décompresse dans un tampon commun.
   Le texte rendu reste valable jusqu'au prochain appel de node_body(). */
typedef struct {
  const char *title;
  unsigned int zoff;          /* début du texte compressé dans content.c */
  unsigned short rawlen;      /* taille du texte décompressé ; 0 = pas de texte (menu ou calculateur) */
  unsigned short first, count; /* enfants : nodes[first .. first+count-1] */
  const char *solver;         /* id de calculateur ou NULL */
} Node;

extern const Node nodes[];
extern const int node_count;
const char *node_body(const Node *n); /* NULL si la rubrique n'a pas de texte */

/* Index de la recherche (tools/gen.js) : kind 0 = titre de section, 1 = définition (« * Notion : »), 2 = auteur,
   3 = mot d'énoncé d'un calculateur (« ? ... » sous son titre ; la recherche ouvre le calculateur). */
typedef struct {
  const char *name;
  unsigned short node; /* rubrique dont le texte contient la notion */
  unsigned char kind;
} Notion;
extern const Notion notions[];
extern const int notion_count;

#endif
