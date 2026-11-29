/* Intro de Nova : « Butterfly » d'Edward Jones (github.com/edwardjones7/ascii-art, licence MIT, voir en bas),
 * porté de Python (numpy, pygame) en C pour la NumWorks. Même scénario, mêmes temps (10 s ; une touche passe) :
 * un curseur, « metamorphose() » tapé puis brouillé, la chrysalide qui apparaît en scintillant, tourne, frissonne et
 * se fend ; ses éclats partent au vent ; le papillon sort froissé, déplie ses ailes, bat des ailes, vient vers nous
 * et se défait en lettres (« become »).
 * Rendu : des points 3D (bien moins que l'original : l'écran n'a que 64 x 30 cases de 5 x 8 pixels), projetés en
 * perspective ; chaque case garde le point le plus proche ; sa lumière choisit le caractère, les bords des formes
 * deviennent - / | \ ; le halo (le flou ajouté de l'original) est imité par le fond des cases voisines.
 * La mémoire (environ 45 Ko) est prêtée par l'appelant : la zone des jeux, libre au lancement. */
#include <eadk.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "intro.h"

#define COLS 64
#define ROWS 30
#define CW 5
#define CH 8
#define NCELL (COLS * ROWS)
#define SCALE 70.0f
#define CAM 5.0f
#define CRACK 2.9f
#define HATCH 3.3f
#define OPEN_END 5.6f
#define FLY 7.7f
#define DURATION 10.0f
#define PI 3.14159265f

static const char RAMP[] = ".:;=+*xo%#&@";
static const char GLITCH[] = "01<>{}[]#$%&*+=?!ABXZ";
/* les mots que deviennent les points qui s'envolent, par scène (avec les seules lettres dessinées : a b c e h m o p r s t u) */
static const char *const WORDS[INTRO_NSCENES] = {"become", "amour", "terre", "balance"};
static int scene; /* 0 papillon, 1 cœur, 2 planète, 3 carpe koï ; toutes tournent en boucle jusqu'à une touche */
void intro_set_scene(int s) { scene = s >= 0 && s < INTRO_NSCENES ? s : 0; }
static const char TYPED[] = "Nova"; /* (l'original tape « metamorphose() ») */
#define NTYPED 4

