/* Aperçu Linux de RyanNote, sans fenêtre : rejoue des touches et enregistre des captures PNG.
   Usage : REVIA_KEYS="right,ok,shot,back" ./output/RyanNote-apercu   -> output/captures/ecranNN.png
   Mêmes noms de touches que sim_win32.c. Police : grille 7x14 / 10x18 comme la NumWorks (tools/simfont.py).
   Compte aussi les pixels envoyés à l'écran : REVIA_STATS=1 affiche le coût de chaque touche. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <eadk.h>
#include "simfont.h"

#define W 320
#define H 240
static unsigned char fb[H][W][3];
static char *script, *script_pos;
static int shot_n, stats;
static unsigned long px_count, call_count;

static void rgb_of(eadk_color_t c, unsigned char *p) {
  p[0] = (unsigned char)(((c >> 11) & 31) * 255 / 31);
  p[1] = (unsigned char)(((c >> 5) & 63) * 255 / 63);
  p[2] = (unsigned char)((c & 31) * 255 / 31);
}
static void init(void) {
  if (script) return;
  const char *s = getenv("REVIA_KEYS");
  script = strdup(s ? s : "shot");
  script_pos = script;
  stats = getenv("REVIA_STATS") != NULL;
}

void eadk_display_push_rect_uniform(eadk_rect_t r, eadk_color_t c) {
  init();
  unsigned char p[3];
  rgb_of(c, p);
  call_count++;
  for (int y = r.y; y < r.y + r.height; y++)
    for (int x = r.x; x < r.x + r.width; x++)
      if (x >= 0 && x < W && y >= 0 && y < H) { memcpy(fb[y][x], p, 3); px_count++; }
}
void eadk_display_pull_rect(eadk_rect_t r, eadk_color_t *px) { /* (relire l'écran : le texte posé sur du verre) */
  for (int y = 0; y < r.height; y++)
    for (int x = 0; x < r.width; x++) {
      int X = r.x + x, Y = r.y + y;
      unsigned char *q = X >= 0 && X < W && Y >= 0 && Y < H ? fb[Y][X] : NULL;
      px[y * r.width + x] = q ? (eadk_color_t)((q[0] >> 3) << 11 | (q[1] >> 2) << 5 | (q[2] >> 3)) : 0;
    }
}
void eadk_display_push_rect(eadk_rect_t r, const eadk_color_t *px) {
  init();
  call_count++;
  for (int y = 0; y < r.height; y++)
    for (int x = 0; x < r.width; x++)
      if (r.x + x >= 0 && r.x + x < W && r.y + y >= 0 && r.y + y < H) { rgb_of(px[y * r.width + x], fb[r.y + y][r.x + x]); px_count++; }
}

static unsigned decode(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  unsigned c = *p;
  int n = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
  if (n > 1) { c &= 0xFF >> (n + 1); for (int i = 1; i < n; i++) c = c << 6 | (p[i] & 0x3F); }
  *s += n;
  return c;
}
static int glyph_index(unsigned cp) {
  for (unsigned i = 0; i < sizeof sf_cp / sizeof sf_cp[0]; i++) if (sf_cp[i] == cp) return (int)i;
  return -1;
}
void eadk_display_draw_string(const char *s, eadk_point_t p, bool large, eadk_color_t fg, eadk_color_t bg) {
  init();
  int cw = large ? 10 : 7, ch = large ? 18 : 14, x = p.x;
  unsigned char f[3], b[3];
  rgb_of(fg, f);
  rgb_of(bg, b);
  call_count++;
  while (*s) {
    unsigned cp = decode(&s);
    while ((unsigned char)*s == 0xCC || (unsigned char)*s == 0xCD) { /* accent combinant : lettre précomposée si connue */
      unsigned m = decode(&s);
      for (unsigned i = 0; i < sizeof sf_comp / sizeof sf_comp[0]; i++)
        if (sf_comp[i][0] == cp && sf_comp[i][1] == m) { cp = sf_comp[i][2]; break; }
    }
    int g = glyph_index(cp);
    if (g < 0) g = glyph_index('?');
    const unsigned char *a = large ? sf_large[g] : sf_small[g];
    for (int yy = 0; yy < ch; yy++)
      for (int xx = 0; xx < cw; xx++) {
        int X = x + xx, Y = p.y + yy;
        if (X < 0 || X >= W || Y < 0 || Y >= H) continue;
        int k = a[yy * cw + xx];
        for (int c = 0; c < 3; c++) fb[Y][X][c] = (unsigned char)((f[c] * k + b[c] * (255 - k)) / 255);
        px_count++;
      }
    x += cw;
  }
}

static void save_png(void) {
  char name[64], cmd[160];
  shot_n++;
  if (system("mkdir -p output/captures")) {}
  snprintf(name, sizeof name, "output/captures/ecran%02d.ppm", shot_n);
  FILE *f = fopen(name, "wb");
  if (!f) return;
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  fwrite(fb, sizeof fb, 1, f);
  fclose(f);
  snprintf(cmd, sizeof cmd, "python3 -c \"from PIL import Image;Image.open('%s').save('%.*s.png')\" && rm %s", name, (int)strlen(name) - 4, name, name);
  if (system(cmd)) {}
  printf("Capture : output/captures/ecran%02d.png\n", shot_n);
}

