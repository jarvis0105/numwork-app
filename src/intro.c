/* Intro de NumR : une chrysalide en ASCII 3D se fend, et c'est « NumR » qui en sort (environ 3 s ; une touche passe).
 * Idée et rendu inspirés de « Butterfly » d'Edward Jones (github.com/edwardjones7/ascii-art, licence MIT) :
 * la scène est faite de points 3D, projetés sur une grille de caractères (64 x 30 cases de 5 x 8 pixels), chaque
 * case gardant le point le plus proche ; la lumière choisit le caractère (de « . » à « @ ») et la couleur.
 * Tout est sur la pile (environ 15 Ko), rien en mémoire permanente. */
#include <eadk.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "intro.h"

#define COLS 64
#define ROWS 30
#define CW 5
#define CH 8
#define T_CRACK 900
#define T_OPEN 1300
#define T_LOGO 2100
#define T_END 2900

/* caractères 5 x 7 : 0 espace, puis de plus en plus « remplis », puis les traits de la fissure */
enum { G_SP, G_DOT, G_COLON, G_DASH, G_EQ, G_PLUS, G_STAR, G_X, G_O, G_PCT, G_HASH, G_AT, G_SL, G_BSL, G_BAR, G_BLOCK, G_N };
#define RAMP_N 11 /* G_DOT .. G_AT */
static const uint8_t GLY[G_N][7] = {
  {0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 4, 0},
  {0, 4, 0, 0, 0, 4, 0},
  {0, 0, 0, 14, 0, 0, 0},
  {0, 0, 31, 0, 31, 0, 0},
  {0, 4, 4, 31, 4, 4, 0},
  {0, 21, 14, 31, 14, 21, 0},
  {0, 0, 17, 10, 4, 10, 17},
  {0, 0, 14, 17, 17, 14, 0},
  {24, 25, 2, 4, 8, 19, 3},
  {10, 31, 10, 10, 31, 10, 0},
  {14, 17, 23, 21, 23, 16, 14},
  {1, 2, 2, 4, 8, 8, 16},
  {16, 8, 8, 4, 2, 2, 1},
  {4, 4, 4, 4, 4, 4, 4},
  {31, 31, 31, 31, 31, 31, 31},
};
/* « NumR » en 5 x 7, chaque point devient 2 x 2 cases */
static const uint8_t LOGO[4][7] = {
  {17, 25, 25, 21, 19, 19, 17}, /* N */
  {0, 0, 17, 17, 17, 19, 13},   /* u */
  {0, 0, 26, 21, 21, 21, 21},   /* m */
  {30, 17, 17, 30, 20, 18, 17}, /* R */
};

typedef struct {
  uint8_t ch[ROWS][COLS];
  uint16_t col[ROWS][COLS];
  int16_t z[ROWS][COLS];
} Grid;

static inline uint16_t rgb565(float r, float g, float b) {
  int R = (int)(r * 31 + 0.5f), G = (int)(g * 63 + 0.5f), B = (int)(b * 31 + 0.5f);
  R = R < 0 ? 0 : R > 31 ? 31 : R, G = G < 0 ? 0 : G > 63 ? 63 : G, B = B < 0 ? 0 : B > 31 ? 31 : B;
  return (uint16_t)(R << 11 | G << 5 | B);
}
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float ss(float a, float b, float x) { /* smoothstep */
  float k = clampf((x - a) / (b - a), 0, 1);
  return k * k * (3 - 2 * k);
}
static uint32_t rng_state;
static float frnd(void) {
  rng_state = rng_state * 1664525u + 1013904223u;
  return (float)(rng_state >> 8) / 16777216.0f;
}

/* un point 3D (x à droite, y en haut, z vers nous) dans la grille, s'il est devant ce qui y est déjà */
static void plot(Grid *g, float x, float y, float z, int ch, uint16_t col) {
  int c = (int)(COLS / 2 + x * 19.0f), r = (int)(ROWS / 2 - y * 11.9f);
  if ((unsigned)c >= COLS || (unsigned)r >= ROWS) return;
  int16_t zz = (int16_t)(z * 1000);
  if (g->ch[r][c] && g->z[r][c] >= zz) return;
  g->ch[r][c] = (uint8_t)ch, g->col[r][c] = col, g->z[r][c] = zz;
}