/* ---------- les caractères (5 x 7) ---------- */
static const char FCH[] = ".:;=+*x%#&@-/|\\_()<>{}[]$?!01ABXZabcehmoprstNRuvln";
static const uint8_t FBM[][7] = {
  {0, 0, 0, 0, 0, 12, 12}, {0, 12, 12, 0, 12, 12, 0}, {0, 12, 12, 0, 12, 4, 8}, {0, 0, 31, 0, 31, 0, 0},
  {0, 4, 4, 31, 4, 4, 0}, {0, 21, 14, 31, 14, 21, 0}, {0, 0, 17, 10, 4, 10, 17}, {24, 25, 2, 4, 8, 19, 3},
  {10, 10, 31, 10, 31, 10, 10}, {12, 18, 20, 8, 21, 18, 13}, {14, 17, 23, 21, 23, 16, 15}, {0, 0, 0, 31, 0, 0, 0},
  {1, 2, 2, 4, 8, 8, 16}, {4, 4, 4, 4, 4, 4, 4}, {16, 8, 8, 4, 2, 2, 1}, {0, 0, 0, 0, 0, 0, 31},
  {2, 4, 8, 8, 8, 4, 2}, {8, 4, 2, 2, 2, 4, 8}, {2, 4, 8, 16, 8, 4, 2}, {8, 4, 2, 1, 2, 4, 8},
  {6, 4, 4, 8, 4, 4, 6}, {12, 4, 4, 2, 4, 4, 12}, {14, 8, 8, 8, 8, 8, 14}, {14, 2, 2, 2, 2, 2, 14},
  {4, 15, 20, 14, 5, 30, 4}, {14, 17, 1, 2, 4, 0, 4}, {4, 4, 4, 4, 4, 0, 4}, {14, 17, 19, 21, 25, 17, 14},
  {4, 12, 4, 4, 4, 4, 14}, {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {17, 17, 10, 4, 10, 17, 17},
  {31, 1, 2, 4, 8, 16, 31}, {0, 0, 14, 1, 15, 17, 15}, {16, 16, 22, 25, 17, 17, 30}, {0, 0, 14, 16, 16, 17, 14},
  {0, 0, 14, 17, 31, 16, 14}, {16, 16, 22, 25, 17, 17, 17}, {0, 0, 26, 21, 21, 17, 17}, {0, 0, 14, 17, 17, 17, 14},
  {0, 0, 30, 17, 30, 16, 16}, {0, 0, 22, 25, 16, 16, 16}, {0, 0, 14, 16, 14, 1, 30}, {8, 8, 28, 8, 8, 9, 6},
  {17, 25, 25, 21, 19, 19, 17}, {30, 17, 17, 30, 20, 18, 17}, {0, 0, 17, 17, 17, 19, 13},
  {0, 0, 17, 17, 17, 10, 4}, /* v (pour « Nova ») */
  {12, 4, 4, 4, 4, 4, 14}, {0, 0, 22, 25, 17, 17, 17}, /* l, n (pour « balance ») */
};
static const uint8_t *glyph(char c) {
  const char *p = c ? strchr(FCH, c) : 0;
  return p ? FBM[p - FCH] : 0;
}
const uint8_t *intro_glyph(char c) { return glyph(c); } /* (les fonds de l'accueil utilisent les mêmes caractères) */

/* ---------- la mémoire prêtée ---------- */
typedef struct {
  float L[NCELL], z[NCELL];                          /* la lumière et la profondeur du point gagnant */
  uint8_t r[NCELL], g[NCELL], b[NCELL], fly[NCELL];  /* sa couleur ; il part en lettres */
  uint16_t pid[NCELL], first_on[NCELL];              /* un nombre à lui ; depuis quand la case est allumée (ms) */
  uint8_t chars[NCELL];                              /* ce qu'on dessine */
  uint16_t cols[NCELL], halo[NCELL];
  uint16_t row[320 * CH];                            /* une rangée de cases, en pixels */
  float LN[3], HALF[3];
  float pu06[32], pu15[32]; /* (tables : cu^0.6 et cu^1.5 des ailes) */
} Mem;

size_t intro_scratch_size(void) { return sizeof(Mem); }

/* ---------- petits outils ---------- */
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float ss(float a, float b, float x) {
  float k = clampf((x - a) / (b - a), 0, 1);
  return k * k * (3 - 2 * k);
}
static inline uint32_t hash(uint32_t x) {
  x ^= x >> 16, x *= 0x7feb352du, x ^= x >> 15, x *= 0x846ca68bu, x ^= x >> 16;
  return x;
}
static inline float h01(uint32_t x) { return (hash(x) >> 8) / 16777216.0f; }
static inline float hgauss(uint32_t x) { return (h01(x) + h01(x + 7919) + h01(x + 104729) - 1.5f) * 2.0f; }
static inline uint16_t rgb565(float r, float g, float b) {
  int R = (int)(clampf(r, 0, 1) * 31 + 0.5f), G = (int)(clampf(g, 0, 1) * 63 + 0.5f), B = (int)(clampf(b, 0, 1) * 31 + 0.5f);
  return (uint16_t)(R << 11 | G << 5 | B);
}

/* courbe lisse par morceaux (Hermite, pentes par différences finies), comme smooth_curve de l'original */
static float smooth(const float (*k)[2], int n, float x) {
  int i = 0;
  while (i < n - 2 && x >= k[i + 1][0]) i++;
  float h = k[i + 1][0] - k[i][0], s = (x - k[i][0]) / h;
  float m0 = i == 0 ? (k[1][1] - k[0][1]) / (k[1][0] - k[0][0])
                    : 0.5f * ((k[i][1] - k[i - 1][1]) / (k[i][0] - k[i - 1][0]) + (k[i + 1][1] - k[i][1]) / h);
  float m1 = i + 1 == n - 1 ? (k[n - 1][1] - k[n - 2][1]) / (k[n - 1][0] - k[n - 2][0])
                            : 0.5f * ((k[i + 1][1] - k[i][1]) / h + (k[i + 2][1] - k[i + 1][1]) / (k[i + 2][0] - k[i + 1][0]));
  return (2 * s * s * s - 3 * s * s + 1) * k[i][1] + (s * s * s - 2 * s * s + s) * h * m0 + (3 * s * s - 2 * s * s * s) * k[i + 1][1] +
         (s * s * s - s * s) * h * m1;
}

typedef struct { float m[9]; } Rot;
static Rot rot(float yaw, float pitch, float roll) { /* Rz . Rx . Ry */
  float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
  float a[9] = {cy, 0, sy, 0, 1, 0, -sy, 0, cy}, b[9] = {1, 0, 0, 0, cp, -sp, 0, sp, cp}, c[9] = {cr, -sr, 0, sr, cr, 0, 0, 0, 1};
  float t[9];
  Rot R;
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) t[i * 3 + j] = b[i * 3] * a[j] + b[i * 3 + 1] * a[3 + j] + b[i * 3 + 2] * a[6 + j];
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) R.m[i * 3 + j] = c[i * 3] * t[j] + c[i * 3 + 1] * t[3 + j] + c[i * 3 + 2] * t[6 + j];
  return R;
}
static inline void apply(const Rot *R, float *v) {
  float x = v[0], y = v[1], z = v[2];
  v[0] = R->m[0] * x + R->m[1] * y + R->m[2] * z;
  v[1] = R->m[3] * x + R->m[4] * y + R->m[5] * z;
  v[2] = R->m[6] * x + R->m[7] * y + R->m[8] * z;
}

