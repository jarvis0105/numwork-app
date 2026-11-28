#ifndef SAVE_H
#define SAVE_H

/* Lit le contenu d'un fichier de la mémoire de la calculatrice : nombre d'octets lus, -1 si absent/indisponible. */
int save_read(const char *name, char *buf, int cap);
/* Écrit (crée ou réécrit sur place, taille identique) : 1 si réussi, 0 sinon. */
int save_write(const char *name, const char *data, int len);

/* Les fichiers de la mémoire (scripts Python, sauvegardes des jeux...) : nom, taille occupée en octets. */
typedef struct { char name[40]; int size; } SaveEntry;
/* Remplit e (au plus max), donne la place occupée et la place totale ; renvoie le nombre de fichiers, -1 si la mémoire
   est introuvable (version d'Epsilon inconnue). */
int save_list(SaveEntry *e, int max, int *used, int *cap);
/* Supprime un fichier : 1 si c'est fait. */
int save_remove(const char *name);

/* Touche Home : retenue pendant que Nova tourne (rn_app_begin), reçue comme l'événement Home,
   puis sortie propre (return rn_app_end(); dans main). Rien à faire dans l'aperçu PC. */
void rn_app_begin(void);
int rn_app_end(void);

#endif
