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
/* Palette Papier (DESIGN.md, apply_theme) : papier #F7F7EF, cartes blanches, filets #DEDBCE, encre #212021.
   INK : l'accent des textes, plus foncé pour rester lisible. */
static rgb BG, CARD, LINE, TEXT, MUTED, RED, ICE, CYAN, BLUE, INK, ON; /* ON : texte posé sur l'accent */
static rgb BTN; /* fond du bouton principal (EXE) */
static rgb EDGE, EDGE_IN; /* le filet des cartes et celui des creux (champs) */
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
#if !defined(REVIA_SIM) && defined(RN_NO_GAMES) /* sans jeux : la même zone commune, pour le lecteur et le calcul */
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
#ifdef SCRATCH_ON
      memset(rn_arena + SCR_BASE, 0, SCR_END - SCR_BASE); /* le jeu a écrit par-dessus les données de l'appli */
#endif
      for (int k = 0; k < 200 && eadk_keyboard_scan(); k++) eadk_timing_msleep(10); /* OK de "Quitter" ne rouvre pas le jeu */
      return 1;
    }
  return 0;
}
#endif

/* Réglages (en mémoire seulement : l'API des applis NumWorks n'offre pas de stockage). */
static struct { int dark, accent, level, open, spare, art; } S = {0, 0, 0, 0, 0, 0}; /* dark : le style (Paramètres : Style) ; les autres : réglages retirés, gardés pour la taille du fichier */
#define FOND_N 2 /* les thèmes (Paramètres : Thème) : Clair, Sombre */
/* Fichier de sauvegarde, visible dans l'appli Python : taille fixe (5 chiffres). */
#define SAVE_NAME "ryannote.py"
static int last_node = -1; /* dernière fiche lue */
static const char save_head[] = "\0# RyanNote : tes reglages, garde ce fichier\nr = \"";
/* Toujours 5 caractères (le fichier se réécrit sur place, à taille égale) ; le 5e n'est plus utilisé
   (les anciennes versions y ajoutaient d'autres réglages, ignorés à la lecture). */
static const int save_max[6] = {FOND_N, 2, 4, 3, 6, 3}; /* (fond : 0 oui ; 1 et 2, anciennes valeurs, deviennent 0 et 1) */
static int settings_save(void) {
  char d[sizeof save_head + 16];
  int n = sizeof save_head - 1, v[6] = {S.dark, S.accent, S.level, S.open, S.spare, S.art};
  memcpy(d, save_head, n);
  for (int i = 0; i < 6; i++) d[n++] = i == 5 ? (v[i] ? 'n' : 'o') : (char)((i ? '0' : 'p') + v[i]); /* fond : o (oui) ou n (non) */ /* le style en lettre (p-t) */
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
  if (t >= 'p' && t <= 't') S.dark = t != 'p'; /* p : Clair ; q à t (anciens styles sombres) : Sombre */
  else S.dark = t == 'h' || t == '7' || t == '8' || t == ':' ? 1 : 0; /* très anciens fichiers */
}

/* Paramètres : Thème (DESIGN.md) : Clair ou Sombre. Un fond, une surface, deux gris de texte, un filet, un accent.
   Valeurs sur la grille RGB565 (R et B par 8, G par 4). Un gris neutre a G = R + 4 en hexadécimal (0xF0F4F0 s'affiche
   F7F7F7) : avec G = R, l'écran le montre légèrement violet. */
typedef struct { rgb bg, card, ice, line, acc, on, text, muted, faint, ink, sel, red, gr2; } Style;
static const char *const fond_names[FOND_N] = {"Clair", "Sombre"};
static const Style styles[FOND_N] = {
  {0xF0F4F0, 0xFFFFFF, 0xE8ECE8, 0xD8DCD8, 0x2860D8, 0xFFFFFF, 0x181C18, 0x585C58, 0xA8ACA8, 0x2050C0, 0xE8F0F8, 0xC82020, 0xD06018}, /* Clair */
  {0x000000, 0x202420, 0x303430, 0x383C38, 0x3070E0, 0xFFFFFF, 0xF0F4F0, 0xB0B4B0, 0x686C68, 0x78A0F8, 0x182848, 0xF88880, 0xF0A040}, /* Sombre */
};
#define FOND_I (S.dark < FOND_N ? S.dark : 0)
static rgb GR2; /* la deuxième courbe (tangente, Cg, f'), les droites */
static rgb FAINT, SEL; /* chevrons et traits discrets ; fond de l'élément choisi */
static void apply_theme(void) {
  const Style *t = &styles[FOND_I];
  BG = t->bg; CARD = t->card; ICE = t->ice; BLUE = BTN = t->acc; ON = t->on; TEXT = t->text; MUTED = t->muted;
  INK = t->ink; RED = t->red; GR2 = t->gr2; FAINT = t->faint; SEL = t->sel;
  CYAN = mix(BLUE, CARD, 55); LINE = EDGE = t->line; EDGE_IN = mix(MUTED, ICE, 40);
}

#define HEADER_H 40 /* fil d'Ariane, puis le titre */
#define FOOTER_H 20
#define LARGE_W 10
#define SMALL_W 7
#define LINE_H 16
#define CX 0 /* début de la zone de contenu (plus de barre latérale : tout l'écran) */
/* Rayons des coins (voir DESIGN.md) : modestes. */
#define R_CARD 6 /* groupes, fenêtres, graphiques */
#define R_CTRL 4 /* champs, boutons, touches */
#define R_PILL R_CTRL
#define R_MAX 24  /* (au-delà, le coin reste à 24 px) */

static void fill(int x, int y, int w, int h, rgb c) {
  if (w <= 0 || h <= 0) return;
  eadk_display_push_rect_uniform((eadk_rect_t){x, y, w, h}, C(c));
}
/* Couverture (0-100) du pixel (k, i) du coin haut gauche d'un arrondi de rayon r : une racine pour le seul bord. */
static int corner_cov(int r, int k, int i) {
  float dx = r - k - 0.5f, dy = r - i - 0.5f, d2 = dx * dx + dy * dy, lo = r - 0.5f, hi = r + 0.5f;
  if (d2 <= lo * lo) return 100;
  if (d2 >= hi * hi) return 0;
  return (int)((hi - sqrtf(d2)) * 100);
}
/* Rectangle aux coins arrondis, bords lissés sur le fond bg ; corners : 1 = coins du haut, 2 = du bas.
   Chaque coin part en un bloc r × r, le reste en trois aplats : 7 envois au plus, chaque pixel une fois. */
static void rbox_ring(int x, int y, int w, int h, int r, rgb c, rgb bg, int corners, rgb ring, int bw) {
  if (w <= 0 || h <= 0) return;
  if (2 * r > h) r = h / 2;
  if (2 * r > w) r = w / 2;
  if (r > R_MAX) r = R_MAX;
  if (r < 0) r = 0;
  if (bw > r) bw = 0;
  int t = corners & 1 ? r : 0, b = corners & 2 ? r : 0;
  if (r) {
    unsigned char cv[R_MAX * R_MAX], ci[R_MAX * R_MAX];
    eadk_color_t q[R_MAX * R_MAX];
    for (int i = 0; i < r; i++)
      for (int k = 0; k < r; k++) {
        cv[i * r + k] = (unsigned char)corner_cov(r, k, i);
        ci[i * r + k] = (unsigned char)(!bw ? 100 : k >= bw && i >= bw ? corner_cov(r - bw, k - bw, i - bw) : 0);
      }
    for (int n = 0; n < 4; n++) {
      int bot = n >> 1, right = n & 1;
      if (!(corners >> bot & 1)) continue;
      for (int i = 0; i < r; i++)
        for (int k = 0; k < r; k++) {
          int j = (bot ? r - 1 - i : i) * r + (right ? r - 1 - k : k);
          rgb in = ci[j] >= 100 ? c : mix(c, ring, ci[j]); /* (la surface, puis l'anneau, puis le fond) */
          q[i * r + k] = C(cv[j] >= 100 ? in : mix(in, bg, cv[j]));
        }
      eadk_display_push_rect((eadk_rect_t){right ? x + w - r : x, bot ? y + h - r : y, r, r}, q);
    }
  }
  int tb = t ? bw : 0, bb = b ? bw : 0; /* l'anneau : bandes du haut et du bas entre les coins, côtés au milieu */
  if (tb) fill(x + r, y, w - 2 * r, tb, ring);
  if (t) fill(x + r, y + tb, w - 2 * r, t - tb, c);
  if (bb) fill(x + r, y + h - bb, w - 2 * r, bb, ring);
  if (b) fill(x + r, y + h - b, w - 2 * r, b - bb, c);
  if (bw) { fill(x, y + t, bw, h - t - b, ring); fill(x + w - bw, y + t, bw, h - t - b, ring); }
  fill(x + bw, y + t, w - 2 * bw, h - t - b, c);
}
static void rbox(int x, int y, int w, int h, int r, rgb c, rgb bg, int corners) { rbox_ring(x, y, w, h, r, c, bg, corners, c, 0); }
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
      else if (sign == 3) { /* ∪ : plus large et plus arrondi qu'un U */
        int L = x, R = x + cw - sc;
        fill(L, t, sc, b - t - 2 * sc, fg); fill(R, t, sc, b - t - 2 * sc, fg);
        fill(L + sc, b - 2 * sc, sc, sc, fg); fill(R - sc, b - 2 * sc, sc, sc, fg); fill(L + 2 * sc, b - sc, R - L - 3 * sc, sc, fg);
      }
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