/* la chrysalide : t en ms ; open de 0 (fermée) à 1 (moitiés écartées) ; crack : la fissure, du haut (0) au bas (1) */
static void chrysalis(Grid *g, float t, float crack, float open) {
  const int NU = 34, NV = 44;
  float sway = 0.55f * sinf(t * 0.0022f), tilt = 0.12f * sinf(t * 0.0017f);
  float lx = -0.5f, ly = 0.6f, lz = 0.75f, ll = 1 / sqrtf(lx * lx + ly * ly + lz * lz);
  lx *= ll, ly *= ll, lz *= ll;
  float fade = 1 - ss(0.35f, 1, open);
  if (fade <= 0.02f) return;
  for (int i = 0; i < NU; i++) {
    float u = (i + 0.5f) / NU, y = (u - 0.5f) * 1.95f;
    float r = 0.66f * powf(sinf(3.14159f * u), 0.8f) * (1 + 0.08f * cosf(6 * 3.14159f * u));
    float ridge = 1 - 0.35f * powf(fabsf(cosf(6 * 3.14159f * u)), 8);
    float zig = 0.05f * sinf(u * 40); /* la ligne de fissure, en zigzag */
    int cracked = u < crack;
    for (int j = 0; j < NV; j++) {
      float v = 6.2831853f * j / NV, cv = cosf(v), sv = sinf(v);
      float x = r * sv, z = r * cv, nx = sv, nz = cv; /* v = 0 : face à nous */
      int side = x > zig ? 1 : -1;
      float ang = sway, dx = 0;
      if (open > 0) ang += side * open * 0.9f, dx = side * open * 0.95f;
      float ca = cosf(ang), sa = sinf(ang);
      float X = x * ca + z * sa + dx, Z = -x * sa + z * ca, NX = nx * ca + nz * sa, NZ = -nx * sa + nz * ca;
      float Y = y + X * tilt;
      float lum = 0.16f + 0.84f * clampf(NX * lx + 0.15f * ly + NZ * lz, 0, 1);
      lum *= ridge;
      int seam = cracked && fabsf(x - zig) < 0.07f && cv > 0;
      if (seam && open < 0.15f) { /* la fissure brille */
        float k = 1 - open / 0.15f;
        plot(g, X, Y, Z + 0.01f, (int)(u * 40) & 1 ? G_SL : G_BSL, rgb565(1, 0.95f * k + 0.5f * (1 - k), 0.55f * k + 0.2f));
        continue;
      }
      int ch = G_DOT + (int)(lum * (RAMP_N - 1) + 0.5f);
      /* vert sombre -> vert -> or, quelques points dorés sur les anneaux */
      float gr, gg, gb;
      if (lum < 0.5f) gr = 0.10f + 0.30f * lum, gg = 0.30f + 0.70f * lum, gb = 0.18f + 0.20f * lum;
      else gr = 0.25f + 0.65f * (lum - 0.5f) * 2, gg = 0.65f + 0.30f * (lum - 0.5f) * 2, gb = 0.28f + 0.10f * (lum - 0.5f) * 2;
      if (ridge < 0.8f && ((j + i) % 5 == 0)) gr = 0.95f, gg = 0.76f, gb = 0.30f, ch = G_STAR;
      plot(g, X, Y, Z, ch, rgb565(gr * fade, gg * fade, gb * fade));
    }
  }
}

/* le mot NumR, en gros pixels pleins : il pivote (90° -> 0) et grandit en sortant de la chrysalide ;
   une ombre décalée lui donne du relief, un reflet le traverse */
static void logo(Grid *g, float k, float shimmer) {
  if (k <= 0) return;
  float th = (1 - k) * 1.45f, c = cosf(th), sc = 0.55f + 0.45f * k;
  const int LW = 10, GAP = 3, W = 4 * LW + 3 * GAP; /* en cases */
  for (int pass = 0; pass < 2; pass++) /* l'ombre, puis les lettres */
    for (int L = 0; L < 4; L++)
      for (int py = 0; py < 7; py++)
        for (int px = 0; px < 5; px++) {
          if (!(LOGO[L][py] >> (4 - px) & 1)) continue;
          for (int sy = 0; sy < 2; sy++)
            for (int sx = 0; sx < 2; sx++) {
              float cx = L * (LW + GAP) + px * 2 + sx - W / 2.0f + 0.5f, cy = py * 2 + sy - 7 + 0.5f;
              int col = (int)(COLS / 2 + cx * c * sc) + pass * 0, row = (int)(ROWS / 2 + cy * sc);
              if (pass == 0) col += 1, row += 1;
              if ((unsigned)col >= COLS || (unsigned)row >= ROWS) continue;
              if (pass == 0) {
                g->ch[row][col] = G_HASH;
                g->col[row][col] = rgb565(0.07f, 0.13f, 0.28f);
                continue;
              }
              float lum = 0.62f + 0.38f * c - 0.30f * (cy + 7) / 14; /* plus clair en haut */
              float w = powf(clampf(0.5f + 0.5f * sinf(shimmer - cx * 0.25f + cy * 0.1f), 0, 1), 6) * 0.45f;
              g->ch[row][col] = G_BLOCK;
              g->col[row][col] = rgb565(0.30f * lum + w, 0.56f * lum + w, 0.95f * lum + 0.05f + w);
              g->z[row][col] = 30000;
            }
        }
}