/* ---------- un point : projeté ; s'il est le plus proche de sa case, éclairé (comme rasterize) et gardé ---------- */
static void point(Mem *M, const float *p, const float *nrm, const float *col, float ao, float fade, int flying, uint32_t pid,
                  float glow) {
  if (fade <= 0) return;
  if (flying != 2) flying = 0; /* (plus d'explosion en lettres : tout reste en place ; 2 = un simple point, sans bord) */
  float depth = p[2];
  if (depth >= CAM - 0.12f) return;
  float k = CAM / fmaxf(CAM - depth, 0.1f);
  int c = (int)floorf((160 + p[0] * k * SCALE) / CW), r = (int)floorf((120 - p[1] * k * SCALE) / CH);
  if ((unsigned)c >= COLS || (unsigned)r >= ROWS) return;
  int i = r * COLS + c;
  if (M->z[i] >= depth) return;
  float n[3] = {nrm[0], nrm[1], nrm[2]}, nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) + 1e-9f;
  n[0] /= nl, n[1] /= nl, n[2] /= nl;
  if (n[2] < 0) n[0] = -n[0], n[1] = -n[1], n[2] = -n[2];
  float nd = n[2], diff = fmaxf(n[0] * M->LN[0] + n[1] * M->LN[1] + n[2] * M->LN[2], 0);
  float sp = fmaxf(n[0] * M->HALF[0] + n[1] * M->HALF[1] + n[2] * M->HALF[2], 0);
  float s2_ = sp * sp, s4 = s2_ * s2_, s16 = s4 * s4 * s4 * s4, spec = s16 * s4 * s2_; /* sp^22, sans powf */
  float lum = (0.25f + 0.95f * diff + 0.3f * (1 - nd) * (1 - nd)) * (0.25f + 0.75f * ao) + 0.6f * glow;
  float dof = 0.55f + 0.45f * clampf((depth + 0.8f) / 1.6f, 0, 1);
  float s2 = (1 - nd) * (1 - nd), sheen = 0.45f * spec * clampf(ao, 0, 1), df = dof * fade;
  float rr = ((col[0] + 0.22f * s2 * col[2]) * lum * 1.2f + sheen) * df;
  float gg = ((col[1] - 0.02f * s2 * col[2]) * lum * 1.2f + sheen) * df;
  float bb = ((col[2] + 0.10f * s2 * col[2]) * lum * 1.2f + sheen) * df;
  float mx = fmaxf(col[0], fmaxf(col[1], col[2]));
  M->L[i] = clampf((lum * (0.35f + 0.65f * mx) + 0.45f * spec * ao) * df, 0, 1);
  M->z[i] = depth;
  M->r[i] = (uint8_t)(clampf(rr, 0, 1) * 255), M->g[i] = (uint8_t)(clampf(gg, 0, 1) * 255), M->b[i] = (uint8_t)(clampf(bb, 0, 1) * 255);
  M->fly[i] = (uint8_t)flying, M->pid[i] = (uint16_t)(pid % 10000);
}

/* ---------- la chrysalide ---------- */
static const float SHR[][2] = {{-0.62f, 0.01f}, {-0.5f, 0.11f}, {-0.25f, 0.22f}, {0.05f, 0.30f},
                               {0.25f, 0.28f},  {0.42f, 0.17f}, {0.54f, 0.06f},  {0.62f, 0.015f}};
