/* Fonds en ASCII, une œuvre du domaine public par thème (tools/art.py). */
#ifndef ART_H
#define ART_H
#define ART_N 4       /* une par thème : Sombre, Néo-brutal, Terminal, Néon */
#define ART_COLS 64   /* cases de 5 x 8 px, tout l'écran */
#define ART_ROWS 30
#define ART_W2 160    /* le lavis : 2 x 2 px par point, 4 bits par point */
#define ART_H2 120
extern const char art_chars[16];                 /* 0 : rien ; puis de plus en plus dense ; puis 4 traits */
extern const unsigned int art_pal[ART_N][16];    /* 0xRRGGBB */
extern const unsigned char art_cells[ART_N][ART_ROWS * ART_COLS]; /* caractère << 4 | couleur */
extern const unsigned char art_wash[ART_N][ART_H2 * ART_W2 / 2];  /* deux points par octet (gauche en haut) */
#endif