static void push(const Grid *g, uint16_t *rowbuf) {
  for (int r = 0; r < ROWS; r++) {
    for (int i = 0; i < 320 * CH; i++) rowbuf[i] = 0;
    for (int c = 0; c < COLS; c++) {
      int ch = g->ch[r][c];
      if (!ch) continue;
      uint16_t col = g->col[r][c];
      if (ch == G_BLOCK) { /* plein : toute la case, pour des lettres sans rayures */
        for (int y = 0; y < CH; y++)
          for (int x = 0; x < CW; x++) rowbuf[y * 320 + c * CW + x] = col;
        continue;
      }
      for (int y = 0; y < 7; y++) {
        uint8_t b = GLY[ch][y];
        if (!b) continue;
        uint16_t *p = rowbuf + y * 320 + c * CW;
        for (int x = 0; x < 5; x++)
          if (b >> (4 - x) & 1) p[x] = col;
      }
    }
    eadk_display_push_rect((eadk_rect_t){0, (uint16_t)(r * CH), 320, CH}, rowbuf);
  }
}

/* éclats : partent de la fissure à l'ouverture */
#define NPART 22
typedef struct { float x, y, vx, vy; uint8_t ch; } Part;

int intro_frame(void *scratch, float t) {
  Grid *g = (Grid *)scratch;
  uint16_t *rowbuf = (uint16_t *)((uint8_t *)scratch + sizeof(Grid));
  Part *pt = (Part *)(rowbuf + 320 * CH);
  memset(g, 0, sizeof *g);
  float crack = ss(T_CRACK, T_OPEN, t), open = ss(T_OPEN, T_OPEN + 600, t);
  chrysalis(g, t, crack, open);
  if (t >= T_OPEN) { /* les éclats */
    float dt = (t - T_OPEN) / 1000;
    for (int i = 0; i < NPART; i++) {
      float x = pt[i].x + pt[i].vx * dt, y = pt[i].y + pt[i].vy * dt - 2.2f * dt * dt;
      float f = 1 - clampf(dt / 1.1f, 0, 1);
      if (f > 0) plot(g, x, y, 5, pt[i].ch, rgb565(0.95f * f, 0.80f * f, 0.35f * f));
    }
  }
  logo(g, ss(T_OPEN + 150, T_LOGO, t), t * 0.006f);
  if (t > T_LOGO) /* quelques étincelles autour */
    for (int i = 0; i < 10; i++) {
      uint32_t h = (uint32_t)(i * 2654435761u + (uint32_t)(t / 90) * 40503u);
      int c = (int)(h % COLS), r = (int)((h >> 8) % ROWS);
      if (r > 6 && r < 23 && c > 6 && c < 57) continue;
      g->ch[r][c] = (h >> 16) & 1 ? G_STAR : G_PLUS;
      g->col[r][c] = (h >> 17) & 1 ? 0xFFFF : rgb565(1, 0.85f, 0.4f);
    }
  push(g, rowbuf);
  return t < T_END;
}

size_t intro_scratch_size(void) { return sizeof(Grid) + 320 * CH * sizeof(uint16_t) + NPART * sizeof(Part); }

void intro_init(void *scratch) {
  Part *pt = (Part *)((uint8_t *)scratch + sizeof(Grid) + 320 * CH * sizeof(uint16_t));
  static const uint8_t ch[4] = {G_STAR, G_PLUS, G_DOT, G_X};
  rng_state = 7;
  for (int i = 0; i < NPART; i++) {
    float u = frnd();
    pt[i].x = 0.05f * (frnd() - 0.5f), pt[i].y = (u - 0.5f) * 1.8f;
    pt[i].vx = (frnd() < 0.5f ? -1 : 1) * (0.6f + 1.4f * frnd()), pt[i].vy = 0.4f + 1.2f * frnd();
    pt[i].ch = ch[i & 3];
  }
}

void intro_play(void) {
  uint8_t scratch[sizeof(Grid) + 320 * CH * sizeof(uint16_t) + NPART * sizeof(Part)] __attribute__((aligned(4)));
  intro_init(scratch);
  uint64_t held = eadk_keyboard_scan(); /* la touche qui a ouvert l'appli ne compte pas */
  uint64_t t0 = eadk_timing_millis();
  for (;;) {
    uint64_t k = eadk_keyboard_scan();
    held &= k;
    if (k & ~held) break; /* une nouvelle touche : on passe */
    float t = (float)(eadk_timing_millis() - t0);
    if (!intro_frame(scratch, t)) break;
    eadk_timing_msleep(5);
  }
  for (int i = 0; i < 200 && (eadk_keyboard_scan() & ~held); i++) eadk_timing_msleep(10); /* touche lâchée */
}