#define SU 40
#define SV 48
static void shell(Mem *M, float t) {
  if (!(t > 1.0f && t < HATCH + 3.0f)) return;
  float s = ss(1.05f, 2.5f, t);
  float shiver = 0.05f * sinf(t * 46) * ss(2.5f, HATCH, t) * (1 - ss(HATCH, HATCH + 0.4f, t));
  Rot R = rot(-0.9f + 0.95f * ss(1.0f, HATCH + 0.2f, t), 0.08f, shiver);
  float g = ss(CRACK - 0.3f, HATCH + 0.1f, t), wid = 0.02f + 0.13f * g;
  static const float WIND[3] = {0.9f, 0.5f, 0.35f};
  float sa_[SV], ca_[SV], rc_[SV], gold_[SV];
  for (int j = 0; j < SV; j++) {
    float a = -PI + 2 * PI * j / (SV - 1);
    sa_[j] = sinf(a), ca_[j] = cosf(a), rc_[j] = 1 + 0.07f * cosf(a * 6), gold_[j] = cosf(a * 12) > 0.1f;
  }
  for (int i = 0; i < SU; i++) {
    float y = -0.62f + 1.24f * i / (SU - 1), k01 = (float)i / (SU - 1);
    float r0 = smooth(SHR, 8, y), dr = (smooth(SHR, 8, fminf(y + 0.01f, 0.62f)) - smooth(SHR, 8, fmaxf(y - 0.01f, -0.62f))) / 0.02f;
    float zig = 0.16f * (sinf(y * 31) >= 0 ? 1 : -1) * fabsf(sinf(y * 15.5f));
    float base[3] = {0.06f * (1 - k01) + 0.30f * k01, 0.20f * (1 - k01) + 0.78f * k01, 0.75f * (1 - k01) + 1.0f * k01};
    float yr = y < 0.08f ? 0.05f * sinf(y * 34) : 0;
    for (int j = 0; j < SV; j++) {
      float a = -PI + 2 * PI * j / (SV - 1), sa = sa_[j], ca = ca_[j];
      float ridge = rc_[j] * (1 + yr);
      float r = r0 * ridge, P[3] = {r * sa, y, r * ca};
      uint32_t id = (uint32_t)(i * SV + j), pid = hash(id * 3 + 1) % 10000;
      float seam = fabsf(a + zig) / PI, delay = HATCH + 0.85f * seam + 0.25f * (0.62f - y) / 1.24f;
      float tau = fmaxf(0, t - delay), brk = fmaxf(0, tau - 0.12f);
      int keep = brk == 0 || pid % 4 == 0;
      float fade = clampf(1 - tau, 0, 1) * keep;
      if (fade <= 0) continue;
      float out = tau * 1.5f, jit = brk > 0 ? powf(brk, 1.4f) * 0.45f : 0;
      float pos[3] = {P[0] * s + P[0] * out, P[1] * s + P[1] * 0.25f * out, P[2] * s + P[2] * out};
      apply(&R, pos);
      pos[0] += WIND[0] * tau * tau + hgauss(id * 7 + 1) * 0.8f * jit;
      pos[1] += WIND[1] * tau * tau + hgauss(id * 7 + 2) * 0.8f * jit;
      pos[2] += WIND[2] * tau * tau + hgauss(id * 7 + 3) * 0.6f * jit;
      float n[3] = {sa, -dr * 0.6f, ca};
      apply(&R, n);
      float q = seam / wid, glow = g > 0 && q < 3 ? expf(-q * q) * g : 0;
      float col[3] = {base[0], base[1], base[2]};
      if (fabsf(y - 0.27f) < 0.02f && gold_[j]) col[0] = 1.0f, col[1] = 0.75f, col[2] = 0.2f; /* l'anneau doré */
      col[0] = col[0] * (1 - glow) + 0.85f * glow, col[1] = col[1] * (1 - glow) + 0.97f * glow, col[2] = col[2] * (1 - glow) + glow;
      point(M, pos, n, col, 0.9f + glow, fade, brk > 0, pid, glow);
    }
  }
}

/* ---------- le papillon ---------- */
static const float FORE[][2] = {{-14, 0.82f}, {-4, 0.90f}, {10, 0.95f}, {24, 1.12f}, {36, 1.33f},
                                {43, 1.36f},  {50, 1.16f}, {58, 0.72f}, {66, 0.10f}};
static const float HIND[][2] = {{-88, 0.12f}, {-78, 0.62f}, {-66, 0.88f}, {-54, 0.97f}, {-42, 0.96f},
                                {-28, 0.90f}, {-12, 0.78f}, {4, 0.55f},   {14, 0.30f}};
static const float STOPS[4][3] = {{0.05f, 0.05f, 0.55f}, {0.04f, 0.22f, 1.00f}, {0.08f, 0.52f, 1.00f}, {0.45f, 0.88f, 1.00f}};
#define WU 22
#define WV 38

