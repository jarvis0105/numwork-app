/* Nova (RyanNote) : fiches de révision + calculateurs pour NumWorks. Interface (EADK).
   Style : fond blanc bleuté, barre latérale bleu marine, icônes Lucide, titres en Geist, bordures fines.
   Les icônes et la police des titres sont des images 4 bits stockées dans l'appli (src/assets.c) :
   la NumWorks ne sait dessiner que ses deux polices, le reste du texte utilise donc la police de la calculatrice. */
#include <eadk.h>
#include <string.h>
#include <math.h>
#include "content.h"
#include "solvers.h"
#include <stdlib.h>
#include "wrap.h"
#include "save.h"
#include "assets.h"
#include "content_size.h"

#ifdef RN_DISCRET /* ./build.sh discret : pas de nom sous l'icône (une espace : rien de visible) */
const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = " ";
#else
const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Révisions";
#endif
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

/* Couleurs en 0xRRGGBB, converties en RGB565 à l'affichage. */
typedef unsigned int rgb;
static eadk_color_t C(rgb c) {
  return (eadk_color_t)(((c >> 19) & 0x1F) << 11 | ((c >> 10) & 0x3F) << 5 | ((c >> 3) & 0x1F)); }
static rgb mix(rgb a, rgb b, int pct) { /* pct % de a, le reste de b */
  rgb r = 0;
  for (int s = 0; s < 24; s += 8) r |= ((((a >> s) & 0xFF) * pct + ((b >> s) & 0xFF) * (100 - pct)) / 100) << s;
  return r;
}
/* Palette (DESIGN.md) : Cloud #F4F5F7, Silver #E7EBF0, Deep Navy #193451, Blue #4C91C9, Cyan #8DC9DC.
   HI / SH / SH2 : lumière et ombres du relief (1 à 2 px) ; INK : bleu des textes, plus foncé pour rester lisible. */
static rgb BG, CARD, LINE, TEXT, MUTED, RED, ICE, CYAN, BLUE, HOME, HI, SH, SH2, INK, ON; /* ON : texte posé sur le bleu */
static rgb BTN; /* fond du bouton principal (EXE) */
/* Style : forme des cartes et des touches. Doux = relief (DESIGN.md) ; les autres dessinent des aplats (flat_c). */
static int dark_ui;
#define WHITE 0xFFFFFF
#define CALC BLUE

static int is_game(const char *id) { return id && !strncmp(id, "g_", 2); }
#if !defined(REVIA_SIM)
#define GAME_MISSING "! Ce jeu n'est pas dans cette version de l'appli : il s'installe à part, comme une autre appli."
#else
#define GAME_MISSING "! Ce jeu ne tourne que sur la calculatrice, pas dans l'aperçu PC."
#endif
#if defined(REVIA_SIM) || defined(RN_NO_GAMES)
static int game_run(const char *id) { (void)id; return 0; } /* aperçu PC, ou appli construite sans jeux */
#endif
#if !defined(REVIA_SIM) && defined(RN_NO_GAMES) /* sans jeux : la même zone commune, pour le verre, le lecteur et le calcul */
#include "../games/arena.h"
__attribute__((used, externally_visible, aligned(8))) char rn_arena[RN_ARENA];
#elif !defined(REVIA_SIM)
/* Non nul : les jeux se croient dans le lanceur NumPlay et ne vident pas la RAM en sortant. */
__attribute__((used, externally_visible)) const uint8_t numplay_launcher[4] = {1};
#include "../games/arena.h" /* tailles écrites par tools/games.sh */
/* Un seul jeu tourne à la fois : tous partagent cette zone (tools/overlay.js y redirige leur .bss). */
__attribute__((used, externally_visible, aligned(8))) char rn_arena[RN_ARENA];
#define GAME(n) int rn_##n##_main(void); extern char rn_##n##_data[], rn_##n##_data_end[];
#ifdef RN_BSS_g2048
GAME(g2048)
#endif
#ifdef RN_BSS_sudoku
GAME(sudoku)
#endif
#ifdef RN_BSS_blockblast
GAME(blockblast)
#endif
#ifdef RN_BSS_uno
GAME(uno)
#endif
#ifdef RN_BSS_snake
GAME(snake)
#endif
#ifdef RN_BSS_connectfour
GAME(connectfour)
#endif
#ifdef RN_BSS_crossyroad
GAME(crossyroad)
#endif
#ifdef RN_BSS_numdash
GAME(numdash)
#endif
#ifdef RN_BSS_rider
GAME(rider)
#endif
#ifdef RN_BSS_undertale
GAME(undertale)
#endif
#ifdef RN_BSS_snowrider
GAME(snowrider)
#endif
#ifdef RN_BSS_motox3m
GAME(motox3m)
#endif
#ifdef RN_BSS_splash
GAME(splash)
#endif
#ifdef RN_BSS_jetpack
GAME(jetpack)
#endif
#ifdef RN_BSS_stickman
GAME(stickman)
#endif
#ifdef RN_BSS_paperio
GAME(paperio)
#endif
#define ENTRY(id, n) {id, rn_##n##_main, rn_##n##_data, rn_##n##_data_end, RN_BSS_##n}
static int game_run(const char *id) {
  static const struct { const char *id; int (*run)(void); char *data, *data_end; unsigned bss; } g[] = {
#ifdef RN_BSS_g2048
    ENTRY("g_2048", g2048),
#endif
#ifdef RN_BSS_sudoku
    ENTRY("g_sudoku", sudoku),
#endif
#ifdef RN_BSS_blockblast
    ENTRY("g_blockblast", blockblast),
#endif
#ifdef RN_BSS_uno
    ENTRY("g_uno", uno),
#endif
#ifdef RN_BSS_snake
    ENTRY("g_snake", snake),
#endif
#ifdef RN_BSS_connectfour
    ENTRY("g_connectfour", connectfour),
#endif
#ifdef RN_BSS_crossyroad
    ENTRY("g_crossyroad", crossyroad),
#endif
#ifdef RN_BSS_numdash
    ENTRY("g_numdash", numdash),
#endif
#ifdef RN_BSS_rider
    ENTRY("g_rider", rider),
#endif
#ifdef RN_BSS_snowrider
    ENTRY("g_snowrider", snowrider),
#endif
#ifdef RN_BSS_motox3m
    ENTRY("g_motox3m", motox3m),
#endif
#ifdef RN_BSS_splash
    ENTRY("g_splash", splash),
#endif
#ifdef RN_BSS_jetpack
    ENTRY("g_jetpack", jetpack),
#endif
#ifdef RN_BSS_stickman
    ENTRY("g_stickman", stickman),
#endif
#ifdef RN_BSS_paperio
    ENTRY("g_paperio", paperio),
#endif
#ifdef RN_BSS_undertale
    ENTRY("g_undertale", undertale),
#endif
  };
  enum { N = sizeof g / sizeof g[0] };
  static char init[RN_DATA_TOTAL + 4 * N]; /* .data de départ de chaque jeu (taille exacte, écrite par games.sh), gardée avant toute partie */
  static unsigned short off[N + 1];
  static int saved;
  if (!saved) {
    unsigned o = 0;
    for (int i = 0; i < N; i++) {
      unsigned n = (unsigned)(g[i].data_end - g[i].data);
      off[i] = (unsigned short)o;
      memcpy(init + o, g[i].data, n);
      o += (n + 3) & ~3u;
    }
    saved = 1;
  }
  for (int i = 0; i < N; i++)
    if (!strcmp(id, g[i].id)) {
      memcpy(g[i].data, init + off[i], g[i].data_end - g[i].data); /* comme le lanceur NumPlay : chaque partie part de zéro */
      memset(rn_arena, 0, g[i].bss);
      g[i].run();
      for (int k = 0; k < 200 && eadk_keyboard_scan(); k++) eadk_timing_msleep(10); /* OK de "Quitter" ne rouvre pas le jeu */
      return 1;
    }
  return 0;
}
#endif

/* Réglages (en mémoire seulement : l'API des applis NumWorks n'offre pas de stockage). */
static struct { int dark, accent, level, open, spare, art; } S = {0, 0, 0, 0, 0, 0}; /* dark : la couleur du fond (Paramètres : Couleur) ; les autres : réglages retirés, gardés pour la taille du fichier */
#define FOND_N 8 /* les couleurs du fond (Paramètres : Couleur) */
/* Fichier de sauvegarde, visible dans l'appli Python : taille fixe (5 chiffres). */
#define SAVE_NAME "ryannote.py"
static int last_node = -1; /* dernière fiche lue */
static int last_open = -1; /* la dernière fiche ou le dernier calculateur ouvert (« Reprendre », sur l'accueil) */
static const char save_head[] = "\0# RyanNote : tes reglages, garde ce fichier\nr = \"";
/* Toujours 5 caractères (le fichier se réécrit sur place, à taille égale) ; le 5e n'est plus utilisé
   (les anciennes versions y ajoutaient d'autres réglages, ignorés à la lecture). */
static const int save_max[6] = {FOND_N, 2, 4, 3, 6, 3}; /* (fond : 0 oui ; 1 et 2, anciennes valeurs, deviennent 0 et 1) */
static int settings_save(void) {
  char d[sizeof save_head + 16];
  int n = sizeof save_head - 1, v[6] = {S.dark, S.accent, S.level, S.open, S.spare, S.art};
  memcpy(d, save_head, n);
  for (int i = 0; i < 6; i++) d[n++] = i == 5 ? (v[i] ? 'n' : 'o') : (char)((i ? '0' : 'a') + v[i]); /* fond : o (oui) ou n (non) */ /* la couleur en lettre (a-i) */
  d[n++] = '"';
  d[n++] = '\n';
  d[n++] = 0;
  return save_write(SAVE_NAME, d, n);
}
static void settings_load(void) {
  char d[96];
  int n = save_read(SAVE_NAME, d, sizeof d), h = sizeof save_head - 1;
  if (n < h + 5 || memcmp(d + 1, save_head + 1, h - 1)) return; /* absent ou inconnu : réglages d'origine */
  int *v[6] = {&S.dark, &S.accent, &S.level, &S.open, &S.spare, &S.art};
  for (int i = 1; i < (n >= h + 6 && d[h + 5] != '"' ? 6 : 5); i++) { /* (le 6e, le fond, est arrivé plus tard) */
    int x = d[h + i] - '0';
    if (x >= 0 && x < save_max[i]) *v[i] = x;
  }
  if (n >= h + 6 && d[h + 5] != '"') S.art = d[h + 5] == 'n' || d[h + 5] == '2'; /* 'o'/'n' ; avant : 0 Nuit, 1 Ange, 2 aucun */
  else S.art = 0;
  S.accent = S.open = S.art = S.level = 0; /* (pages, chapitres, fond et niveau : réglages retirés) */
  char t = d[h];
  if (t >= 'a' && t < 'a' + FOND_N) S.dark = t - 'a';
  else { /* ancien fichier (11 thèmes en chiffres) : Néo-brutal, Terminal et Néon restent, le reste devient Sombre */
    S.dark = t == '7' ? 1 : t == '8' ? 2 : t == ':' ? 3 : 0;
    S.accent = 0;
  }
}

/* Les couleurs : une par fond (Paramètres : Couleur). L'accueil : du verre sombre sur le fond animé. Les cours,
   calculateurs et réglages : un cahier de brouillon (papier quadrillé), à l'accent de la couleur choisie. */
/* des couleurs pastel : douces sur le fond sombre, assombries juste ce qu'il faut sur le papier (lum_fix) */
static const char *const fond_names[FOND_N] = {"Ciel", "Rose", "Corail", "Pervenche", "Lavande", "Menthe", "Blanc", "Noir"};
static const rgb fond_accent[FOND_N] = {0x8CC3EA, 0xF2A7C3, 0xF39C8E, 0xA3AEF4, 0xC5B3EE, 0x8FDCC6, 0x5B8DEF, 0xC9CFDA}; /* Blanc : accent bleu ; Noir : argent */
#define FOND_I (S.dark < FOND_N ? S.dark : 0)
static rgb deepen(rgb c);
#define FOND_BLANC (FOND_I == 6)
#define FOND_NOIR (FOND_I == 7)
static rgb fond_dark(void) { return FOND_BLANC ? 0xE4E8F0 : FOND_NOIR ? 0x060709 : mix(deepen(fond_accent[FOND_I]), 0x05060C, 42); } /* le fond : la teinte, saturée et sombre (vive, pas grise) */
static int glass_home; /* les rubriques en verre : le fond animé, barre, en-têtes et cartes de verre, pas de touches en bas */
static rgb lum_fix(rgb c, int dark) { /* un accent lisible : assez sombre sur le papier, assez clair sur la nuit */
  int l = ((c >> 16 & 255) * 77 + (c >> 8 & 255) * 150 + (c & 255) * 29) >> 8;
  if (dark && l < 150) return mix(c, 0xFFFFFF, 100 - (150 - l) * 60 / 150);
  if (!dark && l > 110) return mix(c, 0x000000, 100 - (l - 110) * 55 / 145);
  return c;
}
static rgb deepen(rgb c) { /* la même teinte, plus saturée et plus sombre : nette sur le papier */
  float r = (c >> 16 & 255) / 255.0f, g = (c >> 8 & 255) / 255.0f, b = (c & 255) / 255.0f;
  float mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b)), sat = mx > 0 ? (mx - mn) / mx : 0, s2 = fminf(1, sat * 2.4f + 0.25f), v2 = 0.58f;
  float k[3] = {r, g, b};
  rgb out = 0;
  for (int i = 0; i < 3; i++) { /* même ordre des composantes : on étire l'écart au maximum */
    float t = mx > mn ? (k[i] - mn) / (mx - mn) : 1; /* 1 pour la plus forte, 0 pour la plus faible */
    float v = v2 * (1 - s2 + s2 * t);
    out = out << 8 | (rgb)(v * 255 + 0.5f);
  }
  return out;
}
static void apply_theme(void) {
  rgb dk = fond_dark(), acc = fond_accent[FOND_I], li = mix(acc, 0xFFFFFF, 30), acc2;
  if (glass_home && FOND_BLANC) { /* l'accueil sur fond blanc : encre sombre, accent bleu */
    dark_ui = 0;
    BG = dk; CARD = 0xFFFFFF; LINE = 0xC9D1DE; TEXT = 0x1C2233; MUTED = 0x5A6378; RED = 0xD23C3C;
    ICE = mix(acc, 0xFFFFFF, 18); acc2 = mix(acc, TEXT, 55);
  } else if (glass_home) { /* l'accueil : le fond sombre, son accent */
    dark_ui = 1;
    BG = dk; CARD = mix(0xFFFFFF, dk, 8); LINE = mix(0xFFFFFF, dk, 20); TEXT = mix(li, 0xFFFFFF, 18); MUTED = mix(TEXT, dk, 62);
    RED = 0xF08A84; ICE = mix(acc, dk, 22); acc = lum_fix(acc, 1); acc2 = mix(acc, li, 50);
  } else if (FOND_NOIR) { /* pages sur fond Noir : Night (DESIGN.md), l'accent bleu */
    dark_ui = 1;
    BG = 0x111C29; CARD = 0x1B2A3A; LINE = 0x293D52; TEXT = 0xDCE6F0; MUTED = mix(TEXT, BG, 62); RED = 0xF08A84;
    ICE = 0x0C1520; acc = 0x64A9E0; acc2 = 0x76C9DC;
  } else { /* pages : Glacier, une seule surface (fond = cartes) ; la couleur choisie teinte les creux et l'accent */
    dark_ui = 0;
    BG = CARD = 0xEFF3F7; LINE = 0xCED7E7; TEXT = 0x29384A; MUTED = 0x5F6880; RED = 0xD23C3C;
    ICE = mix(acc, BG, 16); acc = deepen(acc); acc2 = mix(acc, TEXT, 55); /* creux pastel, traits et titres profonds */
  }
  if (dark_ui) {
    HI = LINE; SH = mix(0x000000, BG, 45); SH2 = mix(0x000000, BG, 22);
    BLUE = acc; INK = BLUE; CYAN = acc2;
  } else {
    HI = 0xFFFFFF; SH = mix(TEXT, BG, 23); SH2 = mix(TEXT, BG, 11);
    BLUE = acc; INK = mix(acc, TEXT, 68); CYAN = acc2;
  }
  ON = dark_ui ? BG : WHITE;
  BTN = INK;
  HOME = BLUE;
}
static void set_home(int on) { if (glass_home != on) { glass_home = on; apply_theme(); } } /* (l'accueil et les pages n'ont pas les mêmes couleurs) */

#define HEADER_H 26
#define FOOTER_H 20
#define LARGE_W 10
#define SMALL_W 7
#define LINE_H 16
#define CX 0 /* début de la zone de contenu (plus de barre latérale : tout l'écran) */
/* Rayons des coins (voir DESIGN.md) : légèrement arrondis, jamais en capsule. */
#define R_CARD 6  /* cartes, bulles, fenêtres */
#define R_CTRL 5  /* champs, boutons, éléments de liste */
#define R_PILL 4  /* petites étiquettes (touches, pages, En clair) */

/* ---------- Fond de l'accueil : un dégradé fixe de la couleur choisie (calculé, pas d'image stockée) ---------- */
static rgb fond_base(int x, int y) { /* le dégradé : plus clair en haut à gauche, sombre en bas */
  static rgb dk, hi, last; /* (ses deux couleurs, calculées une fois par couleur de fond : deepen coûte cher à chaque pixel) */
  static signed char for_i = -1, last_k = -1; /* (et le dernier mélange : le fond se lit colonne par colonne, k change peu) */
  if (for_i != FOND_I) {
    for_i = (signed char)FOND_I, last_k = -1;
    dk = fond_dark(), hi = FOND_BLANC ? 0xFFFFFF : FOND_NOIR ? 0x24262C : mix(deepen(fond_accent[FOND_I]), fond_accent[FOND_I], 70);
  }
  int k = 62 - y * 46 / 240 - x * 12 / 320; /* % de couleur claire */
  if (k < 0) k = 0;
  if (k != last_k) last_k = (signed char)k, last = mix(hi, dk, k);
  return last;
}
static rgb fond_rgb(int x, int y) { /* la couleur du fond en un pixel */
  if (x < 0 || x >= 320 || y < 0 || y >= 240) return BG;
  return fond_base(x, y);
}
static void art_fill(int x0, int y0, int w, int h) { /* une zone du fond, colonne par colonne */
  if (x0 < 0) w += x0, x0 = 0;
  if (x0 + w > 320) w = 320 - x0;
  if (y0 < 0) h += y0, y0 = 0;
  if (y0 + h > 240) h = 240 - y0;
  if (w <= 0 || h <= 0) return;
  eadk_color_t col[240];
  for (int x = x0; x < x0 + w; x++) {
    for (int y = y0; y < y0 + h; y++) col[y - y0] = C(fond_rgb(x, y));
    eadk_display_push_rect((eadk_rect_t){x, y0, 1, h}, col);
  }
}
static eadk_color_t *row_buf; /* une ligne composée en mémoire (row_y) : fill() y écrit au lieu de l'écran */
static int row_y, row_x0, row_x1;
static void fill(int x, int y, int w, int h, rgb c) {
  if (w <= 0 || h <= 0) return;
  if (row_buf) {
    if (y > row_y || y + h <= row_y) return;
    int a = x < 0 ? 0 : x, e = x + w > 320 ? 320 : x + w;
    for (int i = a; i < e; i++) row_buf[i] = C(c);
    if (a < row_x0) row_x0 = a;
    if (e > row_x1) row_x1 = e;
    return;
  }
  if (glass_home && c == BG) { art_fill(x, y, w, h); return; }
  eadk_display_push_rect_uniform((eadk_rect_t){x, y, w, h}, C(c));
}
/* Rectangle aux coins arrondis, bords lissés sur le fond bg ; corners : 1 = coins du haut, 2 = du bas. */
static void rbox(int x, int y, int w, int h, int r, rgb c, rgb bg, int corners) {
  if (r < 0) r = 0;
  if (w <= 0 || h <= 0) return;
  if (2 * r > h) r = h / 2;
  if (2 * r > w) r = w / 2;
  for (int i = 0; i < r; i++) {
    float dy = r - i - 0.5f, dx = r - sqrtf(r * r - dy * dy);
    int in = (int)dx;
    rgb edge = mix(c, bg, 100 - (int)((dx - in) * 100)); /* pixel du bord, couvert en partie */
    for (int b = 0; b < 2; b++) {
      if (!(corners >> b & 1)) continue;
      int yy = b ? y + h - 1 - i : y + i;
      fill(x + in, yy, 1, 1, edge);
      fill(x + w - 1 - in, yy, 1, 1, edge);
      fill(x + in + 1, yy, w - 2 * in - 2, 1, c);
    }
  }
  int t = corners & 1 ? r : 0, b = corners & 2 ? r : 0;
  fill(x, y + t, w, h - t - b, c);
}
static int is_comb(const char *p) { return (unsigned char)*p == 0xCC || (unsigned char)*p == 0xCD; }
static int clen(const char *p) {
  unsigned char c = (unsigned char)*p;
  return c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
}
static int width_chars(const char *s) {
  int n = 0;
  for (; *s; s += clen(s)) n += !is_comb(s);
  return n;
}

