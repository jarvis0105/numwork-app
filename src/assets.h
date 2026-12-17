/* Généré par tools/assets.py */
#ifndef ASSETS_H
#define ASSETS_H
enum { ICON_HOUSE, ICON_SEARCH, ICON_CALCULATOR, ICON_SIGMA, ICON_BOOK_OPEN, ICON_SETTINGS, ICON_GAMEPAD_2, ICON_CODE, ICON_TRENDING_UP, ICON_FILE_TEXT, ICON_GRADUATION_CAP, ICON_FOLDER, ICON_LIGHTBULB, ICON_HISTORY, ICON_STAR, ICON_CLOCK, ICON_HARD_DRIVE, ICON_INFO, ICON_ROTATE_CCW, ICON_MOON, ICON_NUMR, ICON_COUNT };
/* Archimède : image de base (il explique) et, pour les deux autres expressions, la zone qui change */
enum { GUIDE_EXPLIQUE = 0, GUIDE_ENCOURAGE = 1, GUIDE_ERREUR = 2, GUIDE_W = 40, GUIDE_H = 56 };
typedef struct { unsigned short off; unsigned char size; } IconInfo;
typedef struct { unsigned short off; unsigned char x, y, w, h; } PatchInfo;
typedef struct { unsigned short cp; unsigned char adv; unsigned short off; } TitleGlyph;
typedef struct { const TitleGlyph *glyphs; short count; unsigned char h, base; } GeistFont; /* base : ligne de base */
#define TITLE_H 26 /* hauteur de boîte la plus grande */
extern const unsigned char icon_bits[], title_bits[];
extern const IconInfo icon_info[ICON_COUNT];
extern const unsigned char guide_bits[];
extern const PatchInfo guide_patches[2];
extern const unsigned int guide_palette[];
extern const GeistFont geist_title, geist_card, geist_ui, geist_hero, geist_row, geist_small, geist_body;
extern const int title_comp_count;
extern const unsigned short title_comp[][3];
#endif