#define LOOP_T 6.4f /* après l'éclosion : le papillon bat des ailes et vole sur place, jusqu'à une touche */
static float flap_angle(float t) {
  if (t > LOOP_T) { /* battements de vol, qui arrivent en douceur */
    float k = ss(LOOP_T, LOOP_T + 0.8f, t), rest = 18 + 7 * sinf(2 * PI * (t - OPEN_END) / 1.8f);
    return (rest * (1 - k) + k * (26 - 40 * cosf(2 * PI * (t - LOOP_T) / 0.7f))) * PI / 180;
  }
  float a = 87 - 69 * ss(HATCH + 0.45f, OPEN_END, t);
  a += 7 * sinf(2 * PI * (t - OPEN_END) / 1.8f) * ss(5.5f, 6.2f, t) * (1 - ss(FLY - 0.5f, FLY - 0.2f, t));
  float beat = ss(FLY - 0.45f, FLY, t);
  a += beat * (14 - 48 * cosf(2 * PI * (t - FLY + 0.45f) / 0.62f));
  return a * PI / 180;
}

typedef struct {
  Rot R;
  float scale, dx, dy, dz, jit_t, fade_all, fade_cut, fly_cut;
} Pose;

static void bfly_point(Mem *M, const Pose *ps, float *p, float *n, const float *col, float ao, uint32_t id) {
  uint32_t pid = hash(id * 5 + 11) % 10000;
  float fade = ps->fade_all * ((float)(pid % 100) < ps->fade_cut ? 1 : 0);
  if (fade <= 0) return;
  p[0] *= ps->scale, p[1] *= ps->scale, p[2] *= ps->scale;
  apply(&ps->R, p);
  apply(&ps->R, n);
  p[0] += ps->dx, p[1] += ps->dy, p[2] += ps->dz;
  if (ps->jit_t > 0) {
    float j = powf(ps->jit_t, 1.2f) * 1.5f;
    p[0] += hgauss(id * 9 + 1) * 0.22f * j, p[1] += hgauss(id * 9 + 2) * 0.22f * j, p[2] += hgauss(id * 9 + 3) * 0.35f * j;
  }
  point(M, p, n, col, ao, fade, (pid % 1000) / 1000.0f < ps->fly_cut, pid, 0);
}