/* Affiche au plus maxc caractères de s[0..len) ; ".." si coupé ; upper = majuscules ASCII. */
static void text_ex(const char *s, int len, int maxc, int x, int y, int large, rgb fg, rgb bg, int upper) {
  static char buf[256];
  if (len < 0) len = (int)strlen(s);
  int i = 0, n = 0, cut = 0;
  while (i < len && i < 250) {
    int comb = is_comb(s + i);
    if (n == maxc && !comb) { cut = 1; break; }
    i += clen(s + i);
    n += !comb;
  }
  if (i > len) i = len;
  memcpy(buf, s, i);
  if (cut && i >= 2) { /* remplace les 2 derniers caractères par ".." */
    int back = 0;
    for (int k = 0; k < 2; k++) {
      do back++; while (((unsigned char)buf[i - back] & 0xC0) == 0x80);
      if (is_comb(buf + i - back)) k--; /* accent : reculer encore */
    }
    i -= back;
    buf[i++] = '.';
    buf[i++] = '.';
  }
  buf[i] = 0;
  if (upper)
    for (char *p = buf; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
  eadk_display_draw_string(buf, (eadk_point_t){x, y}, large, C(fg), C(bg));
}
static void text(const char *s, int len, int maxc, int x, int y, int large, rgb fg, rgb bg) {
  text_ex(s, len, maxc, x, y, large, fg, bg, 0);
}

/* Exposants dessinés en petits caractères 3x5 (la police NumWorks n'a pas ²) : "x^2" -> x². */
/* Petite police 3x5 des exposants : chiffres, signes et les lettres qui apparaissent dans les cours. */
static const char mini_chars[] = "0123456789-nkxap+/bmuyshletciABT,";
static const unsigned char mini_font[][5] = {
  {7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7}, {7, 1, 7, 1, 7}, {5, 5, 7, 1, 1}, {7, 4, 7, 1, 7}, {7, 4, 7, 5, 7},
  {7, 1, 1, 1, 1}, {7, 5, 7, 5, 7}, {7, 5, 7, 1, 7}, {0, 0, 7, 0, 0}, {0, 6, 5, 5, 5}, {4, 5, 6, 5, 5}, {0, 5, 2, 2, 5},
  {0, 3, 5, 5, 3}, {0, 6, 5, 6, 4},
  {0, 2, 7, 2, 0}, {1, 1, 2, 4, 4}, {4, 4, 6, 5, 6}, {0, 7, 7, 5, 5}, {0, 5, 5, 5, 7}, {5, 5, 3, 1, 6}, {0, 3, 4, 1, 6},
  {4, 4, 6, 5, 5}, {6, 2, 2, 2, 7}, {0, 2, 5, 6, 3}, {2, 7, 2, 2, 1}, {0, 3, 4, 4, 3}, {2, 0, 2, 2, 2},
  {2, 5, 7, 5, 5}, {6, 5, 6, 5, 6}, {7, 2, 2, 2, 2}, {0, 0, 0, 2, 4}};

/* Longueur de l'exposant qui suit '^' : "2", "-1", "n", ou un groupe "(n+1)" dessiné sans ses parenthèses.
   0 = laisser tel quel (lettre absente de la petite police, groupe trop long...). */
static int sup_len(const char *p, const char *end) {
  const char *q = p;
  if (q < end && *q == '(') { /* groupe : (n+1), (-2x), (1/12)... au plus 8 caractères */
    for (q = p + 1; q < end && q - p <= 9 && *q != ')'; q++)
      if (*q != ' ' && !strchr(mini_chars, *q)) return 0;
    return q < end && *q == ')' && q > p + 1 ? (int)(q - p + 1) : 0;
  }
  if (q < end && *q == '-') q++;
  if (q < end && *q >= '0' && *q <= '9') { while (q < end && *q >= '0' && *q <= '9') q++; return (int)(q - p); } /* (r²h, cos²(x) : le chiffre seul) */
  else if (q < end && *q >= 'a' && *q <= 'z' && strchr(mini_chars, *q)) q++;
  else return 0;
  if (q < end && ((*q >= 'a' && *q <= 'z') || (*q >= '0' && *q <= '9') || *q == '(')) return 0; /* (e^xy : ambigu, laissé tel quel) */
  return (int)(q - p);
}

static int width_n(const char *s, int len) {
  int n = 0;
  for (const char *p = s; p < s + len; p += clen(p)) n += !is_comb(p);
  return n;
}

/* ∩ ∪ ⊂ écrits en UTF-8 : 2, 3, 4 (comme les codes des fiches), 0 sinon */
static int set_sign(const char *p, const char *end) {
  if (end - p < 3 || (unsigned char)p[0] != 0xE2) return 0;
  unsigned char b = (unsigned char)p[1], c = (unsigned char)p[2];
  return b == 0x88 && c == 0xA9 ? 2 : b == 0x88 && c == 0xAA ? 3 : b == 0x8A && c == 0x82 ? 4 : 0;
}
/* Texte avec exposants et ≠ dessinés ; la ligne doit déjà tenir dans l'écran. */
static void text_rich(const char *s, int len, int x, int y, int large, rgb fg, rgb bg) {
  int cw = large ? LARGE_W : SMALL_W, sc = large ? 2 : 1, h = large ? 12 : 8;
  const char *end = s + len, *seg = s, *p = s;
#define FLUSH() do { if (p > seg) { text(seg, (int)(p - seg), 99, x, y, large, fg, bg); x += width_n(seg, (int)(p - seg)) * cw; } } while (0)
  while (p < end) {
    int k;
    if (*p == '^' && (k = sup_len(p + 1, end)) > 0) {
      FLUSH();
      fill(x, y, (k + 1) * 4 * sc, large ? 18 : 14, bg); /* fond sous l'exposant */
      for (int i = 1; i <= k; i++) {
        if (p[i] == '(' || p[i] == ')') continue; /* groupe : sans les parenthèses */
        if (p[i] == ' ') { x += 2 * sc; continue; }
        const char *g = strchr(mini_chars, p[i]);
        for (int r = 0; r < 5; r++)
          for (int b = 0; b < 3; b++)
            if (mini_font[g - mini_chars][r] >> (2 - b) & 1) fill(x + b * sc, y + sc + r * sc, sc, sc, fg);
        x += 4 * sc;
      }
      x += large ? 3 * sc : sc;
      p += k + 1;
      seg = p;
    } else if ((*p >= 2 && *p <= 4) || (k = set_sign(p, end)) > 0) { /* ∩ ∪ ⊂ : absents de la police, dessinés au trait */
      int sign = *p >= 2 && *p <= 4 ? *p : k; /* (codes 2 à 4 dans les fiches ; en UTF-8 dans les réponses des calculateurs) */
      FLUSH();
      text(" ", 1, 1, x, y, large, fg, bg);
      int l = x + sc, r = x + cw - 2 * sc, t = y + (large ? 5 : 4), b = y + (large ? 14 : 11);
      if (sign == 2) { fill(l, t + sc, sc, b - t - sc, fg); fill(r, t + sc, sc, b - t - sc, fg); fill(l + sc, t, r - l - sc, sc, fg); }
      else if (sign == 3) { fill(l, t, sc, b - t - sc, fg); fill(r, t, sc, b - t - sc, fg); fill(l + sc, b - sc, r - l - sc, sc, fg); }
      else { fill(l, t + sc, sc, b - t - 2 * sc, fg); fill(l + sc, t, r - l, sc, fg); fill(l + sc, b - sc, r - l, sc, fg); }
      x += cw;
      p += *p >= 2 && *p <= 4 ? 1 : 3;
      seg = p;
    } else if (*p == '_' && p + 1 < end && p[1] >= 'A' && p[1] <= 'Z' && strchr(mini_chars, p[1])) { /* indice : P_A(B), P_Ā(B) */
      FLUSH();
      int bar = p + 3 < end && (unsigned char)p[2] == 0xCC && ((unsigned char)p[3] == 0x85 || (unsigned char)p[3] == 0x84);
      const char *g = strchr(mini_chars, p[1]);
      int y0 = y + (large ? 8 : 7);
      fill(x, y, 5 * sc, large ? 18 : 14, bg);
      for (int r = 0; r < 5; r++)
        for (int b = 0; b < 3; b++)
          if (mini_font[g - mini_chars][r] >> (2 - b) & 1) fill(x + sc + b * sc, y0 + r * sc, sc, sc, fg);
      if (bar) fill(x + sc, y0 - 2 * sc, 3 * sc, sc, fg);
      x += 5 * sc;
      p += bar ? 4 : 2;
      seg = p;
    } else if (*p == '!' && p + 1 < end && p[1] == '=') {
      FLUSH();
      text("=", 1, 1, x, y, large, fg, bg);
      for (int t = 0; t < h; t++) fill(x + cw * 3 / 4 - t * cw / 2 / h, y + (large ? 3 : 2) + t, sc, 1, fg);
      x += cw;
      p += 2;
      seg = p;
    } else p += clen(p);
  }
  FLUSH();
#undef FLUSH
}


/* Relief doux (DESIGN.md) dans le rectangle (x, y, w, h), sur le fond bg.
   mode 0 : surélevé (lumière 1 px en haut à gauche, ombre 2 px en bas à droite) ;
   mode 1 : enfoncé (ombre 2 px en haut à gauche, lumière 1 px en bas à droite) ; mode 2 : enfoncé et choisi (anneau bleu 1 px).
   corners : 1 = haut, 2 = bas (cartes de fiche découpées ligne par ligne). */
static void soft_c(int x, int y, int w, int h, int r, int mode, rgb face, rgb bg, int corners) {
  int t = corners & 1, b = corners >> 1 & 1;
  if (mode == 0 && r >= 1) { /* (rapide : les coins comme d'habitude, le milieu en 3 aplats ; chaque pixel une seule fois) */
    int ht = t ? 2 * r + 1 : 0, hb = b ? 2 * r + 4 : 0;
    if (h > ht + hb) {
      if (ht) { soft_c(x, y, w, ht, r, 3, face, bg, 1); }
      if (hb) { soft_c(x, y + h - hb, w, hb, r, 3, face, bg, 2); }
      int ym = y + ht, hm = h - ht - hb;
      eadk_display_push_rect_uniform((eadk_rect_t){x, ym, 1, hm}, C(HI));
      eadk_display_push_rect_uniform((eadk_rect_t){x + 1, ym, w - 2, hm}, C(face));
      eadk_display_push_rect_uniform((eadk_rect_t){x + w - 1, ym, 1, hm}, C(SH));
      return;
    }
  }
  if ((mode == 1 || mode == 2) && r >= 1 && w > 8) { /* enfoncé, même principe : coins au détail, le milieu en colonnes (5 couches empilées sinon) */
    int ht = t ? 2 * r + 2 : 0, hb = b ? 2 * r + 2 : 0;
    if (h > ht + hb) {
      if (ht) soft_c(x, y, w, ht, r, mode, face, bg, 1);
      if (hb) soft_c(x, y + h - hb, w, hb, r, mode, face, bg, 2);
      int ym = y + ht, hm = h - ht - hb, ring = mode == 2;
      if (ring) { eadk_display_push_rect_uniform((eadk_rect_t){x, ym, 1, hm}, C(BLUE)); eadk_display_push_rect_uniform((eadk_rect_t){x + w - 1, ym, 1, hm}, C(BLUE)); x++, w -= 2; }
      eadk_display_push_rect_uniform((eadk_rect_t){x, ym, 1, hm}, C(SH));
      eadk_display_push_rect_uniform((eadk_rect_t){x + 1, ym, 1, hm}, C(SH2));
      eadk_display_push_rect_uniform((eadk_rect_t){x + 2, ym, w - 3, hm}, C(face));
      eadk_display_push_rect_uniform((eadk_rect_t){x + w - 1, ym, 1, hm}, C(HI));
      return;
    }
  }
  if (!glass_home && !row_buf && x >= 0 && x + w <= 320) { /* les couches empilées, composées ligne par ligne : chaque pixel envoyé une fois */
    eadk_color_t row[320];
    for (int j = y; j < y + h; j++) {
      row_buf = row, row_y = j, row_x0 = 320, row_x1 = 0;
      soft_c(x, y, w, h, r, mode, face, bg, corners);
      row_buf = NULL;
      if (row_x1 > row_x0) eadk_display_push_rect((eadk_rect_t){row_x0, j, row_x1 - row_x0, 1}, row + row_x0);
    }
    return;
  }
  if (mode == 0 || mode == 3) { /* tranche 3D de 3 px en bas (deux sombres, une claire), ombre 1 px à droite */
    rbox(x, y, w, h, r, SH2, bg, corners);
    rbox(x, y, w, h - b, r, SH, bg, corners);
    rbox(x, y, w, h - 2 * b, r, SH, bg, corners);
    rbox(x, y, w - 1, h - 3 * b, r, HI, bg, corners);
    rbox(x + 1, y + t, w - 2, h - t - 3 * b, r - 1, face, HI, corners);
  } else {
    if (mode == 2) { /* choisi : anneau bleu de 1 px, le creux à l'intérieur */
      rbox(x, y, w, h, r, BLUE, bg, corners);
      bg = BLUE; x++; w -= 2;
      if (t) { y++; h--; }
      if (b) h--;
      r--;
    }
    rbox(x, y, w, h, r, HI, bg, corners);
    rbox(x, y, w - 1, h - b, r, SH, bg, corners);
    rbox(x + 1, y + t, w - 2, h - t - b, r - 1, SH2, SH, corners);
    rbox(x + 2, y + 2 * t, w - 3, h - 2 * t - b, r - 1, face, SH2, corners);
  }
}
static void soft(int x, int y, int w, int h, int r, int mode, rgb face, rgb bg) { soft_c(x, y, w, h, r, mode, face, bg, 3); }
/* Bouton principal : bleu, légèrement surélevé (lumière et ombre d'un pixel). */
static void button(int x, int y, int w, int h, rgb bg) {
  rbox(x, y, w, h, R_CTRL, SH, bg, 3);
  rbox(x, y, w - 1, h - 1, R_CTRL, mix(0xFFFFFF, INK, 30), bg, 3);
  rbox(x + 1, y + 1, w - 2, h - 2, R_CTRL - 1, INK, INK, 3);
}
/* Chevron fin : dir 1 = vers la droite, -1 = vers la gauche ; hauteur 9 px. */
static void chevron(int x, int y, int dir, rgb c) {
  for (int t = 0; t < 5; t++) {
    int dx = dir > 0 ? t : 4 - t;
    fill(x + dx, y + t, 2, 1, c);
    fill(x + dx, y + 8 - t, 2, 1, c);
  }
}

/* ---------- Icônes Lucide (4 bits d'alpha) : une ligne envoyée à la fois, 48 pixels de tampon au plus ---------- */
static void ramp16(eadk_color_t *ramp, rgb fg, rgb bg) {
  for (int k = 0; k < 16; k++) ramp[k] = C(mix(fg, bg, k * 100 / 15));
}
static void icon(int id, int x0, int y0, rgb fg, rgb bg) {
  int s = icon_info[id].size;
  const unsigned char *b = icon_bits + icon_info[id].off;
  eadk_color_t ramp[16], row[48];
  ramp16(ramp, fg, bg);
  for (int y = 0; y < s; y++) {
    for (int x = 0; x < s; x++) {
      int i = y * s + x;
      row[x] = ramp[(b[i >> 1] >> (i & 1 ? 0 : 4)) & 15];
    }
    eadk_display_push_rect((eadk_rect_t){x0, y0 + y, s, 1}, row);
  }
}

/* ---------- Texte en Geist : SemiBold 15 (en-têtes), SemiBold 13 (titres de carte), Medium 11 (touches, libellés) ---------- */
static unsigned utf8_next(const char **s, const char *end) {
  const unsigned char *p = (const unsigned char *)*s;
  unsigned c = *p;
  int n = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
  if (*s + n > end) n = (int)(end - *s);
  if (n > 1) { c &= 0xFF >> (n + 1); for (int i = 1; i < n; i++) c = c << 6 | (p[i] & 0x3F); }
  *s += n;
  return c;
}
/* Caractère suivant d'un titre : lettre + accent combinant -> lettre accentuée ; "^2" -> "²". */
static unsigned title_cp(const char **s, const char *end) {
  if (**s == '!' && *s + 1 < end && (*s)[1] == '=') { *s += 2; return 0x2260; } /* ≠ : absent de Geist -> police NumWorks */
  if (**s == '^' && *s + 1 < end && ((*s)[1] == '2' || (*s)[1] == '3')) { unsigned c = (*s)[1] == '2' ? 0xB2 : 0xB3; *s += 2; return c; }
  unsigned c = utf8_next(s, end);
  while (*s < end && ((unsigned char)**s == 0xCC || (unsigned char)**s == 0xCD)) {
    unsigned m = utf8_next(s, end);
    for (int i = 0; i < title_comp_count; i++)
      if (title_comp[i][0] == c && title_comp[i][1] == m) { c = title_comp[i][2]; break; }
  }
  return c;
}
#define F_TITLE (&geist_title)
#define F_CARD (&geist_card)
#define F_UI (&geist_ui)
#define F_HERO (&geist_hero) /* chiffres seulement */
static int title_glyph(const GeistFont *f, unsigned cp) {
  for (int i = 0; i < f->count; i++) if (f->glyphs[i].cp == cp) return i;
  return -1;
}
/* Largeur en pixels, ou -1 si un caractère manque dans Geist (on prend alors la police NumWorks). */
static int geist_width(const GeistFont *f, const char *s, int len) {
  if (len < 0) len = (int)strlen(s);
  const char *end = s + len;
  int w = 0;
  while (s < end) {
    int g = title_glyph(f, title_cp(&s, end));
    if (g < 0) return -1;
    w += f->glyphs[g].adv;
  }
  return w;
}
static int title_width(const char *s, int len) { return geist_width(F_TITLE, s, len); }
/* Les glyphes Geist, niveaux de 0 à 15 sur 4 bits, compressés : un 0 suivi de n vaut n + 1 zéros (tools/assets.py). */
typedef struct { const unsigned char *b; int i, run; } NibRd;
static int nib_get(NibRd *r) {
  if (r->run) { r->run--; return 0; }
  int v = r->b[r->i >> 1] >> (r->i & 1 ? 0 : 4) & 15;
  r->i++;
  if (!v) { r->run = r->b[r->i >> 1] >> (r->i & 1 ? 0 : 4) & 15; r->i++; }
  return v;
}
/* y : haut d'une boîte d'en-tête (18 px, ligne de base à 14) ; les petites tailles se posent sur la même ligne de base. */
static void title_glyph_draw(const GeistFont *f, int g, int x, int y, const eadk_color_t *ramp) {
  eadk_color_t px[24 * TITLE_H];
  const TitleGlyph *gl = &f->glyphs[g];
  int w = gl->adv;
  if (w > 24) w = 24;
  NibRd rd = {title_bits + gl->off, 0, 0};
  for (int i = 0; i < gl->adv * f->h; i++) {
    int xx = i % gl->adv, a = nib_get(&rd);
    if (xx < w) px[(i / gl->adv) * w + xx] = ramp[a];
  }
  eadk_display_push_rect((eadk_rect_t){x, y + 14 - f->base, w, f->h}, px);
}
/* Texte Geist de len octets (-1 = jusqu'au bout) en x, y ; coupé avec ".." au-delà de maxw pixels. Renvoie la largeur.
   Un caractère absent de Geist : tout le texte passe en police NumWorks (grande pour F_TITLE et F_CARD, petite pour F_UI). */
static int geist_text(const GeistFont *f, const char *s, int len, int x, int y, int maxw, rgb fg, rgb bg) {
  if (len < 0) len = (int)strlen(s);
  int w = geist_width(f, s, len);
  if (w < 0) { /* repli : police de la calculatrice, avec exposants dessinés */
    int large = f == F_TITLE || f == F_HERO || f == F_CARD, cw = large ? LARGE_W : SMALL_W, maxc = maxw / cw;
    if (!large) y += 3; /* petite police (base à 11 px) : même ligne de base */
    if (width_n(s, len) <= maxc) { text_rich(s, len, x, y, large, fg, bg); return width_n(s, len) * cw; }
    text(s, len, maxc, x, y, large, fg, bg);
    return maxc * cw;
  }
  eadk_color_t ramp[16];
  ramp16(ramp, fg, bg);
  const char *p = s, *end = s + len;
  int dot = title_glyph(f, '.'), dw = 2 * f->glyphs[dot].adv, x0 = x;
  while (p < end) {
    int g = title_glyph(f, title_cp(&p, end));
    if (w > maxw && x - x0 + f->glyphs[g].adv + dw > maxw) { /* plus de place : ".." */
      title_glyph_draw(f, dot, x, y, ramp);
      title_glyph_draw(f, dot, x + dw / 2, y, ramp);
      return x + dw - x0;
    }
    title_glyph_draw(f, g, x, y, ramp);
    x += f->glyphs[g].adv;
  }
  return x - x0;
}
/* Largeur d'un libellé en Geist 11, ou en petite police NumWorks si un caractère manque. */
static int ui_width(const char *s) {
  int w = geist_width(F_UI, s, -1);
  return w >= 0 ? w : width_chars(s) * SMALL_W;
}
static int title_text(const char *s, int len, int x, int y, int maxw, rgb fg, rgb bg) {
  return geist_text(F_TITLE, s, len, x, y, maxw, fg, bg);
}

/* Texte en petite police sur au plus maxc caractères ; trop long : coupé à la fin d'un mot, avec "..." */
static void text_words(const char *s, int maxc, int x, int y, rgb fg, rgb bg) {
  if (width_chars(s) <= maxc) { text(s, -1, maxc, x, y, 0, fg, bg); return; }
  char b[96];
  int n = 0, cut = 0, w = 0;
  for (const char *p = s; *p && n < (int)sizeof b - 5; ) {
    int l = clen(p);
    if (!is_comb(p)) { if (w == maxc - 3) break; w++; }
    if (*p == ' ') cut = n;
    memcpy(b + n, p, l);
    n += l;
    p += l;
  }
  if (cut > n / 2) n = cut; /* on ne coupe au mot que si on garde plus de la moitié */
  while (n && strchr(" ,;:", b[n - 1])) n--; /* pas de « signe,... » */
  strcpy(b + n, "...");
  text(b, -1, maxc, x, y, 0, fg, bg);
}
/* Petite étiquette arrondie (pages, « En clair ») : creux discret. Renvoie sa largeur. */
static int pill(const char *s, int x, int y, rgb fg, rgb bg, rgb under) {
  int w = width_chars(s) * SMALL_W + 10;
  rbox(x, y, w, 16, R_PILL, bg, under, 3);
  text(s, -1, 20, x + 5, y + 1, 0, fg == BLUE ? INK : fg, bg);
  return w;
}
/* Touche du clavier, dessinée comme une petite touche en relief (barre du bas). */
static int keycap(const char *s, int x, int y, rgb under) {
  int w = ui_width(s) + 10;
  soft(x, y, w, 17, R_PILL, 0, CARD, under);
  geist_text(F_UI, s, -1, x + 5, y - 2, w, INK, CARD);
  return w;
}
/* En-tête des écrans plein écran (fiche, calculateur) : retour, titre en Geist, position à droite ;
   bar_star : une étoile (la fiche est dans les favoris) avant la position. */
#define GOLD 0xE0A21B
static int bar_star;
static int cur_node; /* (définis avec les favoris, plus bas) */
static int fav_index(int idx);
static void fav_toggle(int idx);
static void top_bar(const char *title, const char *right) {
  fill(0, 0, 320, HEADER_H - 2, BG);
  fill(0, HEADER_H - 2, 320, 1, SH2);
  fill(0, HEADER_H - 1, 320, 1, HI);
  chevron(10, 8, -1, INK);
  int rw = right ? width_chars(right) * SMALL_W + 10 : 0, sw = bar_star ? 22 : 0;
  title_text(title, -1, 24, 4, 320 - 24 - rw - sw - 14, TEXT, BG);
  if (bar_star) icon(ICON_STAR, 312 - rw - (right ? 22 : 18), 4, GOLD, BG);
  if (right) pill(right, 312 - rw, 5, INK, ICE, BG);
}

/* Barre du bas : paires (touche, action) en pastilles ; primary = bouton bleu à droite (ou NULL). */
static void glass_footer(const char *const *items, int n);
static void footer_at(int x0, const char *const *items, int n, const char *primary) {
  int y = 240 - FOOTER_H;
  if (glass_home && !primary) { glass_footer(items, n); return; }
  fill(x0, y, 320 - x0, FOOTER_H, BG);
  fill(x0, y, 320 - x0, 1, SH2);
  fill(x0, y + 1, 320 - x0, 1, HI);
  int x = x0 + (primary ? 4 : 8);
  for (int i = 0; i < n; i++) {
    x += keycap(items[2 * i], x, y + 2, BG) + 4;
    geist_text(F_UI, items[2 * i + 1], -1, x, y, 80, MUTED, BG);
    x += ui_width(items[2 * i + 1]) + (primary ? 9 : 13);
  }
  if (primary) { /* bouton principal : bleu en relief ; « EXE » en petit, l'action en Geist 13 blanc */
    const char *act = primary, *key = NULL;
    if (!strncmp(primary, "EXE ", 4)) { key = "EXE"; act = primary + 4; }
    int kw = key ? ui_width(key) + 5 : 0, tw = geist_width(F_CARD, act, -1);
    int w = kw + (tw > 0 ? tw : width_chars(act) * LARGE_W) + 16;
    button(317 - w, y + 2, w, 18, BG);
    if (key) geist_text(F_UI, key, -1, 325 - w, y + 1, kw, mix(ON, BTN, 62), BTN);
    geist_text(F_CARD, act, -1, 325 - w + kw, y + 2, w - 16 - kw, ON, BTN);
  }
}

#define EVENT_NONE ((eadk_event_t)216) /* Ion::Events::None : délai écoulé sans touche */
#define EVENT_HOME ((eadk_event_t)6)   /* Ion::Events::Home, quand Epsilon la retient pour Nova */
#define EVENT_ONOFF ((eadk_event_t)8)  /* Ion::Events::OnOff : on quitte proprement avant que la calculatrice s'éteigne */
#ifndef REVIA_WEB
static void *quit_jmp[5]; /* Home : retour direct dans main, qui quitte proprement (setjmp de GCC, sans libc) */
#endif
/* Attend une touche ; Home (retenue par Epsilon) fait quitter Nova. timeout < 0 : sans limite. */
static eadk_event_t wait_event(int32_t timeout) {
  for (;;) {
    int32_t t = timeout >= 0 && timeout < 100 ? timeout : 100;
    eadk_event_t e = eadk_event_get(&t);
#ifndef REVIA_WEB /* (navigateur : pas de touche Home, et pas de setjmp en WebAssembly) */
    if (e == EVENT_HOME || e == EVENT_ONOFF) __builtin_longjmp(quit_jmp, 1); /* comme le lanceur NumPlay */
#endif
    if (e != EVENT_NONE) return e;
    if (timeout >= 0 && (timeout -= 100) <= 0) return EVENT_NONE;
  }
}
static eadk_event_t next_event(void) { return wait_event(-1); }

static int event_digit(eadk_event_t e) {
  static const eadk_event_t d[10] = {eadk_event_zero, eadk_event_one, eadk_event_two, eadk_event_three, eadk_event_four,
                                     eadk_event_five, eadk_event_six, eadk_event_seven, eadk_event_eight, eadk_event_nine};
  for (int i = 0; i < 10; i++) if (d[i] == e) return i;
  return -1;
}

/* ---------- Barre latérale : les rubriques ---------- */

static const struct { const char *label, *desc, *node; unsigned char icon; } sections[6] = {
  {"Accueil", "Vue générale et accès rapide", NULL, ICON_HOUSE},
  {"Solveur", "Calculs expliqués pas à pas", "Solveur", ICON_CALCULATOR},
  {"Matières", "Les cours, matière par matière", "Matières", ICON_SIGMA},
  {"Jeux", "Une pause entre deux révisions", "Jeux", ICON_GAMEPAD_2},
  {"Paramètres", "Personnalisation et préférences", "Paramètres", ICON_SETTINGS}};
#define NSEC 5
#define SEC_GAMES 3
#define SEC_SETTINGS (NSEC - 1) /* Paramètres : dernière rubrique */
static int sec_node[NSEC], games_node = -1;
static int root_child(const char *title) {
  for (int i = 0; i < nodes[0].count; i++)
    if (!strcmp(nodes[nodes[0].first + i].title, title)) return nodes[0].first + i;
  return -1;
}
static void sections_init(void) {
  for (int i = 0; i < NSEC; i++) sec_node[i] = sections[i].node ? root_child(sections[i].node) : -1;
  games_node = root_child("Jeux");
}

/* Barre latérale : gris très clair, séparée par un pli (ombre + lumière) ; rubrique choisie : touche enfoncée. */
/* ---------- Verre (« liquid glass ») sur le fond animé de l'accueil ----------
   Un élément (la barre, un bouton) se compose dans un tampon : le fond dessous, une teinte sombre, un reflet
   plus clair en haut, des bords lumineux ; puis icônes et texte, mélangés pixel par pixel ; puis il part à l'écran.
   Sur la calculatrice, le tampon est la zone des jeux (libre à l'accueil). */
#define CV_MAX 27500 /* le plus grand élément : le cadre des idées de la recherche (260 x 100 = 26 000) */
#if defined(REVIA_SIM)
static rgb cv_buf[CV_MAX];
#define CV ((rgb *)cv_buf)
#else
#define CV ((rgb *)(void *)rn_arena)
_Static_assert(CV_MAX * 4 <= RN_ARENA, "le tampon du verre doit tenir dans rn_arena");
#endif
static int cvx, cvy, cvw, cvh;
static rgb glass_under(int x, int y) { /* le fond sous le verre (déjà doux : pas besoin de flou) */
  return fond_rgb(x, y);
}
static void cv_begin(int x, int y, int w, int h) { /* le fond sous l'élément (colonne par colonne : les rubans une fois par colonne) */
  if (w * h > CV_MAX) h = CV_MAX / w;
  cvx = x, cvy = y, cvw = w, cvh = h;
  for (int i = 0; i < w; i++) for (int j = 0; j < h; j++) CV[j * w + i] = fond_rgb(x + i, y + j);
}
static void cv_end(void) {
  eadk_color_t row[320];
  for (int j = 0; j < cvh; j++) {
    for (int i = 0; i < cvw; i++) row[i] = C(CV[j * cvw + i]);
    eadk_display_push_rect((eadk_rect_t){cvx, cvy + j, cvw, 1}, row);
  }
}
static void cv_mix(int x, int y, rgb c, int pct) { /* pct % de c sur le pixel */
  int i = x - cvx, j = y - cvy;
  if (i < 0 || j < 0 || i >= cvw || j >= cvh || pct <= 0) return;
  rgb *p = &CV[j * cvw + i];
  *p = pct >= 100 ? c : mix(c, *p, pct);
}
/* Une plaque de verre arrondie, façon « liquid glass ». tint : sa teinte, k : la force de la teinte (en %), rim : le bord.
   - réfraction : près des bords, (retirée : le fond est déjà doux) ;
   - flou : inutile, le fond est déjà doux (glass_under) ;
   - reflets : un dégradé clair en haut, une traînée lumineuse en diagonale, un liseré vif en haut à gauche ;
   - profondeur : le bas de la plaque s'assombrit un peu, son bord du bas est plus sombre que celui du haut. */
static float sd_rrect(float px, float py, float w, float h, float r) { /* distance signée au rectangle arrondi */
  float dx = fabsf(px - w / 2) - (w / 2 - r), dy = fabsf(py - h / 2) - (h / 2 - r);
  float ox = dx > 0 ? dx : 0, oy = dy > 0 ? dy : 0, in = dx > dy ? dx : dy;
  return sqrtf(ox * ox + oy * oy) + (in < 0 ? in : 0) - r;
}
static void cv_glass(int x, int y, int w, int h, int r, rgb tint, int k, rgb rim) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      float sd = sd_rrect(i + 0.5f, j + 0.5f, (float)w, (float)h, (float)r);
      if (sd > 0.5f) continue;
      int cover = sd < -0.5f ? 100 : (int)((0.5f - sd) * 100);
      float e = -sd; /* profondeur sous le bord, en pixels */
      rgb g = k >= 100 ? tint : mix(tint, glass_under(x + i, y + j), k); /* (flou propre : ni lentille ni traînée) */
      float fy = (float)j / (h > 1 ? h - 1 : 1);
      int sheen = fy < 0.45f ? (int)((0.45f - fy) * 40) : 0; /* reflet du haut : 18 % au bord, rien à mi-hauteur */
      if (sheen > 0) g = mix(0xFFFFFF, g, sheen);
      if (fy > 0.7f) g = mix(0x000000, g, (int)((fy - 0.7f) * 30)); /* profondeur : le bas un peu plus sombre */
      if (e < 1.6f) g = fy < 0.5f ? mix(rim, g, 70) : mix(mix(rim, 0x000000, 40), g, 35); /* liseré : vif en haut, sombre en bas */
      else if (e < 3.2f && fy < 0.5f) g = mix(0xFFFFFF, g, 12);                           /* lueur juste sous le liseré */
      cv_mix(x + i, y + j, g, cover);
    }
}
/* La tranche 3D d'une plaque (x, y, w, h, rayon r), visible sous elle sur depth px : couleur c, de pct0 % (en haut)
   à pct1 % (en bas) sur ce qui est dessous. À dessiner avant la plaque ; on ne touche pas à la plaque elle-même. */
static void cv_slab(int x, int y, int w, int h, int r, int depth, rgb c, int pct0, int pct1) {
  for (int j = h - r - 1; j < h + depth; j++)
    for (int i = 0; i < w; i++) {
      if (j >= 0 && j < h && sd_rrect(i + 0.5f, j + 0.5f, (float)w, (float)h, (float)r) <= -0.5f) continue; /* (sous la plaque) */
      int best = 0; /* la couche la plus haute qui couvre ce pixel en entier, sinon la meilleure couverture partielle */
      for (int d = 1; d <= depth; d++) {
        float sd = sd_rrect(i + 0.5f, j - d + 0.5f, (float)w, (float)h, (float)r);
        if (sd > 0.5f) continue;
        int pct = depth > 1 ? pct0 + (pct1 - pct0) * (d - 1) / (depth - 1) : pct0, v = sd < -0.5f ? pct : (int)(pct * (0.5f - sd));
        if (sd < -0.5f) { best = v; break; }
        if (v > best) best = v;
      }
      if (best > 0) cv_mix(x + i, y + j, c, best);
    }
}
static void cv_icon(int id, int x, int y, rgb fg) {
  int sz = icon_info[id].size;
  const unsigned char *b = icon_bits + icon_info[id].off;
  for (int j = 0; j < sz; j++)
    for (int i = 0; i < sz; i++) {
      int k = j * sz + i, a = (b[k >> 1] >> (k & 1 ? 0 : 4)) & 15;
      if (a) cv_mix(x + i, y + j, fg, a * 100 / 15);
    }
}
static int cv_text(const GeistFont *f, const char *s, int x, int y, rgb fg) { /* Geist ; renvoie la largeur */
  const char *p = s, *end = s + strlen(s);
  int x0 = x;
  while (p < end) {
    int g = title_glyph(f, title_cp(&p, end));
    if (g < 0) continue;
    const TitleGlyph *gl = &f->glyphs[g];
    NibRd rd = {title_bits + gl->off, 0, 0};
    for (int i = 0; i < gl->adv * f->h; i++) {
      int a = nib_get(&rd);
      if (a) cv_mix(x + i % gl->adv, y + 14 - f->base + i / gl->adv, fg, a * 100 / 15);
    }
    x += gl->adv;
  }
  return x - x0;
}
/* Les couleurs du verre, selon le thème : verre sombre (ou blanc en Néo-brutal) au repos, clair pour l'élément choisi. */
static rgb glass_tint(void) { return FOND_BLANC ? 0xFFFFFF : mix(0xFFFFFF, mix(deepen(fond_accent[FOND_I]), BG, 60), 20); } /* verre clair, teinté par l'accent */
static int glass_k(void) { return 55; } /* la part de teinte du verre (le fond est sombre : le texte reste lisible) */
static rgb glass_fg(void) { return TEXT; }
static rgb glass_muted(void) { return mix(TEXT, glass_tint(), 72); }
static rgb glass_sel_tint(void) { return BLUE; } /* l'élément choisi : un aplat plein, pas du verre */
static int rgb_lum(rgb c) { return ((c >> 16 & 255) * 77 + (c >> 8 & 255) * 150 + (c & 255) * 29) >> 8; }
static rgb glass_sel_fg(void) { return rgb_lum(glass_sel_tint()) > 150 ? mix(BG, 0x000000, 50) : 0xFFFFFF; }
static rgb glass_rim(int sel) { return sel ? mix(0xFFFFFF, BLUE, 55) : mix(0xFFFFFF, glass_tint(), 38); } /* (un liseré fin, pas un néon) */
#define GLASS_DARK (glass_tint())
/* Du texte de la calculatrice sur le verre : on l'écrit en blanc sur noir à sa place, on relit l'écran pour en tirer la
   transparence de chaque pixel, puis on le mélange au tampon (qui recouvre aussitôt l'écran). */
