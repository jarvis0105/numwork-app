/* Fonds de l'accueil en ASCII : La Nuit étoilée (Van Gogh, 1889), L'Ange déchu (Cabanel, 1847). tools/art.py */
#ifndef ART_H
#define ART_H
#define ART_N 2
#define ART_COLS 56   /* cases de 5 x 8 px, à partir de x = 44 (à droite de la barre) */
#define ART_ROWS 28
#define ART_W2 140    /* le lavis : 2 x 2 px par point, 4 bits par point */
#define ART_H2 112
extern const char art_chars[16];                 /* 0 : rien ; puis de plus en plus dense ; puis 4 traits */
extern const unsigned int art_pal[ART_N][16];    /* 0xRRGGBB */
extern const unsigned char art_cells[ART_N][ART_ROWS * ART_COLS]; /* caractère << 4 | couleur */
extern const unsigned char art_wash[ART_N][ART_H2 * ART_W2 / 2];  /* deux points par octet (gauche en haut) */
#endif