static void butterfly(Mem *M, float t) {
  if (!(t > HATCH)) return;
  float grow = ss(HATCH + 0.1f, OPEN_END - 0.2f, t), size = 0.15f + 0.85f * grow, crumple = powf(1 - grow, 1.4f);
  Pose ps;
  float b = ss(OPEN_END, 6.3f, t) * (1 - ss(FLY - 0.4f, FLY, t));
  ps.scale = 1 + 0.015f * sinf(2 * PI * (t - 6) / 2.4f) * b;
  float out = ss(HATCH, OPEN_END, t), fly = clampf((t - FLY) / 1.25f, 0, 1.6f);
  float yaw = 0.75f - 1.25f * ss(HATCH, 7.4f, t) + 0.45f * ss(7.3f, 8.6f, t);
  float pitch = -0.08f - 0.42f * out + 0.62f * ss(FLY - 0.2f, FLY + 1.0f, t);
  ps.R = rot(yaw, pitch, 0.10f * sinf(t * 1.3f) * out - 0.18f * ss(FLY, FLY + 0.8f, t));
  float hover = 0.035f * sinf(t * 2.4f) * out;
  ps.dx = 0.05f * sinf(fly * 4), ps.dy = hover - 0.12f * sinf(fminf(fly, 1) * PI), ps.dz = 4.55f * powf(fly, 2.2f);
  ps.jit_t = fmaxf(0, t - (FLY + 0.95f));
  ps.fade_all = ss(HATCH, HATCH + 0.5f, t) * (1 - ss(8.95f, 9.4f, t));
  ps.fade_cut = 100 - 72 * ss(8.6f, 9.1f, t);
  ps.fly_cut = ss(FLY + 0.65f, FLY + 1.05f, t);
  if (t > LOOP_T) { /* le vol sur place : un huit lent, un peu de roulis, toujours entier (ni départ ni dispersion) */
    float k = ss(LOOP_T, LOOP_T + 1.2f, t), tt = t - LOOP_T;
    float yaw0 = 0.75f - 1.25f * ss(HATCH, 7.4f, fminf(t, 7.4f));
    ps.R = rot(yaw0 + k * 0.30f * sinf(tt * 0.55f), -0.08f - 0.42f + k * (0.28f + 0.08f * sinf(tt * 1.1f)), 0.10f * sinf(t * 1.3f) + k * 0.12f * sinf(tt * 0.9f));
    ps.scale = 1;
    ps.dx = k * 0.45f * sinf(tt * 0.6f);
    ps.dy = 0.035f * sinf(t * 2.4f) + k * (0.16f * sinf(tt * 1.2f) + 0.05f * sinf(2 * PI * tt / 0.7f));
    ps.dz = 0;
    ps.jit_t = 0, ps.fade_all = 1, ps.fade_cut = 100, ps.fly_cut = 0;
  }
  uint32_t id = 0;
  for (int wi = 0; wi < 2; wi++) { /* les ailes : avant, arrière */
    const float(*keys)[2] = wi ? HIND : FORE;
    int veins = wi ? 7 : 8;
    float f = flap_angle(t - 0.025f * wi), ftip = flap_angle(t - 0.025f * wi - 0.09f), lift = wi ? -0.018f : 0.018f;
    float cang[WU], sang[WU];
    for (int i = 0; i < WU; i++) {
      float a = f + (ftip - f) * M->pu15[i];
      cang[i] = cosf(a), sang[i] = sinf(a);
    }
    for (int j = 0; j < WV; j++) {
      float v = (float)j / (WV - 1), angd = keys[0][0] + (keys[8][0] - keys[0][0]) * v;
      float r = fmaxf(smooth(keys, 9, angd), 0.05f) * (1 + 0.022f * cosf(v * 2 * PI * veins));
      float a = angd * PI / 180, ca = cosf(a), sa = sinf(a);
      float cell = fmodf(v * veins, 1), phase = fabsf(cell - 0.5f), gap = fminf(cell, 1 - cell);
      float ev = 0.10f * ss(0.72f, 1, v) + 0.015f * cosf(v * 2 * PI * veins), cv = cosf(v * 40), sv = v * 21;
      for (int i = 0; i < WU; i++, id++) {
        float cu = (float)i / (WU - 1), rad = cu * r, lat = rad * ca, fwd = rad * sa;
        float s = clampf(cu * 1.15f, 0, 1) * 3;
        int k = s < 2 ? (int)s : 2;
        float fr = s - k, col[3];
        for (int c = 0; c < 3; c++) col[c] = STOPS[k][c] * (1 - fr) + STOPS[k + 1][c] * fr;
        float ao = 0.45f + 0.55f * M->pu06[i];
        float edge = ss(0.80f, 0.88f, cu + ev);
        /* (les nervures, plus larges que dans l'original : sinon elles tombent entre deux cases) */
        float vein = (gap * rad < 0.0035f * veins * 3 && cu > 0.22f) ? 0.72f : 0, dark = fmaxf(edge, vein);
        col[0] = col[0] * (1 - dark) + 0.05f * dark, col[1] = col[1] * (1 - dark) + 0.10f * dark, col[2] = col[2] * (1 - dark) + 0.36f * dark;
        ao *= 1 - 0.5f * dark;
        if (fabsf(cu - 0.91f) < 0.045f && phase < 0.20f) col[0] = 1, col[1] = 0.97f, col[2] = 0.88f, ao = 1.25f; /* les points blancs */
        float x = lat * size, wob = crumple > 0.001f ? crumple * 0.10f * sinf(sv + cu * 9) * cu : 0;
        float bow = 0.10f * sinf(cu * PI) * grow + 0.012f * cv * cu + wob;
        for (int sd = -1; sd <= 1; sd += 2) {
          float p[3] = {sd * (0.045f + x * cang[i] - bow * sang[i]), 0.08f - 0.06f * wi + fwd * size,
                        0.02f + lift + x * sang[i] + bow * cang[i]};
          float n[3] = {-sd * sang[i], 0, cang[i]};
          bfly_point(M, &ps, p, n, col, ao, id * 2 + (sd > 0));
        }
      }
    }
  }
  static const float BY[11] = {-0.46f, -0.40f, -0.25f, -0.08f, -0.02f, 0.10f, 0.20f, 0.235f, 0.27f, 0.32f, 0.36f};
  static const float BR[11] = {0.005f, 0.030f, 0.050f, 0.042f, 0.050f, 0.075f, 0.058f, 0.035f, 0.052f, 0.045f, 0.005f};
  for (int i = 0; i < 30; i++) { /* le corps */
    float y = -0.46f + 0.82f * i / 29, br = BR[10];
    for (int k = 0; k < 10; k++)
      if (y <= BY[k + 1]) { br = BR[k] + (BR[k + 1] - BR[k]) * (y - BY[k]) / (BY[k + 1] - BY[k]); break; }
    float sh = sinf(y * 80), m = 0.65f + 0.35f * sh * sh, col[3] = {0.75f * m, 0.48f * m, 0.16f * m};
    for (int j = 0; j < 12; j++, id++) {
      float a = 2 * PI * j / 11, p[3] = {br * cosf(a), y, br * sinf(a)}, n[3] = {cosf(a), 0, sinf(a)};
      bfly_point(M, &ps, p, n, col, 0.9f, 50000 + id);
    }
  }
  for (int sd = -1; sd <= 1; sd += 2) /* les antennes */
    for (int i = 0; i < 44; i++, id++) {
      float q = (float)i / 43, gs = 0.5f + 0.5f * grow;
      float p[3] = {sd * (0.02f + 0.24f * powf(q, 1.3f)) * gs, (0.33f + 0.42f * q) * gs + 0.165f * (1 - grow),
                    (0.04f + 0.10f * q - 0.07f * q * q * q) * gs};
      float m = 0.65f + 0.5f * (q > 0.93f), col[3] = {1.0f * m, 0.78f * m, 0.35f * m}, n[3] = {0, 0, 1};
      bfly_point(M, &ps, p, n, col, 1.0f, 60000 + id);
    }
}