static void cv_native(const char *s, int len, int maxc, int x, int y, int large, rgb fg) {
  if (len < 0) len = (int)strlen(s);
  int cw = large ? LARGE_W : SMALL_W, chh = large ? 18 : 14, n = width_n(s, len);
  if (n > maxc) n = maxc;
  if (n <= 0) return;
  int w = n * cw;
  text(s, len, maxc, x, y, large, 0xFFFFFF, 0x000000);
  eadk_color_t row[320];
  if (w > 320) w = 320;
  for (int j = 0; j < chh; j++) {
    eadk_display_pull_rect((eadk_rect_t){x, y + j, w, 1}, row);
    for (int i = 0; i < w; i++) { int g = row[i] >> 5 & 63; if (g) cv_mix(x + i, y + j, fg, g * 100 / 63); }
  }
}
/* Geist sur le verre, coupé avec ".." au-delà de maxw ; repli en police de la calculatrice */
static int cv_label(const GeistFont *f, const char *s, int x, int y, int maxw, rgb fg) {
  int w = geist_width(f, s, -1);
  if (w < 0) {
    int large = f == F_TITLE || f == F_CARD, cw = large ? LARGE_W : SMALL_W;
    cv_native(s, -1, maxw / cw, x, y + (large ? 0 : 3), large, fg);
    return width_chars(s) * cw;
  }
  if (w <= maxw) return cv_text(f, s, x, y, fg);
  char b[96];
  int n = (int)strlen(s);
  if (n > 90) n = 90;
  for (; n > 0; n--) {
    while (n > 0 && (((unsigned char)s[n] & 0xC0) == 0x80 || is_comb(s + n))) n--;
    memcpy(b, s, (size_t)n); strcpy(b + n, "..");
    if (geist_width(f, b, -1) <= maxw) break;
  }
  return cv_text(f, b, x, y, fg);
}
static void cv_chevron(int x, int y, rgb c) {
  for (int k = 0; k < 5; k++) { cv_mix(x + k, y + k, c, 100); cv_mix(x + k, y + 8 - k, c, 100); cv_mix(x + k + 1, y + k, c, 60); cv_mix(x + k + 1, y + 8 - k, c, 60); }
}
/* Une ligne de liste en verre : pastille d'icône, titre, sous-titre, chevron ou étoile ; act : 0 repos, 1 choisie, 2 appuyée */
static void glass_row(int x, int y, int w, int h, int ic, const char *title, const char *sub, int act, int chev, int star) {
  rgb fg = act ? glass_sel_fg() : glass_fg(), mu = act ? mix(glass_sel_fg(), glass_sel_tint(), 70) : glass_muted();
  cv_begin(x, y, w, h);
  h -= 3; /* la plaque, et sa tranche 3D de 3 px dessous */
  cv_slab(x, y, w, h, R_CTRL, 3, act ? mix(BLUE, 0x0A192D, 55) : 0x0A192D, act ? 100 : FOND_BLANC ? 30 : 60, act ? 100 : FOND_BLANC ? 18 : 40);
  cv_glass(x, y, w, h, R_CTRL, act ? glass_sel_tint() : glass_tint(), act ? 100 : glass_k(), glass_rim(act));
  int iy = y + (h - 26) / 2 + 1; /* la pastille : un petit cube (tranche de 3 px) */
  cv_slab(x + 7, iy, 26, 23, R_PILL, 3, mix(0x000000, BLUE, act ? 60 : 45), 100, 100);
  cv_glass(x + 7, iy, 26, 23, R_PILL, act ? mix(0x000000, BLUE, 30) : mix(BLUE, BG, 18), act ? 100 : 85, act ? glass_sel_fg() : mix(BLUE, BG, 45));
  cv_icon(ic, x + 11, iy + 2, act ? 0xFFFFFF : FOND_BLANC ? BLUE : mix(BLUE, 0xFFFFFF, 75));
  if (sub && sub[0]) {
    cv_label(F_CARD, title, x + 41, y + 2, w - 41 - 22, fg);
    cv_native(sub, -1, (w - 41 - 22) / SMALL_W, x + 41, y + 19, 0, mu);
  } else cv_label(F_CARD, title, x + 41, y + (h - 16) / 2 - 1, w - 41 - 22, fg);
  if (chev) cv_chevron(x + w - 16, y + (h - 9) / 2, act ? fg : mu);
  else if (star) cv_icon(ICON_STAR, x + w - 24, y + (h - 18) / 2, GOLD);
  cv_end();
}
/* En-tête de verre : titre, description, et à droite la position (« 3/12 ») */
static void glass_header(const char *title, const char *desc, const char *right) { /* le titre posé sur le fond, sans cadre */
  cv_begin(CX, 0, 320 - CX, 44);
  int rw = 0, one = !desc || !desc[0], ty = one ? 12 : 4;
  if (right) {
    rw = width_chars(right) * SMALL_W + 12;
    cv_glass(312 - rw, ty + 1, rw, 17, R_PILL, mix(BLUE, BG, 25), 90, mix(BLUE, BG, 50));
    cv_native(right, -1, 8, 312 - rw + 6, ty + 2, 0, BLUE);
  }
  cv_label(F_TITLE, title, CX + 12, ty, 320 - CX - 30 - rw, glass_fg());
  if (!one) cv_native(desc, -1, (320 - CX - 30) / SMALL_W, CX + 12, 24, 0, glass_muted());
  for (int x = CX + 12; x < 308; x++) cv_mix(x, 42, BLUE, 35); /* un filet fin sous l'en-tête */
  cv_end();
}
/* La barre du bas sur le verre : les mêmes petites touches (une plaque de verre et sa tranche), posées sur le fond */
static void glass_footer(const char *const *items, int n) {
  cv_begin(0, 240 - FOOTER_H, 320, FOOTER_H);
  int x = 8, y = 240 - FOOTER_H + 2;
  for (int i = 0; i < n; i++) {
    int w = ui_width(items[2 * i]) + 10;
    cv_slab(x, y, w, 14, R_PILL, 2, 0x0A192D, FOND_BLANC ? 30 : 60, FOND_BLANC ? 18 : 40);
    cv_glass(x, y, w, 14, R_PILL, glass_tint(), glass_k(), glass_rim(0));
    cv_label(F_UI, items[2 * i], x + 5, y - 3, w, glass_fg());
    x += w + 4;
    x += cv_label(F_UI, items[2 * i + 1], x, y - 3, 90, glass_muted()) + 13;
  }
  cv_end();
}
/* La bulle d'explication, sans Archimède : un cadre de verre, un titre, le message */
static void glass_say(int x, int y, const char *title, const char *msg) {
  int w = 312 - x;
  cv_begin(x, y, w + 2, 60);
  cv_glass(x, y, w, 58, R_CARD, glass_tint(), glass_k(), glass_rim(0));
  int ty = y + 5;
  if (title) { cv_label(F_CARD, title, x + 10, ty, w - 20, CYAN); ty += 19; }
  Line l[5];
  int cw = (w - 20) / SMALL_W, max = title ? 2 : 3, n = wrap_text(msg, cw, l, max + 1);
  for (int i = 0; i < n && i < max; i++) {
    int len = l[i].len;
    while (len && l[i].p[len - 1] == '\n') len--;
    if (i == max - 1 && n > max) { /* trop long : la dernière ligne finit par "..." */
      char b[64];
      while (len > 0 && width_n(l[i].p, len) > cw - 3) len--;
      while (len > 0 && (((unsigned char)l[i].p[len] & 0xC0) == 0x80 || is_comb(l[i].p + len))) len--;
      while (len > 0 && l[i].p[len - 1] == ' ') len--;
      if (len > (int)sizeof b - 4) len = (int)sizeof b - 4;
      memcpy(b, l[i].p, (size_t)len);
      strcpy(b + len, "...");
      cv_native(b, -1, cw, x + 10, ty + i * 14, 0, glass_fg());
    } else cv_native(l[i].p, len, cw, x + 10, ty + i * 14, 0, glass_fg());
  }
  cv_end();
}
/* En-tête de la zone de contenu : titre en Geist, puis « 03 · description » en petit. */
static void content_header(const char *title, int num, const char *desc, const char *right) {
  if (glass_home) { (void)num; glass_header(title, desc, right); return; }
  fill(CX, 0, 320 - CX, 44, BG);
  int rw = right ? width_chars(right) * SMALL_W + 10 : 0;
  title_text(title, -1, CX + 12, 6, 320 - CX - 24 - rw, TEXT, BG);
  if (right) pill(right, 312 - rw, 7, INK, ICE, BG);
  if (desc) {
    char b[64];
    fmt(b, sizeof b, "%s", desc); /* (num : la rubrique, déjà montrée par la barre de gauche) */
    (void)num;
    text(b, -1, (320 - CX - 24) / SMALL_W, CX + 12, 26, 0, MUTED, BG);
  }
}

static void list_pos(const char *pos) { pill(pos, 312 - (width_chars(pos) * SMALL_W + 10), 7, INK, ICE, BG); } /* (hors verre) */

/* ---------- Lecteur de fiche et résultats en cartes ---------- */

#define MAX_LINES 900
#define WRAP_W 40
#define TEXT_TOP (HEADER_H + 2)
#define TEXT_H (240 - TEXT_TOP)
#define CARD_GAP 7 /* espace entre deux cartes (au-dessus du titre de la suivante) */
#define HEAD_H (22 + CARD_GAP) /* ligne de titre d'une carte : 22 px + l'espace du dessus */
/* Sur la calculatrice, ces deux tampons de travail (refaits à chaque ouverture) vivent dans la zone commune des jeux :
   rien n'est perdu quand un jeu s'en sert, et la RAM libérée suffit aux jeux les plus gourmands. */
#define OUT_BUF_SIZE 8000
#if defined(REVIA_SIM)
static Line lines[MAX_LINES];
static char out_buf[OUT_BUF_SIZE];
#else
#define lines ((Line *)rn_arena)
#define out_buf (rn_arena + sizeof(Line) * MAX_LINES)
_Static_assert(sizeof(Line) * MAX_LINES + OUT_BUF_SIZE <= CAS_ARENA_OFFSET && CAS_ARENA_OFFSET + CAS_ARENA_BYTES <= RN_ARENA,
               "lecteur et calcul formel doivent tenir dans rn_arena");
_Static_assert(BODY_ARENA_OFFSET + BODY_MAX + 1 <= RN_ARENA, "le texte décompressé d'une fiche doit tenir dans rn_arena");
#endif

static int g_n, g_fh; /* texte en cours de mise en page : nombre de lignes, premier titre */
static int card_end(int i) { return i >= g_fh && lines[i].style != WRAP_HEAD && (i + 1 >= g_n || lines[i + 1].style == WRAP_HEAD); }
#define HERO_H 38
#define PLOT_H 140
static int lh(int i) {
  int st = lines[i].style;
  return st == WRAP_HEAD ? HEAD_H : (st == WRAP_HERO ? HERO_H : st == WRAP_PLOT ? PLOT_H : LINE_H) + (card_end(i) ? 4 : 0);
}
/* Grand résultat : « a = √39 ≈ 6.245 » -> nom « a », signe « ≈ », valeur « 6.245 » (en chiffres Geist 22),
   et au besoin le calcul exact « a = √39 » en petit. Refusé si la valeur n'est pas faite de chiffres, ou s'il y a
   plusieurs résultats sur la ligne. */
typedef struct { int var, mid, vlen; const char *op, *val; } Hero;
static int hero_parse(const char *p, int len, Hero *h) {
  int first = -1, last = -1;
  for (int i = 0; i + 2 < len; i++) {
    if (p[i] == ';' || !strncmp(p + i, " ou ", 4) || !strncmp(p + i, " et ", 4)) return 0;
    int eq = p[i] == ' ' && p[i + 1] == '=' && p[i + 2] == ' ';
    int ap = i + 4 < len && p[i] == ' ' && !strncmp(p + i + 1, "≈", 3) && p[i + 4] == ' ';
    if (eq || ap) { if (first < 0) first = i; last = i; }
  }
  if (first <= 0 || first > 22) return 0;
  for (int i = 0; i < last; i++) if (p[i] == ',' || p[i] == ':') return 0; /* « n = 6, avec u(6) = 5.9 » : pas un résultat unique */
  h->op = p[last + 1] == '=' ? "=" : "≈";
  h->val = p + last + (h->op[0] == '=' ? 3 : 5);
  h->vlen = (int)(p + len - h->val);
  h->var = first;
  h->mid = first != last ? last : 0;
  int w = geist_width(F_HERO, h->val, h->vlen), nw = geist_width(F_TITLE, p, first);
  if (nw < 0) nw = width_n(p, first) * LARGE_W;
  return h->vlen > 0 && w > 0 && nw + 22 + w <= 266; /* nom + signe + valeur tiennent dans le creux */
}
static int layout(const char *text) { /* découpe le texte et note où commencent les cartes */
  g_n = wrap_text(text, WRAP_W, lines, MAX_LINES);
  g_fh = g_n;
  for (int k = 0; k < g_n; k++) if (lines[k].style == WRAP_HEAD) { g_fh = k; break; }
  for (int k = 0; k < g_n; k++) /* « @@G » : la place du graphique (seulement s'il y a un calcul à dessiner) */
    if (lines[k].len >= 3 && !strncmp(lines[k].p, "@@G", 3)) lines[k].style = trig_graph.on ? WRAP_PLOT : WRAP_TEXT, lines[k].len = trig_graph.on ? lines[k].len : 0;
  /* « Les réponses » qui commence par un seul résultat court, sur une seule ligne : il passe en grand */
  for (int k = g_fh; k + 1 < g_n; k++) {
    if (lines[k].style != WRAP_HEAD || lines[k].len < 12 || strncmp(lines[k].p, "Les réponses", 12)) continue;
    int r = k + 1, imp = 0;
    for (int j = r; j < g_n && lines[j].style != WRAP_HEAD; j++) imp += lines[j].style == WRAP_IMPORTANT;
    int alone = r + 1 >= g_n || lines[r + 1].style != WRAP_IMPORTANT; /* la suite d'une ligne coupée garde son style */
    Hero h;
    if (lines[r].style == WRAP_IMPORTANT && imp == 1 && alone && hero_parse(lines[r].p, lines[r].len, &h)) lines[r].style = WRAP_HERO;
    break;
  }
  return g_n;
}
/* Nombre de lignes entières affichables à partir de top */
static int fit(int top, int n) {
  int h = 0, k = 0;
  while (top + k < n && h + lh(top + k) <= TEXT_H) h += lh(top + k++);
  /* un titre seul en bas de page, alors que son graphique passe à la page suivante : il part avec lui */
  if (k > 1 && top + k < n && lines[top + k].style == WRAP_PLOT && lines[top + k - 1].style == WRAP_HEAD) k--;
  return k ? k : 1;
}
static int last_top(int n) {
  int t = n, h = 0;
  while (t > 0 && h + lh(t - 1) <= TEXT_H) h += lh(--t);
  return t;
}
/* Pages : on avance d'un écran moins une ligne ; renvoie le total et la page de top. */
static int pages(int n, int top, int *cur) {
  int t = 0, p = 1, mt = last_top(n);
  if (cur) *cur = 1;
  while (t < mt) {
    int step = fit(t, n) - 1;
    t += step > 0 ? step : 1;
    p++;
    if (cur && t <= top) *cur = p;
  }
  if (cur && top >= mt) *cur = p;
  return p;
}
static int head_fits(const char *s, int len) {
  int w = geist_width(F_CARD, s, len);
  return (w >= 0 ? w : width_n(s, len) * LARGE_W) <= 280;
}
/* La ligne k continue-t-elle la phrase de la ligne d'avant (même ligne du texte source) ? */
static int continues(const char *text, int k) { return k > 0 && lines[k].p > text && lines[k].p[-1] != '\n'; }
static int starts(const Line *l, const char *w) { size_t n = strlen(w); return l->len >= n && !strncmp(l->p, w, n); }

static int g_jump = -1; /* notion de la recherche à montrer à l'ouverture de la fiche (index dans notions[]) */
static int rd_top; /* la première ligne montrée : donnée à l'ouverture (la page où l'on était), rendue à la sortie */
/* Première ligne de la fiche qui porte la notion j : son titre de section, sa définition ou sa ligne d'auteur. */
static int jump_line(int j, int n) {
  const Notion *nt = &notions[j];
  int len = (int)strlen(nt->name);
  for (int k = 0; k < n; k++) {
    const Line *l = &lines[k];
    const char *p = l->p;
    int ln = l->len, want = nt->kind == 0 ? WRAP_HEAD : nt->kind == 1 ? WRAP_DEF : WRAP_BULLET;
    if (nt->kind == 2 && ln >= 2 && p[0] == '-' && p[1] == ' ') { p += 2; ln -= 2; }
    if (l->style != want || ln < len || strncmp(p, nt->name, (size_t)len)) continue;
    if (nt->kind) for (int b = 1; b <= 3 && k - b >= 0; b++) if (lines[k - b].style == WRAP_HEAD) return k - b; /* avec son titre */
    return k;
  }
  return 0;
}
/* Le graphique d'un calcul de trigonométrie : la courbe (bleu), la droite y = k (cyan, pointillés), les solutions
   (bande claire pour une inéquation, points pour une équation). Les deux axes ont chacun leur échelle (repère non orthonormé),
   choisie pour que la courbe remplisse le cadre. */
static double plot_f(double x) {
  const TrigGraph *g = &trig_graph;
  double u = g->a * x + g->b, v = g->f == 1 ? cos(u) : g->f == 2 ? sin(u) : tan(u);
  return g->A * (g->p == 2 ? v * v : v) + g->B;
}
static void plot_other(int y, int h, rgb bg);
static void plot_draw(int y, int h, rgb bg) {
  const TrigGraph *g = &trig_graph;
  if (g->kind != GR_TRIG) { plot_other(y, h, bg); return; }
  soft(12, y + 2, 288, h - 4, R_CTRL, 1, ICE, bg);
  int X0 = 44, X1 = 292, Y0 = y + 8, Y1 = y + h - 20;
  double lo = g->lo, hi = g->hi, ylo = g->ylo, yhi = g->yhi;
  #define SX(v) (X0 + (int)(((v) - lo) / (hi - lo) * (X1 - X0) + 0.5))
  #define SY(v) (Y1 - (int)(((v) - ylo) / (yhi - ylo) * (Y1 - Y0) + 0.5))
  rgb grid = mix(LINE, ICE, 55), band = mix(CYAN, ICE, 22);
  for (int i = 0; i < g->np; i++) { /* les morceaux solutions */
    int a = SX(g->u.t.plo[i]), b = SX(g->u.t.phi[i]);
    if (b - a < 2) a--, b++;
    fill(a, Y0, b - a + 1, Y1 - Y0 + 1, band);
  }
  int nt = 0; /* graduations en x (multiples de xstep), avec une étiquette sur deux si elles sont serrées */
  for (double t = ceil(lo / g->xstep - 1e-9) * g->xstep; t <= hi + 1e-9; t += g->xstep) nt++;
  int every = nt > 6 ? 2 : 1, i = 0;
  for (double t = ceil(lo / g->xstep - 1e-9) * g->xstep; t <= hi + 1e-9; t += g->xstep, i++) {
    int x = SX(t);
    fill(x, Y0, 1, Y1 - Y0 + 1, fabs(t) < 1e-9 ? MUTED : grid);
    if (i % every == 0) { const char *s = trig_pi(t); int w = width_chars(s) * SMALL_W; text(s, -1, 8, x - w / 2 < 16 ? 16 : x - w / 2 > 294 - w ? 294 - w : x - w / 2, Y1 + 2, 0, MUTED, ICE); }
  }
  for (double t = ceil(ylo / g->ystep - 1e-9) * g->ystep; t <= yhi + 1e-9; t += g->ystep) { /* graduations en y */
    int yy = SY(t);
    fill(X0, yy, X1 - X0 + 1, 1, fabs(t) < 1e-9 ? MUTED : grid);
    const char *s = trig_pi(t);
    int w = width_chars(s) * SMALL_W;
    if (yy - 7 > y + 4 && yy + 7 < Y1 + 2) text(s, -1, 5, X0 - 4 - w, yy - 7, 0, MUTED, ICE);
  }
  if (g->K >= ylo && g->K <= yhi) { int yk = SY(g->K); for (int x = X0; x <= X1; x += 6) fill(x, yk, 3, 1, CYAN); }
  int py = -1; /* la courbe, colonne par colonne ; on ne relie pas à travers les valeurs interdites de tan */
  for (int x = X0; x <= X1; x++) {
    double v = plot_f(lo + (hi - lo) * (x - X0) / (X1 - X0));
    if (!isfinite(v) || v < ylo - (yhi - ylo) || v > yhi + (yhi - ylo)) { py = -1; continue; }
    int yy = SY(v);
    if (yy < Y0) yy = Y0 - 1;
    if (yy > Y1) yy = Y1 + 1;
    int a = py < 0 || abs(py - yy) > (Y1 - Y0) ? yy : py, top = a < yy ? a : yy, bot = a < yy ? yy : a;
    if (top < Y0) top = Y0;
    if (bot > Y1) bot = Y1;
    if (bot >= top) fill(x, top, 2, bot - top + 1, BLUE);
    py = yy;
  }
  if (g->K >= ylo && g->K <= yhi) /* les solutions de l'équation, sur la droite y = k */
    for (int k = 0; k < g->nr; k++) { int x = SX(g->u.t.r[k]), yk = SY(g->K); rbox(x - 3, yk - 3, 7, 7, 3, INK, ICE, 3); }
  #undef SX
  #undef SY
}

/* Les autres graphiques (voir solvers.h) : courbes échantillonnées, termes d'une suite, cercle (repère orthonormé). */
#define GR2 0x2A9D8F /* la deuxième courbe (tangente, Cg, f'), les droites : un vert */
static void gr_dot(int x, int y, rgb c) { rbox(x - 3, y - 3, 7, 7, 3, c, ICE, 3); }
static void gr_dash(int x0, int y0, int x1, int y1, rgb c) { /* un trait horizontal ou vertical en pointillés */
  if (y0 == y1) for (int x = x0; x <= x1; x += 6) fill(x, y0, 3, 1, c);
  else for (int y = y0; y <= y1; y += 6) fill(x0, y, 1, 3, c);
}
static void plot_other(int y, int h, rgb bg) {
  const TrigGraph *g = &trig_graph;
  soft(12, y + 2, 288, h - 4, R_CTRL, 1, ICE, bg);
  rgb grid = mix(LINE, ICE, 55);
  if (g->kind == GR_CERCLE) { /* repère orthonormé : une unité = autant de pixels dans les deux sens */
    int Y0 = y + 10, Y1 = y + h - 12, cyp = (Y0 + Y1) / 2, cxp = 156;
    double R = g->u.k.R, sc = (Y1 - Y0) / (2.0 * R) / (g->u.k.trig ? 1.35 : 1.25);
    double ox = g->u.k.cx, oy = g->u.k.cy; /* le centre de l'écran */
    #define PX(v) (cxp + (int)lround(((v) - ox) * sc))
    #define PY(v) (cyp - (int)lround(((v) - oy) * sc))
    if (!g->u.k.trig) { /* graduations : une par unité (ou plus espacées) */
      double st = 1;
      while (sc * st < 12) st *= 2;
      for (double t = ceil((ox - 140 / sc) / st) * st; PX(t) < 298; t += st) if (PX(t) > 14) fill(PX(t), Y0 - 6, 1, Y1 - Y0 + 12, fabs(t) < 1e-9 ? MUTED : grid);
      for (double t = ceil((oy - (cyp - Y0 + 6) / sc) / st) * st; PY(t) > Y0 - 7; t += st) if (PY(t) < Y1 + 7) fill(14, PY(t), 284, 1, fabs(t) < 1e-9 ? MUTED : grid);
    } else {
      fill(PX(-1.3), PY(0), PX(1.3) - PX(-1.3), 1, MUTED);
      fill(PX(0), PY(1.3), 1, PY(-1.3) - PY(1.3), MUTED);
      text("1", -1, 2, PX(1) + 3, PY(0) + 1, 0, MUTED, ICE);
    }
    int px = -1, py = -1; /* le cercle, en 2 px */
    for (int i = 0; i <= 720; i++) {
      double t = 6.283185307179586 * i / 720;
      int qx = PX(g->u.k.cx + R * cos(t)), qy = PY(g->u.k.cy + R * sin(t));
      if (qx == px && qy == py) continue;
      if (qy >= y + 4 && qy + 1 <= y + h - 4 && qx >= 13 && qx <= 297) fill(qx, qy, 2, 2, BLUE);
      px = qx, py = qy;
    }
    if (g->u.k.trig) {
      int ln = g->u.k.line;
      if (ln & 1) gr_dash(PX(g->u.k.k), PY(1.3), PX(g->u.k.k), PY(-1.3), GR2);
      if (ln & 2) { double k2 = ln & 1 ? g->A : g->u.k.k; gr_dash(PX(-1.3), PY(k2), PX(1.3), PY(k2), GR2); }
      if (ln & 4) { if (ln & 1) gr_dash(PX(g->A), PY(1.3), PX(g->A), PY(-1.3), GR2); else gr_dash(PX(-1.3), PY(g->A), PX(1.3), PY(g->A), GR2); }
      for (int i = 0; i < g->u.k.np; i++) { /* les points, et leur angle à côté, vers l'extérieur */
        double a = g->u.k.ang[i];
        int qx = PX(g->u.k.px[i]), qy = PY(g->u.k.py[i]);
        for (int t = 0; t <= 40; t++) fill(PX(0) + (qx - PX(0)) * t / 40, PY(0) + (qy - PY(0)) * t / 40, 1, 1, mix(INK, ICE, 45)); /* le rayon */
        gr_dot(qx, qy, INK);
        const char *l = trig_pi(a);
        int w = width_chars(l) * SMALL_W, lx = qx + (int)(cos(a) * 14) - (cos(a) < -0.3 ? w : cos(a) > 0.3 ? 0 : w / 2), ly = qy - (int)(sin(a) * 12) - 7;
        if (lx < 16) lx = 16;
        if (lx + w > 296) lx = 296 - w;
        if (ly < y + 4) ly = y + 4;
        if (ly > y + h - 18) ly = y + h - 18;
        text(l, -1, 10, lx, ly, 0, INK, ICE);
      }
    } else {
      gr_dot(PX(g->u.k.cx), PY(g->u.k.cy), INK);
      text("Ω", -1, 1, PX(g->u.k.cx) + 5, PY(g->u.k.cy) - 15, 0, INK, ICE);
    }
    #undef PX
    #undef PY
    return;
  }
  int X0 = 44, X1 = 292, Y0 = y + 8, Y1 = y + h - 20;
  double lo = g->lo, hi = g->hi, ylo = g->ylo, yhi = g->yhi;
  #define SX(v) (X0 + (int)(((v) - lo) / (hi - lo) * (X1 - X0) + 0.5))
  #define SY(v) (Y1 - (int)(((v) - ylo) / (yhi - ylo) * (Y1 - Y0) + 0.5))
  int nt = 0, i = 0;
  for (double t = ceil(lo / g->xstep - 1e-9) * g->xstep; t <= hi + 1e-9; t += g->xstep) nt++;
  int every = nt > 6 ? 2 : 1;
  for (double t = ceil(lo / g->xstep - 1e-9) * g->xstep; t <= hi + 1e-9; t += g->xstep, i++) {
    int x = SX(t);
    fill(x, Y0, 1, Y1 - Y0 + 1, fabs(t) < 1e-9 ? MUTED : grid);
    if (i % every == 0) { const char *s = trig_pi(t); int w = width_chars(s) * SMALL_W; text(s, -1, 8, x - w / 2 < 16 ? 16 : x - w / 2 > 294 - w ? 294 - w : x - w / 2, Y1 + 2, 0, MUTED, ICE); }
  }
  for (double t = ceil(ylo / g->ystep - 1e-9) * g->ystep; t <= yhi + 1e-9; t += g->ystep) {
    int yy = SY(t);
    fill(X0, yy, X1 - X0 + 1, 1, fabs(t) < 1e-9 ? MUTED : grid);
    const char *s = trig_pi(t);
    int w = width_chars(s) * SMALL_W;
    if (yy - 7 > y + 4 && yy + 7 < Y1 + 2) text(s, -1, 5, X0 - 4 - w, yy - 7, 0, MUTED, ICE);
  }
  if (g->kind == GR_SUITE) {
    if (g->u.s.hasL && g->u.s.L >= ylo && g->u.s.L <= yhi) gr_dash(X0, SY(g->u.s.L), X1, SY(g->u.s.L), GR2);
    for (int k = 0; k < g->u.s.n; k++) {
      int yy = SY(g->u.s.u[k]);
      if (yy >= Y0 && yy <= Y1) gr_dot(SX(g->u.s.n0 + k), yy, BLUE);
    }
  } else {
    for (int c = g->u.c.nc - 1; c >= 0; c--) { /* la courbe 2 d'abord : la courbe principale passe devant */
      int py = -1;
      for (int x = X0; x <= X1; x++) {
        double fk = (double)(x - X0) / (X1 - X0) * (GR_N - 1);
        int k = (int)fk;
        if (k >= GR_N - 1) k = GR_N - 2;
        double a = g->u.c.y[c][k], b = g->u.c.y[c][k + 1], v = a + (b - a) * (fk - k);
        if (!isfinite(v) || v < ylo - (yhi - ylo) || v > yhi + (yhi - ylo)) { py = -1; continue; }
        int yy = SY(v);
        if (yy < Y0) yy = Y0 - 1;
        if (yy > Y1) yy = Y1 + 1;
        int a0 = py < 0 || abs(py - yy) > (Y1 - Y0) ? yy : py, top = a0 < yy ? a0 : yy, bot = a0 < yy ? yy : a0;
        if (top < Y0) top = Y0;
        if (bot > Y1) bot = Y1;
        if (bot >= top) fill(x, top, 2, bot - top + 1, c ? GR2 : BLUE);
        py = yy;
      }
    }
    for (int k = 0; k < g->u.c.nm; k++) {
      int yy = SY(g->u.c.my[k]), xx = SX(g->u.c.mx[k]);
      if (yy >= Y0 && yy <= Y1 && xx >= X0 && xx <= X1) gr_dot(xx, yy, INK);
    }
  }
  #undef SX
  #undef SY
}