/* Les surfaces (DESIGN.md) : des aplats arrondis, sans filet ni ombre, dans le rectangle (x, y, w, h) sur le fond bg.
   La teinte dit l'état : face donnée par l'appelant (surface, surface active ou accent). corners : 1 = haut, 2 = bas
   (cartes de fiche découpées ligne par ligne). mode 2 sur une face autre que l'accent : champ actif, anneau de 2 px. */
static void soft_c(int x, int y, int w, int h, int r, int mode, rgb face, rgb bg, int corners) {
  rbox_ring(x, y, w, h, r, face, bg, corners, BLUE, mode == 2 && face != BLUE ? 2 : 0); /* champ actif : anneau de 2 px de l'accent */
}
static void soft(int x, int y, int w, int h, int r, int mode, rgb face, rgb bg) { soft_c(x, y, w, h, r, mode, face, bg, 3); }

/* ---------- Icônes Lucide (4 bits d'alpha) : une ligne envoyée à la fois, 48 pixels de tampon au plus ---------- */
static void ramp16(eadk_color_t *ramp, rgb fg, rgb bg) {
  for (int k = 0; k < 16; k++) ramp[k] = C(mix(fg, bg, k * 100 / 15));
}
static void icon(int id, int x0, int y0, rgb fg, rgb bg) {
  int s = icon_info[id].size;
  const unsigned char *b = icon_bits + icon_info[id].off;
  eadk_color_t ramp[16], px[20 * 20]; /* (l'icône entière en un envoi) */
  if (s > 20) return;
  ramp16(ramp, fg, bg);
  for (int i = 0; i < s * s; i++) px[i] = ramp[(b[i >> 1] >> (i & 1 ? 0 : 4)) & 15];
  eadk_display_push_rect((eadk_rect_t){x0, y0, s, s}, px);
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
#define F_ROW (&geist_row)     /* Regular 13 : lignes de liste, libellés */
#define F_SMALL (&geist_small) /* Regular 11 : sous-titres, légendes */
#define F_BODY (&geist_body)   /* Regular 13 : texte des fiches et des résultats */
static int title_glyph(const GeistFont *f, unsigned cp) {
  for (int i = 0; i < f->count; i++) if (f->glyphs[i].cp == cp) return i;
  return -1;
}
/* Virgule décimale (1,25) : son espace à droite la ferait lire « 1, 25 » ; on la resserre entre deux chiffres. */
#define DEC_COMMA(p, s, end) ((p)[-1] == ',' && (p) - 1 > (s) && (p)[-2] >= '0' && (p)[-2] <= '9' && (p) < (end) && *(p) >= '0' && *(p) <= '9' ? 2 : 0)
/* Largeur en pixels, ou -1 si un caractère manque dans Geist (on prend alors la police NumWorks). */
static int geist_width(const GeistFont *f, const char *s, int len) {
  if (len < 0) len = (int)strlen(s);
  const char *end = s + len;
  int w = 0;
  const char *s0 = s;
  while (s < end) {
    int g = title_glyph(f, title_cp(&s, end));
    w += g < 0 ? SMALL_W : f->glyphs[g].adv; /* (absent : dessiné dans la petite police NumWorks) */
    w -= DEC_COMMA(s, s0, end);
  }
  return w;
}
static int geist_has(const GeistFont *f, const char *s, int len) { /* tous les caractères sont dans la police */
  const char *end = s + len;
  while (s < end) if (title_glyph(f, title_cp(&s, end)) < 0) return 0;
  return 1;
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
/* Un caractère de f posé sur la ligne de base bl, encre seule (le fond n'est pas repeint : rien n'est effacé autour).
   Sert aux exposants et indices, en Regular 11. Renvoie l'avance, ou -1 si le caractère manque. */
static int ink_char(const GeistFont *f, char c, int x, int bl, rgb fg, rgb bg) {
  int g = title_glyph(f, (unsigned char)c);
  if (g < 0) return -1;
  const TitleGlyph *gl = &f->glyphs[g];
  eadk_color_t ramp[16];
  ramp16(ramp, fg, bg);
  NibRd rd = {title_bits + gl->off, 0, 0};
  for (int i = 0; i < gl->adv * f->h; i++) {
    int a = nib_get(&rd);
    if (a) eadk_display_push_rect((eadk_rect_t){x + i % gl->adv, bl - f->base + i / gl->adv, 1, 1}, &ramp[a]);
  }
  return gl->adv;
}
/* Texte Geist de len octets (-1 = jusqu'au bout) en x, y ; coupé avec ".." au-delà de maxw pixels. Renvoie la largeur.
   Un caractère absent de la police (rare : les polices reprennent ceux des fiches) : ce caractère seul passe dans la
   petite police NumWorks, le reste du texte garde Geist. */
static int geist_text(const GeistFont *f, const char *s, int len, int x, int y, int maxw, rgb fg, rgb bg) {
  if (len < 0) len = (int)strlen(s);
  int w = geist_width(f, s, len);
  eadk_color_t ramp[16];
  ramp16(ramp, fg, bg);
  const char *p = s, *end = s + len;
  int dot = title_glyph(f, '.'), dw = 2 * f->glyphs[dot].adv, x0 = x;
  while (p < end) {
    const char *c0 = p;
    int g = title_glyph(f, title_cp(&p, end)), adv = g < 0 ? SMALL_W : f->glyphs[g].adv;
    if (w > maxw && x - x0 + adv + dw > maxw) { /* plus de place : ".." */
      title_glyph_draw(f, dot, x, y, ramp);
      title_glyph_draw(f, dot, x + dw / 2, y, ramp);
      return x + dw - x0;
    }
    if (g < 0) text(c0, (int)(p - c0), 1, x, y + 3, 0, fg, bg);
    else title_glyph_draw(f, g, x, y, ramp);
    x += adv - DEC_COMMA(p, s, end);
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
/* Texte courant en Geist Regular (police à largeur variable), ligne de base à y + 14 : exposants (« ^n », « ^(n+1) »)
   et indices (« P_A ») dessinés en petit, ∩ ∪ ⊂ (codes 2 à 4 des fiches) et ≠ pris dans la police. « ^2 », « ^3 » : ² et ³.
   Coupé avec ".." au-delà de maxw. Renvoie la largeur. */
static int prose(const GeistFont *f, const char *s, int len, int x, int y, int maxw, rgb fg, rgb bg) {
  static const char *const sets[3] = {"\xE2\x88\xA9", "\xE2\x88\xAA", "\xE2\x8A\x82"}; /* ∩ ∪ ⊂ (en octets : tools/gen.js remplace ces signes dans les sources) */
  const char *end = s + len, *seg = s, *p = s;
  int x0 = x, top = y + 14 - f->base;
#define FLUSH() do { if (p > seg) x += geist_text(f, seg, (int)(p - seg), x, y, maxw - (x - x0), fg, bg); } while (0)
  while (p < end && x - x0 < maxw) {
    int k;
    if (*p == '^' && (k = sup_len(p + 1, end)) > 0 && !(k == 1 && (p[1] == '2' || p[1] == '3'))) {
      FLUSH();
      int y0 = y + (f == F_SMALL ? 5 : 3);
      int big = f != F_SMALL; /* exposant en Regular 11, posé 5 px au-dessus de la ligne de base (petite police : 3×5) */
      fill(x, top, k * (big ? 7 : 4) + 1, f->h, bg);
      for (int i = 1; i <= k; i++) {
        if (p[i] == '(' || p[i] == ')') continue; /* groupe : sans les parenthèses */
        if (p[i] == ' ') { x += 2; continue; }
        int w = big ? ink_char(F_SMALL, p[i], x, y + 14 - 5, fg, bg) : -1;
        if (w > 0) { x += w - 1; continue; }
        const char *g = strchr(mini_chars, p[i]);
        for (int r = 0; r < 5; r++)
          for (int b = 0; b < 3; b++)
            if (mini_font[g - mini_chars][r] >> (2 - b) & 1) fill(x + b, y0 + r, 1, 1, fg);
        x += 4;
      }
      x += 1;
      p += k + 1;
      seg = p;
    } else if (p + 2 < end && ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) && (unsigned char)p[1] == 0xCC &&
               ((unsigned char)p[2] == 0x85 || (unsigned char)p[2] == 0x84)) { /* Ā (contraire de A) : la lettre, puis la barre */
      FLUSH();
      int w = geist_text(f, p, 1, x, y, 99, fg, bg);
      fill(x + 1, top + 1, w - 2 > 2 ? w - 2 : 2, 1, fg);
      x += w;
      p += 3;
      seg = p;
    } else if (*p >= 2 && *p <= 4) {
      FLUSH();
      x += geist_text(f, sets[*p - 2], -1, x, y, 99, fg, bg);
      p++;
      seg = p;
    } else if (*p == '_' && p + 1 < end && p[1] >= 'A' && p[1] <= 'Z' && strchr(mini_chars, p[1])) { /* indice : P_A(B), P_Ā(B) */
      FLUSH();
      int bar = p + 3 < end && (unsigned char)p[2] == 0xCC && ((unsigned char)p[3] == 0x85 || (unsigned char)p[3] == 0x84);
      const char *g = strchr(mini_chars, p[1]);
      int y0 = y + 11;
      fill(x, top, 5, f->h, bg);
      int w = f != F_SMALL ? ink_char(F_SMALL, p[1], x + 1, y + 14 + 3, fg, bg) : -1; /* indice en Regular 11, 3 px sous la ligne de base */
      if (w > 0) {
        if (bar) fill(x + 2, y + 6, w - 2, 1, fg);
        x += w + 1;
      } else {
        for (int r = 0; r < 5; r++)
          for (int b = 0; b < 3; b++)
            if (mini_font[g - mini_chars][r] >> (2 - b) & 1) fill(x + 1 + b, y0 + r, 1, 1, fg);
        if (bar) fill(x + 1, y0 - 2, 3, 1, fg);
        x += 5;
      }
      p += bar ? 4 : 2;
      seg = p;
    } else p += clen(p);
  }
  if (x - x0 < maxw) FLUSH();
#undef FLUSH
  return x - x0;
}
/* Découpe du texte courant (wrap.c) : largeur d'un caractère en Geist Regular 13. */
static int prose_adv(const char *q, const char *end) {
  if (*q == '^') return 1;
  if (*q >= 2 && *q <= 4) return 9;
  const char *t = q;
  uint32_t cp = utf8_next(&t, end);
  if (cp == 0x304 || cp == 0x305) return 0; /* (la barre de Ā : posée sur la lettre) */
  int g = title_glyph(F_BODY, cp);
  return g < 0 ? SMALL_W : F_BODY->glyphs[g].adv;
}
/* Code Python aligné (lignes en retrait, def, for, while) : il garde la police NumWorks, à largeur fixe. */
static int is_code(const char *b) {
  if (!strncmp(b, "def ", 4) || !strncmp(b, "for ", 4) || !strncmp(b, "while ", 6) || !strncmp(b, "print(", 6)) return 1;
  if (b[0] != ' ' || b[1] != ' ') return 0;
  for (const char *q = b; *q && *q != '\n'; q++) if (q[0] == ' ' && q[1] == ':' && q[2] == ' ') return 0; /* « Ex : » en retrait */
  return 1;
}
static int line_code(const char *src, const char *p) { /* la ligne d'écran en p : du code ? */
  while (p > src && p[-1] != '\n') p--;
  return is_code(p);
}


/* Petite étiquette (« En clair », « Ex », « Tips ») : un aplat discret aux coins modestes, Geist Medium 11. Renvoie sa largeur. */
static int pill(const char *s, int x, int y, rgb fg, rgb bg, rgb under) {
  int w = ui_width(s) + 10;
  rbox(x, y + 1, w, 14, R_PILL, bg, under, 3);
  fill(x, y, w, 1, under), fill(x, y + 15, w, 1, under);
  geist_text(F_UI, s, -1, x + 5, y - 1, w, fg == BLUE ? INK : fg, bg);
  return w;
}
/* Chevron fin de 4 × 7 px : dir 1 = vers la droite, -1 = vers la gauche. */
static void chevr(int x, int y, int dir, rgb c) {
  for (int t = 0; t < 4; t++) {
    int dx = dir > 0 ? t : 3 - t;
    fill(x + dx, y + t, 1 + (t < 3), 1, c);
    if (t < 3) fill(x + dx, y + 6 - t, 2, 1, c);
  }
}
/* Petit séparateur du fil d'Ariane (3 × 5 px). */
static void crumb_sep(int x, int y, rgb c) {
  for (int t = 0; t < 3; t++) { fill(x + t, y + t, 1, 1, c); if (t < 2) fill(x + t, y + 4 - t, 1, 1, c); }
}
/* Touche du clavier (barre du bas). Renvoie sa largeur. */
static int keycap(const char *s, int x, int y, rgb under) {
  int w = ui_width(s) + 10;
  rbox_ring(x, y, w, 16, 3, CARD, under, 3, mix(MUTED, under, 35), 1);
  geist_text(F_UI, s, -1, x + 5, y - 1, w, TEXT, CARD);
  return w;
}
/* ---------- En-tête : le fil d'Ariane (les rubriques au-dessus), le titre, la position à droite ---------- */
#define GOLD 0xE0A21B
static int bar_star;
static int cur_node; /* (définis avec les favoris, plus bas) */
static int fav_index(int idx);
static void fav_toggle(int idx);
static int parent_of(int idx);
static const char *hdr_crumb = "Accueil"; /* fil d'Ariane d'un écran sans rubrique (Paramètres, Favoris...) */
/* Le fil d'Ariane de la rubrique node (sans l'accueil ni le titre affiché) en x ; trop long, il perd ses premiers
   éléments. Chaque élément est suivi d'un séparateur. Renvoie la largeur dessinée. */
static int crumb(int node, const char *title, int x, int y, int maxw, rgb fg, rgb bg, int trail) {
  const char *part[6];
  int n = 0;
  if (node >= 0) {
    int path[8], k = 0;
    for (int p = parent_of(node); p > 0 && k < 8; p = parent_of(p)) path[k++] = p;
    if (k && !strcmp(nodes[path[0]].title, title)) k--, memmove(path, path + 1, sizeof(int) * k); /* (« L'essentiel » prend le titre du chapitre) */
    while (k > 6) k--;
    for (int i = k - 1; i >= 0; i--) part[n++] = nodes[path[i]].title;
  }
  if (!n && (node < 0 || parent_of(node) == 0)) part[n++] = hdr_crumb;
  int w[6], tot = 0, i0 = 0;
  for (int i = 0; i < n; i++) { w[i] = ui_width(part[i]); tot += w[i] + 13; }
  while (tot > maxw && i0 < n - 1) tot -= w[i0++] + 13;
  int x0 = x;
  for (int i = i0; i < n; i++) {
    x += geist_text(F_UI, part[i], -1, x, y, maxw - (x - x0) - 13, fg, bg);
    if (i == n - 1 && !trail) break;
    crumb_sep(x + 5, y + 6, fg);
    x += 13;
  }
  return x - x0;
}
/* L'en-tête de tous les écrans : node, la rubrique affichée (-1 : aucune) ; right : la position (« 3/14 »). */
static void header(int node, const char *title, const char *right) {
  int rw = right ? geist_width(F_UI, right, -1) : 0, sw = bar_star ? 20 : 0;
  fill(0, 0, 320, HEADER_H, BG);
  crumb(node, title, 16, 1, 288, MUTED, BG, 0);
  title_text(title, -1, 16, 18, 288 - rw - sw - (right ? 8 : 0), TEXT, BG);
  if (right) geist_text(F_UI, right, -1, 304 - rw, 19, rw, MUTED, BG);
  if (bar_star) icon(ICON_STAR, 304 - rw - (right ? 8 : 0) - 16, 19, GOLD, BG);
}
/* En-tête des écrans plein écran (fiche, calculateur) : la rubrique ouverte donne le fil d'Ariane. */
static void top_bar(const char *title, const char *right) { header(cur_node, title, right); }

/* Barre du bas : paires (touche, action) ; primary = l'action principale à droite (ou NULL). */
static void footer_at(int x0, const char *const *items, int n, const char *primary) {
  int y = 240 - FOOTER_H;
  fill(x0, y, 320 - x0, FOOTER_H, BG);
  int x = x0 + 8;
  for (int i = 0; i < n; i++) {
    x += keycap(items[2 * i], x, y + 2, BG) + 5;
    x += geist_text(F_SMALL, items[2 * i + 1], -1, x, y - 1, 90, MUTED, BG) + 12;
  }
  if (primary) { /* l'action principale : « EXE » puis l'action, à l'accent */
    const char *act = primary, *key = NULL;
    if (!strncmp(primary, "EXE ", 4)) { key = "EXE"; act = primary + 4; }
    int kw = key ? ui_width(key) + 6 : 0, tw = geist_width(F_UI, act, -1);
    if (tw < 0) tw = width_chars(act) * SMALL_W;
    int w = kw + tw + 16;
    rbox(312 - w, y + 1, w, 18, R_CTRL, BTN, BG, 3);
    if (key) geist_text(F_UI, key, -1, 320 - w, y, kw, mix(ON, BTN, 65), BTN);
    geist_text(F_UI, act, -1, 320 - w + kw, y, tw + 2, ON, BTN);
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

/* En-tête des listes : hdr_node, la rubrique de la liste (-1 : écran sans rubrique, le fil d'Ariane vaut hdr_crumb).
   (num et desc : l'ancienne description sous le titre, remplacée par le fil d'Ariane.) */
static int hdr_node = -1;
static void content_header(const char *title, int num, const char *desc, const char *right) {
  (void)num, (void)desc;
  header(hdr_node, title, right);
}
/* La position seule (« 3/14 ») : on change d'élément sans redessiner l'en-tête. */
static void list_pos(const char *pos) {
  int rw = geist_width(F_UI, pos, -1);
  fill(250, 19, 54, 18, BG);
  geist_text(F_UI, pos, -1, 304 - rw, 19, rw, MUTED, BG);
}

/* ---------- Lecteur de fiche et résultats en cartes ---------- */

#define MAX_LINES 900
#define WRAP_PX 272 /* largeur du texte courant (Geist Regular 13), en pixels */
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
_Static_assert(BODY_ARENA_OFFSET + BODY_MAX + 1 <= SCR_BASE, "lecteur, calcul formel et fiches ne doivent pas toucher aux données de SCR_BASE");
#endif

static int g_n, g_fh; /* texte en cours de mise en page : nombre de lignes, premier titre */
static int card_end(int i) { return i >= g_fh && lines[i].style != WRAP_HEAD && (i + 1 >= g_n || lines[i + 1].style == WRAP_HEAD); }
#define HERO_H 38
#define PLOT_H 140
#define TAB_H(t) ((t)->kind == 1 ? 114 : 54) /* tableau de variations : 3 rangées ; de signes : 2 */
static int lh(int i) {
  int st = lines[i].style;
  if (st == WRAP_TABLE) return TAB_H(&var_tab[lines[i].indent % VT_MAX]) + (card_end(i) ? 4 : 0);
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
  int w = geist_has(F_HERO, h->val, h->vlen) ? geist_width(F_HERO, h->val, h->vlen) : -1, nw = geist_width(F_TITLE, p, first);
  if (nw < 0) nw = width_n(p, first) * LARGE_W;
  return h->vlen > 0 && w > 0 && nw + 22 + w <= 266; /* nom + signe + valeur tiennent dans le creux */
}
static int layout(const char *text) { /* découpe le texte et note où commencent les cartes */
  g_n = wrap_text(text, WRAP_PX, lines, MAX_LINES);
  g_fh = g_n;
  for (int k = 0; k < g_n; k++) if (lines[k].style == WRAP_HEAD) { g_fh = k; break; }
  for (int k = 0; k < g_n; k++) /* « @@G » : la place du graphique (seulement s'il y a un calcul à dessiner) */
    if (lines[k].len >= 3 && !strncmp(lines[k].p, "@@G", 3)) lines[k].style = trig_graph.on ? WRAP_PLOT : WRAP_TEXT, lines[k].len = trig_graph.on ? lines[k].len : 0;
    else if (lines[k].len >= 4 && !strncmp(lines[k].p, "@@V", 3) && lines[k].p[3] >= '0' && lines[k].p[3] < '0' + VT_MAX) { /* tableau dessiné */
      int t = lines[k].p[3] - '0', on = var_tab[t].on;
      lines[k].style = on ? WRAP_TABLE : WRAP_TEXT, lines[k].indent = (unsigned char)t, lines[k].len = on ? lines[k].len : 0;
    }
  /* « Les réponses » qui commence par un seul résultat court, sur une seule ligne : il passe en grand */
  for (int k = g_fh; k + 1 < g_n; k++) {
    if (lines[k].style != WRAP_HEAD || lines[k].len < 12 || strncmp(lines[k].p, "Les réponses", 12)) continue;
    int r = k + 1, imp = 0;
    for (int j = r; j < g_n && lines[j].style != WRAP_HEAD; j++) imp += lines[j].style == WRAP_IMPORTANT;
    int alone = r + 1 >= g_n || lines[r + 1].style != WRAP_IMPORTANT; /* la suite d'une ligne coupée garde son style */
    Hero h;
    (void)imp, (void)alone, (void)h; /* (une seule présentation : la réponse principale reste en ligne surlignée, jamais en grand) */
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
  if (k > 1 && top + k < n && lines[top + k].style == WRAP_TABLE) k--; /* (sa ligne d'annonce, ou son titre, part avec lui) */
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
  soft(12, y + 2, 288, h - 4, R_CARD, 1, ICE, bg);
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

/* Tableau de variations ou de signes (voir solvers.h), comme au tableau : colonne des noms, rangée des x,
   rangée des signes (0 sous les zéros, double barre aux valeurs interdites), puis les flèches de f et ses valeurs. */
static void tb_line(int x0, int y0, int x1, int y1, rgb c) { /* trait de 2 px, pour les flèches */
  int n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0);
  for (int i = 0; i <= n; i++) fill(x0 + (n ? (x1 - x0) * i / n : 0), y0 + (n ? (y1 - y0) * i / n : 0), 2, 2, c);
}
static void tb_text(const char *s, int cx, int y, int maxc, rgb c) { /* centré sur cx, sans sortir du cadre */
  int w = width_chars(s);
  if (w > maxc) w = maxc;
  int x = cx - w * SMALL_W / 2;
  if (x < 66) x = 66;
  if (x + w * SMALL_W > 296) x = 296 - w * SMALL_W;
  text(s, -1, maxc, x, y, 0, c, ICE);
}
static void table_draw(const VarTab *t, int y, int h, rgb bg) {
  soft(12, y + 2, 288, h - 4, R_CARD, 1, ICE, bg);
  if (t->n < 2) return;
  int X0 = 84, X1 = 280, Y0 = y + 6, Ys = y + 26, Yf = y + 48, Ye = y + h - 6;
  int px[VT_PTS], gap = (X1 - X0) / (t->n - 1), maxc = gap / SMALL_W;
  if (maxc < 3) maxc = 3;
  for (int i = 0; i < t->n; i++) px[i] = X0 + (X1 - X0) * i / (t->n - 1);
  rgb grid = mix(LINE, ICE, 70), hatch = mix(LINE, ICE, 35);
  int last = t->kind == 1 ? Ye : Yf - 2;
  fill(62, Y0, 1, last - Y0, grid); /* colonne des noms */
  fill(16, Ys - 2, 280, 1, grid);
  if (t->kind == 1) fill(16, Yf - 2, 280, 1, grid);
  text("x", -1, 1, 34, Y0 + 2, 0, TEXT, ICE);
  text(t->lab[0], -1, 6, 38 - width_chars(t->lab[0]) * SMALL_W / 2, Ys + 2, 0, TEXT, ICE);
  if (t->kind == 1) text(t->lab[1], -1, 6, 38 - width_chars(t->lab[1]) * SMALL_W / 2, (Yf + Ye) / 2 - 7, 0, TEXT, ICE);
  for (int i = 0; i + 1 < t->n; i++) /* morceaux où f n'est pas définie : hachurés */
    if (!t->s[i]) fill(px[i] + 2, Ys - 1, px[i + 1] - px[i] - 3, last - Ys + 1, hatch);
  for (int i = 0; i < t->n; i++) {
    tb_text(t->x[i], px[i], Y0 + 2, maxc, TEXT);
    if (t->hole[i]) { fill(px[i] - 2, Ys - 1, 1, last - Ys + 1, INK); fill(px[i] + 1, Ys - 1, 1, last - Ys + 1, INK); }
    else if (t->z[i]) { fill(px[i], Ys - 1, 1, 3, grid); tb_text("0", px[i], Ys + 2, 1, TEXT); fill(px[i], Ys + 17, 1, Yf - Ys - 18, grid); }
    else if (i && i + 1 < t->n) fill(px[i], Ys - 1, 1, Yf - Ys - 2, grid);
  }
  for (int i = 0; i + 1 < t->n; i++) {
    int m = (px[i] + px[i + 1]) / 2, s = t->s[i];
    if (s) tb_text(s == 1 ? "+" : s == -1 ? "-" : "0", m, Ys + 2, 1, s == 1 ? BLUE : s == -1 ? RED : TEXT);
  }
  if (t->kind != 1) return;
  int yT = Yf + 1, yB = Ye - 15, aT = Yf + 18, aB = Ye - 18, aM = (Yf + Ye) / 2;
  for (int i = 0; i < t->n; i++) { /* valeurs de f : en haut si elle est atteinte en fin de montée ou en début de descente */
    if (!t->y[i][0]) continue;
    int l = i ? t->s[i - 1] : 0, r = i + 1 < t->n ? t->s[i] : 0;
    int top = l == 1 || (l != -1 && r == -1), mid = !top && l != -1 && r != 1 && (l == 2 || r == 2);
    tb_text(t->y[i], px[i], top ? yT : mid ? aM - 7 : yB, maxc, TEXT);
  }
  for (int i = 0; i + 1 < t->n; i++) { /* les flèches */
    int s = t->s[i];
    if (!s) continue;
    int xa = px[i] + 8, xb = px[i + 1] - 8, ya = s == 1 ? aB : s == -1 ? aT : aM, yb = s == 1 ? aT : s == -1 ? aB : aM;
    if (s == 2) xa = px[i] + 20, xb = px[i + 1] - 20;
    if (xb - xa < 6) xa = px[i] + 3, xb = px[i + 1] - 3;
    tb_line(xa, ya, xb, yb, INK);
    double dx = xb - xa, dy = yb - ya, L = sqrt(dx * dx + dy * dy);
    if (L < 1) continue;
    dx /= L, dy /= L;
    for (int sd = -1; sd <= 1; sd += 2) /* la pointe : deux traits de 6 px à ±35° */
      tb_line(xb, yb, xb - (int)lround(6 * (dx * 0.82 - sd * dy * 0.57)), yb - (int)lround(6 * (dy * 0.82 + sd * dx * 0.57)), INK);
  }
}

/* Les autres graphiques (voir solvers.h) : courbes échantillonnées, termes d'une suite, cercle (repère orthonormé). */
static void gr_dot(int x, int y, rgb c) { rbox(x - 3, y - 3, 7, 7, 3, c, ICE, 3); }
static void gr_dash(int x0, int y0, int x1, int y1, rgb c) { /* un trait horizontal ou vertical en pointillés */
  if (y0 == y1) for (int x = x0; x <= x1; x += 6) fill(x, y0, 3, 1, c);
  else for (int y = y0; y <= y1; y += 6) fill(x0, y, 1, 3, c);
}
static void plot_other(int y, int h, rgb bg) {
  const TrigGraph *g = &trig_graph;
  soft(12, y + 2, 288, h - 4, R_CARD, 1, ICE, bg);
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
    for (int c = g->u.c.nc + g->u.c.nl - 1; c >= 0; c--) { /* droites et courbe 2 d'abord : la courbe principale passe devant */
      int py = -1;
      for (int x = X0; x <= X1; x++) {
        double fk = (double)(x - X0) / (X1 - X0) * (GR_N - 1);
        int k = (int)fk;
        if (k >= GR_N - 1) k = GR_N - 2;
        double v = c >= g->u.c.nc ? g->u.c.lm * (lo + (hi - lo) * (x - X0) / (X1 - X0)) + g->u.c.lp[c - g->u.c.nc]
                                  : g->u.c.y[c][k] + (g->u.c.y[c][k + 1] - g->u.c.y[c][k]) * (fk - k);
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
  int top = 0, maxtop = last_top(n), cur, first_head = g_fh;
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
          fill(0, y, 8, h, BG), fill(304, y, 8, h, BG); /* (le fond autour de l'encadré et sous ses coins : il couvre le reste) */
          soft_c(8, y, 296, h, R_CARD, 1, ICE, BG, t | b << 1);
          bg = ICE;
        } else fill(0, y, 312, h, BG), bg = BG;
        x = 16;
      } else { /* dans une carte : du titre de partie jusqu'au suivant */
        int t = st == WRAP_HEAD, b = k + 1 >= n || lines[k + 1].style == WRAP_HEAD;
        int y0 = y + (t ? CARD_GAP : 0), hh = h - (t ? CARD_GAP : 0);
        int hd = k;
        while (hd > 0 && lines[hd].style != WRAP_HEAD) hd--;
        ans = starts(&lines[hd], "Les réponses"); /* la carte des réponses se distingue : fond teinté, titre bleu, ampoule */
        bg = CARD;
        fill(0, y, 8, h, BG); /* (le fond seulement autour de la carte : elle couvre le reste) */
        fill(304, y, 8, h, BG);
        if (t) fill(8, y, 296, CARD_GAP, BG); /* (l'espace entre deux cartes ; les coins portent leur fond) */
        soft_c(8, y0, 296, hh, R_CARD, 0, bg, BG, t | b << 1);
      }
      if (st == WRAP_PLOT) { plot_draw(y, h - (card_end(k) ? 4 : 0), bg); y += h; continue; }
      if (st == WRAP_TABLE) { table_draw(&var_tab[l->indent % VT_MAX], y, h - (card_end(k) ? 4 : 0), bg); y += h; continue; }
      if (st == WRAP_HERO) { /* grand résultat : creux, filet cyan, « a ≈ » puis la valeur en grand, calcul exact à droite */
        Hero hr = {0}; /* (hero_parse ne remplit pas tout si la ligne est mal formée) */
        hero_parse(p, len, &hr);
        int base = y + 29;
        soft(12, y + 3, 288, 33, R_CTRL, 1, ICE, bg);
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
        geist_text(F_CARD, p, len, x, y + 3 + CARD_GAP, 262, ans ? INK : TEXT, bg);
        fill(16, y + h - 2, 280, 1, LINE);
      } else {
        if (st == WRAP_IMPORTANT || st == WRAP_DEF || st == WRAP_EX) { /* à retenir : glace + trait bleu ; définition : cyan */
          int ex = st == WRAP_EX;
          rgb bar = st == WRAP_IMPORTANT ? BLUE : st == WRAP_DEF ? CYAN : LINE;
          int xl = 12;
          bg = ex ? (k < first_head ? BG : bg) : st == WRAP_IMPORTANT ? ICE : mix(CYAN, CARD, 12);
          if (!ex) fill(xl, y, 288, h, bg);
          fill(xl, y, 2, h, bar);
          x = xl + 8;
          if (ex && len >= 4 && !strncmp(p, "Ex :", 4)) { x += pill("Ex", x, y, INK, ICE, bg) + 4; p += 4; len -= 4; while (len && *p == ' ') { p++; len--; } }
        } else if (st == WRAP_BULLET) {
          if (!l->indent && len >= 2) { rbox(x + 1, y + 6, 4, 4, 2, INK, bg, 3); p += 2; len -= 2; }
          x += 2 * SMALL_W;
        } else if (!continues(src, k) && (starts(l, "En clair :") || starts(l, "En bref :"))) { /* étiquette en pastille */
          int clair = starts(l, "En clair :");
          x += pill(clair ? "En clair" : "En bref", x, y, clair ? INK : TEXT, clair ? ICE : mix(CYAN, bg, 25), bg) + 5;
          p += clair ? 10 : 9;
          len -= clair ? 10 : 9;
          while (len && *p == ' ') { p++; len--; }
        } else if (!continues(src, k) && starts(l, "Faux.")) { /* le verdict de « ta réponse », en rouge */
          x += prose(F_BODY, "Faux.", 5, x, y - 2, 99, RED, bg), p += 5, len -= 5;
        }
        if (line_code(src, l->p)) text_rich(p, len, x, y, 0, fg, bg); /* (code aligné : police NumWorks) */
        else prose(F_BODY, p, len, x, y - 2, 296 - x, fg, bg);
      }
      y += h;
    }
    fill(0, y, 312, 240 - y, BG);
    ptop = top, pend = y;
    fill(312, TEXT_TOP, 8, TEXT_H, BG);
    if (total > 1) { /* barre de défilement fine */
      int hh = TEXT_H - 4, bh = hh * shown / n;
      if (bh < 12) bh = 12;
      fill(315, TEXT_TOP, 2, hh, mix(LINE, BG, 50));
      rbox(315, TEXT_TOP + (hh - bh) * top / (maxtop ? maxtop : 1), 2, bh, 1, mix(MUTED, BG, 60), BG, 3);
    }
    for (;;) {
      eadk_event_t e = held_event != EVENT_NONE ? held_event : next_event();
      held_event = EVENT_NONE;
      int old = top;
      if (e == eadk_event_down || e == eadk_event_up) { /* les répétitions déjà en attente : on les prend toutes avant de redessiner */
        /* un appui descend de 3 lignes ; touche maintenue : le pas grandit (3, puis 6, puis 12 lignes) */
        static uint64_t last_t;
        static eadk_event_t last_e;
        static int streak;
        uint64_t now = eadk_timing_millis();
        streak = e == last_e && now - last_t < 250 ? streak + 1 : 0;
        last_e = e, last_t = now;
        int step = streak < 4 ? 3 : streak < 12 ? 6 : 12;
        eadk_event_t e2 = e;
        int k = 0;
        while (e2 == e && k < 8) { top += e == eadk_event_down ? step : -step; k++; e2 = wait_event(0); }
        if (e2 != EVENT_NONE) held_event = e2; /* (la touche suivante, lue d'avance : traitée ensuite) */
      }
      else if (e == eadk_event_right || e == eadk_event_shift_down) top += shown > 1 ? shown - 1 : 1;
      else if (e == eadk_event_left || e == eadk_event_shift_up) { /* recule d'un écran */
        int h = 0;
        while (top > 0 && h + lh(top - 1) <= TEXT_H - LINE_H) h += lh(--top);
      } else if (e == eadk_event_back || e == eadk_event_ok || e == eadk_event_exe) return e;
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
  int x = 12, y = 62, w = 296, h = 138;
  fill(x - 4, y - 4, w + 8, h + 4, BG);
  rbox_ring(x, y, w, h, R_CARD, CARD, BG, 3, LINE, 1);
  fill(x + 12, y + 14, 2, 34, RED); /* (un trait rouge : quelque chose à corriger) */
  geist_text(F_CARD, "Saisie à corriger", -1, x + 22, y + 12, w - 34, TEXT, CARD);
  geist_text(F_ROW, "Ce qui ne va pas :", -1, x + 22, y + 30, 200, MUTED, CARD);
  Line l[9];
  int n = wrap_text(msg, w - 24, l, 4);
  for (int i = 0; i < n; i++) {
    int len = l[i].len;
    while (len && (l[i].p[len - 1] == '\n')) len--;
    prose(F_BODY, l[i].p, len, x + 12, y + 50 + i * 16, w - 24, TEXT, CARD);
  }
  int tw = geist_width(F_UI, "Corriger", -1), kw = geist_width(F_UI, "OK", -1) + 6, bw = kw + tw + 16;
  rbox(x + w - bw - 12, y + h - 28, bw, 18, R_CTRL, BTN, CARD, 3);
  geist_text(F_UI, "OK", -1, x + w - bw - 4, y + h - 29, kw, mix(ON, BTN, 65), BTN);
  geist_text(F_UI, "Corriger", -1, x + w - bw - 4 + kw, y + h - 29, tw + 2, ON, BTN);
  next_event();
}

/* ---------- Calculateur ---------- */

/* Valeurs saisies, gardées pour les 6 derniers calculateurs ouverts (1,5 Ko, sans limite de nombre de calculateurs). */
#define VSLOTS 6
typedef struct { short id; unsigned short age; char v[SOLVER_MAX_FIELDS][FIELD_LEN]; } VSlot;
#ifdef SCRATCH_ON /* dans l'arène (voir solvers.h) : un jeu les efface, elles repartent de zéro */
_Static_assert(sizeof(VSlot) * VSLOTS <= SCR_SAVE - SCR_VSLOT, "les valeurs retenues débordent de leur place dans l'arène");
#define vslot ((VSlot *)(void *)(rn_arena + SCR_VSLOT))
#else
static VSlot vslot[VSLOTS];
#endif
static unsigned short vclock;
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
  return vslot[pick].v;
}

/* Un champ de saisie : un creux où l'on écrit, « a = 12_ ». Actif : creux entouré de bleu. */
/* typing : seule la valeur du champ actif change (une frappe) ; le creux et le libellé restent à l'écran. */
/* Les champs sont les lignes d'un groupe blanc.
   Le champ actif : fond léger, trait de l'accent à gauche, libellé à l'accent, curseur. */
#define FIELD_X0 8
#define FIELD_X1 312
static void field_row(const Solver *sv, char (*val)[FIELD_LEN], int i, int act, int top, int rowh, int vx, int typing) {
  int y = top + i * rowh, h = rowh, maxc = (FIELD_X1 - 10 - vx) / LARGE_W, last = i == sv->nfields - 1;
  int ty = y + (h - 18) / 2 + 1;
  rgb face = act ? SEL : CARD;
  if (!typing) {
    rbox(8, y, 304, h, R_CARD, face, BG, (i == 0) | (last ? 2 : 0));
    if (!last) fill(16, y + h - 1, 296, 1, LINE);
    if (act) rbox(11, y + 6, 3, h - 12, 1, BLUE, face, 3);
    char lab[32];
    fmt(lab, sizeof lab, "%s =", strcmp(sv->labels[i], "ta réponse") ? sv->labels[i] : "Ta réponse");
    geist_text(F_ROW, lab, -1, FIELD_X0 + 12, y + (h - 16) / 2 - 2, vx - FIELD_X0 - 18, act ? INK : MUTED, face);
  }
  char v[FIELD_LEN + 2];
  const char *vs = val[i];
  for (int over = width_chars(vs) + act - maxc; over > 0; over--) vs += clen(vs); /* saisie longue : on montre la fin */
  fmt(v, sizeof v, act ? "%s_" : "%s", vs);
  if (!act && !v[0] && !strcmp(sv->labels[i], "ta réponse")) { geist_text(F_ROW, "(facultatif)", -1, vx, y + (h - 16) / 2 - 2, 150, MUTED, face); return; }
  if (!act && strchr(v, '*') == NULL && strchr(v, '^') == NULL) text(v, -1, maxc, vx, ty, 1, TEXT, face);
  else if (!act) { /* x^2*e^x -> x²×e^x dessiné : on remplace * par × et on dessine les exposants */
    char pretty[2 * FIELD_LEN];
    int n = 0;
    for (const char *p = v; *p && n < (int)sizeof pretty - 3; p++)
      if (*p == '*') { memcpy(pretty + n, "×", 2); n += 2; }
      else pretty[n++] = *p;
    pretty[n] = 0;
    if (width_chars(pretty) <= maxc) text_rich(pretty, n, vx, ty, 1, TEXT, face);
    else text(pretty, -1, maxc, vx, ty, 1, TEXT, face);
  } else text(v, -1, maxc, vx, ty, 1, TEXT, face);
  if (typing) { /* (le reste du champ, après le texte : un caractère effacé disparaît) */
    int tw = vx + (width_chars(v) < maxc ? width_chars(v) : maxc) * LARGE_W;
    if (tw < FIELD_X1 - 4) fill(tw, ty, FIELD_X1 - 4 - tw, 18, face);
  }
}

/* ---------- Tableau de valeurs : les champs « liste » se remplissent case par case ---------- */
/* Champs liste : (calculateur, 1re colonne, 2e colonne ou -1). Le contenu reste une chaîne "5 8 11" pour le calcul. */
static int list_field(const Solver *sv, int f, int *pair) {
  static const struct { const char *id; signed char a, b; } L[] = {{"stats", 0, 1}, {"va", 0, 1}, {"liste", 0, -1}, {"prod", 0, 2}};
  for (unsigned i = 0; i < sizeof L / sizeof L[0]; i++)
    if (!strcmp(sv->id, L[i].id) && (L[i].a == f || L[i].b == f)) { *pair = L[i].b; return L[i].a; }
  return -1;
}
#define TROWS 16
#define TCELL 12
#define TVIS 7 /* lignes visibles */
#ifdef SCRATCH_ON /* la table de saisie vit dans l'arène (voir solvers.h) */
_Static_assert(2 * TROWS * TCELL <= SCR_END - SCR_TAB, "la table de saisie déborde de sa place dans l'arène");
#define tcell ((char(*)[TROWS][TCELL])(void *)(rn_arena + SCR_TAB))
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
  int n = 0, any = 0;
  out[0] = 0;
  for (int k = 0; k <= last; k++) any |= tcell[col][k][0] != 0;
  if (!any) return 1; /* colonne laissée vide (effectifs facultatifs) : le champ reste vide */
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
  rgb face = act ? ICE : CARD;
  soft(x, y, w, 20, R_CTRL, act ? 2 : 1, face, BG);
  fill(x, y + 20, w, 1, BG);
  char b[TCELL + 2];
  fmt(b, sizeof b, act ? "%s_" : "%s", tcell[col][row]);
  text(b, -1, (w - 20) / SMALL_W, x + 10, y + 4, 0, TEXT, face);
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
    geist_text(F_ROW, full_msg ? "Tableau plein : enlève des chiffres." : "Une valeur par case. Retour : valider.", -1, 16, 240 - FOOTER_H - 18, 288, full_msg ? RED : MUTED, BG);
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
  int rowh = sv->nfields > 5 ? 23 : sv->nfields > 4 ? 26 : sv->nfields == 4 ? 30 : 32, lw = 0, top = HEADER_H + 20;
  for (int i = 0; i < sv->nfields; i++) {
    char lab[32];
    fmt(lab, sizeof lab, "%s =", sv->labels[i]);
    int w = geist_width(F_ROW, lab, -1);
    if (w < 0) w = width_chars(lab) * SMALL_W;
    if (w > lw) lw = w;
  }
  int vx = FIELD_X0 + 12 + lw + 12; /* valeurs alignées juste après le plus long libellé */
  if (vx < FIELD_X0 + 64) vx = FIELD_X0 + 64;
  if (vx > 145) vx = 145;
  const int hint_y = 240 - FOOTER_H - 17;
  for (;;) {
    if (full) { /* écran entier : à l'ouverture et au retour des résultats */
      top_bar(sv->title, NULL);
      fill(0, HEADER_H, 320, top - HEADER_H, BG); /* le fond seulement autour des champs : ils couvrent le reste */
      geist_text(F_ROW, sv->intro, -1, FIELD_X0 + 12, HEADER_H, 296, MUTED, BG);
      for (int i = 0; i < sv->nfields; i++) {
        int y = top + i * rowh;
        fill(0, y, 8, rowh, BG), fill(312, y, 8, rowh, BG);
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
        int hx = 16 + pill("Tips", 16, hint_y, INK, ICE, BG) + 6, n = (int)strlen(hint); /* l'aide du champ */
        const GeistFont *hf = geist_width(F_ROW, hint, n) <= 304 - hx ? F_ROW : F_SMALL;
        prose(hf, hint, n, hx, hint_y - 1, 304 - hx, MUTED, BG);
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
      var_tab_reset();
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
      return;
    }
  }
}

/* ---------- Listes (menus) dans la zone de contenu ---------- */

#define ROW_H 34 /* une ligne du groupe : titre et sous-titre */
#define LIST_TOP 44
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
  int w = geist_width(F_ROW, msg, -1) + 24, x = (320 - w) / 2, y = 192;
  rbox(x, y, w, 24, R_CTRL, TEXT, BG, 3);
  geist_text(F_ROW, msg, -1, x + 12, y + 3, w - 24, BG, TEXT);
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

/* Une ligne de liste : l'icône, le titre (Geist Regular 13), le sous-titre en gris, un chevron.
   act : 0 normale, 1 choisie (fond léger et trait de l'accent), 2 enfoncée (OK vient d'être appuyé).
   Les lignes forment un groupe blanc aux coins arrondis, séparées par des filets. */
static int card_star; /* la ligne suivante est un favori : une étoile à droite */
static int list_n; /* lignes visibles sur la page (le groupe arrondit la première et la dernière) */
static void row_at(int y, int first, int last, int icon_id, const char *title, const char *sub, int act, int chev) {
  int h = ROW_H, sel = act == 1;
  int x = 8, w = 304, tx = x + 34;
  rgb face = sel ? SEL : act ? ICE : CARD;
  rbox(x, y, w, h, R_CARD, face, BG, (first ? 1 : 0) | (last ? 2 : 0));
  if (!last) fill(tx, y + h - 1, x + w - tx, 1, LINE);
  if (sel) rbox(x + 3, y + 8, 3, h - 16, 1, BLUE, face, 3);
  icon(icon_id, x + 12, y + (h - 16) / 2, sel ? BLUE : INK, face);
  int tw = x + w - tx - 22;
  if (sub && sub[0]) {
    geist_text(F_ROW, sub, -1, tx, y + h - 20, tw, MUTED, face); /* (d'abord le sous-titre : le titre passe devant) */
    geist_text(F_ROW, title, -1, tx, y + h - 34, tw, TEXT, face);
  } else if (geist_width(F_ROW, title, -1) > tw) { /* titre trop long : sur deux lignes, coupé à un espace */
    int cut = 0, len = (int)strlen(title);
    for (int k = 1; k < len; k++) if (title[k] == ' ' && geist_width(F_ROW, title, k) <= tw) cut = k;
    if (!cut) cut = len;
    geist_text(F_ROW, title + cut + (cut < len), -1, tx, y + h - 20, tw, TEXT, face);
    geist_text(F_ROW, title, cut, tx, y + h - 34, tw, TEXT, face);
  } else geist_text(F_ROW, title, -1, tx, y + (h - 16) / 2 - 3, tw, TEXT, face);
  if (chev) chevr(x + w - 16, y + (h - 7) / 2, 1, sel ? BLUE : FAINT);
  else if (card_star) icon(ICON_STAR, x + w - 26, y + (h - 16) / 2, GOLD, face);
  card_star = 0;
}
static void list_card(int i, int icon_id, const char *title, const char *sub, int act, int chev) {
  row_at(LIST_TOP + i * ROW_H, i == 0, i >= list_n - 1, icon_id, title, sub, act, chev);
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
  hdr_node = idx;
  content_header(m->title, num, num ? sections[s].desc : sub, n > MENU_ROWS ? pos : NULL);
  hdr_node = -1;
}
/* Le fond d'une liste de n cartes, seulement autour d'elles : les cartes se dessinent ensuite par-dessus, sans écran vide
   entre les deux (moins de pixels envoyés, pas de clignotement). */
static void list_bg(int n) {
  int bottom = 240 - FOOTER_H, y = HEADER_H, end = LIST_TOP + n * ROW_H;
  list_n = n;
  fill(CX, y, 320 - CX, LIST_TOP - y, BG);
  fill(0, LIST_TOP, 8, n * ROW_H, BG);
  fill(312, LIST_TOP, 8, n * ROW_H, BG);
  fill(CX, end, 320 - CX, bottom - end, BG);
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
      if (n > MENU_ROWS) { char pos[16]; fmt(pos, sizeof pos, "%d/%d", sel + 1, n); list_pos(pos); }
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
  fill(x, y, 320 - x, 60, BG);
  (void)pose; /* (plus de personnage : la bulle seule, sur toute la largeur) */
  int bx = x + 2, bw = 312 - bx;
  soft(bx, y, bw, 58, R_CARD, 0, CARD, BG);
  int ty = y + 4;
  if (title) { geist_text(F_CARD, title, -1, bx + 10, ty, bw - 20, TEXT, CARD); ty += 19; }
  Line l[5];
  int cw = bw - 20, max = title ? 2 : 3, n = wrap_text(msg, cw, l, max + 1);
  for (int i = 0; i < n && i < max; i++) /* trop long : la dernière ligne finit par ".." */
    prose(F_BODY, l[i].p, i == max - 1 && n > max ? (int)strlen(l[i].p) : l[i].len, bx + 10, ty + i * 16 - 2, i == max - 1 && n > max ? cw - 4 : cw + 8, TEXT, CARD);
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
  rgb bg = active ? SEL : i >= 26 ? ICE : CARD, fg = active ? BLUE : i == 28 ? INK : TEXT; /* touche choisie : fond léger, anneau de l'accent */
  rbox_ring(x, y, w, 20, R_CTRL, bg, BG, 3, BLUE, active ? 1 : 0);
  int lw = geist_width(F_ROW, lab, -1);
  geist_text(F_ROW, lab, -1, x + (w - lw) / 2, y - 1, w, fg, bg);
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
  fill(CX, 0, 320 - CX, 6, BG), fill(CX, 6, 8, 28, BG), fill(312, 6, 8, 28, BG), fill(CX, 34, 320 - CX, 6, BG);
  rgb face = focus ? SEL : CARD; /* comme le champ de l'accueil : choisi, fond léger et anneau de l'accent */
  rbox_ring(CX + 8, 6, 320 - CX - 16, 28, R_CARD, face, BG, 3, BLUE, focus ? 1 : 0);
  icon(ICON_SEARCH, CX + 20, 12, focus ? BLUE : MUTED, face);
  char shown[32];
  fmt(shown, sizeof shown, focus ? "%s_" : "%s", q);
  if (*q || focus) text(shown, -1, 22, CX + 46, 11, 1, TEXT, face);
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
        fill(CX, y, 320 - CX, y0 - y, BG);
        fill(CX, y0, 8, shown * ROW_H, BG);
        fill(312, y0, 8, shown * ROW_H, BG);
        y = y0 + shown * ROW_H;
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
        if (pp > 0) fmt(path, sizeof path, "%s · %s", nodes[pp].title, nodes[p].title);
        else if (p > 0) fmt(path, sizeof path, "%s", nodes[p].title);
        /* les mêmes lignes que les menus, en groupe sous la bulle */
        int ic = r >= 0 ? node_icon(k) : notions[-1 - r].kind == 1 ? ICON_LIGHTBULB : notions[-1 - r].kind == 2 ? ICON_GRADUATION_CAP : ICON_FILE_TEXT;
        row_at(y0 + i * ROW_H, i == 0, i == shown - 1, ic, r >= 0 ? nodes[k].title : notions[-1 - r].name, path, act, 0);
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
static void open_node(int idx) { open_node_(idx); }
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
    cur_node = idx;
    if (sv) solver_screen(sv);
    else reader(c->title, "! Calculateur introuvable.");
    cur_node = was;
  } else if (c->count) menu(idx, 0);
  else {
    last_node = idx;
    cur_node = idx;
    reader(fiche_title(idx), node_body(c));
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
    geist_text(F_ROW, "Tape 4 chiffres : 1405 pour 14:05.", -1, 16, HEADER_H + 6, 288, MUTED, BG);
    char show[8] = "__:__";
    for (int i = 0; i < n; i++) show[i < 2 ? i : i + 1] = t[i];
    rbox(90, 76, 140, 52, R_CARD, CARD, BG, 3);
    geist_text(F_HERO, show, -1, 160 - geist_width(F_HERO, show, -1) / 2, 96, 130, TEXT, CARD);
    geist_text(F_ROW, err ? "Heure impossible : de 00:00 à 23:59." : "Elle avance tant que la calculatrice est", -1, 16, 140, 288, err ? RED : MUTED, BG);
    if (!err) geist_text(F_ROW, "allumée. Si elle retarde, règle-la ici.", -1, 16, 156, 288, MUTED, BG);
    geist_text(F_ROW, "Effacer : plus d'horloge.", -1, 16, 180, 288, MUTED, BG);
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
  "Des fiches, des cours et des calculateurs pour réviser le lycée : Maths et SES.\n"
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
  "- Snake et Puissance 4 viennent de NumPlay, par Mason363 (licence GPL-3.0, github.com/Mason363/NumPlay).\n"
  "= Sauvegarde\n"
  "Les paramètres sont enregistrés dans ryannote.py (appli Python). Si la sauvegarde échoue, ils restent actifs jusqu'à la fermeture : libère de la place dans Python puis réessaie. Supprimer ryannote.py remet les réglages d'origine.";

static const char *const set_labels[] = {"Thème", "Horloge", "Mémoire", "À propos", "Réinitialiser"};
static const unsigned char set_icons[] = {ICON_MOON, ICON_CLOCK, ICON_HARD_DRIVE, ICON_INFO, ICON_ROTATE_CCW};
#define SET_NV 1 /* réglage à valeurs (le thème) ; puis Horloge, Mémoire, À propos et Réinitialiser */
static const char *set_value(int i, int v) { (void)i; return fond_names[v]; }
#define SET_N 5
#define SET_ROWS SET_N /* (tout tient : pas de défilement) */
#define SET_RH 30
static int set_y(int r) { return r == 0 ? 44 : 84 + (r - 1) * SET_RH; }
#define SET_HINT_Y 203
static void settings_row(int i, int r, int act) {
  int *val[SET_NV] = {&S.dark};
  int y = set_y(r), h = SET_RH, sel = act != 0;
  int x = 8, w = 304, first = r <= 1, last = r == 0 || r == SET_N - 1;
  rgb face = sel ? SEL : CARD;
  rbox(x, y, w, h, R_CARD, face, BG, (first ? 1 : 0) | (last ? 2 : 0));
  if (!last) fill(x + 34, y + h - 1, w - 34, 1, LINE);
  if (sel) rbox(x + 3, y + 7, 3, h - 14, 1, BLUE, face, 3);
  icon(set_icons[i], x + 12, y + 7, sel ? BLUE : INK, face);
  geist_text(F_ROW, set_labels[i], -1, x + 34, y + 5, 150, i == SET_N - 1 ? RED : TEXT, face);
  char v[16] = "";
  if (i < SET_NV) fmt(v, sizeof v, "%s", set_value(i, *val[i]));
  else if (i == SET_NV) { int m = clock_now(); if (m >= 0) clock_text(v, m); else fmt(v, sizeof v, "Non réglée"); }
  int vw = v[0] ? geist_width(F_ROW, v, -1) : 0, vx = x + w - 20 - vw;
  if (v[0]) geist_text(F_ROW, v, -1, vx, y + 5, vw + 2, MUTED, face);
  if (i < SET_NV && sel) chevr(vx - 10, y + 12, -1, BLUE);
  chevr(x + w - 14, y + 12, 1, sel ? BLUE : FAINT);
}
static void settings_page(int sel, int focus) {
  int top = sel >= SET_ROWS ? sel - SET_ROWS + 1 : 0;
  fill(CX, 0, 320 - CX, 240 - FOOTER_H, BG);
  hdr_crumb = "Accueil";
  content_header("Paramètres", 0, NULL, NULL);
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
#ifdef SCRATCH_ON
  _Static_assert(sizeof(SaveEntry) * 40 <= SCR_NUM - SCR_SAVE, "la liste des fichiers déborde de sa place dans l'arène");
  SaveEntry *f = (SaveEntry *)(void *)(rn_arena + SCR_SAVE);
#else
  static SaveEntry f[40];
#endif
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
    hdr_crumb = d; /* la place libre (ou la question) dans le fil d'Ariane, au-dessus du titre */
    content_header("Mémoire", 0, d, n > MENU_ROWS ? pos : NULL);
    hdr_crumb = "Paramètres";
    list_bg(n - top < MENU_ROWS ? n - top : MENU_ROWS);
    { /* la jauge : rouge quand il reste moins d'un dixième */
      int w = 288, u = cap ? (int)((long)w * used / cap) : 0;
      fill(16, 39, w, 2, LINE);
      fill(16, 39, u, 2, cap - used < cap / 10 ? RED : BLUE);
    }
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
  static const char *const hints[] = {"Clair ou sombre : flèches gauche et droite.",
                                      "L'heure, en haut de l'accueil.", "Voir et libérer la place.",
                                      "Mode d'emploi et crédits.", "Revenir aux réglages d'origine."};
  static const char *const keys[] = {"OK", "Choisir", "Retour", "Revenir"};
  int sel = 0, done = 0, saved = 1, full = 1, psel = 0;
  for (;;) {
    int *val[SET_NV] = {&S.dark};
    int top = sel >= SET_ROWS ? sel - SET_ROWS + 1 : 0, ptop = psel >= SET_ROWS ? psel - SET_ROWS + 1 : 0;
    if (full || top != ptop) { settings_page(sel, 1); footer_at(CX, keys, 2, NULL); }
    else if (psel != sel) { settings_row(psel, psel - top, 0); settings_row(sel, sel - top, 1); }
    else settings_row(sel, sel - top, 1);
    int hy = SET_HINT_Y;
    const char *hint = !saved ? "Mémoire pleine : voir Mémoire, ci-dessus." : done ? "Paramètres d'origine remis." : hints[sel];
    fill(CX, hy, 320 - CX, 240 - FOOTER_H - hy, BG);
    geist_text(F_ROW, hint, -1, 16, hy, 296, !saved ? RED : done ? INK : MUTED, BG);
    done = full = 0;
    psel = sel;
    eadk_event_t e = next_event();
    int dir = e == eadk_event_right || e == eadk_event_ok || e == eadk_event_exe ? 1 : e == eadk_event_left ? -1 : 0;
    if (e == eadk_event_down) sel = (sel + 1) % SET_N;
    else if (e == eadk_event_up) sel = (sel + SET_N - 1) % SET_N;
    else if (e == eadk_event_back) return;
    else if (dir && sel < SET_NV) { *val[sel] = (*val[sel] + dir + nopt[sel]) % nopt[sel]; int th = sel == 0;
      apply_theme(); saved = settings_save(); full = th; }
    else if (dir > 0 && sel >= SET_NV && sel <= SET_NV + 2) { /* (sous-écrans : leur fil d'Ariane dit Paramètres) */
      hdr_crumb = "Paramètres";
      if (sel == SET_NV) clock_screen();
      else if (sel == SET_NV + 1) { memory_screen(); saved = settings_save(); }
      else reader("À propos", about_text);
      hdr_crumb = "Accueil";
      full = 1;
    }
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
      if (nfav > MENU_ROWS) list_pos(pos);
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
      if (k > MENU_ROWS) list_pos(pos);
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
      solver_screen(sv);
      k = hist_entries(buf, ent), sel = 0, top = 0, full = 1; /* (le calcul refait est remonté en tête) */
    } else if (e == eadk_event_back || e == eadk_event_left) return;
  }
}

/* ---------- L'accueil : la recherche (élément 0), les quatre entrées (1 à 4 : Matières, Solveur, Favoris, Jeux),
   la roue des réglages (élément 5) et l'heure. ---------- */
enum { DASH_MATIERES, DASH_SOLVEUR, DASH_FAVORIS, DASH_JEUX };
static const unsigned char dash_icons[4] = {ICON_SIGMA, ICON_CALCULATOR, ICON_STAR, ICON_GAMEPAD_2};
static const char *const dash_titles[4] = {"Matières", "Solveur", "Favoris", "Jeux"};
#define DASH_Y 78 /* le groupe des quatre entrées */
static void dash_rect(int i, int *x, int *y, int *w, int *h) {
  if (i == 0) { *x = 8, *y = 44, *w = 304, *h = 26; return; }
  if (i == 5) { *x = 280, *y = 11, *w = 28, *h = 24; return; }
  *x = 8, *w = 304, *h = ROW_H, *y = DASH_Y + (i - 1) * ROW_H;
}
static int clk_shown = -1; /* la minute affichée à l'accueil */
static void dash_clock(void) {
  int m = clock_now();
  char c[8] = "";
  if (m >= 0) clock_text(c, m);
  clk_shown = m;
  fill(200, 13, 76, 20, BG);
  if (m >= 0) geist_text(F_ROW, c, -1, 272 - geist_width(F_ROW, c, -1), 13, 60, MUTED, BG);
}
static void dash_search(int act) {
  int x, y, w, h;
  dash_rect(0, &x, &y, &w, &h);
  int sel = act == 1;
  rgb face = sel ? SEL : act ? ICE : CARD;
  rbox_ring(x, y, w, h, R_CARD, face, BG, 3, BLUE, sel ? 1 : 0);
  icon(ICON_SEARCH, x + 12, y + 5, sel ? BLUE : MUTED, face);
  geist_text(F_ROW, "Rechercher une notion", -1, x + 34, y + 4, w - 46, MUTED, face);
}
static void dash_gear(int act) {
  int x, y, w, h;
  dash_rect(5, &x, &y, &w, &h);
  int sel = act == 1;
  rgb face = sel ? SEL : act ? ICE : BG;
  rbox(x, y, w, h, R_CTRL, face, BG, 3);
  icon(ICON_SETTINGS, x + (w - 16) / 2, y + (h - 16) / 2, sel ? BLUE : MUTED, face);
}
static void dash_card(int i, int act) {
  int x, y, w, h;
  dash_rect(i + 1, &x, &y, &w, &h);
  row_at(y, i == 0, i == 3, dash_icons[i], dash_titles[i], NULL, act, 1);
}
static void dashboard_page(int sel) {
  fill(0, 0, 320, 44, BG); /* le fond autour des éléments seulement (chaque pixel une fois) */
  fill(0, 44, 8, 26, BG), fill(312, 44, 8, 26, BG), fill(0, 70, 320, DASH_Y - 70, BG);
  fill(0, DASH_Y, 8, 4 * ROW_H, BG), fill(312, DASH_Y, 8, 4 * ROW_H, BG), fill(0, DASH_Y + 4 * ROW_H, 320, 220 - DASH_Y - 4 * ROW_H, BG);
  title_text("Accueil", -1, 16, 13, 200, TEXT, BG);
  dash_clock();
  dash_search(sel == 0);
  dash_gear(sel == 5);
  for (int i = 0; i < 4; i++) dash_card(i, i + 1 == sel);
  static const char *const keys[] = {"OK", "Ouvrir", "abc", "Rechercher", "1-4", "Aller"};
  footer_at(0, keys, 3, NULL);
}
static void enter(int s);
static void dash_item(int i, int act) { if (i == 0) dash_search(act); else if (i == 5) dash_gear(act); else dash_card(i - 1, act); }
static void dashboard(void) {
  int sel = 1, full = 1, psel = 1;
  for (;;) {
    if (full) dashboard_page(sel);
    else if (psel != sel) {
      dash_item(psel, 0);
      dash_item(sel, 1);
    }
    full = 0;
    psel = sel;
    eadk_event_t e = wait_event(1000); /* (sans touche : l'heure, si elle a changé) */
    if (e == EVENT_NONE) { if (clock_now() != clk_shown) dash_clock(); continue; }
    int d = event_digit(e);
    char ch = event_letter(e);
    if (sel == 0 && e >= eadk_event_exp && e <= eadk_event_minus) ch = event_letter((eadk_event_t)(e + eadk_event_lower_a - eadk_event_exp)); /* (la barre de recherche choisie : sans alpha, comme dans la recherche) */
    if (ch >= 'a' && ch <= 'z') { search_first = ch; search_screen(); full = 1; continue; } /* une lettre : la recherche s'ouvre avec elle */
    if (d >= 1 && d <= 4) { dash_item(psel, 0); sel = d; dash_item(sel, 1); e = eadk_event_ok; }
    if (sel >= 1 && sel <= 4 && e == eadk_event_right) e = eadk_event_ok; /* (une ligne : la flèche droite l'ouvre) */
    int dx = e == eadk_event_right ? 1 : e == eadk_event_left ? -1 : 0, dy = e == eadk_event_down ? 1 : e == eadk_event_up ? -1 : 0;
    if (dx || dy) { /* l'élément le plus proche dans la direction de la flèche, sans saut en biais */
      int x, y, w, h, best = -1, bd = 1 << 30;
      dash_rect(sel, &x, &y, &w, &h);
      int cx = x + w / 2, cy = y + h / 2;
      for (int k = 0; k < 6; k++) {
        if (k == sel) continue;
        dash_rect(k, &x, &y, &w, &h);
        int ex = x + w / 2 - cx, ey = y + h / 2 - cy, along = ex * dx + ey * dy, across = dx ? ey : ex;
        if (across < 0) across = -across;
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
  for (;;) dashboard();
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
#ifdef SCRATCH_ON
  memset(rn_arena + SCR_BASE, 0, SCR_END - SCR_BASE); /* (la RAM garde les restes d'un lancement ou d'un jeu précédent) */
#endif
  settings_load();
  fav_load();
  clock_load();
  apply_theme();
  sections_init();
  wrap_head_fits = head_fits;
  wrap_adv = prose_adv; /* texte courant à largeur variable ; le code aligné garde la police NumWorks */
  wrap_mono = is_code;
  home();
  return 0;
}