/* ---------- l'image ---------- */
#include "intro_scenes.c"

static void put_glyph(uint16_t *row, int x, const uint8_t *bm, uint16_t col) {
  for (int y = 0; y < 7; y++)
    for (int k = 0; k < 5; k++)
      if (bm[y] >> (4 - k) & 1 && x + k >= 0 && x + k < 320) row[y * 320 + x + k] = col;
}

int intro_frame(void *mem, float tms) {
  Mem *M = (Mem *)mem;
  float t = tms / 1000;
  uint32_t frame = (uint32_t)(tms / 33);
  for (int i = 0; i < NCELL; i++) M->L[i] = 0, M->z[i] = -1e9f;
  switch (scene) {
  case 1: heart(M, t); break;
  case 2: planet(M, t); break;
  case 3: koi(M, t); break;
  default: shell(M, t), butterfly(M, t);
  }
  const char *word = WORDS[scene];
  int wl = (int)strlen(word);
  /* les cases : caractère, couleur, bords */
  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++) {
      int i = r * COLS + c;
      M->chars[i] = 0, M->cols[i] = 0;
      if (M->L[i] <= 0.03f) { M->first_on[i] = 0xFFFF; continue; }
      float D = M->z[i], nb[4];
      int ok[4] = {c + 1 < COLS, c > 0, r + 1 < ROWS, r > 0}, ni[4] = {i + 1, i - 1, i + COLS, i - COLS};
      float jump = 0, mx = -3;
      for (int k = 0; k < 4; k++) {
        nb[k] = ok[k] && M->L[ni[k]] > 0.03f ? M->z[ni[k]] : -3.0f;
        jump = fmaxf(jump, fabsf(D - nb[k])), mx = fmaxf(mx, nb[k]);
      }
      int edge = jump > 0.28f && (jump > 1.8f || D >= mx) && !M->fly[i];
      char ch;
      float cr = M->r[i] / 255.0f, cg = M->g[i] / 255.0f, cb = M->b[i] / 255.0f;
      if (M->fly[i] == 2) ch = M->L[i] > 0.85f ? ':' : '.';
      else if (M->fly[i]) ch = word[M->pid[i] % wl];
      else if (edge) {
        float gx = (nb[0] - nb[1]) / CW, gy = (nb[2] - nb[3]) / CH, a = fmodf(atan2f(-gx, -gy) * 180 / PI + 360, 180);
        ch = a < 22.5f || a >= 157.5f ? '-' : a < 67.5f ? '/' : a < 112.5f ? '|' : '\\';
        cr = cr * 1.25f + 0.06f, cg = cg * 1.25f + 0.12f, cb = cb * 1.25f + 0.22f;
      } else if (M->L[i] > 0.80f) ch = (i % (wl + 1)) < wl ? word[i % (wl + 1)] : ' ';
      else ch = RAMP[(int)clampf(M->L[i] * 11, 0, 11)];
      if (0) { /* (le scintillement d'apparition est retiré) */ /* (les scènes bougent : le scintillement s'arrête plus tôt) une case qui s'allume scintille un instant */
        uint16_t now = (uint16_t)tms;
        if (M->first_on[i] == 0xFFFF) M->first_on[i] = now;
        float settle = 0.12f + 0.5f * h01((uint32_t)i * 31 + 5);
        if (!M->fly[i] && (uint16_t)(now - M->first_on[i]) / 1000.0f < settle) {
          ch = GLITCH[hash((uint32_t)i * 977 + frame) % (sizeof GLITCH - 1)];
          cr = cr * 0.5f + 0.45f, cg = cg * 0.5f + 0.45f, cb = cb * 0.5f + 0.45f;
        }
      }
      if (ch == ' ') continue;
      M->chars[i] = (uint8_t)ch, M->cols[i] = rgb565(cr, cg, cb);
    }
  for (int r = 0; r < ROWS; r++) /* le halo : un peu de la couleur des cases voisines */
    for (int c = 0; c < COLS; c++) {
      float sr = 0, sg = 0, sb = 0;
      for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
          int rr = r + dy, cc = c + dx;
          if ((unsigned)rr >= ROWS || (unsigned)cc >= COLS) continue;
          int j = rr * COLS + cc;
          if (!M->chars[j]) continue;
          float w = M->L[j] * (dx || dy ? 0.05f : 0.09f);
          sr += M->r[j] * w, sg += M->g[j] * w, sb += M->b[j] * w;
        }
      M->halo[r * COLS + c] = rgb565(sr / 255, sg / 255, sb / 255);
    }
  /* le texte : curseur, « metamorphose() » tapé puis brouillé */
  int n = 0;
  char txt[20];
  float tf = 1;
  int blink = fmodf(t * 2.2f, 1) < 0.55f;
  if (t < 0.3f) {
    if (blink) txt[n++] = '_';
  } else if (t < 1.0f) {
    int k = (int)((t - 0.3f) / 0.6f * NTYPED) + 1;
    if (k > NTYPED) k = NTYPED;
    for (int i = 0; i < k; i++) txt[n++] = TYPED[i];
    txt[n++] = '_';
  } else if (t < 1.4f) {
    tf = 1 - (t - 1.0f) / 0.4f;
    for (int i = 0; i < NTYPED; i++) {
      uint32_t h = hash((uint32_t)i * 131 + frame * 7);
      char c = h01(h) < 0.6f ? GLITCH[h % (sizeof GLITCH - 1)] : TYPED[i];
      txt[n++] = h01(h + 3) < tf ? c : ' ';
    }
  } /* (plus de curseur seul à la fin : l'intro s'arrête avant, Nova enchaîne sur l'œuvre) */
  int tx = t < 0.3f || t > 9.4f ? 157 : 160 - NTYPED * 3; /* centré, comme l'original */
  uint16_t tcol = t >= 1.0f && t < 1.4f ? rgb565(0.5f * tf, 0.8f * tf, tf) : rgb565(220 / 255.0f, 230 / 255.0f, 1);
  /* les rangées, envoyées juste après le retour du balayage de l'écran : l'image ne se déchire pas */
  eadk_display_wait_for_vblank();
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      uint16_t h = M->halo[r * COLS + c];
      for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) M->row[y * 320 + c * CW + x] = h;
    }
    for (int c = 0; c < COLS; c++) {
      int i = r * COLS + c;
      const uint8_t *bm = glyph((char)M->chars[i]);
      if (bm) put_glyph(M->row, c * CW, bm, M->cols[i]);
    }
    if (r == ROWS / 2)
      for (int i = 0; i < n; i++) {
        const uint8_t *bm = glyph(txt[i]);
        if (bm) put_glyph(M->row, tx + i * 6, bm, tcol);
      }
    eadk_display_push_rect((eadk_rect_t){0, (uint16_t)(r * CH), 320, CH}, M->row);
  }
  return t < DURATION;
}