/* Décale les lignes [y0, y1) de dy pixels (zone du texte, sans la barre de défilement) : défiler d'une ligne ne redessine
   que la ligne qui apparaît. */
static void shift_rows(int y0, int y1, int dy) { /* par blocs de SHIFT_K lignes de pixels : 4 fois moins d'échanges avec l'écran */
#define SHIFT_K 4
  eadk_color_t blk[312 * SHIFT_K];
  int k = dy < 0 ? -dy : dy;
  if (k > SHIFT_K) k = SHIFT_K; /* (un bloc ne doit pas recouvrir des lignes pas encore relues) */
  if (k < 1) return;
  if (dy < 0) for (int y = y0; y < y1; y += k) {
    int h = y1 - y < k ? y1 - y : k;
    eadk_display_pull_rect((eadk_rect_t){0, y, 312, h}, blk);
    eadk_display_push_rect((eadk_rect_t){0, y + dy, 312, h}, blk);
  }
  else for (int y = y1; y > y0; y -= k) {
    int h = y - y0 < k ? y - y0 : k;
    eadk_display_pull_rect((eadk_rect_t){0, y - h, 312, h}, blk);
    eadk_display_push_rect((eadk_rect_t){0, y - h + dy, 312, h}, blk);
  }
}
static eadk_event_t held_event = EVENT_NONE; /* une touche lue d'avance pendant le défilement */
static eadk_event_t reader(const char *title, const char *body) {
  const char *src = body ? body : "(fiche vide)";
  int n = layout(src);
  int top = rd_top, maxtop = last_top(n), cur, first_head = g_fh;
  rd_top = 0;
  if (top > maxtop) top = maxtop;
  if (g_jump >= 0) { top = jump_line(g_jump, n); if (top > maxtop) top = maxtop; g_jump = -1; }
  int total = pages(n, 0, NULL);
  char bar_pos[16] = "";
  int ptop = -1, pend = 0; /* l'écran d'avant : sa première ligne, la fin de son texte */
  int bar_fav = -1; /* la barre du haut n'est redessinée que si elle change (page, favori) : défiler va plus vite */
  for (;;) {
    char pos[16];
    pages(n, top, &cur);
    fmt(pos, sizeof pos, "%d/%d", cur, total);
    bar_star = cur_node >= 0 && fav_index(cur_node) >= 0;
    if (bar_star != bar_fav || strcmp(pos, bar_pos)) top_bar(title, total > 1 ? pos : NULL);
    bar_fav = bar_star;
    memcpy(bar_pos, pos, sizeof pos);
    bar_star = 0;
    int lo = 0, hi = 240; /* les lignes à dessiner : toutes, ou seulement celles qui apparaissent */
    int dy = 0; /* (plusieurs lignes d'un coup si la touche est restée appuyée : un seul décalage) */
    if (ptop >= 0) for (int k = top < ptop ? top : ptop; k < (top < ptop ? ptop : top); k++) dy += lh(k);
    if (ptop >= 0 && top > ptop && pend - dy > TEXT_TOP) {
      shift_rows(TEXT_TOP + dy, pend, -dy);
      lo = pend - dy;
    } else if (ptop >= 0 && top < ptop && dy < TEXT_H) {
      int end = pend < 240 - dy ? pend : 240 - dy;
      shift_rows(TEXT_TOP, end, dy);
      hi = TEXT_TOP + dy;
    } else fill(0, HEADER_H, 320, TEXT_TOP - HEADER_H, BG);
    int shown = fit(top, n), y = TEXT_TOP;
    /* « En bref » du début : on remonte au début de sa phrase si la page commence au milieu */
    int brief = 0;
    { int k0 = top; while (k0 > 0 && continues(src, k0)) k0--; brief = k0 < first_head && starts(&lines[k0], "En bref"); }
    for (int i = 0; i < shown; i++) {
      int k = top + i, h = lh(k), st = lines[k].style;
      Line *l = &lines[k];
      const char *p = l->p;
      int len = l->len, x = 16;
      rgb bg = CARD, fg = TEXT;
      int ans = 0;
      if (!continues(src, k)) brief = k < first_head && starts(l, "En bref");
      if (y + h <= lo || y >= hi) { y += h; continue; } /* (déjà à l'écran, décalée) */
      if (k < first_head) { /* avant le premier titre : texte libre sur le fond, « En bref » dans un encadré glace */
        if (brief) {
          int t = !continues(src, k), b = k + 1 >= n || !continues(src, k + 1);
          fill(0, y, 6, h, BG), fill(306, y, 6, h, BG); /* (le fond autour de l'encadré et sous ses coins : il couvre le reste) */
          if (t) fill(6, y, R_CARD, R_CARD, BG), fill(306 - R_CARD, y, R_CARD, R_CARD, BG);
          if (b) fill(6, y + h - R_CARD, R_CARD, R_CARD, BG), fill(306 - R_CARD, y + h - R_CARD, R_CARD, R_CARD, BG);
          soft_c(6, y, 300, h, R_CARD, 1, ICE, BG, t | b << 1);
          fill(8, y + (t ? 4 : 0), 2, h - (t ? 4 : 0) - (b ? 3 : 0), CYAN);
          bg = ICE;
        } else fill(0, y, 312, h, BG), bg = BG;
        x = 14;
      } else { /* dans une carte : du titre de partie jusqu'au suivant */
        int t = st == WRAP_HEAD, b = k + 1 >= n || lines[k + 1].style == WRAP_HEAD;
        int y0 = y + (t ? CARD_GAP : 0), hh = h - (t ? CARD_GAP : 0);
        int hd = k;
        while (hd > 0 && lines[hd].style != WRAP_HEAD) hd--;
        ans = starts(&lines[hd], "Les réponses"); /* la carte des réponses se distingue : fond teinté, titre bleu, ampoule */
        bg = ans ? mix(BLUE, CARD, 8) : CARD;
        fill(0, y, 6, h, BG); /* (le fond seulement autour de la carte : elle couvre le reste) */
        fill(306, y, 6, h, BG);
        if (t) fill(6, y, 300, CARD_GAP + R_CARD, BG); /* (et sous les coins arrondis) */
        if (b) fill(6, y + h - R_CARD, R_CARD, R_CARD, BG), fill(306 - R_CARD, y + h - R_CARD, R_CARD, R_CARD, BG);
        soft_c(6, y0, 300, hh, R_CARD, 0, bg, BG, t | b << 1);
      }
      if (st == WRAP_PLOT) { plot_draw(y, h - (card_end(k) ? 4 : 0), bg); y += h; continue; }
      if (st == WRAP_HERO) { /* grand résultat : creux, filet cyan, « a ≈ » puis la valeur en grand, calcul exact à droite */
        Hero hr;
        hero_parse(p, len, &hr);
        int base = y + 29;
        soft(12, y + 3, 288, 33, R_CTRL, 1, ICE, bg);
        fill(16, y + 8, 3, 23, CYAN);
        char name[48];
        memcpy(name, p, (size_t)hr.var); /* hr.var <= 22 */
        fmt(name + hr.var, sizeof name - (size_t)hr.var, " %s", hr.op);
        int vw = geist_width(F_HERO, hr.val, hr.vlen);
        int xv = 26 + geist_text(F_TITLE, name, -1, 26, base - 14, 292 - 26 - 6 - vw, TEXT, ICE) + 6;
        xv += geist_text(F_HERO, hr.val, hr.vlen, xv, base - 14, 292 - xv, INK, ICE);
        int mw = hr.mid ? width_n(p, hr.mid) * SMALL_W : 0;
        if (mw && xv + 12 + mw <= 292) text_rich(p, hr.mid, 292 - mw, base - 11, 0, MUTED, ICE);
        y += h;
        continue;
      }
      if (st == WRAP_HEAD) { /* titre de carte : Geist, trait fin dessous */
        geist_text(F_TITLE, p, len, 16, y + 2 + CARD_GAP, 262, ans ? INK : TEXT, bg);
        if (ans) icon(ICON_LIGHTBULB, 282, y + 2 + CARD_GAP, INK, bg);
        fill(16, y + h - 2, 278, 1, ans ? mix(BLUE, bg, 30) : LINE);
      } else {
        if (st == WRAP_IMPORTANT || st == WRAP_DEF || st == WRAP_EX) { /* à retenir : glace + trait bleu ; définition : cyan */
          int ex = st == WRAP_EX;
          rgb bar = st == WRAP_IMPORTANT ? BLUE : st == WRAP_DEF ? CYAN : LINE;
          bg = ex ? (k < first_head ? BG : bg) : st == WRAP_IMPORTANT ? ICE : mix(CYAN, CARD, 12);
          if (!ex) fill(12, y, 290, h, bg);
          fill(12, y, 3, h, bar);
          x = 20;
          if (ex && len >= 4 && !strncmp(p, "Ex :", 4)) { x += pill("Ex", x, y, INK, ICE, bg) + 4; p += 4; len -= 4; while (len && *p == ' ') { p++; len--; } }
        } else if (st == WRAP_BULLET) {
          if (!l->indent && len >= 2) { rbox(x + 1, y + 5, 5, 5, 2, BLUE, bg, 3); p += 2; len -= 2; }
          x += 2 * SMALL_W;
        } else if (!continues(src, k) && (starts(l, "En clair :") || starts(l, "En bref :"))) { /* étiquette en pastille */
          int clair = starts(l, "En clair :");
          x += pill(clair ? "En clair" : "En bref", x, y, clair ? INK : TEXT, clair ? ICE : mix(CYAN, bg, 25), bg) + 5;
          p += clair ? 10 : 9;
          len -= clair ? 10 : 9;
          while (len && *p == ' ') { p++; len--; }
        }
        text_rich(p, len, x, y, 0, fg, bg);
      }
      y += h;
    }
    fill(0, y, 312, 240 - y, BG);
    ptop = top, pend = y;
    fill(312, TEXT_TOP, 8, TEXT_H, BG);
    if (total > 1) { /* barre de défilement fine */
      int hh = TEXT_H - 4, bh = hh * shown / n;
      if (bh < 12) bh = 12;
      fill(315, TEXT_TOP, 1, hh, SH2);
      rbox(314, TEXT_TOP + (hh - bh) * top / (maxtop ? maxtop : 1), 3, bh, 2, mix(BLUE, BG, 72), BG, 3);
    }
    for (;;) {
      eadk_event_t e = held_event != EVENT_NONE ? held_event : next_event();
      held_event = EVENT_NONE;
      int old = top;
      if (e == eadk_event_down || e == eadk_event_up) { /* les répétitions déjà en attente : on les prend toutes avant de redessiner */
        eadk_event_t e2 = e;
        int k = 0;
        while (e2 == e && k < 8) { top += e == eadk_event_down ? 1 : -1; k++; e2 = wait_event(0); }
        if (e2 != EVENT_NONE) held_event = e2; /* (la touche suivante, lue d'avance : traitée ensuite) */
      }
      else if (e == eadk_event_right || e == eadk_event_shift_down) top += shown > 1 ? shown - 1 : 1;
      else if (e == eadk_event_left || e == eadk_event_shift_up) { /* recule d'un écran */
        int h = 0;
        while (top > 0 && h + lh(top - 1) <= TEXT_H - LINE_H) h += lh(--top);
      } else if (e == eadk_event_back || e == eadk_event_ok || e == eadk_event_exe) { rd_top = top; return e; }
      else if (e == eadk_event_plus && cur_node >= 0) { fav_toggle(cur_node); ptop = -1; break; } /* (puis on redessine tout) */
      else continue;
      if (top > maxtop) top = maxtop;
      if (top < 0) top = 0;
      if (top != old) break;
    }
  }
}

/* Une erreur de saisie expliquée dans une carte, par-dessus le calculateur ; une touche pour revenir. */
static void guide_say(int pose, int x, int y, const char *title, const char *msg);
static void guide_popup(const char *msg) {
  int x = 12, y = 52, w = 296, h = 150;
  fill(x - 4, y - 4, w + 8, h + 4, BG);
  soft(x, y, w, h, R_CARD, 0, CARD, BG);
  fill(x + 12, y + 14, 3, 34, RED); /* (un trait rouge : quelque chose à corriger) */
  geist_text(F_CARD, "Oups, on corrige ?", -1, x + 22, y + 14, w - 34, INK, CARD);
  text("Ce qui ne va pas :", -1, 30, x + 22, y + 34, 0, MUTED, CARD);
  Line l[9];
  int n = wrap_text(msg, (w - 24) / SMALL_W, l, 4);
  for (int i = 0; i < n; i++) {
    int len = l[i].len;
    while (len && (l[i].p[len - 1] == '\n')) len--;
    text_rich(l[i].p, len, x + 12, y + 70 + i * 14, 0, TEXT, CARD);
  }
  int bw = 15 * SMALL_W + 14;
  button(x + w - bw - 12, y + h - 26, bw, 18, CARD);
  text("OK : je corrige", -1, 16, x + w - bw - 5, y + h - 24, 0, ON, BTN);
  next_event();
}

/* ---------- Calculateur ---------- */

/* Valeurs saisies, gardées pour les 6 derniers calculateurs ouverts (1,5 Ko, sans limite de nombre de calculateurs). */
#define VSLOTS 6
static struct { short id; unsigned short age; char v[SOLVER_MAX_FIELDS][FIELD_LEN]; } vslot[VSLOTS];
static unsigned short vclock;
static int solver_restore(const Solver *sv, char (*v)[FIELD_LEN]);
static void rep_calc(const Solver *sv, char (*v)[FIELD_LEN]);
static char (*solver_values(const Solver *sv))[FIELD_LEN] {
  int id = (int)(sv - solvers) + 1, pick = 0; /* id 0 = emplacement libre */
  for (int i = 0; i < VSLOTS; i++) {
    if (vslot[i].id == id) { vslot[i].age = ++vclock; return vslot[i].v; }
    if (vslot[i].age < vslot[pick].age) pick = i; /* le plus ancien (ou un libre) sera remplacé */
  }
  vslot[pick].id = (short)id;
  vslot[pick].age = ++vclock;
  for (int i = 0; i < SOLVER_MAX_FIELDS; i++) {
    const char *d = i < sv->nfields && sv->defaults[i] ? sv->defaults[i] : "";
    strncpy(vslot[pick].v[i], d, FIELD_LEN - 1);
    vslot[pick].v[i][FIELD_LEN - 1] = 0;
  }
  solver_restore(sv, vslot[pick].v); /* (les dernières valeurs tapées, gardées dans la calculatrice) */
  return vslot[pick].v;
}

/* Un champ de saisie : un creux où l'on écrit, « a = 12_ ». Actif : creux entouré de bleu. */
/* typing : seule la valeur du champ actif change (une frappe) ; le creux et le libellé restent à l'écran. */
static void field_row(const Solver *sv, char (*val)[FIELD_LEN], int i, int act, int top, int rowh, int vx, int typing) {
  int y = top + i * rowh, h = rowh - 5, maxc = (300 - vx) / LARGE_W;
  int ty = y + (h - 18) / 2 + 1;
  if (!typing) {
    for (int c = 0; c < 4; c++) fill(c & 1 ? 310 - R_CTRL : 10, c & 2 ? y + h - R_CTRL : y, R_CTRL, R_CTRL, BG); /* (le fond sous les coins : le creux couvre le reste) */
    soft(10, y, 300, h, R_CTRL, act ? 2 : 1, ICE, BG);
    char lab[32];
    fmt(lab, sizeof lab, "%s =", sv->labels[i]);
    geist_text(F_UI, lab, -1, 20, ty, vx - 26, act ? INK : MUTED, ICE);
  }
  char v[FIELD_LEN + 2];
  const char *vs = val[i];
  for (int over = width_chars(vs) + act - maxc; over > 0; over--) vs += clen(vs); /* saisie longue : on montre la fin */
  fmt(v, sizeof v, act ? "%s_" : "%s", vs);
  if (!act && strchr(v, '*') == NULL && strchr(v, '^') == NULL) text(v, -1, maxc, vx, ty, 1, TEXT, ICE);
  else if (!act) { /* x^2*e^x -> x²×e^x dessiné : on remplace * par × et on dessine les exposants */
    char pretty[2 * FIELD_LEN];
    int n = 0;
    for (const char *p = v; *p && n < (int)sizeof pretty - 3; p++)
      if (*p == '*') { memcpy(pretty + n, "×", 2); n += 2; }
      else pretty[n++] = *p;
    pretty[n] = 0;
    if (width_chars(pretty) <= maxc) text_rich(pretty, n, vx, ty, 1, TEXT, ICE);
    else text(pretty, -1, maxc, vx, ty, 1, TEXT, ICE);
  } else text(v, -1, maxc, vx, ty, 1, TEXT, ICE);
  if (typing) { /* (le reste du creux, après le texte : un caractère effacé disparaît) */
    int tw = vx + (width_chars(v) < maxc ? width_chars(v) : maxc) * LARGE_W;
    if (tw < 308) fill(tw, ty, 308 - tw, 18, ICE);
  }
}

/* ---------- Tableau de valeurs : les champs « liste » se remplissent case par case ---------- */
/* Champs liste : (calculateur, 1re colonne, 2e colonne ou -1). Le contenu reste une chaîne "5 8 11" pour le calcul. */
static int list_field(const Solver *sv, int f, int *pair) {
  static const struct { const char *id; signed char a, b; } L[] = {{"suite_auto", 0, -1}, {"stats", 0, 1}, {"va", 0, 1}, {"liste", 0, -1}, {"prod", 0, 1}};
  for (unsigned i = 0; i < sizeof L / sizeof L[0]; i++)
    if (!strcmp(sv->id, L[i].id) && (L[i].a == f || L[i].b == f)) { *pair = L[i].b; return L[i].a; }
  return -1;
}
#define TROWS 16
#define TCELL 12
#define TVIS 7 /* lignes visibles */
#if RN_ARENA >= SCRATCH_OFFSET + SCRATCH_BYTES /* la table de saisie vit dans l'arène (voir solvers.h) */
#define tcell ((char(*)[TROWS][TCELL])(void *)(rn_arena + SCRATCH_OFFSET + SCRATCH_NUM_BYTES + SCRATCH_TXT_BYTES))
#else
static char tcell[2][TROWS][TCELL];
#endif
static void table_split(const char *s, int col) {
  int k = 0;
  while (*s && k < TROWS) {
    while (*s == ' ' || *s == ';' || *s == ',') s++;
    if (!*s) break;
    int n = 0;
    while (*s && *s != ' ' && *s != ';' && *s != ',') { if (n < TCELL - 1) tcell[col][k][n++] = *s; s++; }
    tcell[col][k++][n] = 0;
  }
}
/* Recolle les cases en "a b c" ; une case vide au milieu devient "?" (le calculateur dira quoi corriger). */
static int table_join(char *out, int col, int last) {
  int n = 0;
  out[0] = 0;
  for (int k = 0; k <= last; k++) {
    const char *c = tcell[col][k][0] ? tcell[col][k] : "?";
    int l = (int)strlen(c);
    if (n + l + 2 > FIELD_LEN) return 0; /* ne tient plus */
    if (n) out[n++] = ' ';
    memcpy(out + n, c, l);
    n += l;
    out[n] = 0;
  }
  return 1;
}
static void table_cell(int col, int row, int vis, int act, int ncol) {
  int w = ncol == 2 ? 128 : 200, x = 52 + col * (w + 8), y = HEADER_H + 32 + vis * 22;
  fill(x, y, w, 21, BG);
  soft(x, y, w, 20, R_CTRL, act ? 2 : 1, ICE, BG);
  char b[TCELL + 2];
  fmt(b, sizeof b, act ? "%s_" : "%s", tcell[col][row]);
  text(b, -1, (w - 12) / SMALL_W, x + 8, y + 4, 0, TEXT, ICE);
}
static void table_row(int row, int vis, int r, int c, int ncol) {
  int y = HEADER_H + 32 + vis * 22;
  char k[6];
  fmt(k, sizeof k, "%d", row + 1);
  fill(0, y, 52, 21, BG);
  text(k, -1, 3, 40 - width_chars(k) * SMALL_W, y + 3, 0, MUTED, BG);
  for (int col = 0; col < ncol; col++) table_cell(col, row, vis, row == r && col == c, ncol);
}
/* Renvoie 1 si l'élève appuie sur EXE (calculer tout de suite), 0 s'il revient au formulaire. */
static int table_editor(const Solver *sv, char (*val)[FIELD_LEN], int fa, int fb) {
  static const char *const keys[] = {"OK", "Suivant", "Retour", "Valider"};
  int ncol = fb >= 0 ? 2 : 1, r = 0, c = 0, top = 0, full = 1, full_msg = 0, fresh = 1; /* fresh : la 1re frappe remplace la case */
  memset(tcell, 0, 2 * TROWS * TCELL);
  table_split(val[fa], 0);
  if (ncol == 2) table_split(val[fb], 1);
  for (;;) {
    int last = -1;
    for (int k = 0; k < TROWS; k++) if (tcell[0][k][0] || (ncol == 2 && tcell[1][k][0])) last = k;
    int rows = last + 2 > TROWS ? TROWS : last + 2; /* une ligne vide de plus pour ajouter */
    if (r >= rows) r = rows - 1;
    int ntop = r < top ? r : r >= top + TVIS ? r - TVIS + 1 : top;
    if (full || ntop != top) {
      top = ntop;
      top_bar(sv->title, "Tableau");
      fill(0, HEADER_H, 320, 240 - HEADER_H - FOOTER_H, BG);
      int w = ncol == 2 ? 128 : 200;
      for (int col = 0; col < ncol; col++) geist_text(F_CARD, sv->labels[col ? fb : fa], -1, 56 + col * (w + 8), HEADER_H + 8, w - 8, INK, BG);
      for (int v = 0; v < TVIS && top + v < rows; v++) table_row(top + v, v, r, c, ncol);
      footer_at(0, keys, 2, "EXE Calculer");
      full = 0;
    }
    fill(0, 240 - FOOTER_H - 17, 320, 16, BG);
    text(full_msg ? "Tableau plein : enlève des chiffres." : "Une valeur par case. Retour : valider.", -1, 44, 10, 240 - FOOTER_H - 17, 0, full_msg ? RED : MUTED, BG);
    full_msg = 0;
    eadk_event_t e = next_event();
    char *cl = tcell[c][r];
    size_t L = strlen(cl);
    int d = event_digit(e), pr = r, pc = c;
    char ch = d >= 0 ? (char)('0' + d) : e == eadk_event_dot ? '.' : e == eadk_event_minus ? '-' : e == eadk_event_division ? '/' : 0;
    if (ch) { if (fresh) L = 0; if (L + 1 < TCELL) { cl[L] = ch; cl[L + 1] = 0; } }
    else if (e == eadk_event_backspace) { if (L) cl[L - 1] = 0; }
    else if (e == eadk_event_clear) cl[0] = 0;
    else if (e == eadk_event_up) { if (r) r--; }
    else if (e == eadk_event_down || e == eadk_event_ok) { if (r + 1 < TROWS) r++; }
    else if (e == eadk_event_left && c) c--;
    else if (e == eadk_event_right && c + 1 < ncol) c++;
    else if (e == eadk_event_back || e == eadk_event_exe) {
      char a[FIELD_LEN], b[FIELD_LEN];
      int lst = -1;
      for (int k = 0; k < TROWS; k++) if (tcell[0][k][0] || (ncol == 2 && tcell[1][k][0])) lst = k;
      if (!table_join(a, 0, lst) || (ncol == 2 && !table_join(b, 1, lst))) { full_msg = 1; continue; }
      strcpy(val[fa], a);
      if (ncol == 2) strcpy(val[fb], b);
      return e == eadk_event_exe;
    } else continue;
    fresh = pr != r || pc != c; /* nouvelle case : la prochaine frappe remplacera son contenu */
    /* redessin partiel : la ou les cases qui changent ; tout l'écran si on défile ou si une ligne apparaît */
    int last2 = -1;
    for (int k = 0; k < TROWS; k++) if (tcell[0][k][0] || (ncol == 2 && tcell[1][k][0])) last2 = k;
    if (last2 != last || r < top || r >= top + TVIS) { full = 1; continue; }
    table_row(pr, pr - top, r, c, ncol);
    if (pr != r || pc != c) table_row(r, r - top, r, c, ncol);
  }
}

