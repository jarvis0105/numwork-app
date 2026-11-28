/* Fonds en ASCII : onze œuvres du domaine public (tools/art.py), compressées. */
#ifndef ART_H
#define ART_H
#define ART_N 11
#define ART_COLS 64   /* cases de 5 x 8 px, tout l'écran */
#define ART_ROWS 30
#define ART_W2 160    /* le lavis : 2 x 2 px par point, 4 bits par point */
#define ART_H2 120
#define ART_RAW (ART_ROWS * ART_COLS + ART_H2 * ART_W2 / 2) /* une œuvre décompressée : cases, puis lavis */
extern const char art_chars[16];                 /* 0 : rien ; puis de plus en plus dense ; puis 4 traits */
extern const unsigned int art_pal[ART_N][16];    /* 0xRRGGBB */
extern const unsigned int art_ui[ART_N][3];      /* fond, accent, clair : les couleurs de l'appli pour cette œuvre */
extern const unsigned int art_off[ART_N + 1];    /* où commence chaque œuvre dans art_z */
extern const unsigned char art_z[];              /* LZSS (tools/art.py) */
#endif