void intro_init(void *mem) {
  Mem *M = (Mem *)mem;
  for (int i = 0; i < NCELL; i++) M->first_on[i] = 0xFFFF;
  float l[3] = {-0.5f, 0.6f, 0.75f}, ll = sqrtf(l[0] * l[0] + l[1] * l[1] + l[2] * l[2]);
  for (int k = 0; k < 3; k++) M->LN[k] = l[k] / ll;
  float h[3] = {M->LN[0], M->LN[1], M->LN[2] + 1}, hl = sqrtf(h[0] * h[0] + h[1] * h[1] + h[2] * h[2]);
  for (int k = 0; k < 3; k++) M->HALF[k] = h[k] / hl;
  for (int i = 0; i < WU; i++) {
    float cu = (float)i / (WU - 1);
    M->pu06[i] = powf(cu, 0.6f), M->pu15[i] = powf(cu, 1.5f);
  }
}

void intro_play(void *mem) {
  intro_init(mem);
  uint64_t held = eadk_keyboard_scan(); /* la touche qui a ouvert l'appli ne compte pas */
  uint64_t t0 = eadk_timing_millis();
  for (;;) { /* sans fin, jusqu'à une touche : Nova enchaîne alors en fondu sur l'œuvre */
    uint64_t k = eadk_keyboard_scan(), now = eadk_timing_millis();
    held &= k;
    if (k & ~held) break;
    float t = (float)(now - t0);
    intro_frame(mem, t);
  }
  for (int i = 0; i < 200 && (eadk_keyboard_scan() & ~held); i++) eadk_timing_msleep(10); /* touche lâchée */
}

/* Butterfly (butterfly/butterfly.py) : MIT License, Copyright (c) 2026 Edward Jones.
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
 * documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to the following conditions: The above copyright
 * notice and this permission notice shall be included in all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
 * OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE. */