static void hist_push(const Solver *sv, char (*val)[FIELD_LEN]);
static char event_letter(eadk_event_t e);
static void solver_screen(const Solver *sv) {
  char (*val)[FIELD_LEN] = solver_values(sv);
  static const char *const keys[] = {"OK", "Suivant", "Retour", "Quitter"};
  int cur = 0, full = 1, prev = 0, fresh = 1; /* fresh : la 1re frappe sur un champ remplace l'exemple */
  int rowh = sv->nfields > 4 ? 26 : sv->nfields == 4 ? 32 : sv->nfields == 3 ? 36 : 40, lw = 0, top = HEADER_H + 22;
  for (int i = 0; i < sv->nfields; i++) {
    char lab[32];
    fmt(lab, sizeof lab, "%s =", sv->labels[i]);
    if (ui_width(lab) > lw) lw = ui_width(lab);
  }
  int vx = 20 + lw + 14; /* valeurs alignées juste après le plus long libellé (Geist 11) */
  if (vx > 145) vx = 145;
  const int hint_y = 240 - FOOTER_H - 17;
  for (;;) {
    if (full) { /* écran entier : à l'ouverture et au retour des résultats */
      top_bar(sv->title, NULL);
      fill(0, HEADER_H, 320, top - HEADER_H, BG); /* le fond seulement autour des champs : ils couvrent le reste */
      text_ex(sv->intro, -1, 44, 10, HEADER_H + 4, 0, MUTED, BG, 0);
      for (int i = 0; i < sv->nfields; i++) {
        int y = top + i * rowh;
        fill(0, y, 10, rowh - 5, BG), fill(310, y, 10, rowh - 5, BG), fill(0, y + rowh - 5, 320, 5, BG);
        field_row(sv, val, i, i == cur, top, rowh, vx, 0);
      }
      int free_y = top + sv->nfields * rowh;
      fill(0, free_y, 320, 240 - FOOTER_H - free_y, BG);
      footer_at(0, keys, 2, "EXE Calculer");
    } else if (prev != cur) { /* on change de champ : seules deux lignes bougent */
      field_row(sv, val, prev, 0, top, rowh, vx, 0);
      field_row(sv, val, cur, 1, top, rowh, vx, 0);
    } else field_row(sv, val, cur, 1, top, rowh, vx, 1); /* frappe : seule la valeur du champ actif change */
    if (full || prev != cur) {
      fill(0, hint_y, 320, 16, BG);
      int lp;
      const char *hint = list_field(sv, cur, &lp) >= 0 ? "OK : remplir le tableau, case par case" : sv->hints[cur];
      if (hint) { /* aide du champ, avec une ampoule */
        int w = width_chars(hint), hx = w <= 41 ? 30 : 10;
        if (w <= 41) icon(ICON_LIGHTBULB, 8, hint_y - 1, CYAN, BG);
        if (w <= 44) text_rich(hint, (int)strlen(hint), hx, hint_y, 0, INK, BG);
        else text(hint, -1, 44, hx, hint_y, 0, INK, BG);
      }
    }
    if (full || prev != cur) fresh = 1;
    full = 0;
    prev = cur;
    eadk_event_t e = next_event();
    int pair, fa = list_field(sv, cur, &pair);
    if (fa >= 0 && (e == eadk_event_ok || e == eadk_event_right || event_digit(e) >= 0 || e == eadk_event_minus || e == eadk_event_dot)) {
      if (table_editor(sv, val, fa, pair)) e = eadk_event_exe; /* EXE dans le tableau : on calcule */
      else { full = 1; continue; }
    }
    char *f = val[cur];
    size_t L = strlen(f);
    char one[2] = {0, 0};
    const char *add = one;
    int d = event_digit(e);
    if (d >= 0) one[0] = (char)('0' + d);
    else if (e == eadk_event_dot) one[0] = '.';
    else if (e == eadk_event_minus) one[0] = '-';
    else if (e == eadk_event_division) one[0] = '/';
    else if (e == eadk_event_plus) one[0] = '+';
    else if (e == eadk_event_multiplication) one[0] = '*';
    else if (e == eadk_event_ee) one[0] = 'e';
    else if (e == eadk_event_space || e == eadk_event_comma) one[0] = ' '; /* séparateur de liste (statistiques) */
    else if (e >= eadk_event_upper_a && e <= eadk_event_upper_f) one[0] = (char)('A' + (e - eadk_event_upper_a));
    else if (event_letter(e) >= 'a') one[0] = event_letter(e); /* f(3+h), hexadécimal en minuscules */
    else { /* calcul formel : x (ou q), puissances, fonctions */
      static const struct { eadk_event_t e; const char *s; } k[] = {
        {eadk_event_xnt, "x"}, {eadk_event_lower_x, "x"}, {eadk_event_lower_q, "q"}, {eadk_event_upper_q, "q"},
        {eadk_event_lower_n, "n"}, {eadk_event_upper_n, "n"},
        {eadk_event_power, "^"}, {eadk_event_square, "^2"}, {eadk_event_left_parenthesis, "("},
        {eadk_event_right_parenthesis, ")"}, {eadk_event_exp, "e^("}, {eadk_event_ln, "ln("}, {eadk_event_sine, "sin("},
        {eadk_event_cosine, "cos("}, {eadk_event_tangent, "tan("}, {eadk_event_sqrt, "√("}, {eadk_event_pi, "π"},
        {eadk_event_greater, ">"}, {eadk_event_lower, "<"}, {eadk_event_equal, "="}};
      add = NULL;
      for (unsigned i = 0; i < sizeof k / sizeof k[0]; i++) if (k[i].e == e) add = k[i].s;
      /* x,n,t dans une suite : n (le champ d'exemple s'écrit avec n et sans x) */
      if (e == eadk_event_xnt && sv->defaults[cur] && strchr(sv->defaults[cur], 'n') && !strchr(sv->defaults[cur], 'x')) add = "n";
    }
    if (e == eadk_event_square && !fresh && L >= 4 && f[L - 1] == '(' && L + 2 < FIELD_LEN &&
        (!strncmp(f + L - 4, "sin", 3) || !strncmp(f + L - 4, "cos", 3) || !strncmp(f + L - 4, "tan", 3))) {
      strcpy(f + L - 1, "^2("); /* cos puis x² : cos²( comme on l'écrit, avant l'angle */
      add = NULL, e = EVENT_NONE;
    }
    if (add && *add) {
      if (fresh) { f[0] = 0; L = 0; } /* on tape une nouvelle valeur : l'ancienne s'efface */
      if (L + strlen(add) < FIELD_LEN) strcat(f, add);
      fresh = 0;
    } else if (e == eadk_event_backspace) {
      fresh = 0;
      while (L && ((unsigned char)f[L - 1] & 0xC0) == 0x80) L--; /* caractère UTF-8 entier (√, π) */
      if (L) L--;
      if (f[L] == '(') { /* "ln(", "sin(", "cos^2(" s'effacent d'un coup ; "f(" garde son f */
        static const char *const fn[] = {"ln", "sin", "cos", "tan"};
        size_t M = L >= 5 && f[L - 1] == '2' && f[L - 2] == '^' ? L - 2 : L;
        for (int i = 0; i < 4; i++) {
          size_t k = strlen(fn[i]);
          if (M >= k && !strncmp(f + M - k, fn[i], k)) { L = M - k; break; }
        }
      }
      f[L] = 0;
    } else if (e == eadk_event_clear) {
      f[0] = 0;
    } else if (e == eadk_event_up) {
      cur = (cur + sv->nfields - 1) % sv->nfields;
    } else if (e == eadk_event_down || (e == eadk_event_ok && cur < sv->nfields - 1)) {
      cur = (cur + 1) % sv->nfields;
    } else if (e == eadk_event_exe || e == eadk_event_ok) {
      double v[SOLVER_MAX_FIELDS];
      const char *s[SOLVER_MAX_FIELDS];
      for (int i = 0; i < sv->nfields; i++) { v[i] = parse_number(val[i]); s[i] = val[i]; }
      for (int i = sv->nfields; i < SOLVER_MAX_FIELDS; i++) { v[i] = NAN; s[i] = ""; }
      Out o = {out_buf, OUT_BUF_SIZE, 0};
      out_buf[0] = 0;
      trig_graph.on = 0;
      sv->run(v, s, &o);
      solver_graph(sv->id, v, s, &o); /* (le dessin de la réponse, quand il aide) */
      copie_reorder(&o);
      if (out_buf[0] == '!' && !strchr(out_buf, '=')) guide_popup(out_buf + 2); /* saisie à corriger : une carte le dit */
      else {
        hist_push(sv, val); /* (Derniers calculs) */ /* d'abord les réponses et « Pour la copie » ; le détail des calculs est replié derrière OK */
        { /* « Ta réponse » fausse : le verdict seul (l'erreur probable, la piste) ; la correction attend OK */
          static const char ta[] = "= Ta réponse\nFaux", corr[] = "= La correction\nOK : afficher la correction.\n";
          char *vend = strncmp(out_buf, ta, sizeof ta - 1) ? NULL : strstr(out_buf + 1, "\n= ");
          if (vend && strlen(vend + 1) > sizeof corr) {
            char save[sizeof corr];
            memcpy(save, vend + 1, sizeof corr);
            memcpy(vend + 1, corr, sizeof corr);
            eadk_event_t r = reader(sv->title, out_buf);
            memcpy(vend + 1, save, sizeof corr);
            if (r != eadk_event_ok && r != eadk_event_exe) { full = 1; continue; }
          }
        }
        char *cut = NULL, *cp = strstr(out_buf, "\n= Pour la copie\n");
        if (cp) cut = strstr(cp + 1, "\n= ");
        if (cut && !strncmp(cut, "\n= Le graphique\n", 16)) cut = strstr(cut + 1, "\n= "); /* (le graphique reste visible) */
        static const char more[] = "= Détail des calculs\nOK : afficher le détail.\n";
        if (cut && strlen(cut + 1) > sizeof more + 80) {
          char save[sizeof more];
          memcpy(save, cut + 1, sizeof more);
          memcpy(cut + 1, more, sizeof more);
          eadk_event_t r = reader(sv->title, out_buf);
          memcpy(cut + 1, save, sizeof more);
          if (r == eadk_event_ok || r == eadk_event_exe) reader(sv->title, out_buf);
        } else reader(sv->title, out_buf);
      }
      full = 1;
    } else if (e == eadk_event_back) {
      rep_calc(sv, val); /* (Reprendre : ce calculateur et ses valeurs) */
      return;
    }
  }
}

/* ---------- Listes (menus) dans la zone de contenu ---------- */

#define ROW_H 43
#define LIST_TOP 46
#define MENU_ROWS ((240 - LIST_TOP - FOOTER_H) / ROW_H)
#define MENU_CACHE 64

static void open_node(int idx);
static int parent_of(int idx);
static void home(void);
static int cur_node = -1;  /* la fiche ou le calculateur ouvert (touche + : favori) */

/* ---------- Favoris : touche + sur une fiche ou un calculateur ; carte « Favoris » de l'accueil ----------
   Gardés dans numrfav.py, en commentaires Python (« #F rubrique|titre » par ligne) : retrouvés par leur titre et
   celui de leur rubrique, ils survivent aux nouvelles versions de Nova. */
#define FAV_MAX 16
#define FAV_FILE "numrfav.py"
static short fav[FAV_MAX];
static int nfav;
static void fav_key(int idx, char *out, int cap) {
  int p = parent_of(idx);
  fmt(out, (size_t)cap, "%s|%s", p >= 0 ? nodes[p].title : "", nodes[idx].title);
}
static void fav_load(void) {
  char buf[1400], k[128];
  nfav = 0;
  int n = save_read(FAV_FILE, buf, sizeof buf);
  if (n <= 0) return;
  char *p = buf;
  while (p < buf + n && !*p) p++; /* (l'octet d'état du script, nul) */
  for (; (p = strstr(p, "#F ")) && nfav < FAV_MAX;) {
    p += 3;
    char *e = strchr(p, '\n'), *bar = strchr(p, '|');
    if (!e || !bar || bar > e) break;
    *e = 0;
    for (int i = 0; i < node_count; i++) {
      if (strcmp(nodes[i].title, bar + 1)) continue; /* le titre d'abord, la rubrique ensuite */
      fav_key(i, k, sizeof k);
      if (!strcmp(k, p)) { fav[nfav++] = (short)i; break; }
    }
    p = e + 1;
  }
}
static int fav_save(void) {
  static const char head[] = "# Tes favoris (garde ce fichier)\n";
  char buf[1400], k[128];
  int n = 0;
  buf[n++] = 0; /* (l'octet d'état des scripts Python) */
  memcpy(buf + n, head, sizeof head - 1);
  n += (int)sizeof head - 1;
  for (int i = 0; i < nfav; i++) {
    fav_key(fav[i], k, sizeof k);
    int l = (int)strlen(k);
    if (n + l + 5 >= (int)sizeof buf) break;
    memcpy(buf + n, "#F ", 3), n += 3;
    memcpy(buf + n, k, (size_t)l), n += l;
    buf[n++] = '\n';
  }
  buf[n++] = 0;
  return save_write(FAV_FILE, buf, n);
}
static int fav_index(int idx) {
  for (int i = 0; i < nfav; i++) if (fav[i] == idx) return i;
  return -1;
}
/* Une fiche, un calculateur ou un jeu (pas un dossier). */
static int fav_ok(int idx) { return idx > 0 && !nodes[idx].count; }
/* Ajoute ou retire, enregistre, et le dit en bas de l'écran. */
static void fav_toggle(int idx) {
  const char *msg;
  int i = fav_index(idx);
  if (i >= 0) {
    memmove(fav + i, fav + i + 1, sizeof fav[0] * (size_t)(nfav - i - 1));
    nfav--;
    msg = "Retiré des favoris";
  } else if (nfav >= FAV_MAX) msg = "16 favoris au maximum";
  else fav[nfav++] = (short)idx, msg = "Ajouté aux favoris";
  if (!fav_save()) msg = "Mémoire pleine : Paramètres > Mémoire";
  int w = width_chars(msg) * SMALL_W + 24, x = (320 - w) / 2, y = 196;
  soft(x, y, w, 24, R_PILL, 0, TEXT, BG);
  text(msg, -1, 40, x + 12, y + 4, 0, BG, TEXT);
  eadk_timing_msleep(700);
}

/* Nombre de pages d'une fiche (découpage complet du texte : on ne le fait qu'une fois par menu). */
static int fiche_pages(const Node *c) {
  const char *b = node_body(c);
  return pages(layout(b ? b : ""), 0, NULL);
}

static int is_game(const char *id);
static void subtitle(const Node *c, int npages, char *out, int cap) {
  if (is_game(c->solver)) { out[0] = 0; return; }
  if (c->solver) {
    const Solver *sv = strcmp(c->solver, "search") && strcmp(c->solver, "settings") ? solver_find(c->solver) : NULL;
    fmt(out, cap, "%s", sv ? sv->intro : "");
    return;
  }
  (void)npages;
  out[0] = 0; /* (plus de « 3 rubriques », « 13 calculateurs »… : le titre suffit) */
}

/* Icône d'une rubrique, d'après ce qu'elle contient. */
static int node_icon(int k) {
  const Node *c = &nodes[k];
  if (is_game(c->solver)) return ICON_GAMEPAD_2;
  if (c->solver) return !strcmp(c->solver, "search") ? ICON_SEARCH : !strcmp(c->solver, "settings") ? ICON_SETTINGS : ICON_CALCULATOR;
  if (!c->count) return strcmp(c->title, "Cours") ? ICON_FILE_TEXT : ICON_BOOK_OPEN;
  if (c->count == 2 && !strcmp(nodes[c->first].title, "Cours")) return ICON_BOOK_OPEN;
  if (!strncmp(c->title, "Ch. ", 4) || (c->count && !strcmp(nodes[c->first].title, "L'essentiel"))) return ICON_BOOK_OPEN;
  static const struct { const char *w; unsigned char icon; } by[] = {
    {"Seconde", ICON_GRADUATION_CAP}, {"Première", ICON_GRADUATION_CAP}, {"Terminale", ICON_GRADUATION_CAP},
    {"Math", ICON_SIGMA}, {"NSI", ICON_CODE},
    {"SES", ICON_TRENDING_UP}, {"conomie", ICON_TRENDING_UP}, {"Calcul", ICON_CALCULATOR},
    {"Bases", ICON_CALCULATOR}, {"Jeux", ICON_GAMEPAD_2}, {"emploi", ICON_LIGHTBULB}, {"Méthodes", ICON_LIGHTBULB}};
  for (unsigned i = 0; i < sizeof by / sizeof by[0]; i++) if (strstr(c->title, by[i].w)) return by[i].icon;
  return ICON_FOLDER;
}

/* Une carte de liste : icône dans un carré glace, titre en Geist, sous-titre, chevron. */
/* act : 0 normale, 1 choisie, 2 enfoncée (OK vient d'être appuyé) */
static int card_star; /* la carte suivante est un favori : une étoile à droite */
static void list_card(int i, int icon_id, const char *title, const char *sub, int act, int chev) {
  int x = CX + 8, y = LIST_TOP + i * ROW_H, w = 320 - CX - 16, h = ROW_H - 5;
  if (glass_home) { glass_row(CX + 8, y, w, h, icon_id, title, sub, act, chev, card_star); card_star = 0; return; }
  rgb in = act ? ICE : CARD;
  fill(CX + 8, y, w + 8, h, BG);
  soft(x, y, w, h, R_CARD, act == 2 ? 1 : act ? 2 : 0, in, BG);
  int iy = y + (h - 26) / 2;
  rbox(x + 7, iy, 26, 26, R_CTRL, act ? BLUE : ICE, in, 3);
  icon(icon_id, x + 11, iy + 4, act ? ON : INK, act ? BLUE : ICE);
  if (sub && sub[0]) {
    geist_text(F_CARD, title, -1, x + 41, y + 2, w - 41 - 22, TEXT, in);
    text_words(sub, (w - 41 - 22) / SMALL_W, x + 41, y + 19, MUTED, in);
  } else geist_text(F_CARD, title, -1, x + 41, y + (h - 16) / 2 - 1, w - 41 - 22, TEXT, in);
  if (chev) chevron(x + w - 16, y + (h - 9) / 2, 1, act ? INK : mix(MUTED, in, 45));
  else if (card_star) icon(ICON_STAR, x + w - 24, y + (h - 18) / 2, GOLD, in);
  card_star = 0;
}
static void menu_card(int idx, int k, int i, int act, unsigned char *pg) {
  const Node *c = &nodes[nodes[idx].first + k];
  int np = 0;
  if (!c->count && !c->solver) { /* nombre de pages : calculé une fois, puis gardé tant que le menu est ouvert */
    if (k < MENU_CACHE && pg[k]) np = pg[k];
    else { np = fiche_pages(c); if (k < MENU_CACHE) pg[k] = (unsigned char)(np > 255 ? 255 : np); }
  }
  char sub[48];
  subtitle(c, np, sub, sizeof sub);
  card_star = fav_index(nodes[idx].first + k) >= 0;
  list_card(i, node_icon(nodes[idx].first + k), c->title, sub, act, c->count != 0);
}
/* Section de la barre latérale qui contient la rubrique idx (0 = Accueil sinon). */
static int section_of(int idx) {
  int p;
  while (idx > 0 && (p = parent_of(idx)) > 0) idx = p;
  for (int i = 0; i < NSEC; i++) if (sec_node[i] == idx) return i;
  return 0;
}
static void menu_header(int idx, int sel, int num) {
  const Node *m = &nodes[idx];
  int n = m->count;
  char pos[16], sub[48];
  fmt(pos, sizeof pos, "%d/%d", (sel < 0 ? 0 : sel) + 1, n);
  int s = section_of(idx);
  subtitle(m, 0, sub, sizeof sub);
  content_header(m->title, num, num ? sections[s].desc : sub, n > MENU_ROWS ? pos : NULL);
}
/* Le fond d'une liste de n cartes, seulement autour d'elles : les cartes se dessinent ensuite par-dessus, sans écran vide
   entre les deux (moins de pixels envoyés, pas de clignotement). */
static void list_bg(int n) {
  int bottom = 240 - FOOTER_H, y = 44, w = 320 - CX - 16, h = ROW_H - 5;
  for (int i = 0; i < n; i++) {
    int cy = LIST_TOP + i * ROW_H;
    fill(CX, y, 320 - CX, cy - y, BG);
    fill(CX, cy, 8, h, BG);
    fill(CX + 8 + w, cy, 320 - (CX + 8 + w), h, BG);
    y = cy + h;
  }
  fill(CX, y, 320 - CX, bottom - y, BG);
}
static void menu_page(int idx, int sel, int top, int num, unsigned char *pg) {
  const Node *m = &nodes[idx];
  int n = m->count, shown = n - top < MENU_ROWS ? n - top : MENU_ROWS;
  menu_header(idx, sel, num);
  list_bg(shown);
  for (int i = 0; i < shown; i++) menu_card(idx, top + i, i, top + i == sel, pg);
}
/* OK sur une carte : elle s'enfonce un instant avant de s'ouvrir */
static void press_card(int idx, int k, int i, unsigned char *pg) {
  menu_card(idx, k, i, 2, pg);
  eadk_timing_msleep(35);
}

static void menu(int idx, int num) {
  const Node *m = &nodes[idx];
  int sel = 0, top = 0, n = m->count, full = 1, psel = 0, ptop = -1;
  unsigned char pg[MENU_CACHE];
  memset(pg, 0, sizeof pg);
  static const char *const keys[] = {"OK", "Ouvrir", "+", "Favori", "Retour", "Revenir"};
  for (;;) {
    if (sel < top) top = sel;
    if (sel >= top + MENU_ROWS) top = sel - MENU_ROWS + 1;
    if (full || top != ptop) { /* écran entier seulement si la liste défile */
      menu_page(idx, sel, top, num, pg);
      footer_at(CX, keys, 3, NULL);
    } else if (psel != sel) { /* même page : on ne redessine que l'ancienne et la nouvelle carte */
      menu_card(idx, psel, psel - top, 0, pg);
      menu_card(idx, sel, sel - top, 1, pg);
      if (n > MENU_ROWS && glass_home) menu_header(idx, sel, num);
      else if (n > MENU_ROWS) { char pos[16]; fmt(pos, sizeof pos, "%d/%d", sel + 1, n); list_pos(pos); }
    }
    full = 0;
    psel = sel;
    ptop = top;
    eadk_event_t e = next_event();
    int d = event_digit(e);
    if (e == eadk_event_down) sel = (sel + 1) % n;
    else if (e == eadk_event_up) sel = (sel + n - 1) % n;
    else if (e == eadk_event_right || e == eadk_event_ok || e == eadk_event_exe) { press_card(idx, sel, sel - top, pg); open_node(m->first + sel); full = 1; }
    else if (d >= 1 && d <= n) { sel = d - 1; open_node(m->first + sel); full = 1; }
    else if (e == eadk_event_plus && fav_ok(m->first + sel)) { fav_toggle(m->first + sel); full = 1; }
    else if (e == eadk_event_back || e == eadk_event_left) return;
  }
}

/* ---------- Recherche : la notion expliquée ---------- */

/* Minuscule sans accent : "Élasticité" -> "elasticite" */
static void simplify(const char *s, char *out, int cap) {
  int n = 0;
  for (; *s && n < cap - 1; s += clen(s)) {
    if (is_comb(s)) continue;
    char c = *s;
    if ((unsigned char)c >= 0x80) continue;
    out[n++] = c >= 'A' && c <= 'Z' ? c + 32 : c;
  }
  out[n] = 0;
}

/* a (la lettres) et b (lb lettres) diffèrent d'au plus une faute : une lettre en trop, en moins, changée, ou deux lettres inversées */
static int near1(const char *a, int la, const char *b, int lb) {
  if (la - lb > 1 || lb - la > 1) return 0;
  int i = 0;
  while (i < la && i < lb && a[i] == b[i]) i++;
  if (i == la && i == lb) return 1;
  if (la == lb) {
    if (!strncmp(a + i + 1, b + i + 1, (size_t)(la - i - 1))) return 1;                       /* une lettre changée */
    return i + 1 < la && a[i] == b[i + 1] && a[i + 1] == b[i] && !strncmp(a + i + 2, b + i + 2, (size_t)(la - i - 2)); /* inversées */
  }
  if (la > lb) return !strncmp(a + i + 1, b + i, (size_t)(lb - i));
  return !strncmp(a + i, b + i + 1, (size_t)(la - i));
}

/* Le titre t (simplifié) contient-il la recherche q ?
   3 : q tel quel ; 2 : tous les mots de q, dans n'importe quel ordre ; 1 : tous les mots, avec au plus une faute par mot (4 lettres et plus). */
static int qmatch(const char *t, const char *q) {
  if (strstr(t, q)) return 3;
  int all = 1, fuzzy = 0;
  for (const char *w = q; *w;) {
    while (*w == ' ') w++;
    if (!*w) break;
    int n = 0;
    while (w[n] && w[n] != ' ') n++;
    char word[24];
    int m = n < 23 ? n : 23;
    memcpy(word, w, (size_t)m); word[m] = 0;
    if (!strstr(t, word)) {
      static const char *const suf[] = {"ation", "ees", "ee", "es", "e", "s"};
      int ok = 0;
      for (int k = 0; k < 6 && !ok; k++) { /* sans sa fin : dérivée, dérivation, dérivés se retrouvent */
        int ls = (int)strlen(suf[k]);
        if (m - ls >= 4 && !strcmp(word + m - ls, suf[k])) { char st[24]; memcpy(st, word, (size_t)(m - ls)); st[m - ls] = 0; ok = strstr(t, st) != NULL; }
      }
      if (ok) { w += n; continue; }
      if (m >= 4) /* comparé au début de chaque mot du titre, à une lettre près */
        for (const char *u = t; *u && !ok; ) {
          while (*u && !(*u >= 'a' && *u <= 'z') && !(*u >= '0' && *u <= '9')) u++;
          int k = 0;
          while ((u[k] >= 'a' && u[k] <= 'z') || (u[k] >= '0' && u[k] <= '9')) k++;
          for (int L = m - 1; L <= m + 1 && !ok; L++)
            if (L > 0 && L <= k) ok = near1(word, m, u, L);
          u += k;
        }
      if (!ok) { all = 0; break; }
      fuzzy = 1;
    }
    w += n;
  }
  return all ? (fuzzy ? 1 : 2) : 0;
}

static int parent_of(int idx) {
  for (int i = 0; i < node_count; i++)
    if (idx >= nodes[i].first && idx < nodes[i].first + nodes[i].count) return i;
  return -1;
}

/* Phrase d'explication d'une rubrique : son « En bref », l'intro du calculateur, ou son contenu. */
/* Notion trouvée : la définition (ou l'idée de l'auteur) tirée de la fiche ; une section : l'« En bref » de la fiche. */
static void explain(int k, char *out, int cap);
static void notion_explain(int j, char *out, int cap) {
  const Notion *nt = &notions[j];
  if (nt->kind) {
    const char *b = node_body(&nodes[nt->node]);
    size_t len = strlen(nt->name);
    for (const char *p = b; p && *p;) {
      const char *q = p + 2; /* après « * » ou « - » */
      if ((p[0] == '*' || p[0] == '-') && p[1] == ' ' && !strncmp(q, nt->name, len) && !strncmp(q + len, " : ", 3)) {
        int n = 0;
        for (q += len + 3; *q && *q != '\n' && n < cap - 1; q++) out[n++] = *q;
        out[n] = 0;
        return;
      }
      const char *e = strchr(p, '\n');
      p = e ? e + 1 : NULL;
    }
  }
  explain(nt->node, out, cap);
}
static void explain(int k, char *out, int cap) {
  const Node *c = &nodes[k];
  const Node *src = c;
  if (c->count == 2 && !strcmp(nodes[c->first].title, "Cours")) src = &nodes[c->first + 1]; /* l'« En bref » est dans la méthode */
  else if (c->count && !strcmp(nodes[c->first].title, "L'essentiel")) src = &nodes[c->first]; /* chapitre : dans L'essentiel */
  const char *b = node_body(src); /* l'« En bref » est dans la méthode */
  if (b && !strncmp(b, "En bref : ", 10)) {
    int n = 0;
    for (b += 10; *b && *b != '\n' && n < cap - 1; b++) out[n++] = *b;
    out[n] = 0;
    return;
  }
  if (c->solver) { const Solver *sv = solver_find(c->solver); fmt(out, cap, "%s", sv ? sv->intro : "Ouvre-le avec OK."); return; }
  char sub[48];
  subtitle(c, 0, sub, sizeof sub);
  fmt(out, cap, c->count ? (sub[0] ? "Une rubrique : %s." : "Une rubrique : OK pour l'ouvrir.") : "Ouvre la fiche avec OK.", sub);
}

/* La bulle d'explication (jusqu'à 3 lignes). */
static void guide_say(int pose, int x, int y, const char *title, const char *msg) {
  if (glass_home) { (void)pose; fill(x, y, 2, 60, BG); fill(314, y, 6, 60, BG); glass_say(x + 2, y, title, msg); return; } /* (le verre couvre le reste) */
  fill(x, y, 320 - x, 60, BG);
  (void)pose; /* (plus de personnage : la bulle seule, sur toute la largeur) */
  int bx = x + 2, bw = 312 - bx;
  soft(bx, y, bw, 58, R_CARD, 0, CARD, BG);
  int ty = y + 4;
  if (title) { geist_text(F_CARD, title, -1, bx + 10, ty, bw - 20, INK, CARD); ty += 19; }
  Line l[5];
  int cw = (bw - 20) / SMALL_W, max = title ? 2 : 3, n = wrap_text(msg, cw, l, max + 1);
  for (int i = 0; i < n && i < max; i++) {
    if (i == max - 1 && n > max) { /* trop long : on coupe la dernière ligne avec "..." */
      char b[64];
      int len = l[i].len;
      while (len > 0 && width_n(l[i].p, len) > cw - 3) len--;
      while (len > 0 && ((unsigned char)l[i].p[len] & 0xC0) == 0x80) len--;
      while (len > 0 && is_comb(l[i].p + len)) len--;
      memcpy(b, l[i].p, len);
      strcpy(b + len, "...");
      text(b, -1, cw, bx + 10, ty + i * 14, 0, TEXT, CARD);
    } else text_rich(l[i].p, l[i].len, bx + 10, ty + i * 14, 0, TEXT, CARD);
  }
}

static char event_letter(eadk_event_t e);
#define MAX_RESULTS 60
/* Clavier virtuel de la recherche (touche Toolbox) : boutons arrondis. */
#define KB_N 29
#define KB_Y 128
static void kb_pos(int i, int *x, int *y, int *w) {
  static const unsigned char row_start[4] = {0, 10, 20, 26}, row_x[3] = {CX + 25, CX + 25, CX + 79};
  int r = i >= 26 ? 3 : i >= 20 ? 2 : i >= 10 ? 1 : 0;
  *y = KB_Y + r * 22;
  if (r < 3) { *x = row_x[r] + (i - row_start[r]) * 27; *w = 24; }
  else { static const short bx[3] = {CX + 25, CX + 95, CX + 225}, bw[3] = {64, 124, 64}; *x = bx[i - 26]; *w = bw[i - 26]; }
}
static void search_key(int i, int active) {
  static const char letters[] = "AZERTYUIOPQSDFGHJKLMWXCVBN";
  static const char *const big[3] = {"Effacer", "Espace", "OK"};
  int x, y, w;
  kb_pos(i, &x, &y, &w);
  char l[2] = {letters[i < 26 ? i : 0], 0};
  const char *lab = i < 26 ? l : big[i - 26];
  rgb bg = active ? ICE : CARD, fg = active || i == 28 ? INK : TEXT; /* touche choisie : enfoncée */
  fill(x, y, w, 19, BG);
  soft(x, y, w, 20, R_CTRL, active ? 2 : 0, bg, BG);
  text(lab, -1, 8, x + (w - width_chars(lab) * SMALL_W) / 2 + active, y + 2 + active, 0, fg, bg);
}
static int search_key_move(int selected, int direction) {
  int x, y, w;
  kb_pos(selected, &x, &y, &w);
  if (direction == 1 || direction == -1) {
    int first = selected, last = selected, fx, fy, fw;
    while (first > 0 && (kb_pos(first - 1, &fx, &fy, &fw), fy == y)) first--;
    while (last < KB_N - 1 && (kb_pos(last + 1, &fx, &fy, &fw), fy == y)) last++;
    return selected == (direction > 0 ? last : first) ? (direction > 0 ? first : last) : selected + direction;
  }
  int best = selected, distance = 10000;
  for (int i = 0; i < KB_N; i++) {
    int ix, iy, iw;
    kb_pos(i, &ix, &iy, &iw);
    if (iy - y != (direction > 0 ? 22 : -22)) continue; /* rangée juste en dessous / au-dessus */
    int dd = ix + iw / 2 - x - w / 2;
    if (dd < 0) dd = -dd;
    if (dd < distance) { distance = dd; best = i; }
  }
  return best;
}