static int char_to_event(char c) {
  static const eadk_event_t d[10] = {eadk_event_zero, eadk_event_one, eadk_event_two, eadk_event_three, eadk_event_four,
                                     eadk_event_five, eadk_event_six, eadk_event_seven, eadk_event_eight, eadk_event_nine};
  if (c >= '0' && c <= '9') return d[c - '0'];
  if (c == '.') return eadk_event_dot;
  if (c == '-') return eadk_event_minus;
  if (c == '/') return eadk_event_division;
  if (c == '^') return eadk_event_power;
  if (c == '(') return eadk_event_left_parenthesis;
  if (c == ')') return eadk_event_right_parenthesis;
  if (c == '*') return eadk_event_multiplication;
  if (c == '+') return eadk_event_plus;
  if (c == '>') return eadk_event_greater;
  if (c == '<') return eadk_event_lower;
  static const eadk_event_t lo[26] = {eadk_event_lower_a, eadk_event_lower_b, eadk_event_lower_c, eadk_event_lower_d, eadk_event_lower_e,
    eadk_event_lower_f, eadk_event_lower_g, eadk_event_lower_h, eadk_event_lower_i, eadk_event_lower_j, eadk_event_lower_k, eadk_event_lower_l,
    eadk_event_lower_m, eadk_event_lower_n, eadk_event_lower_o, eadk_event_lower_p, eadk_event_lower_q, eadk_event_lower_r, eadk_event_lower_s,
    eadk_event_lower_t, eadk_event_lower_u, eadk_event_lower_v, eadk_event_lower_w, eadk_event_lower_x, eadk_event_lower_y, eadk_event_lower_z};
  if (c >= 'a' && c <= 'z') return lo[c - 'a'];
  if (c >= 'A' && c <= 'F') return eadk_event_upper_a + (int)(c - 'A');
  return -1;
}

static int script_event(void) {
  static const struct { const char *name; int ev; } names[] = {
    {"up", eadk_event_up}, {"down", eadk_event_down}, {"left", eadk_event_left}, {"right", eadk_event_right},
    {"ok", eadk_event_ok}, {"exe", eadk_event_exe}, {"back", eadk_event_back}, {"del", eadk_event_backspace},
    {"clear", eadk_event_clear}, {"pgdn", eadk_event_shift_down}, {"toolbox", eadk_event_toolbox}, {"xnt", eadk_event_xnt},
    {"exp", eadk_event_exp}, {"ln", eadk_event_ln}, {"sin", eadk_event_sine}, {"sqrt", eadk_event_sqrt}, {"square", eadk_event_square}, {"space", eadk_event_space}, {"pi", eadk_event_pi},
    {"plus", eadk_event_plus}, {"alpha", eadk_event_alpha}, {"shift", eadk_event_shift}, {"var", eadk_event_var}, {"ans", eadk_event_ans}, {"comma", eadk_event_comma}};
  for (;;) {
    if (stats && call_count) { printf("  %lu appels, %lu pixels\n", call_count, px_count); }
    call_count = px_count = 0;
    if (!*script_pos) exit(0);
    char tok[32];
    int n = 0;
    while (*script_pos && *script_pos != ',' && n < 31) tok[n++] = *script_pos++;
    tok[n] = 0;
    if (*script_pos == ',') script_pos++;
    if (stats) printf("touche %s\n", tok);
    if (!strcmp(tok, "shot")) { save_png(); continue; }
    for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++) if (!strcmp(tok, names[i].name)) return names[i].ev;
    if (n == 1 && char_to_event(tok[0]) >= 0) return char_to_event(tok[0]);
    fprintf(stderr, "touche inconnue : %s\n", tok);
  }
}

/* Avec un délai court (moins d'une seconde), on rend d'abord "aucune touche" (216), comme la calculatrice
   quand l'élève s'arrête : l'appli dessine alors ce qu'elle avait mis en attente. */
eadk_event_t eadk_event_get(int32_t *timeout) {
  static int gave_none;
  init();
  if (timeout && *timeout < 1000 && !gave_none) { gave_none = 1; *timeout = 0; return (eadk_event_t)216; }
  gave_none = 0;
  return (eadk_event_t)script_event();
}
static uint64_t fake_ms;
void eadk_timing_msleep(uint32_t ms) { fake_ms += ms; }
uint64_t eadk_timing_millis(void) { return fake_ms; }
uint32_t eadk_random(void) { static int s; if (!s) s = 1, srand((unsigned)time(NULL)); return (uint32_t)rand() << 16 ^ (uint32_t)rand(); }
bool eadk_usb_is_plugged(void) { return true; }
eadk_keyboard_state_t eadk_keyboard_scan(void) { return 0; }
bool eadk_display_wait_for_vblank(void) { fake_ms += 33; return true; } /* (une image) */
