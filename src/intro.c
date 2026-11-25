/* Intro de NumR : une chrysalide en ASCII 3D se fend, un papillon en sort et s'envole (environ 4 s ; une touche passe).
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
#define T_FLY 3200
#define T_END 4000

/* caractères 5 x 7 : 0 espace, puis de plus en plus « remplis », puis les traits de la fissure */
enum { G_SP, G_DOT, G_COLON, G_DASH, G_EQ, G_PLUS, G_STAR, G_X, G_O, G_PCT, G_HASH, G_AT, G_SL, G_BSL, G_BAR, G_N };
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

/* le bord d'une aile : rayon selon l'angle (0 = vers l'extérieur, + vers le haut) ; aile avant en haut, arrière en bas */
static float wing_r(float a) {
  if (a >= 0) return 0.25f + 0.95f * powf(sinf(clampf(a / 1.45f, 0, 1) * 3.14159f), 0.55f) * (1 - 0.18f * a); /* avant */
  return 0.20f + 0.62f * powf(sinf(clampf(-a / 1.35f, 0, 1) * 3.14159f), 0.7f);                                /* arrière */
}

/* le papillon : sc sa taille (0..1), flap l'angle des ailes relevées (0 à plat, 1.4 presque fermées), y0 sa hauteur */
static void butterfly(Grid *g, float sc, float flap, float y0, float t) {
  if (sc <= 0) return;
  float lx = -0.5f, ly = 0.6f, lz = 0.75f, ll = 1 / sqrtf(lx * lx + ly * ly + lz * lz);
  lx *= ll, ly *= ll, lz *= ll;
  float cf = cosf(flap), sf = sinf(flap), tilt = 0.12f * sinf(t * 0.003f);
  const int NA = 52, NU = 18;
  for (int side = -1; side <= 1; side += 2)
    for (int j = 0; j < NA; j++) {
      float a = -1.35f + 2.8f * (j + 0.5f) / NA, R = wing_r(a), ca = cosf(a), sa = sinf(a);
      for (int i = 0; i < NU; i++) {
        float u = (i + 0.5f) / NU, wx = 1.45f * u * R * ca, wy = 1.30f * u * R * sa;
        /* l'aile pivote autour du corps : elle monte vers nous */
        float X = side * (0.06f + wx * cf) * sc, Z = wx * sf * sc, Y = (wy + 0.05f) * sc + y0 + X * tilt;
        float nx = -side * sf, nz = cf, lum = 0.25f + 0.75f * clampf(nx * lx + nz * lz, 0, 1);
        float vein = fabsf(sinf(a * 7.0f)) < 0.12f && u > 0.25f; /* les nervures */
        int border = u > 0.90f, spot = a > 0.55f && a < 1.15f && u > 0.72f && u < 0.86f && ((j / 2) & 1);
        float r, gg, b;
        if (border) r = 0.05f, gg = 0.05f, b = 0.12f;
        else if (spot) r = 1, gg = 1, b = 1;
        else { /* bleu nuit près du corps, bleu vif, puis cyan au bord */
          float k = u * 1.1f;
          r = 0.04f + 0.30f * k * k, gg = 0.10f + 0.62f * k, b = 0.55f + 0.45f * k;
          if (vein) r *= 0.4f, gg *= 0.4f, b *= 0.5f;
        }
        int ch = border ? G_DOT + (int)(lum * 3) : spot ? G_O : G_DOT + (int)(lum * (RAMP_N - 1) + 0.5f);
        plot(g, X, Y, Z, ch, rgb565(r * (0.45f + 0.55f * lum), gg * (0.45f + 0.55f * lum), b * (0.45f + 0.55f * lum)));
      }
    }
  for (int i = 0; i < 16; i++) { /* le corps, orange */
    float u = i / 15.0f, y = (0.40f - 1.05f * u) * sc + y0;
    for (int k = -1; k <= 1; k++) plot(g, k * 0.035f * sc, y, 0.3f, i < 3 ? G_O : G_HASH, rgb565(0.95f, 0.55f - 0.2f * u, 0.12f));
  }
  for (int side = -1; side <= 1; side += 2) /* les antennes */
    for (int i = 0; i < 9; i++) {
      float u = (i + 1) / 9.0f;
      plot(g, side * (0.03f + 0.30f * powf(u, 1.3f)) * sc, (0.42f + 0.50f * u) * sc + y0, 0.4f, i == 8 ? G_O : side < 0 ? G_BSL : G_SL,
           rgb565(1, 0.80f, 0.35f));
    }
}

static void push(const Grid *g, uint16_t *rowbuf) {
  for (int r = 0; r < ROWS; r++) {
    for (int i = 0; i < 320 * CH; i++) rowbuf[i] = 0;
    for (int c = 0; c < COLS; c++) {
      int ch = g->ch[r][c];
      if (!ch) continue;
      uint16_t col = g->col[r][c];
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
  if (t >= T_OPEN) { /* le papillon sort replié, s'ouvre, bat des ailes, puis s'envole */
    float grow = ss(T_OPEN, T_OPEN + 700, t), unfold = ss(T_OPEN + 350, T_OPEN + 1000, t);
    float beat = 0.15f + 0.95f * fabsf(sinf((t - T_OPEN) * 0.0075f));
    float flap = 1.35f * (1 - unfold) + beat * unfold, fly = ss(T_FLY, T_END, t);
    butterfly(g, 0.35f + 0.65f * grow, flap, -0.12f + 0.08f * sinf(t * 0.004f) + fly * fly * 2.6f, t);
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
