/* Fonds de l'accueil : neuf œuvres du domaine public (tools/art.py), compressées. */
#ifndef ART_H
#define ART_H
#define ART_N 9
#define ART_W2 160    /* 2 x 2 px par point, 5 bits par point (32 couleurs), agrandi en lissant */
#define ART_H2 120
#define ART_RAW (ART_H2 * ART_W2 * 5 / 8) /* une œuvre décompressée */
extern const unsigned int art_pal[ART_N][32];    /* 0xRRGGBB */
extern const unsigned int art_ui[ART_N][3];      /* fond sombre, (accent), clair : tirés de l'œuvre */
extern const unsigned char art_light[ART_N];     /* clarté moyenne du bas de l'écran (0-255) */
extern const unsigned int art_off[ART_N + 1];    /* où commence chaque œuvre dans art_z */
extern const unsigned char art_z[];              /* LZSS (tools/art.py) */
#endif
