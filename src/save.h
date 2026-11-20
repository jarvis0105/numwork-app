#ifndef SAVE_H
#define SAVE_H

/* Lit le contenu d'un fichier de la mémoire de la calculatrice : nombre d'octets lus, -1 si absent/indisponible. */
int save_read(const char *name, char *buf, int cap);
/* Écrit (crée ou réécrit sur place, taille identique) : 1 si réussi, 0 sinon. */
int save_write(const char *name, const char *data, int len);

#endif