static void search_draw_box(const char *q, int focus) {
  if (glass_home) {
    cv_begin(CX, 0, 320 - CX, 40);
    cv_glass(CX + 8, 6, 320 - CX - 16, 28, R_CTRL, focus ? glass_sel_tint() : glass_tint(), focus ? 100 : glass_k(), glass_rim(focus));
    rgb fg = focus ? glass_sel_fg() : glass_fg();
    cv_icon(ICON_SEARCH, CX + 16, 12, focus ? glass_sel_fg() : glass_muted());
    char shown[32];
    fmt(shown, sizeof shown, focus ? "%s_" : "%s", q);
    if (*q || focus) cv_native(shown, -1, 22, CX + 42, 11, 1, fg);
    cv_end();
    return;
  }
  fill(CX, 0, 320 - CX, 40, BG);
  soft(CX + 8, 6, 320 - CX - 16, 28, R_CTRL, focus ? 2 : 1, ICE, BG);
  icon(ICON_SEARCH, CX + 16, 12, focus ? INK : MUTED, ICE);
  char shown[32];
  fmt(shown, sizeof shown, focus ? "%s_" : "%s", q);
  if (*q || focus) text(shown, -1, 22, CX + 42, 11, 1, TEXT, ICE);
}

static char search_first; /* la lettre tapée sur l'accueil, qui a ouvert la recherche */
static void search_screen(void) {
  static char q[24];
  if (search_first) { q[0] = search_first; q[1] = 0; search_first = 0; }
  static const char keyboard_letters[] = "azertyuiopqsdfghjklmwxcvbn";
  static short res[MAX_RESULTS];
  static const char *const keys[] = {"Toolbox", "Clavier", "OK", "Ouvrir"}, *const kb_keys[] = {"Toolbox", "Fermer", "OK", "Taper"};
  int sel = 0, top = 0, keyboard = 0, key_sel = 0, nres = 0, dirty = 1;
  char drawn_q[sizeof q]; /* ce qui est à l'écran (drawn_kb < 0 : rien) */
  int drawn_kb = -1, drawn_sel = -1, drawn_top = -1;
  for (;;) {
    if (dirty) { /* nouvelle recherche seulement quand le mot change */
      nres = 0;
      if (q[0]) {
        char t[64];
        /* d'abord ce qui correspond exactement ou mot à mot, puis, s'il reste de la place, à une faute près */
        for (int round = 0; round < 2; round++)
        for (int pass = 0; pass < 3; pass++) { /* titres de fiches, puis notions dans les fiches, puis calculateurs */
          if (pass == 0) /* d'abord les calculateurs dont un mot d'énoncé correspond (« taux de variation ») */
            for (int j = 0; j < notion_count && nres < MAX_RESULTS; j++) {
              int sc = notions[j].kind == 3 && strlen(q) >= 3 ? qmatch(notions[j].name, q) : 0, dup = 0; /* (pas dès la 1re lettre) */
              if (round ? sc != 1 : sc < 2) continue;
              for (int r = 0; r < nres; r++) dup |= res[r] == notions[j].node;
              if (!dup) res[nres++] = (short)notions[j].node;
            }
          if (pass == 1) {
            for (int j = 0; j < notion_count && nres < MAX_RESULTS; j++) {
              if (notions[j].kind == 3) continue;
              simplify(notions[j].name, t, sizeof t);
              int sc = qmatch(t, q);
              if (!sc && strchr(q, ' ')) { /* « derivee produit » : produit dans la notion, dérivée dans le titre de la fiche */
                int hit = 0;
                for (const char *w = q; *w && !hit;) {
                  while (*w == ' ') w++;
                  char word[24]; int n = 0;
                  while (w[n] && w[n] != ' ') n++;
                  int m = n < 23 ? n : 23; memcpy(word, w, (size_t)m); word[m] = 0;
                  hit = m && qmatch(t, word);
                  w += n;
                }
                if (hit) {
                  char t2[128];
                  size_t L = strlen(t);
                  if (L < sizeof t2 - 2) {
                    memcpy(t2, t, L); t2[L] = ' ';
                    int nd = notions[j].node, pa = parent_of(nd); /* « Cours », « Méthode »... : le vrai titre est celui du parent */
                    simplify(nodes[pa > 0 ? pa : nd].title, t2 + L + 1, (int)(sizeof t2 - L - 1));
                    sc = qmatch(t2, q);
                    if (sc == 3) sc = 2;
                  }
                }
              }
              if (round ? sc != 1 : sc < 2) continue;
              int dup = 0; /* même nom qu'une fiche déjà trouvée : inutile de le répéter */
              for (int r = 0; r < nres && !dup; r++) dup = res[r] >= 0 ? !strcmp(nodes[res[r]].title, notions[j].name) : res[r] == -1 - j;
              if (!dup) res[nres++] = (short)(-1 - j);
            }
          } else
          for (int i = 1; i < node_count && nres < MAX_RESULTS; i++) {
            const char *sv = nodes[i].solver;
            if ((sv != NULL) != (pass == 2) || (sv && (!strcmp(sv, "search") || !strcmp(sv, "settings")))) continue;
            int dup = 0;
            for (int j = 0; j < nres; j++) dup |= res[j] == i || (sv && res[j] >= 0 && nodes[res[j]].solver && !strcmp(nodes[res[j]].solver, sv));
            simplify(nodes[i].title, t, sizeof t);
            int sc = qmatch(t, q);
            if (!dup && (round ? sc == 1 : sc >= 2)) res[nres++] = (short)i;
          }
        }
      }
      dirty = 0;
    }
    if (sel >= nres) sel = nres ? nres - 1 : 0;
    int rows = keyboard ? 0 : 3, y0 = 104;
    if (sel < top) top = sel;
    if (rows && sel >= top + rows) top = sel - rows + 1;
    /* on ne redessine que ce qui change : le mot (barre et tout le reste), ou la carte choisie (bulle et cartes) */
    int all = drawn_kb < 0 || strcmp(q, drawn_q) || keyboard != drawn_kb, shown = nres - top < rows ? nres - top : rows;
    if (all) {
      search_draw_box(q, 1);
      int y = 40, bottom = 240 - FOOTER_H;
      if (q[0] && !keyboard) { /* le fond seulement autour de la bulle et des cartes : elles couvrent le reste */
        fill(CX, 40, 320 - CX, 2, BG);
        fill(CX, 42, 6, 60, BG);
        y = 102;
        for (int i = 0; i < shown; i++) {
          int cy = y0 + i * 38;
          fill(CX, y, 320 - CX, cy - y, BG);
          fill(CX, cy, 8, 34, BG);
          fill(312, cy, 8, 34, BG);
          y = cy + 34;
        }
      }
      fill(CX, y, 320 - CX, bottom - y, BG);
      memcpy(drawn_q, q, sizeof drawn_q);
      drawn_kb = keyboard;
    }
    if (!all && sel == drawn_sel) {} /* (rien n'a changé) */
    else if (!q[0]) guide_say(GUIDE_EXPLIQUE, CX + 6, 42, "Cherche une notion", "Tape les lettres au-dessus des touches, sans alpha. Ex : derive, pib, boucle");
    else if (!nres) guide_say(GUIDE_ERREUR, CX + 6, 42, "Hmm...", "Rien trouvé. Essaie un mot plus court.");
    else { /* la notion choisie, expliquée avec la phrase « En bref » de sa fiche */
      char msg[160];
      if (res[sel] >= 0) explain(res[sel], msg, sizeof msg);
      else notion_explain(-1 - res[sel], msg, sizeof msg);
      if (msg[0] >= 'a' && msg[0] <= 'z' && ((msg[1] >= 'a' && msg[1] <= 'z') || (unsigned char)msg[1] >= 0x80))
        msg[0] = (char)(msg[0] - 32); /* phrase : majuscule au début (pas « f'(a) », « u_n » : des maths) */
      guide_say(GUIDE_EXPLIQUE, CX + 6, 42, NULL, msg);
    }
    if (keyboard) { if (all) for (int i = 0; i < KB_N; i++) search_key(i, i == key_sel); }
    else
      for (int i = 0; i < shown; i++) {
        int r = res[top + i], k = r >= 0 ? r : notions[-1 - r].node, act = top + i == sel;
        if (!all && top == drawn_top && top + i != sel && top + i != drawn_sel) continue; /* (même page : 2 cartes) */
        char path[64] = "";
        int p = r >= 0 ? parent_of(k) : k, pp = p > 0 ? parent_of(p) : -1; /* notion : chemin = sa fiche */
        if (r < 0 && !strcmp(nodes[p].title, "Cours") && pp > 0) { p = pp; pp = parent_of(pp); } /* « Dérivation > Cours » -> « Dérivation » */
        if (pp > 0) fmt(path, sizeof path, "%s > %s", nodes[pp].title, nodes[p].title);
        else if (p > 0) fmt(path, sizeof path, "%s", nodes[p].title);
        /* même carte que les menus, sous la bulle */
        int x = CX + 8, y = y0 + i * 38, w = 320 - CX - 16, h = 34;
        if (glass_home) {
          int ic = r >= 0 ? node_icon(k) : notions[-1 - r].kind == 1 ? ICON_LIGHTBULB : notions[-1 - r].kind == 2 ? ICON_GRADUATION_CAP : ICON_FILE_TEXT;
          glass_row(x, y, w, h, ic, r >= 0 ? nodes[k].title : notions[-1 - r].name, path, act, 0, 0);
          continue;
        }
        rgb in = act ? ICE : CARD;
        soft(x, y, w, h, R_CARD, act ? 2 : 0, in, BG);
        int ic = r >= 0 ? node_icon(k) : notions[-1 - r].kind == 1 ? ICON_LIGHTBULB : notions[-1 - r].kind == 2 ? ICON_GRADUATION_CAP : ICON_FILE_TEXT;
        icon(ic, x + 8, y + 8, INK, in);
        geist_text(F_CARD, r >= 0 ? nodes[k].title : notions[-1 - r].name, -1, x + 34, y + 1, w - 42, TEXT, in);
        text(path, -1, (w - 42) / SMALL_W, x + 34, y + 18, 0, MUTED, in);
      }
    if (all) footer_at(CX, keyboard ? kb_keys : keys, 2, NULL);
    drawn_sel = sel, drawn_top = top;
    for (;;) { /* touches du clavier virtuel : on ne redessine que les deux touches concernées */
      eadk_event_t e = next_event();
      /* les lettres sans alpha : chaque touche tape la lettre écrite au-dessus (exp = a, sin = g, 7 = m, - = espace) */
      char ch = e >= eadk_event_exp && e <= eadk_event_minus ? event_letter((eadk_event_t)(e + eadk_event_lower_a - eadk_event_exp)) : 0;
      if (!ch) ch = event_letter(e);
      size_t L = strlen(q);
      if (keyboard && (e == eadk_event_left || e == eadk_event_right || e == eadk_event_up || e == eadk_event_down)) {
        int old = key_sel;
        key_sel = search_key_move(key_sel, e == eadk_event_right ? 1 : e == eadk_event_left ? -1 : e == eadk_event_down ? 2 : -2);
        search_key(old, 0);
        search_key(key_sel, 1);
        continue;
      }
      if (e == eadk_event_toolbox) { keyboard = !keyboard; top = 0; }
      else if (keyboard && (e == eadk_event_ok || e == eadk_event_exe)) {
        if (key_sel < 26) { if (L + 1 < sizeof q) { q[L] = keyboard_letters[key_sel]; q[L + 1] = 0; } }
        else if (key_sel == 26 && L) q[L - 1] = 0;
        else if (key_sel == 27 && L + 1 < sizeof q) { q[L] = ' '; q[L + 1] = 0; }
        else if (key_sel == 28) keyboard = 0;
        sel = top = 0;
        dirty = 1;
      }
      else if (ch && !keyboard) { if (L + 1 < sizeof q) { q[L] = ch; q[L + 1] = 0; sel = top = 0; dirty = 1; } }
      else if (e == eadk_event_backspace) { if (L) q[L - 1] = 0; sel = top = 0; dirty = 1; }
      else if (e == eadk_event_clear) { q[0] = 0; sel = top = 0; dirty = 1; }
      else if (!keyboard && e == eadk_event_down && nres) sel = (sel + 1) % nres;
      else if (!keyboard && e == eadk_event_up && nres) sel = (sel + nres - 1) % nres;
      else if (!keyboard && (e == eadk_event_ok || e == eadk_event_exe) && nres) {
        if (res[sel] >= 0) open_node(res[sel]);
        else { g_jump = -1 - res[sel]; open_node(notions[g_jump].node); g_jump = -1; } /* la fiche s'ouvre sur la notion */
        drawn_kb = -1;
      }
      else if (e == eadk_event_back || (e == eadk_event_left && !keyboard)) { if (keyboard) keyboard = 0; else return; }
      else continue;
      break;
    }
  }
}

static void settings_screen(void);

/* Titre affiché pour une fiche : « L'essentiel », « Cours », « Méthode » ne disent pas de quoi on parle ->
   le nom du chapitre (« Ch. 2 Suites »), suivi de « · Cours » s'il reste de la place. */
/* ---------- Reprendre : la dernière chose ouverte, et la page de chaque fiche ----------
   Un petit fichier de la calculatrice, comme les favoris : « #R » la dernière fiche (f), le dernier calculateur et ses
   valeurs (c) ou une série Réviser en cours (r) ; « #P » la page des 8 dernières fiches lues. Chaque rubrique est notée
   avec une lettre tirée de son titre : après une mise à jour du contenu, un numéro qui a changé n'ouvre pas une autre fiche. */
#define REP_FILE "numrrep.py"
#define REP_BUF 1000
#define REP_PAGES 8
static const char rep_head[] = "# NumR : reprendre ou tu en etais (garde ce fichier)\n";
static char rep_kind; /* 'f', 'c', 'r' ou 0 : ce que propose « Reprendre » */
static char node_tag(int idx) {
  unsigned h = 5381;
  for (const char *p = nodes[idx].title; *p; p++) h = h * 33 + (unsigned char)*p;
  return (char)('A' + h % 26);
}
static int rd_int(const char **p) {
  int v = 0;
  while (**p == ' ') (*p)++;
  while (**p >= '0' && **p <= '9' && v < 100000) v = v * 10 + *(*p)++ - '0';
  return v;
}
static int rep_node(const char **p) { /* « 123K » : la rubrique 123, si sa lettre est toujours K ; -1 sinon */
  int idx = rd_int(p);
  char t = **p;
  if (t) (*p)++;
  return idx > 0 && idx < node_count && node_tag(idx) == t ? idx : -1;
}
static int rep_lines(char *buf, char **ln, int max) { /* lit le fichier ; ln : ses lignes « #R ... » et « #P ... » */
  int n = save_read(REP_FILE, buf, REP_BUF), k = 0;
  if (n <= 0) return 0;
  for (char *p = buf, *e; k < max && (e = memchr(p, '\n', (size_t)(buf + n - p))); p = e + 1) {
    *e = 0;
    if (p[0] == '#' && (p[1] == 'R' || p[1] == 'P') && p[2] == ' ') ln[k++] = p;
  }
  return k;
}
/* Réécrit le fichier : la ligne R (sinon l'ancienne), puis la page de la fiche pidx (si pidx > 0) devant les autres. */
static void rep_save(const char *R, int pidx, int ptop) {
  char buf[REP_BUF], out[REP_BUF], *ln[REP_PAGES + 2];
  int k = rep_lines(buf, ln, REP_PAGES + 2), n = 0, np = 0;
  out[n++] = 0; /* (l'octet d'état des scripts Python) */
  n += fmt(out + n, sizeof out - n, "%s", rep_head);
  if (R) n += fmt(out + n, sizeof out - n, "#R %s\n", R);
  for (int i = 0; i < k; i++) if (!R && ln[i][1] == 'R') n += fmt(out + n, sizeof out - n, "%s\n", ln[i]);
  if (pidx > 0) n += fmt(out + n, sizeof out - n, "#P %d%c %d\n", pidx, node_tag(pidx), ptop), np++;
  for (int i = 0; i < k && np < REP_PAGES; i++) {
    const char *p = ln[i] + 3;
    if (ln[i][1] != 'P' || (pidx > 0 && rep_node(&p) == pidx)) continue;
    if (n + (int)strlen(ln[i]) + 3 >= (int)sizeof out) break;
    n += fmt(out + n, sizeof out - n, "%s\n", ln[i]), np++;
  }
  if (n >= (int)sizeof out - 1) return; /* (ne devrait pas arriver : rien n'est écrit plutôt qu'un fichier coupé) */
  out[n++] = 0;
  save_write(REP_FILE, out, n);
}
static int rep_page(int idx) { /* la page où l'on était dans cette fiche (sa première ligne), 0 sinon */
  char buf[REP_BUF], *ln[REP_PAGES + 2];
  int k = rep_lines(buf, ln, REP_PAGES + 2);
  for (int i = 0; i < k; i++) {
    const char *p = ln[i] + 3;
    if (ln[i][1] == 'P' && rep_node(&p) == idx) return rd_int(&p);
  }
  return 0;
}
static void rep_fiche(int idx, int top) { /* on lit cette fiche : Reprendre la propose, à cette page */
  char R[16];
  fmt(R, sizeof R, "f %d%c", idx, node_tag(idx));
  rep_save(R, top >= 0 ? idx : 0, top);
  rep_kind = 'f';
}
static void rep_load(void) { /* au lancement : ce que propose Reprendre */
  char buf[REP_BUF], *ln[REP_PAGES + 2];
  int k = rep_lines(buf, ln, REP_PAGES + 2);
  for (int i = 0; i < k; i++) {
    if (ln[i][1] != 'R') continue;
    const char *p = ln[i] + 4;
    char c = ln[i][3];
    if (c == 'r') rep_kind = 'r';
    else if ((c == 'f' || c == 'c') && p[0] == ' ' && (p++, last_open = rep_node(&p)) >= 0) rep_kind = c;
  }
}

static const char *fiche_title(int idx) {
  static char t[80];
  const char *n = nodes[idx].title;
  if (strcmp(n, "L'essentiel") && strcmp(n, "Cours") && strcmp(n, "Méthode")) return n;
  int p = parent_of(idx);
  if (p <= 0) return n;
  if (!strcmp(n, "L'essentiel")) return nodes[p].title;
  fmt(t, sizeof t, "%s · %s", nodes[p].title, n);
  return title_width(t, (int)strlen(t)) > 0 && title_width(t, (int)strlen(t)) <= 240 ? t : nodes[p].title;
}

static void open_node_(int idx);
static void open_node(int idx) { /* les listes restent en verre ; fiches, calculateurs, jeux et paramètres : fond normal */
  const Node *c = &nodes[idx];
  int g = glass_home;
  if ((!c->count || c->solver) && !(c->solver && !strcmp(c->solver, "historique"))) set_home(0); /* (Derniers calculs : une liste) */
  open_node_(idx);
  set_home(g);
}
static void hist_screen(void);
static void open_node_(int idx) {
  const Node *c = &nodes[idx];
  int was = cur_node;
  if (S.open && c->count == 2 && !strcmp(nodes[c->first].title, "Cours")) { /* Paramètres : cours ou méthode direct */
    last_node = idx;
    reader(c->title, node_body(&nodes[c->first + S.open - 1]));
    return;
  }
  if (c->solver && !strcmp(c->solver, "settings")) settings_screen();
  else if (c->solver && !strcmp(c->solver, "search")) search_screen();
  else if (c->solver && !strcmp(c->solver, "historique")) hist_screen();
  else if (is_game(c->solver)) { if (!game_run(c->solver)) reader(c->title, GAME_MISSING); }
  else if (c->solver) {
    const Solver *sv = solver_find(c->solver);
    cur_node = last_open = idx;
    if (sv) solver_screen(sv);
    else reader(c->title, "! Calculateur introuvable.");
    cur_node = was;
  } else if (c->count) menu(idx, 0);
  else {
    last_node = last_open = idx;
    cur_node = idx;
    rep_fiche(idx, -1); /* (dès l'ouverture : la touche Home quitte sans repasser par ici) */
    rd_top = rep_page(idx); /* on retrouve la page où l'on était */
    reader(fiche_title(idx), node_body(c));
    rep_fiche(idx, rd_top);
    cur_node = was;
  }
}

/* ---------- Horloge ----------
   Les applis n'ont pas accès à l'heure de la calculatrice : seulement au temps écoulé depuis son allumage. On règle
   donc l'heure une fois (Paramètres > Horloge) ; on garde l'heure réglée et l'instant du réglage, et l'horloge avance
   avec ce temps écoulé. Une calculatrice réinitialisée (temps écoulé plus petit) demande un nouveau réglage. */
#define CLOCK_FILE "numrclock.py"
static int clk_on, clk_base; /* l'heure réglée, en minutes depuis minuit */
static uint64_t clk_ms;      /* le temps écoulé au moment du réglage */
static void clock_load(void) {
  char d[80];
  int n = save_read(CLOCK_FILE, d, sizeof d - 1);
  clk_on = 0;
  if (n <= 0) return;
  d[n] = 0;
  char *p = d;
  while (p < d + n && !*p) p++;
  if (!(p = strstr(p, "#C "))) return;
  p += 3;
  long b = strtol(p, &p, 10);
  unsigned long long m = strtoull(p, &p, 10);
  if (b < 0 || b >= 1440 || (uint64_t)m > eadk_timing_millis()) return; /* (calculatrice réinitialisée : à refaire) */
  clk_base = (int)b, clk_ms = (uint64_t)m, clk_on = 1;
}
static int clock_now(void) { /* minutes depuis minuit, ou -1 */
  if (!clk_on) return -1;
  uint64_t t = eadk_timing_millis();
  if (t < clk_ms) { clk_on = 0; return -1; }
  return (int)((clk_base + (t - clk_ms) / 60000) % 1440);
}
static int clock_save(int on, int minutes) {
  char d[80], num[24];
  int n = 0;
  d[n++] = 0;
  n += fmt(d + n, sizeof d - n, "# Ton horloge (garde ce fichier)\n");
  if (on) {
    uint64_t t = eadk_timing_millis();
    int k = 0;
    do num[k++] = (char)('0' + t % 10), t /= 10; while (t && k < 23); /* (à l'envers) */
    n += fmt(d + n, sizeof d - n, "#C %d ", minutes);
    while (k) d[n++] = num[--k];
    d[n++] = '\n';
  }
  d[n++] = 0;
  int ok = save_write(CLOCK_FILE, d, n);
  clock_load();
  return ok;
}
static void clock_text(char *b, int m) { fmt(b, 8, "%d%d:%d%d", m / 600, m / 60 % 10, m % 60 / 10, m % 10); }
static void clock_screen(void) {
  char t[5] = "";
  int n = 0, err = 0, cur = clock_now();
  if (cur >= 0) { char c[8]; clock_text(c, cur); t[0] = c[0], t[1] = c[1], t[2] = c[3], t[3] = c[4], n = 4; }
  for (;;) {
    top_bar("Horloge", NULL);
    fill(0, HEADER_H, 320, 240 - HEADER_H - FOOTER_H, BG);
    text("Tape 4 chiffres : 1405 pour 14:05.", -1, 44, 10, HEADER_H + 10, 0, MUTED, BG);
    char show[8] = "__:__";
    for (int i = 0; i < n; i++) show[i < 2 ? i : i + 1] = t[i];
    soft(90, 86, 140, 52, R_CARD, 1, ICE, BG);
    geist_text(F_TITLE, show, -1, 160 - geist_width(F_TITLE, show, -1) / 2, 104, 130, INK, ICE);
    text(err ? "Heure impossible : de 00:00 à 23:59." : "Elle avance tant que la calculatrice est", -1, 44, 10, 156, 0, err ? RED : MUTED, BG);
    if (!err) text("allumée. Si elle retarde, règle-la ici.", -1, 44, 10, 172, 0, MUTED, BG);
    text("Effacer : plus d'horloge.", -1, 44, 10, 196, 0, MUTED, BG);
    static const char *const keys[] = {"OK", "Valider", "Retour", "Annuler"};
    footer_at(0, keys, 2, NULL);
    eadk_event_t e = next_event();
    int d = event_digit(e);
    err = 0;
    if (d >= 0 && n < 4) t[n++] = (char)('0' + d);
    else if (d >= 0) { t[0] = (char)('0' + d), n = 1; }
    else if (e == eadk_event_backspace && n) n--;
    else if (e == eadk_event_clear || (e == eadk_event_backspace && !n)) { clock_save(0, 0); return; }
    else if ((e == eadk_event_ok || e == eadk_event_exe) && n == 4) {
      int h = (t[0] - '0') * 10 + t[1] - '0', m = (t[2] - '0') * 10 + t[3] - '0';
      if (h > 23 || m > 59) err = 1;
      else { clock_save(1, h * 60 + m); return; }
    } else if (e == eadk_event_back || e == eadk_event_left) return;
  }
}

/* ---------- Paramètres ---------- */

static const char about_text[] =
  "En bref : cette appli t'aide à réviser le lycée sur ta NumWorks, sans Internet.\n"
  "= L'appli\n"
  "* Créé par Ryan.\n"
  "Des fiches, des cours et des calculateurs pour réviser le lycée : Maths, NSI et SES.\n"
  "= Comment c'est écrit\n"
  "- Des phrases courtes, avec des mots simples.\n"
  "- Chaque fiche commence par \"En bref\" : l'idée en une phrase.\n"
  "- La Recherche résume chaque notion avec la phrase \"En bref\" de sa fiche.\n"
  "= Se déplacer\n"
  "- Flèches pour choisir, OK ou droite pour entrer.\n"
  "- Retour ou gauche : revenir. Touches 1 à 9 : accès direct.\n"
  "- Dans une fiche : gauche/droite = page d'avant/d'après.\n"
  "= Les encadrés\n"
  "! Encadré bleu : à apprendre par cœur.\n"
  "* Encadré cyan : une définition.\n"
  "Ex : un exemple corrigé.\n"
  "En clair : une explication sans jargon.\n"
  "= Note sur l'app\n"
  "- Tout suit le programme du lycée, de la Seconde à la Terminale.\n"
  "- Elle est désactivée en mode examen, comme toutes les applis NumWorks.\n"
  "= Crédits\n"
  "- Icônes : Lucide (lucide.dev, licence ISC).\n"
  "- Titres : police Geist de Vercel (SIL Open Font License).\n"
  "- Snake, Puissance 4 et Moto X3M viennent de NumPlay, par Mason363 (licence GPL-3.0, github.com/Mason363/NumPlay). Ici, toutes les motos et couleurs sont débloquées.\n"
  "= Sauvegarde\n"
  "Les paramètres sont enregistrés dans ryannote.py (appli Python). Si la sauvegarde échoue, ils restent actifs jusqu'à la fermeture : libère de la place dans Python puis réessaie. Supprimer ryannote.py remet les réglages d'origine.";

static const char *const set_labels[] = {"Couleur", "Horloge", "Mémoire", "À propos", "Réinitialiser"};
#define SET_NV 1 /* réglage à valeurs (la couleur) ; puis Horloge, Mémoire, À propos et Réinitialiser */
static const char *set_value(int i, int v) { (void)i; return fond_names[v]; }
#define SET_N 5
#define SET_ROWS SET_N /* (tout tient : pas de défilement) */
#define SET_Y0 50
#define SET_RH 26
static void settings_row(int i, int r, int act) {
  int *val[SET_NV] = {&S.dark};
  int x = CX + 8, w = 320 - CX - 16, y = SET_Y0 + r * SET_RH, h = SET_RH - 2;
  if (glass_home) { /* une plaque de verre par réglage : nom, valeur à droite, flèches quand elle est choisie */
    rgb fg = act ? glass_sel_fg() : glass_fg(), mu = act ? glass_sel_fg() : glass_muted();
    cv_begin(x, y, w, SET_RH);
    h -= 2; /* la plaque, et sa tranche 3D de 3 px dessous */
    cv_slab(x, y, w, h, R_CTRL, 3, act ? mix(BLUE, 0x0A192D, 55) : 0x0A192D, act ? 100 : FOND_BLANC ? 30 : 60, act ? 100 : FOND_BLANC ? 18 : 40);
    cv_glass(x, y, w, h, R_CTRL, act ? glass_sel_tint() : glass_tint(), act ? 100 : glass_k(), glass_rim(act));
    cv_label(F_CARD, set_labels[i], x + 10, y + 3, 130, fg);
    if (i < SET_NV) {
      const char *v = set_value(i, *val[i]);
      int vx = x + w - 16 - width_chars(v) * SMALL_W;
      cv_native(v, -1, 13, vx, y + 5, 0, mu);
      if (act) for (int k = 0; k < 4; k++) { cv_mix(vx - 6 + k, y + 12 - k, fg, 100); cv_mix(vx - 6 + k, y + 12 + k, fg, 100); }
      if (act) cv_chevron(x + w - 11, y + 8, fg);
    } else cv_chevron(x + w - 14, y + 8, mu);
    cv_end();
    return;
  }
  rgb in = act ? ICE : CARD;
  fill(x, y, w, SET_RH, BG);
  soft(x, y, w, h, R_CTRL, act ? 2 : 0, in, BG);
  geist_text(F_CARD, set_labels[i], -1, x + 10, y + 1, 130, TEXT, in);
  if (i < SET_NV) {
    const char *v = set_value(i, *val[i]);
    int vx = x + w - 16 - width_chars(v) * SMALL_W;
    text(v, -1, 13, vx, y + 3, 0, act ? INK : MUTED, in);
    if (act) { chevron(vx - 9, y + 6, -1, INK); chevron(x + w - 11, y + 6, 1, INK); }
  } else chevron(x + w - 14, y + 6, 1, act ? INK : mix(MUTED, CARD, 45));
}
static void settings_page(int sel, int focus) {
  int top = sel >= SET_ROWS ? sel - SET_ROWS + 1 : 0;
  char pos[8];
  fmt(pos, sizeof pos, "%d/%d", sel + 1, SET_N);
  fill(CX, 0, 320 - CX, 240 - (glass_home ? 0 : FOOTER_H), BG);
  if (glass_home) glass_header("Paramètres", NULL, focus ? pos : NULL);
  else {
    title_text("Paramètres", -1, CX + 12, 6, 180, TEXT, BG);
    if (focus) pill(pos, 312 - (width_chars(pos) * SMALL_W + 10), 7, INK, ICE, BG);
  }
  for (int r = 0; r < SET_ROWS; r++) settings_row(top + r, r, focus && top + r == sel);
}

/* ---------- Mémoire : les fichiers de la calculatrice, pour faire de la place ----------
   Les sauvegardes des jeux (.sav) ne se voient nulle part ailleurs sur la calculatrice : ici on peut les supprimer. */
static const char *mem_kind(const char *n, int *ic) {
  static const char *const gone[] = {"rider", "snowrider", "undertale", "utconfig", "utresume", "paperio", "splash", "numdash", "numvisuals"};
  size_t L = strlen(n);
  int old = 0;
  for (unsigned k = 0; k < sizeof gone / sizeof gone[0]; k++) {
    size_t g = strlen(gone[k]);
    if (!strncmp(n, gone[k], g) && (n[g] == '.' || n[g] == '_')) old = 1;
  }
  *ic = ICON_FILE_TEXT;
  if (!strcmp(n, SAVE_NAME)) { *ic = ICON_SETTINGS; return "Réglages de l'appli"; }
  if (!strcmp(n, FAV_FILE)) { *ic = ICON_STAR; return "Tes favoris"; }
  if (old) { *ic = ICON_GAMEPAD_2; return "Jeu retiré"; }
  if (L > 4 && !strcmp(n + L - 4, ".sav")) { *ic = ICON_GAMEPAD_2; return "Sauvegarde de jeu"; }
  if (L > 9 && !strcmp(n + L - 9, "_saves.py")) { *ic = ICON_GAMEPAD_2; return "Sauvegarde (copie)"; }
  if (L > 3 && !strcmp(n + L - 3, ".py")) return "Script Python";
  return "Fichier";
}
static void kb_str(char *b, int cap, int bytes) { /* 1210 -> « 1,2 Ko » ; 296 -> « 296 o » */
  if (bytes < 1000) fmt(b, (size_t)cap, "%d o", bytes);
  else { int t = (bytes * 10 + 512) / 1024; fmt(b, (size_t)cap, "%d,%d Ko", t / 10, t % 10); }
}
static void memory_screen(void) {
  static SaveEntry f[40];
  static const char *const keys[] = {"Effacer", "Supprimer", "Retour", "Revenir"};
  static const char *const ask[] = {"OK", "Oui, supprimer", "Retour", "Non"};
  int sel = 0, top = 0, confirm = 0;
  const char *msg = NULL;
  for (;;) {
    int used = 0, cap = 0, n = save_list(f, 40, &used, &cap);
    for (int i = 0; i < n; i++) /* les plus gros d'abord */
      for (int j = i + 1; j < n; j++) if (f[j].size > f[i].size) { SaveEntry t = f[i]; f[i] = f[j]; f[j] = t; }
    if (sel >= n) sel = n ? n - 1 : 0;
    if (sel < top) top = sel;
    if (sel >= top + MENU_ROWS) top = sel - MENU_ROWS + 1;
    char d[48], fr[16], tot[16], pos[12];
    if (n < 0) {
      content_header("Mémoire", 0, "Introuvable sur cette version", NULL);
      fill(CX, 44, 320 - CX, 240 - 44 - FOOTER_H, BG);
      guide_say(GUIDE_ERREUR, CX + 6, 56, "Désolé", "Je ne trouve pas la mémoire de cette calculatrice.");
      footer_at(CX, keys + 2, 1, NULL);
      eadk_event_t e = next_event();
      if (e == eadk_event_back || e == eadk_event_left) return;
      continue;
    }
    kb_str(fr, sizeof fr, cap - used);
    kb_str(tot, sizeof tot, cap);
    if (confirm) fmt(d, sizeof d, "Supprimer %s ?", f[sel].name); /* la question (ou le résultat) sous le titre : */
    else if (msg) fmt(d, sizeof d, "%s", msg);                        /* (une bulle en bas cachait la dernière carte) */
    else fmt(d, sizeof d, "%s libres sur %s", fr, tot);
    fmt(pos, sizeof pos, "%d/%d", sel + 1, n);
    content_header("Mémoire", 0, d, n > MENU_ROWS ? pos : NULL);
    { /* la jauge : rouge quand il reste moins d'un dixième */
      int w = 320 - CX - 24, u = cap ? (int)((long)w * used / cap) : 0;
      fill(CX + 12, 39, w, 3, LINE);
      fill(CX + 12, 39, u, 3, cap - used < cap / 10 ? RED : BLUE);
    }
    fill(CX, 44, 320 - CX, 240 - 44 - FOOTER_H, BG);
    if (!n) guide_say(GUIDE_EXPLIQUE, CX + 6, 56, "Tout est vide", "Aucun fichier dans la mémoire.");
    for (int i = 0; i < MENU_ROWS && top + i < n; i++) {
      int ic, k = top + i;
      char sub[48], sz[16];
      const char *kind = mem_kind(f[k].name, &ic);
      kb_str(sz, sizeof sz, f[k].size);
      fmt(sub, sizeof sub, "%s · %s", sz, kind);
      list_card(i, ic, f[k].name, sub, k == sel, 0);
    }
    footer_at(CX, confirm ? ask : keys, n || confirm ? 2 : 1, NULL);
    msg = NULL;
    eadk_event_t e = next_event();
    if (confirm) {
      if (e == eadk_event_ok || e == eadk_event_exe) msg = save_remove(f[sel].name) ? "Supprimé" : "Impossible de supprimer";
      confirm = 0;
      if (msg && !strcmp(f[sel].name, FAV_FILE)) nfav = 0;
      continue;
    }
    if (e == eadk_event_down && n) sel = (sel + 1) % n;
    else if (e == eadk_event_up && n) sel = (sel + n - 1) % n;
    else if ((e == eadk_event_backspace || e == eadk_event_clear) && n) confirm = 1;
    else if (e == eadk_event_back || e == eadk_event_left) return;
  }
}

static void settings_screen(void) {
  static const int nopt[SET_NV] = {FOND_N};
  static const char *const hints[] = {"La couleur du fond et des boutons.",
                                      "L'heure, en haut de l'accueil.", "Voir et libérer la place.",
                                      "Mode d'emploi et crédits.", "Revenir aux réglages d'origine."};
  static const char *const keys[] = {"<>", "Changer", "Retour", "Revenir"};
  int sel = 0, done = 0, saved = 1, full = 1, psel = 0;
  for (;;) {
    int *val[SET_NV] = {&S.dark};
    int top = sel >= SET_ROWS ? sel - SET_ROWS + 1 : 0, ptop = psel >= SET_ROWS ? psel - SET_ROWS + 1 : 0;
    if (full || top != ptop) { settings_page(sel, 1); if (!glass_home) footer_at(CX, keys, 2, NULL); }
    else if (psel != sel) {
      char pos[8];
      fmt(pos, sizeof pos, "%d/%d", sel + 1, SET_N);
      if (glass_home) { /* (l'en-tête d'abord : la première plaque passe par-dessus, comme au premier dessin) */
        glass_header("Paramètres", NULL, pos);
        if (top != psel && top != sel) settings_row(top, 0, 0);
      } else pill(pos, 312 - (width_chars(pos) * SMALL_W + 10), 7, INK, ICE, BG);
      settings_row(psel, psel - top, 0); settings_row(sel, sel - top, 1);
    }
    else settings_row(sel, sel - top, 1);
    int hy = SET_Y0 + SET_ROWS * SET_RH + 1;
    const char *hint = !saved ? "Mémoire pleine : voir Mémoire, ci-dessus." : done ? "Paramètres d'origine remis." : hints[sel];
    if (glass_home) { /* l'aide du réglage, sur une bande de verre */
      fill(CX, hy, 320 - CX, 240 - hy, BG);
      cv_begin(CX + 8, hy + 2, 320 - CX - 16, 22);
      cv_glass(CX + 8, hy + 2, 320 - CX - 16, 22, R_CTRL, glass_tint(), glass_k(), glass_rim(0));
      cv_native(hint, -1, 37, CX + 16, hy + 6, 0, !saved ? RED : done ? 0x12A57A : glass_muted());
      cv_end();
    } else {
      fill(CX, hy, 320 - CX, 240 - FOOTER_H - hy, BG);
      text(hint, -1, 38, CX + 10, hy, 0, !saved ? RED : done ? 0x12A57A : MUTED, BG);
    }
    done = full = 0;
    psel = sel;
    eadk_event_t e = next_event();
    int dir = e == eadk_event_right || e == eadk_event_ok || e == eadk_event_exe ? 1 : e == eadk_event_left ? -1 : 0;
    if (e == eadk_event_down) sel = (sel + 1) % SET_N;
    else if (e == eadk_event_up) sel = (sel + SET_N - 1) % SET_N;
    else if (e == eadk_event_back) return;
    else if (dir && sel < SET_NV) { *val[sel] = (*val[sel] + dir + nopt[sel]) % nopt[sel]; int th = sel == 0;
      apply_theme(); saved = settings_save(); full = th; }
    else if (dir > 0 && sel == SET_NV) { int g = glass_home; set_home(0); clock_screen(); set_home(g); full = 1; }
    else if (dir > 0 && sel == SET_NV + 1) { memory_screen(); saved = settings_save(); full = 1; }
    else if (dir > 0 && sel == SET_NV + 2) { int g = glass_home; set_home(0); reader("À propos", about_text); set_home(g); full = 1; }
    else if (dir > 0 && sel == SET_NV + 3) { S.dark = 0; apply_theme(); done = full = 1; saved = settings_save(); }
    else if (dir < 0 && sel >= SET_NV) return;
  }
}

/* ---------- Favoris ---------- */
static void fav_screen(void) {
  static const char *const keys[] = {"OK", "Ouvrir", "+", "Retirer"};
  int sel = 0, top = 0, full = 1, psel = -1, ptop = -1;
  for (;;) {
    if (sel >= nfav) sel = nfav - 1;
    if (sel < 0) sel = 0;
    if (sel < top) top = sel;
    if (sel >= top + MENU_ROWS) top = sel - MENU_ROWS + 1;
    char pos[16];
    fmt(pos, sizeof pos, "%d/%d", sel + 1, nfav);
    if (!full && top == ptop && sel != psel) { /* même page : l'ancienne et la nouvelle carte seulement */
      for (int r = 0; r < 2; r++) {
        int j = r ? sel : psel, idx = fav[j], p = parent_of(idx);
        list_card(j - top, node_icon(idx), nodes[idx].title, p > 0 ? nodes[p].title : "", r, 0);
      }
      if (nfav > MENU_ROWS && glass_home) content_header("Favoris", 0, "Tes fiches et calculateurs", pos);
      else if (nfav > MENU_ROWS) list_pos(pos);
    } else if (full || top != ptop) {
      content_header("Favoris", 0, nfav ? "Tes fiches et calculateurs" : "Aucun favori pour l'instant", nfav > MENU_ROWS ? pos : NULL);
      if (!nfav) fill(CX, 44, 320 - CX, 240 - 44 - FOOTER_H, BG);
      else list_bg(nfav - top < MENU_ROWS ? nfav - top : MENU_ROWS);
      if (!nfav) guide_say(GUIDE_EXPLIQUE, CX + 6, 56, "Ajoute tes favoris", "Appuie sur + dans une liste, ou sur une fiche ouverte.");
      for (int i = 0; i < MENU_ROWS && top + i < nfav; i++) {
        int idx = fav[top + i], p = parent_of(idx);
        list_card(i, node_icon(idx), nodes[idx].title, p > 0 ? nodes[p].title : "", top + i == sel, 0);
      }
      footer_at(CX, keys, nfav ? 2 : 0, NULL);
    }
    full = 0, psel = sel, ptop = top;
    eadk_event_t e = next_event();
    int d = event_digit(e);
    if (e == eadk_event_down && nfav) sel = (sel + 1) % nfav;
    else if (e == eadk_event_up && nfav) sel = (sel + nfav - 1) % nfav;
    else if ((e == eadk_event_ok || e == eadk_event_right || e == eadk_event_exe) && nfav) open_node(fav[sel]), full = 1;
    else if (d >= 1 && d <= nfav) { sel = d - 1; open_node(fav[sel]); full = 1; }
    else if ((e == eadk_event_plus || e == eadk_event_backspace) && nfav) fav_toggle(fav[sel]), full = 1;
    else if (e == eadk_event_back || e == eadk_event_left) return;
  }
}

/* ---------- Derniers calculs ----------
   Les 8 derniers calculs du Solveur (calculateur et valeurs), dans un fichier de la calculatrice comme les favoris :
   rien en mémoire vive tant que la liste n'est pas ouverte. */
#define HIST_FILE "numrhist.py"
#define HIST_MAX 8
#define HIST_BUF 1800
static const char hist_head[] = "# Tes derniers calculs (garde ce fichier)\n";
static void copy_n(char *dst, int cap, const char *src, int n) { /* n octets de src, coupés à cap - 1 */
  if (n > cap - 1) n = cap - 1;
  memcpy(dst, src, (size_t)n), dst[n] = 0;
}
static int hist_entries(char *buf, char **ent) { /* lit le fichier ; ent[i] : « id|v0|v1... » (fin de ligne mise à 0) */
  int n = save_read(HIST_FILE, buf, HIST_BUF - 1), k = 0;
  if (n <= 0) return 0;
  buf[n] = 0;
  char *p0 = buf;
  while (p0 < buf + n && !*p0) p0++; /* (l'octet d'état du script, nul) */
  for (char *p = p0; k < HIST_MAX && (p = strstr(p, "#H ")); ) {
    p += 3;
    char *e = strchr(p, '\n');
    if (!e) break;
    *e = 0, ent[k++] = p, p = e + 1;
  }
  return k;
}
static int hist_first_node(void) { /* le calculateur du dernier calcul gardé (rubrique), -1 sinon */
  char buf[HIST_BUF], *ent[HIST_MAX], id[32];
  if (!hist_entries(buf, ent)) return -1;
  char *bar = strchr(ent[0], '|');
  copy_n(id, sizeof id, ent[0], bar ? (int)(bar - ent[0]) : (int)strlen(ent[0]));
  for (int i = 0; i < node_count; i++) if (nodes[i].solver && !strcmp(nodes[i].solver, id)) return i;
  return -1;
}
static void hist_push(const Solver *sv, char (*val)[FIELD_LEN]) {
  char buf[HIST_BUF], out[HIST_BUF], line[300], *ent[HIST_MAX];
  int L = fmt(line, sizeof line, "%s", sv->id);
  for (int i = 0; i < sv->nfields; i++) L += fmt(line + L, sizeof line - L, "|%s", val[i]);
  if (L >= (int)sizeof line - 1) return; /* (trop long : pas gardé) */
  int k = hist_entries(buf, ent), n = 0;
  out[n++] = 0; /* (l'octet d'état des scripts Python) */
  n += fmt(out + n, sizeof out - n, "%s#H %s\n", hist_head, line);
  for (int i = 0, kept = 1; i < k && kept < HIST_MAX; i++) {
    if (!strcmp(ent[i], line)) continue; /* le même calcul remonte en tête */
    if (n + (int)strlen(ent[i]) + 6 >= (int)sizeof out) break;
    n += fmt(out + n, sizeof out - n, "#H %s\n", ent[i]), kept++;
  }
  out[n++] = 0;
  save_write(HIST_FILE, out, n);
}
static int solver_node(const char *id) { /* la rubrique de ce calculateur (la première), -1 sinon */
  if (cur_node > 0 && nodes[cur_node].solver && !strcmp(nodes[cur_node].solver, id)) return cur_node;
  for (int i = 0; i < node_count; i++) if (nodes[i].solver && !strcmp(nodes[i].solver, id)) return i;
  return -1;
}
static void vals_split(const char *bar, char (*v)[FIELD_LEN], int nf) { /* « |2|9|4 » -> les champs */
  for (int i = 0; i < nf && bar && *bar == '|'; i++) {
    const char *q = strchr(bar + 1, '|');
    copy_n(v[i], FIELD_LEN, bar + 1, q ? (int)(q - bar - 1) : (int)strlen(bar + 1));
    bar = q;
  }
}
/* On quitte un calculateur : Reprendre le rouvrira avec ces valeurs. */
static void rep_calc(const Solver *sv, char (*v)[FIELD_LEN]) {
  int idx = solver_node(sv->id);
  if (idx < 0) return;
  char R[REP_BUF - 80];
  int L = fmt(R, sizeof R, "c %d%c ", idx, node_tag(idx));
  for (int i = 0; i < sv->nfields; i++) L += fmt(R + L, sizeof R - L, "|%s", v[i]);
  if (L >= (int)sizeof R - 1) return;
  last_open = idx;
  rep_save(R, 0, 0);
  rep_kind = 'c';
}
/* Un calculateur pas encore ouvert depuis le lancement : ses dernières valeurs (Reprendre, sinon Derniers calculs). */
static int solver_restore(const Solver *sv, char (*v)[FIELD_LEN]) {
  char buf[HIST_BUF], *ent[HIST_MAX];
  int k = rep_lines(buf, ent, HIST_MAX);
  for (int i = 0; i < k; i++) {
    const char *p = ent[i] + 5;
    int idx;
    if (strncmp(ent[i], "#R c ", 5) || (idx = rep_node(&p)) < 0 || strcmp(nodes[idx].solver ? nodes[idx].solver : "", sv->id)) continue;
    vals_split(p + 1, v, sv->nfields);
    return 1;
  }
  k = hist_entries(buf, ent);
  for (int i = 0; i < k; i++) {
    const char *bar = strchr(ent[i], '|');
    if (!bar || (int)strlen(sv->id) != (int)(bar - ent[i]) || strncmp(ent[i], sv->id, (size_t)(bar - ent[i]))) continue;
    vals_split(bar, v, sv->nfields);
    return 1;
  }
  return 0;
}
static void hist_card(const char *p, int i, int act) { /* le calculateur, puis ses valeurs : « 2 ; 9 ; 4 » */
  char id[32], sub[64];
  const char *bar = strchr(p, '|');
  int il = bar ? (int)(bar - p) : (int)strlen(p), sl = 0;
  copy_n(id, sizeof id, p, il);
  const Solver *sv = solver_find(id);
  sub[0] = 0;
  for (const char *q = bar; q && sl < (int)sizeof sub - 4; ) {
    const char *e = strchr(q + 1, '|');
    int vl = e ? (int)(e - q - 1) : (int)strlen(q + 1);
    if (sl) sl += fmt(sub + sl, sizeof sub - sl, " ; ");
    copy_n(sub + sl, (int)sizeof sub - sl, q + 1, vl);
    sl += (int)strlen(sub + sl);
    q = e;
  }
  list_card(i, ICON_CALCULATOR, sv ? sv->title : id, sub, act, 1);
}
static void hist_screen(void) {
  char buf[HIST_BUF], *ent[HIST_MAX];
  int k = hist_entries(buf, ent), sel = 0, top = 0, full = 1, psel = -1, ptop = -1;
  for (;;) {
    if (sel < top) top = sel;
    if (sel >= top + MENU_ROWS) top = sel - MENU_ROWS + 1;
    char pos[16];
    fmt(pos, sizeof pos, "%d/%d", sel + 1, k);
    if (!full && top == ptop && sel != psel) { /* même page : l'ancienne et la nouvelle carte seulement */
      hist_card(ent[psel], psel - top, 0);
      hist_card(ent[sel], sel - top, 1);
      if (k > MENU_ROWS && glass_home) content_header("Derniers calculs", 0, "OK : rouvrir avec les mêmes valeurs", pos);
      else if (k > MENU_ROWS) list_pos(pos);
    } else if (full || top != ptop) {
      content_header("Derniers calculs", 0, k ? "OK : rouvrir avec les mêmes valeurs" : "Aucun calcul pour l'instant", k > MENU_ROWS ? pos : NULL);
      if (!k) fill(CX, 44, 320 - CX, 240 - 44 - FOOTER_H, BG);
      else list_bg(k - top < MENU_ROWS ? k - top : MENU_ROWS);
      if (!k) guide_say(GUIDE_EXPLIQUE, CX + 6, 56, "Rien à rouvrir", "Chaque calcul fait dans le Solveur s'ajoute ici.");
      for (int i = 0; i < MENU_ROWS && top + i < k; i++) hist_card(ent[top + i], i, top + i == sel);
      { static const char *const keys[] = {"OK", "Rouvrir", "Retour", "Revenir"}; footer_at(CX, keys, k ? 2 : 1, NULL); }
    }
    full = 0, psel = sel, ptop = top;
    eadk_event_t e = next_event();
    if (e == eadk_event_down && k) sel = (sel + 1) % k;
    else if (e == eadk_event_up && k) sel = (sel + k - 1) % k;
    else if ((e == eadk_event_ok || e == eadk_event_right || e == eadk_event_exe) && k) {
      char id[32], *p = ent[sel], *bar = strchr(p, '|');
      int il = bar ? (int)(bar - p) : (int)strlen(p);
      copy_n(id, sizeof id, p, il);
      const Solver *sv = solver_find(id);
      if (!sv) continue;
      char (*val)[FIELD_LEN] = solver_values(sv);
      for (int i = 0; i < sv->nfields && bar; i++) { /* les valeurs reviennent dans les champs */
        char *q = strchr(bar + 1, '|');
        int vl = q ? (int)(q - bar - 1) : (int)strlen(bar + 1);
        copy_n(val[i], FIELD_LEN, bar + 1, vl);
        bar = q;
      }
      int g = glass_home;
      set_home(0);
      solver_screen(sv);
      set_home(g);
      k = hist_entries(buf, ent), sel = 0, top = 0, full = 1; /* (le calcul refait est remonté en tête) */
    } else if (e == eadk_event_back || e == eadk_event_left) return;
  }
}

/* ---------- Réviser : des questions flash, par chapitre ou tout mélangé ----------
   La question, OK : la réponse, puis OK (je savais) ou Effacer (à revoir). Répétition espacée simple : chaque question a
   une boîte de 0 (jamais vue) à 5 ; ratée, elle revient en boîte 1 et passe en tête des séries suivantes ; ratée dans
   une série, elle y revient quelques questions plus loin. Tout est dans un fichier de la calculatrice (2 octets par
   question : une lettre tirée de la question, puis la boîte), avec la série en cours : on la reprend où on l'a laissée. */
#define REV_FILE "numrrev.py"
#define REV_CARDS 500 /* (au-delà, la sauvegarde ne suit plus : gen.js peut en produire jusque-là) */
#define REV_BUF (2 * REV_CARDS + 200)
#define REV_N 10      /* questions par série */
#define REV_MAX 20    /* avec les questions ratées qui reviennent */
#define REV_AGAIN 0x4000 /* (une question ratée qui revient dans la série) */
typedef struct { short deck, pos, n, item[REV_MAX]; } Series; /* deck -1 : tout mélangé */
static const char rev_head[] = "# NumR : tes revisions (garde ce fichier)\n";
static short rev_due = -1; /* questions à revoir (ratées la dernière fois) ; -1 : pas encore lu */
static signed char rev_open_deck = -2; /* la série en cours : son chapitre (-1 tout mélangé), -2 aucune */
static unsigned char rev_open_pos, rev_open_n;
static int deck_of(int card) {
  for (int d = 0; d < deck_count; d++) if (card < decks[d].first + decks[d].count) return d;
  return deck_count - 1;
}
/* Lit le fichier : les boîtes (retrouvées par leur lettre, même si des questions ont été ajoutées ou retirées) et la série. */
static void rev_load(unsigned char *box, Series *s) {
  char buf[REV_BUF];
  int n = save_read(REV_FILE, buf, sizeof buf);
  memset(box, 0, (size_t)card_count);
  s->deck = -2, s->pos = s->n = 0;
  if (n <= 0) return;
  const char *b = strstr(buf + 1, "\n#B "), *e = b ? strchr(b + 4, '\n') : NULL;
  if (b && e) {
    int np = (int)(e - b - 4) / 2, j = 0;
    b += 4;
    for (int i = 0; i < card_count && i < REV_CARDS; i++)
      for (int t = j; t < np && t < j + 8; t++)
        if (b[2 * t] == card_hash[i]) { int v = b[2 * t + 1] - '0'; box[i] = (unsigned char)(v >= 0 && v <= 5 ? v : 0); j = t + 1; break; }
  }
  const char *p = strstr(buf + 1, "\n#S ");
  if (!p || (p += 4, rd_int(&p)) != card_count) return; /* (le contenu a changé : la série est oubliée) */
  int d = rd_int(&p) - 1, pos = rd_int(&p), m = rd_int(&p);
  if (d < -1 || d >= deck_count || m < 1 || m > REV_MAX || pos >= m) return;
  for (int i = 0; i < m; i++) {
    int c = rd_int(&p);
    if (c >= card_count) return;
    s->item[i] = (short)(c | (*p == 'r' ? REV_AGAIN : 0));
    if (*p == 'r') p++;
  }
  s->deck = (short)d, s->pos = (short)pos, s->n = (short)m;
}
static void rev_note(const unsigned char *box, const Series *s) { /* ce que montre l'accueil */
  int due = 0;
  for (int i = 0; i < card_count; i++) due += box[i] == 1;
  rev_due = (short)due;
  rev_open_deck = (signed char)(s && s->pos < s->n ? s->deck : -2);
  if (s) rev_open_pos = (unsigned char)s->pos, rev_open_n = (unsigned char)s->n;
}
static void rev_save(const unsigned char *box, const Series *s) {
  char out[REV_BUF];
  int n = 0;
  rev_note(box, s);
  if (card_count > REV_CARDS) return;
  out[n++] = 0;
  n += fmt(out + n, sizeof out - n, "%s#B ", rev_head);
  for (int i = 0; i < card_count; i++) out[n++] = card_hash[i], out[n++] = (char)('0' + box[i]);
  out[n++] = '\n';
  if (s && s->pos < s->n) {
    n += fmt(out + n, sizeof out - n, "#S %d %d %d %d", card_count, s->deck + 1, s->pos, s->n);
    for (int i = 0; i < s->n; i++) n += fmt(out + n, sizeof out - n, " %d%s", s->item[i] & ~REV_AGAIN, s->item[i] & REV_AGAIN ? "r" : "");
    out[n++] = '\n';
  }
  out[n++] = 0;
  save_write(REV_FILE, out, n);
}
static void rev_info(void) { /* (une fois : l'accueil affiche le nombre de questions à revoir et la série en cours) */
  if (rev_due >= 0) return;
  unsigned char box[REV_CARDS];
  Series s;
  rev_load(box, &s);
  rev_note(box, &s);
}
/* Une nouvelle série : d'abord les questions ratées, puis les nouvelles, puis les mieux sues (un peu de hasard). */
static void rev_new(Series *s, int deck, const unsigned char *box) {
  int lo = deck < 0 ? 0 : decks[deck].first, hi = deck < 0 ? card_count : lo + decks[deck].count, m = 0;
  unsigned char key[REV_N];
  for (int i = lo; i < hi && i < REV_CARDS; i++) {
    int k = (box[i] == 1 ? 0 : box[i] == 0 ? 1 : box[i]) * 10 + (int)(eadk_random() % 15), j = m < REV_N ? m++ : REV_N;
    while (j > 0 && key[j - 1] > k) { if (j < REV_N) key[j] = key[j - 1], s->item[j] = s->item[j - 1]; j--; }
    if (j < REV_N) key[j] = (unsigned char)k, s->item[j] = (short)i;
  }
  s->deck = (short)deck, s->pos = 0, s->n = (short)m;
}
static void rev_text(int card, char *q, char *a, int cap) { /* la question et sa réponse */
  const Deck *d = &decks[deck_of(card)];
  const char *p = node_body(&d->text);
  for (int k = 0; p && k < 2 * (card - d->first); k++) if ((p = strchr(p, '\n'))) p++;
  const char *e = p ? strchr(p, '\n') : NULL, *e2 = e ? strchr(e + 1, '\n') : NULL;
  copy_n(q, cap, p ? p : "", e ? (int)(e - p) : 0);
  copy_n(a, cap, e ? e + 1 : "", e ? (e2 ? (int)(e2 - e - 1) : (int)strlen(e + 1)) : 0);
}
/* La carte : la question, puis (montrée) la réponse dans un creux au filet cyan. Grande police si tout tient. */
#define REV_TOP (HEADER_H + 6)
#define REV_BOTTOM (240 - FOOTER_H - 4)
static int rev_layout(const char *q, const char *a, int *qlarge, int *alarge, int *qh, int *ah) {
  Line l[12];
  for (int c = 0; c < 3; c++) { /* grand + grand, grand + petit, petit + petit */
    int ql = c < 2, al = c == 0;
    int nq = wrap_text(q, ql ? 27 : 39, l, 12), na = wrap_text(a, al ? 27 : 39, l, 12);
    *qh = 26 + nq * (ql ? 20 : 15) + 6, *ah = 26 + na * (al ? 20 : 15) + 6;
    *qlarge = ql, *alarge = al;
    if (REV_TOP + *qh + CARD_GAP + *ah <= REV_BOTTOM) return 1;
  }
  return 0;
}
static void rev_lines(const char *t, int large, int x, int y, int maxy, rgb fg, rgb bg) {
  Line l[12];
  int n = wrap_text(t, large ? 27 : 39, l, 12), lh = large ? 20 : 15;
  for (int i = 0; i < n && y + lh <= maxy + 2; i++, y += lh) {
    int len = l[i].len;
    while (len && (l[i].p[len - 1] == '\n' || l[i].p[len - 1] == ' ')) len--;
    text_rich(l[i].p, len, x, y, large, fg, bg);
  }
}
static void rev_draw(const char *title, int pos, int n, const char *q, const char *a, int part) { /* part : 0 tout, 1 la réponse */
  int ql, al, qh, ah;
  rev_layout(q, a, &ql, &al, &qh, &ah);
  int ya = REV_TOP + qh + CARD_GAP;
  if (ya + ah > REV_BOTTOM) ah = REV_BOTTOM - ya; /* (ne devrait pas arriver : gen.js limite la longueur) */
  if (!part) {
    char p[16];
    fmt(p, sizeof p, "%d/%d", pos, n);
    top_bar(title, p);
    fill(0, HEADER_H, 320, REV_TOP - HEADER_H, BG);
    fill(0, REV_TOP, 8, qh, BG), fill(312, REV_TOP, 8, qh, BG);
    soft(8, REV_TOP, 304, qh, R_CARD, 0, CARD, BG);
    geist_text(F_UI, "Question", -1, 20, REV_TOP + 4, 200, MUTED, CARD);
    rev_lines(q, ql, 20, REV_TOP + 24, REV_TOP + qh - 6, TEXT, CARD);
    fill(0, REV_TOP + qh, 320, 240 - FOOTER_H - REV_TOP - qh, BG);
    static const char *const k0[] = {"OK", "Voir la réponse", "Retour", "Plus tard"};
    footer_at(0, k0, 2, NULL);
    return;
  }
  fill(0, ya, 8, ah, BG), fill(312, ya, 8, ah, BG);
  soft(8, ya, 304, ah, R_CARD, 1, ICE, BG);
  fill(14, ya + 7, 3, ah - 14, CYAN);
  geist_text(F_UI, "Réponse", -1, 24, ya + 4, 200, INK, ICE);
  rev_lines(a, al, 24, ya + 24, ya + ah - 6, TEXT, ICE);
  static const char *const k1[] = {"OK", "Je savais", "Effacer", "À revoir"};
  footer_at(0, k1, 2, NULL);
}
/* Joue la série ; 1 si elle est finie, 0 si l'élève la laisse pour plus tard (elle est gardée). */
static int rev_play(Series *s, unsigned char *box) {
  char q[240], a[240];
  int g = glass_home;
  set_home(0);
  rep_save("r", 0, 0), rep_kind = 'r';
  while (s->pos < s->n) {
    int it = s->item[s->pos], c = it & ~REV_AGAIN;
    rev_text(c, q, a, sizeof q);
    const char *title = decks[deck_of(c)].title;
    rev_draw(title, s->pos + 1, s->n, q, a, 0);
    eadk_event_t e;
    while ((e = next_event()) != eadk_event_ok && e != eadk_event_exe && e != eadk_event_back) {}
    if (e == eadk_event_back) break;
    rev_draw(title, s->pos + 1, s->n, q, a, 1);
    while ((e = next_event()) != eadk_event_ok && e != eadk_event_exe && e != eadk_event_backspace && e != eadk_event_back) {}
    if (e == eadk_event_back) break;
    if (e == eadk_event_backspace) { /* à revoir : boîte 1, et elle revient 4 questions plus loin (une fois) */
      box[c] = 1;
      if (!(it & REV_AGAIN) && s->n < REV_MAX) {
        int at = s->pos + 4 < s->n ? s->pos + 4 : s->n;
        memmove(s->item + at + 1, s->item + at, sizeof s->item[0] * (size_t)(s->n - at));
        s->item[at] = (short)(c | REV_AGAIN), s->n++;
      }
    } else if (!(it & REV_AGAIN)) box[c] = (unsigned char)(box[c] == 0 ? 3 : box[c] < 5 ? box[c] + 1 : 5);
    s->pos++;
    rev_save(box, s); /* (après chaque réponse : la touche Home quitte sans prévenir) */
  }
  set_home(g);
  if (s->pos < s->n) return 0;
  rep_kind = 0, last_open = -1; /* (série finie : Reprendre ne la propose plus) */
  rep_save("-", 0, 0);
  return 1;
}
/* La fin de série : le score, puis une carte par chapitre à revoir (OK : sa fiche) ; la première relance une série. */
static int rev_end(const Series *s) {
  short dk[REV_N], dn[REV_N], df[REV_N];
  int nd = 0, first = 0, tot = 0;
  for (int i = 0; i < s->n; i++) {
    if (s->item[i] & REV_AGAIN) continue;
    int c = s->item[i], miss = 0;
    tot++;
    for (int j = 0; j < s->n; j++) miss |= s->item[j] == (c | REV_AGAIN);
    if (!miss) { first++; continue; }
    int d = deck_of(c), k = 0;
    while (k < nd && dk[k] != d) k++;
    if (k == nd) dk[nd] = (short)d, dn[nd] = 0, df[nd++] = (short)card_fiche[c];
    dn[k]++;
  }
  char desc[64], sub[48];
  fmt(desc, sizeof desc, first == tot ? "%d/%d du premier coup : bravo !" : "%d/%d du premier coup", first, tot);
  static const char *const keys[] = {"OK", "Ouvrir", "Retour", "Revenir"};
  int sel = 0, n = 1 + nd, full = 1, psel = 0, top = 0, ptop = -1;
  for (;;) {
    if (sel < top) top = sel;
    if (sel >= top + MENU_ROWS) top = sel - MENU_ROWS + 1;
    if (full || top != ptop) {
      content_header("Série terminée", 0, desc, NULL);
      list_bg(n - top < MENU_ROWS ? n - top : MENU_ROWS);
      footer_at(CX, keys, 2, NULL);
    }
    for (int i = top; i < n && i < top + MENU_ROWS; i++) {
      if (!full && top == ptop && i != sel && i != psel) continue;
      if (!i) list_card(0, ICON_GRADUATION_CAP, "Nouvelle série", "D'abord les questions à revoir", sel == 0, 1);
      else {
        fmt(sub, sizeof sub, dn[i - 1] > 1 ? "%d questions à revoir : la fiche" : "%d question à revoir : la fiche", dn[i - 1]);
        list_card(i - top, ICON_BOOK_OPEN, decks[dk[i - 1]].title, sub, sel == i, 1);
      }
    }
    full = 0, psel = sel, ptop = top;
    eadk_event_t e = next_event();
    if (e == eadk_event_down) sel = (sel + 1) % n;
    else if (e == eadk_event_up) sel = (sel + n - 1) % n;
    else if (e == eadk_event_ok || e == eadk_event_exe || e == eadk_event_right) {
      if (!sel) return 1;
      open_node(df[sel - 1]);
      full = 1;
    } else if (e == eadk_event_back || e == eadk_event_left) return 0;
  }
}
static void rev_go(Series *s, unsigned char *box) { /* joue, puis la fin de série ; « Nouvelle série » recommence */
  while (rev_play(s, box) && rev_end(s)) {
    rev_new(s, s->deck, box);
    if (!s->n) return;
  }
}
static void revise_resume(void) { /* Reprendre : la série en cours, là où elle s'est arrêtée */
  unsigned char box[REV_CARDS];
  Series s;
  rev_load(box, &s);
  if (s.deck >= -1) rev_go(&s, box);
}
/* Le choix : tout mélangé, ou un chapitre (avec ce qu'il reste à revoir). */
static void revise_screen(void) {
  unsigned char box[REV_CARDS];
  Series s;
  rev_load(box, &s);
  rev_note(box, &s);
  static const char *const keys[] = {"OK", "Commencer", "Retour", "Revenir"};
  int n = 1 + deck_count, sel = 0, top = 0, full = 1, psel = 0, ptop = -1;
  for (;;) {
    if (sel < top) top = sel;
    if (sel >= top + MENU_ROWS) top = sel - MENU_ROWS + 1;
    char pos[16], sub[48], hd[48];
    fmt(pos, sizeof pos, "%d/%d", sel + 1, n);
    fmt(hd, sizeof hd, rev_due > 0 ? "%d questions à revoir" : "Questions flash : 5 minutes suffisent", rev_due);
    if (full || top != ptop) {
      content_header("Réviser", 0, hd, pos);
      list_bg(n - top < MENU_ROWS ? n - top : MENU_ROWS);
      footer_at(CX, keys, 2, NULL);
    } else if (glass_home) content_header("Réviser", 0, hd, pos);
    for (int i = top; i < n && i < top + MENU_ROWS; i++) {
      if (!full && top == ptop && i != sel && i != psel) continue;
      int lo = i ? decks[i - 1].first : 0, cnt = i ? decks[i - 1].count : card_count, due = 0;
      for (int c = lo; c < lo + cnt && c < REV_CARDS; c++) due += box[c] == 1;
      const char *g = i ? decks[i - 1].group : "Tous les chapitres";
      if (due) fmt(sub, sizeof sub, "%s · %d à revoir", g, due);
      else fmt(sub, sizeof sub, "%s · %d questions", g, cnt);
      int ic = !i ? ICON_GRADUATION_CAP : g[0] == 'N' ? ICON_CODE : g[0] == 'S' ? ICON_TRENDING_UP : ICON_SIGMA;
      list_card(i - top, ic, i ? decks[i - 1].title : "Tout mélangé", sub, i == sel, 1);
    }
    full = 0, psel = sel, ptop = top;
    eadk_event_t e = next_event();
    if (e == eadk_event_down) sel = (sel + 1) % n;
    else if (e == eadk_event_up) sel = (sel + n - 1) % n;
    else if (e == eadk_event_ok || e == eadk_event_exe || e == eadk_event_right) {
      rev_new(&s, sel - 1, box);
      if (s.n) rev_go(&s, box);
      full = 1;
    } else if (e == eadk_event_back || e == eadk_event_left) return;
  }
}

/* ---------- Accueil : 4 boutons d'accès rapide ---------- */

/* ---------- L'accueil : une barre en haut (la recherche, élément 0, l'heure, puis la roue des réglages, élément 5),
   puis une grille de tuiles 2 x 3 : Reprendre (6) et Réviser (7), puis les 4 rubriques (1 à 4). Sans rien à reprendre,
   Réviser prend toute la largeur. Marges de 8 px partout. ---------- */
#define BAR_GX 274 /* la roue : la fin de la barre, après un filet */
static int hist_first_node(void);
static int resume_kind(void) { /* ce que « Reprendre » rouvre : 'r' la série Réviser, 'f' une fiche, 'c' un calculateur, 0 rien */
  static int from_hist = -2;
  rev_info();
  if (rep_kind == 'r' && rev_open_deck >= -1) return 'r';
  if (last_open < 0 && from_hist == -2) from_hist = hist_first_node(); /* (sinon : le dernier calcul gardé) */
  if (last_open < 0 && from_hist >= 0) last_open = from_hist, from_hist = -1;
  return last_open < 0 ? 0 : nodes[last_open].solver ? 'c' : 'f';
}
static void dash_rect(int i, int *x, int *y, int *w, int *h) {
  if (i == 0) { *x = 8, *y = 8, *w = BAR_GX - 8, *h = 30; return; }
  if (i == 5) { *x = BAR_GX, *y = 8, *w = 312 - BAR_GX, *h = 30; return; }
  if (i == 6 && !resume_kind()) { *x = *y = *w = *h = 0; return; } /* (rien à reprendre : pas de tuile) */
  if (i >= 6) { *w = i == 7 && !resume_kind() ? 304 : 148, *h = 50, *x = i == 7 && *w == 148 ? 164 : 8, *y = 56; return; }
  *w = 148, *h = 50, *x = 8 + ((i - 1) % 2) * 156, *y = 118 + ((i - 1) / 2) * 62;
}
/* Le focus : élément blanc plein, texte sombre, contour de 2 px de la couleur du tableau. */
#define HOME_SEL (FOND_BLANC ? mix(fond_accent[FOND_I], 0xFFFFFF, 28) : 0xF4F6FA)
#define HOME_SEL_FG 0x16181D
/* Les tuiles au repos : verre sombre, teinté par la couleur dominante du tableau ; plus opaque sur un tableau clair. */
#define HOME_TINT (FOND_BLANC ? 0xFFFFFF : mix(0xFFFFFF, mix(deepen(fond_accent[FOND_I]), fond_dark(), 60), 22))
#define HOME_FG (FOND_BLANC ? 0x1C2233 : 0xFFFFFF) /* le texte des tuiles */ /* les tuiles : un verre clair sur le fond vif */
#define HOME_K 58
static void focus_ring(int x, int y, int w, int h, int r) {
  for (int j = 0; j < h; j++)
    for (int q = 0; q < w; q++) {
      float sd = sd_rrect(q + 0.5f, j + 0.5f, (float)w, (float)h, (float)r);
      if (sd > -2.4f && sd <= 0.5f) cv_mix(x + q, y + j, BLUE, sd > -0.5f ? 60 : 100);
    }
}
/* L'icône posée sur une pastille de la couleur du tableau : blanche, ou sombre si cette couleur est claire. */
#define ICON_ON_ACCENT (rgb_lum(BLUE) > 150 ? 0x1A1A1A : 0xFFFFFF)
/* La barre : la recherche (choisie : pleine, couleur du tableau, curseur), l'heure, la roue (choisie : une plaque claire). */
static int clk_shown = -1; /* la minute affichée à l'accueil */
static int bar_part; /* 0 : rien de choisi, 1 : la recherche, 2 : la roue */
static void dash_bar(int part) {
  int x = 8, y = 8, w = 304, h = 30, m = clock_now();
  bar_part = part;
  cv_begin(x - 2, y - 2, w + 4, h + 4);
  rgb fg = part == 1 ? ICON_ON_ACCENT : HOME_FG, rim = FOND_BLANC ? 0xC9D1DE : mix(0xFFFFFF, HOME_TINT, 60);
  cv_glass(x, y, w, h, R_CTRL, part == 1 ? BLUE : mix(0x000000, HOME_TINT, FOND_BLANC ? 6 : 30), part == 1 ? 100 : HOME_K, part == 1 ? BLUE : rim);
  if (part != 1) for (int d = 1; d <= 2; d++) for (int i = x + R_CTRL; i < x + w - R_CTRL; i++) cv_mix(i, y + d, 0x000000, d == 1 ? 35 : 15); /* creusée : ombre en haut */
  cv_icon(ICON_SEARCH, x + 10, y + (h - 18) / 2, fg);
  int end = BAR_GX - 8;
  if (m >= 0) {
    char c[8];
    clock_text(c, m);
    end -= geist_width(F_CARD, c, -1);
    cv_label(F_CARD, c, end, y + (h - 18) / 2, 60, fg);
    end -= 8;
  }
  clk_shown = m;
  cv_label(F_CARD, part == 1 ? "_" : "Rechercher", x + 34, y + (h - 18) / 2, end - x - 34, part == 1 ? fg : mix(HOME_FG, HOME_TINT, 85));
  if (part == 2) {
    cv_glass(BAR_GX, y, x + w - BAR_GX, h, R_CTRL, HOME_SEL, 100, BLUE);
    focus_ring(BAR_GX, y, x + w - BAR_GX, h, R_CTRL);
  } else for (int j = y + 7; j < y + h - 7; j++) cv_mix(BAR_GX, j, fg, 35);
  cv_icon(ICON_SETTINGS, BAR_GX + (x + w - BAR_GX - 18) / 2, y + (h - 18) / 2, part == 2 ? HOME_SEL_FG : fg);
  cv_end();
}
static void dash_search(int act) { dash_bar(act ? 1 : 0); }
static void dash_gear(int act) { dash_bar(act ? 2 : 0); }
/* Les tuiles, dans l'ordre d'usage : Matières et Solveur en haut, Favoris et Jeux en bas. */
enum { DASH_MATIERES, DASH_SOLVEUR, DASH_FAVORIS, DASH_JEUX };
static void dash_tile(int r, int ic, const char *title, const char *sub, int badge, int act) { /* act : 0 repos, 1 choisie, 2 appuyée */
  int x, y, w, h;
  dash_rect(r, &x, &y, &w, &h);
  if (!w) return;
  rgb tint = act ? HOME_SEL : HOME_TINT;
  int k = act ? 100 : HOME_K, lift = act == 1 ? 3 : act == 2 ? -2 : 0, depth = 4 + lift; /* choisie : soulevée ; appuyée : enfoncée */
  if (act == 2) tint = mix(0x000000, tint, 12);
  rgb fg = act ? HOME_SEL_FG : HOME_FG;
  cv_begin(x - 3, y - 4, w + 6, h + 9); /* (toujours la même zone, marge du fond comprise : le fond revient quand la tuile redescend) */
  y -= lift;
  if (act) cv_slab(x, y, w, h, R_CARD, depth, mix(BLUE, 0x0A192D, 55), 100, 100);
  else cv_slab(x, y, w, h, R_CARD, depth, 0x0A192D, FOND_BLANC ? 30 : 70, FOND_BLANC ? 18 : 50);
  cv_glass(x, y, w, h, R_CARD, tint, k, act ? 0xFFFFFF : (FOND_BLANC ? 0xC9D1DE : mix(0xFFFFFF, HOME_TINT, 60)));
  if (act) focus_ring(x, y, w, h, R_CARD);
  int ts = 32, tx = x + 9, ty = y + (h - ts) / 2 - 1; /* la pastille d'icône : un petit cube de la couleur du tableau ; le nom à côté */
  cv_slab(tx, ty, ts, ts - 3, R_CTRL, 3, mix(0x000000, BLUE, 35), 100, 100);
  cv_glass(tx, ty, ts, ts - 3, R_CTRL, BLUE, 100, mix(0xFFFFFF, BLUE, 45));
  int sz = icon_info[ic].size;
  cv_icon(ic, tx + (ts - sz) / 2, ty + (ts - 3 - sz) / 2, ICON_ON_ACCENT);
  if (sub) { /* (Reprendre, Réviser : le nom, puis en petit ce qui sera ouvert) */
    cv_label(F_CARD, title, tx + ts + 9, y + 6, x + w - tx - ts - 17, fg);
    cv_label(F_UI, sub, tx + ts + 9, y + 26, x + w - tx - ts - 17, act ? mix(fg, tint, 70) : mix(HOME_FG, HOME_TINT, 78));
  } else if (geist_width(F_CARD, title, -1) > 0) cv_text(F_CARD, title, tx + ts + 9, y + (h - 18) / 2, fg);
  else cv_native(title, -1, 9, tx + ts + 9, y + (h - 14) / 2, 0, fg);
  if (badge) { /* le nombre de favoris : un badge */
    char nb[8];
    fmt(nb, sizeof nb, "%d", badge);
    int bw = width_chars(nb) * SMALL_W + 8;
    cv_glass(tx + ts - bw / 2 - 2, ty - 5, bw, 15, R_PILL, 0xFF3B30, 100, 0xFF8A80);
    cv_native(nb, -1, 3, tx + ts - bw / 2 + 2, ty - 5, 0, 0xFFFFFF);
  }
  cv_end();
}
static void dash_card(int i, int act) {
  static const unsigned char icons_[4] = {ICON_SIGMA, ICON_CALCULATOR, ICON_STAR, ICON_GAMEPAD_2};
  static const char *const titles[4] = {"Matières", "Solveur", "Favoris", "Jeux"};
  dash_tile(i + 1, icons_[i], titles[i], NULL, i == DASH_FAVORIS ? nfav : 0, act);
}
static void dash_resume(int act) { /* « Reprendre » : la fiche, le calculateur ou la série Réviser d'avant */
  int k = resume_kind();
  char t[48];
  if (!k) return;
  if (k == 'r') fmt(t, sizeof t, "Série : %d/%d", rev_open_pos + 1, rev_open_n);
  else {
    const char *n = k == 'f' ? fiche_title(last_open) : nodes[last_open].title;
    if (!strncmp(n, "Ch. ", 4)) { n += 4; while (*n >= '0' && *n <= '9') n++; while (*n == ' ') n++; } /* (« Ch. 1 Second degré ») */
    fmt(t, sizeof t, "%s", n);
  }
  dash_tile(6, k == 'r' ? ICON_GRADUATION_CAP : k == 'c' ? ICON_CALCULATOR : ICON_BOOK_OPEN, "Reprendre", t, 0, act);
}
static void dash_revise(int act) { /* « Réviser » : ce qu'il reste à revoir */
  char t[32];
  rev_info();
  if (rev_due > 0) fmt(t, sizeof t, "%d à revoir", rev_due);
  else fmt(t, sizeof t, "%d questions", card_count);
  dash_tile(7, ICON_GRADUATION_CAP, "Réviser", t, 0, act);
}
static void dash_rect(int i, int *x, int *y, int *w, int *h);
static void dashboard_page(int sel) {
  for (int x = 0; x < 320; x++) { /* le fond, colonne par colonne, sauf sous les éléments (leur dessin le contient) */
    unsigned char cov[240] = {0};
    for (int i = 0; i < 8; i++) {
      int ix, iy, w, h, m = i == 0 || i == 5 ? 2 : 3;
      dash_rect(i, &ix, &iy, &w, &h);
      if (!w || x < ix - m || x >= ix + w + m) continue;
      for (int q = iy - m; q < iy + h + m; q++) if (q >= 0 && q < 240) cov[q] = 1;
    }
    for (int y0 = 0; y0 < 240;) {
      if (cov[y0]) { y0++; continue; }
      int y1 = y0;
      while (y1 < 240 && !cov[y1]) y1++;
      art_fill(x, y0, 1, y1 - y0);
      y0 = y1;
    }
  }
  dash_bar(sel == 0 ? 1 : sel == 5 ? 2 : 0);
  dash_resume(sel == 6);
  dash_revise(sel == 7);
  for (int i = 0; i < 4; i++) dash_card(i, i + 1 == sel);
}
static void enter(int s);
static void dash_item(int i, int act) { if (i == 0) dash_search(act); else if (i == 5) dash_gear(act); else if (i == 6) dash_resume(act); else if (i == 7) dash_revise(act); else dash_card(i - 1, act); }
static void dashboard(void) {
  int sel = resume_kind() ? 6 : 1, full = 1, psel = sel; /* (OK tout de suite : on reprend où l'on en était) */
  for (;;) {
    if (sel == 6 && !resume_kind()) sel = 7;
    if (full) dashboard_page(sel);
    else if (psel != sel) {
      dash_item(psel, 0);
      dash_item(sel, 1);
    }
    full = 0;
    psel = sel;
    eadk_event_t e = wait_event(1000); /* (sans touche : l'heure, si elle a changé) */
    if (e == EVENT_NONE) { if (clock_now() != clk_shown) dash_bar(bar_part); continue; }
    int d = event_digit(e);
    char ch = event_letter(e);
    if (sel == 0 && e >= eadk_event_exp && e <= eadk_event_minus) ch = event_letter((eadk_event_t)(e + eadk_event_lower_a - eadk_event_exp)); /* (la barre de recherche choisie : sans alpha, comme dans la recherche) */
    if (ch >= 'a' && ch <= 'z') { search_first = ch; search_screen(); full = 1; continue; } /* une lettre : la recherche s'ouvre avec elle */
    if (d >= 1 && d <= 4) { dash_item(psel, 0); sel = d; dash_item(sel, 1); e = eadk_event_ok; }
    int dx = e == eadk_event_right ? 1 : e == eadk_event_left ? -1 : 0, dy = e == eadk_event_down ? 1 : e == eadk_event_up ? -1 : 0;
    if (dx || dy) { /* l'élément le plus proche dans la direction de la flèche, sans saut en biais */
      int x, y, w, h, best = -1, bd = 1 << 30;
      dash_rect(sel, &x, &y, &w, &h);
      int cx = x + w / 2, cy = y + h / 2;
      for (int k = 0; k < 8; k++) {
        if (k == sel) continue;
        dash_rect(k, &x, &y, &w, &h);
        if (!w) continue;
        int ex = x + w / 2 - cx, ey = y + h / 2 - cy, along = ex * dx + ey * dy;
        int across = dx ? (cy < y ? y - cy : cy > y + h ? cy - y - h : 0) : (cx < x ? x - cx : cx > x + w ? cx - x - w : 0); /* (jusqu'au bord : une plaque large est en face de chaque tuile) */
        if (along <= 4 || across > 2 * along) continue;
        if (along + 3 * across < bd) bd = along + 3 * across, best = k;
      }
      if (best >= 0) sel = best;
    } else if (e == eadk_event_ok || e == eadk_event_exe) {
      dash_item(sel, 2);
      eadk_timing_msleep(35);
      if (sel == 0) search_screen();
      else if (sel == 1 + DASH_MATIERES && sec_node[2] >= 0) menu(sec_node[2], 3);
      else if (sel == 1 + DASH_SOLVEUR && sec_node[1] >= 0) menu(sec_node[1], 2);
      else if (sel == 1 + DASH_FAVORIS) fav_screen();
      else if (sel == 1 + DASH_JEUX && sec_node[SEC_GAMES] >= 0) menu(sec_node[SEC_GAMES], SEC_GAMES + 1);
      else if (sel == 5) enter(SEC_SETTINGS);
      else if (sel == 6 && resume_kind() == 'r') revise_resume();
      else if (sel == 6 && resume_kind()) open_node(last_open);
      else if (sel == 7) revise_screen();
      set_home(1);
      full = 1;
    }
  }
}

static void enter(int s) {
  if (s == 0) dashboard();
  else if (s == SEC_SETTINGS) settings_screen();
  else if (sec_node[s] >= 0) menu(sec_node[s], s + 1);
}

static void home(void) { /* l'accueil : la grille en plein écran (la barre latérale reste dans les rubriques) */
  for (;;) { set_home(1); dashboard(); }
}

static char event_letter(eadk_event_t e) {
  static const eadk_event_t lo[26] = {
    eadk_event_lower_a, eadk_event_lower_b, eadk_event_lower_c, eadk_event_lower_d, eadk_event_lower_e, eadk_event_lower_f,
    eadk_event_lower_g, eadk_event_lower_h, eadk_event_lower_i, eadk_event_lower_j, eadk_event_lower_k, eadk_event_lower_l,
    eadk_event_lower_m, eadk_event_lower_n, eadk_event_lower_o, eadk_event_lower_p, eadk_event_lower_q, eadk_event_lower_r,
    eadk_event_lower_s, eadk_event_lower_t, eadk_event_lower_u, eadk_event_lower_v, eadk_event_lower_w, eadk_event_lower_x,
    eadk_event_lower_y, eadk_event_lower_z};
  static const eadk_event_t up[26] = {
    eadk_event_upper_a, eadk_event_upper_b, eadk_event_upper_c, eadk_event_upper_d, eadk_event_upper_e, eadk_event_upper_f,
    eadk_event_upper_g, eadk_event_upper_h, eadk_event_upper_i, eadk_event_upper_j, eadk_event_upper_k, eadk_event_upper_l,
    eadk_event_upper_m, eadk_event_upper_n, eadk_event_upper_o, eadk_event_upper_p, eadk_event_upper_q, eadk_event_upper_r,
    eadk_event_upper_s, eadk_event_upper_t, eadk_event_upper_u, eadk_event_upper_v, eadk_event_upper_w, eadk_event_upper_x,
    eadk_event_upper_y, eadk_event_upper_z};
  for (int i = 0; i < 26; i++) if (lo[i] == e || up[i] == e) return (char)('a' + i);
  if (e == eadk_event_space) return ' ';
  int d = event_digit(e);
  return d >= 0 ? (char)('0' + d) : 0;
}

#ifndef REVIA_SIM
/* Réclamés par abort() de newlib, absents de l'OS NumWorks : jamais appelés en pratique. */
int _kill(int pid, int sig) { (void)pid; (void)sig; return -1; }
int _getpid(void) { return 1; }
void _exit(int code) { (void)code; for (;;) eadk_timing_msleep(1000); }
#endif

int main(int argc, char *argv[]) {
  (void)argc;
  (void)argv;
#ifndef REVIA_WEB
  if (__builtin_setjmp(quit_jmp)) return rn_app_end(); /* Home */
#endif
  rn_app_begin();
  settings_load();
  fav_load();
  clock_load();
  rep_load();
  glass_home = 1; apply_theme(); /* (l'accueil d'abord : ses couleurs) */
  sections_init();
  wrap_head_fits = head_fits;
  home();
  return 0;
}
