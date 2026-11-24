/* Splash : course de bouées sur un toboggan géant (jeu original de NumR).
 *
 * La piste : une ligne centrale échantillonnée tous les mètres (cap, pente, courbure), tirée au hasard à chaque
 * course : lignes droites, virages, spirales, descentes. Le tube est un demi-tuyau de rayon TUBE_R.
 * Un concurrent sur la piste se repère par s (mètres parcourus) et a (angle dans le tube, 0 = fond,
 * négatif = à gauche). Dans un virage, la force centrifuge le fait monter vers l'extérieur ; trop haut (EDGE),
 * il est éjecté et vole : il peut retomber plus bas sur la piste (un raccourci) ou dans l'eau (perdu).
 * Se cogner : par derrière, celui de devant est poussé (il prend de la vitesse) ; sur le côté, chacun repart
 * de son côté.
 *
 * L'image est faite par bandes de BAND lignes (pas de place pour l'écran entier en RAM) : les polygones de la
 * piste, des concurrents et de la piscine sont projetés une fois, triés du plus loin au plus proche, puis
 * remplis bande par bande. */
#include <math.h>
#include <string.h>
#include "splash.h"

#define W SCREEN_W
#define H SCREEN_H
#define BAND 40
#define NMAX 1400
#define NR 8
#define TUBE_R 2.4f
#define EDGE 1.85f    /* au-delà, éjecté */
#define CENTRI 0.4f   /* la force centrifuge, adoucie (sinon les spirales éjectent tout le monde) */
#define LEAN 0.55f    /* se pencher : de combien l'équilibre se décale dans le tube */
#define SIDE 1.70f    /* demi-angle dessiné du tube */
#define STRIPS 8
#define GRAV 9.8f
#define DT (1.0f / 30)
#define FOCAL 190.0f
#define ZNEAR 0.35f
#define MAXPOLY 760
#define NBUCKET 768
#define VIEW_AHEAD 120
#define POOL_R 15.0f

int splash_autopilot;
uint32_t splash_seed = 1;

/* ---------- petits vecteurs ---------- */
typedef struct { float x, y, z; } V3;
static inline V3 v3(float x, float y, float z) { V3 r = {x, y, z}; return r; }
static inline V3 add(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 sub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 mul(V3 a, float k) { return v3(a.x * k, a.y * k, a.z * k); }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline V3 norm(V3 a) {
  float l = sqrtf(dot(a, a));
  return l > 1e-6f ? mul(a, 1 / l) : v3(0, 0, 1);
}
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }

static uint32_t rng;
static float frand(void) {
  rng = rng * 1664525u + 1013904223u;
  return (float)(rng >> 8) / 16777216.0f;
}
static float frange(float a, float b) { return a + (b - a) * frand(); }

/* ---------- couleurs ---------- */
static inline uint16_t rgb(uint32_t c) { return (uint16_t)(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x1F)); }
static uint16_t shade(uint32_t c, float k) {
  int r = (int)(((c >> 16) & 255) * k), g = (int)(((c >> 8) & 255) * k), b = (int)((c & 255) * k);
  if (r > 255) r = 255;
  if (g > 255) g = 255;
  if (b > 255) b = 255;
  return rgb((uint32_t)(r << 16 | g << 8 | b));
}
static uint32_t mix(uint32_t a, uint32_t b, float t) {
  int ra = (a >> 16) & 255, ga = (a >> 8) & 255, ba = a & 255, rb = (b >> 16) & 255, gb = (b >> 8) & 255, bb = b & 255;
  return (uint32_t)((int)(ra + (rb - ra) * t) << 16 | (int)(ga + (gb - ga) * t) << 8 | (int)(ba + (bb - ba) * t));
}
/* les tubes : couleur, rayure */
static const uint32_t PAL[5][2] = {{0xF4511E, 0xFF9E6B}, {0x8E24AA, 0xC77DDB}, {0xFBC02D, 0xFFE58A},
                                   {0x43A047, 0x93D696}, {0xE53935, 0xF28B8A}};
static const uint32_t RIDER_COL[NR] = {0xFF1744, 0x2979FF, 0x00C853, 0xFFD600, 0xAA00FF, 0xFF6D00, 0x00B8D4, 0xF50057};
#define SKY_TOP 0x4AA8EA
#define SKY_LOW 0xD3EEFF
#define SEA_HI 0x2F8FD8
#define SEA_LO 0x0B5296
#define WATER_A 0x5FD3F7
#define WATER_B 0xC4EEFC

/* ---------- la piste ---------- */
static struct {
  float px[NMAX], py[NMAX], pz[NMAX], yaw[NMAX], pitch[NMAX], k[NMAX];
  uint8_t pal[NMAX];
  int n;
} T;
static V3 pool_c;

static V3 tpos(int i) { return v3(T.px[i], T.py[i], T.pz[i]); }

static void frame_i(int i, V3 *f, V3 *r, V3 *u) {
  float y = T.yaw[i], p = T.pitch[i], cp = cosf(p), sy = sinf(y), cy = cosf(y), sp = sinf(p);
  *f = v3(cp * sy, sp, cp * cy);
  *r = v3(cy, 0, -sy);
  *u = v3(-sp * sy, cp, -sp * cy); /* f x r */
}
static void frame_at(float s, V3 *c, V3 *f, V3 *r, V3 *u, float *k, float *pitch) {
  if (s < 0) s = 0;
  if (s > T.n - 1.001f) s = T.n - 1.001f;
  int i = (int)s;
  float t = s - i;
  *c = add(tpos(i), mul(sub(tpos(i + 1), tpos(i)), t));
  float y = T.yaw[i] + (T.yaw[i + 1] - T.yaw[i]) * t, p = T.pitch[i] + (T.pitch[i + 1] - T.pitch[i]) * t;
  float cp = cosf(p), sy = sinf(y), cy = cosf(y), sp = sinf(p);
  *f = v3(cp * sy, sp, cp * cy);
  *r = v3(cy, 0, -sy);
  *u = v3(-sp * sy, cp, -sp * cy);
  if (k) *k = T.k[i] + (T.k[i + 1] - T.k[i]) * t;
  if (pitch) *pitch = p;
}

static float g_yaw, g_pitch, g_k;
static V3 g_pos;
static void emit(int len, float k, float pitch, int pal) {
  for (int j = 0; j < len && T.n < NMAX - 30; j++) {
    g_k += (k - g_k) * 0.25f;
    g_pitch += (pitch - g_pitch) * 0.12f;
    int i = T.n++;
    T.px[i] = g_pos.x, T.py[i] = g_pos.y, T.pz[i] = g_pos.z;
    T.yaw[i] = g_yaw, T.pitch[i] = g_pitch, T.k[i] = g_k, T.pal[i] = (uint8_t)pal;
    g_yaw += g_k;
    float cp = cosf(g_pitch);
    g_pos = add(g_pos, v3(cp * sinf(g_yaw), sinf(g_pitch), cp * cosf(g_yaw)));
  }
}
static void gen_track(uint32_t seed) {
  rng = seed * 2654435761u + 12345u;
  T.n = 0;
  g_yaw = 0, g_pitch = -0.05f, g_k = 0, g_pos = v3(0, 0, 0);
  int pal = (int)(frand() * 5), last = -1;
  emit(16, 0, -0.04f, pal);
  emit(10, 0, -0.25f, pal);
  while (T.n < 1050) {
    pal = (pal + 1 + (int)(frand() * 3)) % 5;
    float r = frand();
    int kind = r < 0.30f ? 0 : r < 0.48f ? 1 : r < 0.68f ? 2 : r < 0.86f ? 3 : 4;
    if (kind == last && kind != 0) kind = 0;
    last = kind;
    float sg = frand() < 0.5f ? -1 : 1;
    if (kind == 0) { /* virage */
      float ang = frange(1.2f, 2.6f), rad = frange(11, 18);
      emit((int)(ang * rad), sg / rad, -0.22f, pal);
    } else if (kind == 1) { /* ligne droite */
      emit((int)frange(20, 38), 0, frange(-0.30f, -0.18f), pal);
    } else if (kind == 2) { /* spirale : on peut sauter d'un étage à l'autre */
      float ang = frange(6.3f, 9.4f), rad = 7.5f;
      emit((int)(ang * rad), sg / rad, -0.34f, pal);
    } else if (kind == 3) { /* S */
      float rad = frange(9, 12);
      emit((int)(frange(0.9f, 1.4f) * rad), sg / rad, -0.24f, pal);
      emit((int)(frange(0.9f, 1.4f) * rad), -sg / rad, -0.24f, pal);
    } else { /* grande descente */
      emit(18, 0, -0.55f, pal);
      emit(8, 0, -0.2f, pal);
    }
  }
  emit(24, 0, -0.16f, pal); /* l'arrivée : on sort au-dessus de la piscine */
  /* la fin à 3 m au-dessus de l'eau */
  float dy = T.py[T.n - 1] - 3.0f;
  for (int i = 0; i < T.n; i++) T.py[i] -= dy;
  V3 f, r, u;
  frame_i(T.n - 1, &f, &r, &u);
  pool_c = add(tpos(T.n - 1), mul(norm(v3(f.x, 0, f.z)), 11));
  pool_c.y = 0;
}

/* ---------- les concurrents ---------- */
enum { R_RACE, R_DONE, R_OUT };
typedef struct {
  float s, a, va, v, boost, target, retarget, pace, fly_t, bob;
  V3 p, w;
  int fly, state, place, turbo;
} Rider;
static Rider R[NR];
static int nfinished, game_state, countdown_f, end_t, place_shown;
static float race_time;
enum { G_TITLE, G_COUNT, G_RACE, G_END };

static V3 rider_pos(const Rider *q) {
  if (q->fly || q->state != R_RACE) return q->p;
  V3 c, f, r, u;
  frame_at(q->s, &c, &f, &r, &u, 0, 0);
  return add(c, mul(add(mul(r, sinf(q->a)), mul(u, -cosf(q->a))), TUBE_R - 0.35f));
}

static void new_race(void) {
  gen_track(splash_seed);
  memset(R, 0, sizeof R);
  for (int i = 0; i < NR; i++) {
    Rider *q = &R[i];
    int row = i >> 1; /* le joueur (0) part dernier */
    q->s = 3.0f + row * 2.4f;
    q->a = (i & 1) ? 0.55f : -0.55f;
    q->v = 0;
    q->state = R_RACE;
    q->pace = i ? frange(0.93f, 1.04f) : 1.0f;
    q->target = frange(-0.5f, 0.5f);
    q->retarget = frange(0.5f, 2.0f);
    q->turbo = 2;
  }
  nfinished = 0;
  race_time = 0;
}

#ifdef SPLASH_DEBUG
#include <stdio.h>
#endif
static void launch(Rider *q) {
  V3 c, f, r, u;
  float dk, dp;
  frame_at(q->s, &c, &f, &r, &u, &dk, &dp);
#ifdef SPLASH_DEBUG
  printf("launch rider %d s %.0f v %.1f a %.2f va %.2f k %.3f pitch %.2f\n", (int)(q - R), q->s, q->v, q->a, q->va, dk, dp);
#endif
  V3 t = add(mul(r, cosf(q->a)), mul(u, sinf(q->a)));
  q->p = rider_pos(q);
  q->w = add(mul(f, q->v * 0.62f), mul(t, q->va * TUBE_R * 0.8f)); /* le bord freine */
  q->w.y += 2.0f;
  q->fly = 1;
  q->fly_t = 0;
}

static int nearest_sample(V3 p) {
  int best = 0;
  float bd = 1e30f;
  for (int i = 0; i < T.n; i += 3) {
    float dx = T.px[i] - p.x, dy = T.py[i] - p.y, dz = T.pz[i] - p.z, d = dx * dx + dy * dy + dz * dz;
    if (d < bd) bd = d, best = i;
  }
  for (int i = best - 3; i <= best + 3; i++) {
    if (i < 0 || i >= T.n) continue;
    float dx = T.px[i] - p.x, dy = T.py[i] - p.y, dz = T.pz[i] - p.z, d = dx * dx + dy * dy + dz * dz;
    if (d <= bd) bd = d, best = i;
  }
  return best;
}

static void finish(Rider *q) {
  if (q->state != R_RACE) return;
  q->state = R_DONE;
  q->place = ++nfinished;
}

static void fly_step(Rider *q, float steer) {
  q->fly_t += DT;
  q->w.y -= GRAV * DT;
  if (steer) { /* en l'air, on tourne */
    float an = steer * 2.6f * DT, c = cosf(an), sn = sinf(an), x = q->w.x, z = q->w.z;
    q->w.x = x * c + z * sn, q->w.z = -x * sn + z * c;
  }
  q->p = add(q->p, mul(q->w, DT));
  if (q->state == R_RACE) { /* retombe sur la piste ? */
    int j = nearest_sample(q->p);
    if (j < T.n - 3 && q->fly_t > 0.2f) {
      V3 f, r, u;
      frame_i(j, &f, &r, &u);
      V3 d = sub(q->p, tpos(j));
      float df = dot(d, f), dr = dot(d, r), du = dot(d, u);
      if (fabsf(df) < 1.5f && dr * dr + du * du < TUBE_R * TUBE_R * 1.8f && du < 1.0f && dot(q->w, u) < 0) {
        q->s = j + df;
        q->a = clampf(atan2f(dr, -du), -1.4f, 1.4f);
        q->va = 0;
        float fv = dot(q->w, f);
        q->v = fv > 6 ? fv : 6;
        q->fly = 0;
#ifdef SPLASH_DEBUG
        printf("land rider %d s %.0f\n", (int)(q - R), q->s);
#endif
        return;
      }
    }
  }
  if (q->p.y < 0.2f) { /* dans l'eau */
    float dx = q->p.x - pool_c.x, dz = q->p.z - pool_c.z;
    if (dx * dx + dz * dz < POOL_R * POOL_R) finish(q);
    else if (q->state == R_RACE) q->state = R_OUT;
    q->p.y = 0.2f;
    q->w = v3(0, 0, 0);
  }
}

static void track_step(Rider *q, float steer, int is_player) {
  V3 c, f, r, u;
  float k, p;
  frame_at(q->s, &c, &f, &r, &u, &k, &p);
  float acc = -GRAV * sinf(p) * q->pace - 0.0030f * q->v * q->v - 0.35f;
  if (q->boost > 0) acc += 10, q->boost -= DT;
  q->v = clampf(q->v + acc * DT, 3.0f, 42.0f);
  q->s += q->v * DT;
  /* l'équilibre : là où la centrifuge et la pesanteur se compensent, décalé de steer * LEAN quand on se penche */
  float b = q->a - steer * LEAN;
  (void)is_player;
  float add_a = (-CENTRI * q->v * q->v * k * cosf(b) - GRAV * cosf(p) * sinf(b)) / TUBE_R - 2.6f * q->va;
  q->va += add_a * DT;
  q->a += q->va * DT;
  if (q->s >= T.n - 1.5f) { /* l'arrivée : on file dans la piscine */
    q->s = T.n - 1.5f;
    finish(q);
    launch(q);
  } else if (fabsf(q->a) > EDGE) launch(q);
}

/* en vol : vers le morceau de piste le plus proche en dessous */
static float air_steer(Rider *q) {
  int best = -1;
  float bd = 1e30f;
  for (int i = 0; i < T.n - 3; i += 2) {
    if (T.py[i] > q->p.y - 1.0f) continue;
    float dx = T.px[i] - q->p.x, dz = T.pz[i] - q->p.z, d = dx * dx + dz * dz;
    if (d < bd) bd = d, best = i;
  }
  if (best < 0) return 0;
  float dx = T.px[best] - q->p.x, dz = T.pz[best] - q->p.z;
  float cr = q->w.z * dx - q->w.x * dz; /* > 0 : la cible est à droite */
  return cr > 0.5f ? 1.0f : cr < -0.5f ? -1.0f : 0;
}
static float ai_steer(Rider *q) {
  if (q->fly) return air_steer(q);
  q->retarget -= DT;
  if (q->retarget <= 0) {
    q->target = frange(-0.9f, 0.9f);
    q->retarget = frange(0.8f, 2.5f);
  }
  if (fabsf(q->a) > 1.35f) return q->a > 0 ? -1.0f : 1.0f; /* trop haut : on se penche vers le fond */
  return q->target;
}

static void collide(void) {
  for (int i = 0; i < NR; i++)
    for (int j = i + 1; j < NR; j++) {
      Rider *a = &R[i], *b = &R[j];
      if (a->fly || b->fly || a->state != R_RACE || b->state != R_RACE) continue;
      float ds = b->s - a->s, da = (b->a - a->a) * TUBE_R;
      if (fabsf(ds) > 1.3f || fabsf(da) > 1.1f) continue;
      if (fabsf(ds) > fabsf(da) * 0.9f) { /* par derrière : celui de devant est poussé */
        Rider *fr = ds > 0 ? b : a, *bk = ds > 0 ? a : b;
        fr->v += 2.5f;
        bk->v *= 0.92f;
        bk->s = fr->s - 1.3f;
      } else { /* sur le côté : chacun de son côté */
        float sg = da > 0 ? 1 : -1;
        b->va += sg * 2.6f;
        a->va -= sg * 2.6f;
        b->a += sg * 0.05f;
        a->a -= sg * 0.05f;
      }
    }
}

static int player_place(void) {
  const Rider *me = &R[0];
  if (me->state == R_DONE) return me->place;
  int ahead = nfinished;
  for (int i = 1; i < NR; i++)
    if (R[i].state == R_RACE && R[i].s > me->s) ahead++;
  return ahead + 1;
}

static uint32_t keys, prev_keys;
static void step(void) {
  int pressed = (int)(keys & ~prev_keys);
  if (game_state == G_COUNT) {
    if (--countdown_f <= 0) game_state = G_RACE;
    return;
  }
  if (game_state != G_RACE && game_state != G_END) return;
  if (game_state == G_RACE) race_time += DT;
  for (int i = 0; i < NR; i++) {
    Rider *q = &R[i];
    float steer;
    if (i == 0 && !splash_autopilot && game_state == G_RACE) {
      steer = (keys & K_LEFT ? -1.0f : 0) + (keys & K_RIGHT ? 1.0f : 0);
      if ((pressed & K_OK) && q->turbo > 0 && !q->fly && q->state == R_RACE) q->turbo--, q->boost = 2.5f;
    } else steer = ai_steer(q);
    if (q->state == R_OUT) { q->bob += DT; continue; }
    if (q->fly || q->state == R_DONE) fly_step(q, q->state == R_RACE ? steer : 0);
    else track_step(q, steer, i == 0);
  }
  collide();
  if (game_state == G_RACE && R[0].state != R_RACE) {
    game_state = G_END;
    end_t = 0;
    place_shown = R[0].state == R_DONE ? R[0].place : 0;
  }
  if (game_state == G_END) end_t++;
}

/* ---------- la caméra ---------- */
static V3 cam, cam_f, cam_r, cam_u, look_dir;
static int cam_init;
static void camera_update(void) {
  const Rider *q = &R[0];
  V3 p = rider_pos(q), dir;
  if (q->fly || q->state != R_RACE) {
    V3 w = q->w;
    w.y *= 0.3f;
    dir = dot(w, w) > 1 ? norm(w) : look_dir;
  } else {
    V3 c, f, r, u;
    frame_at(q->s + 2.0f, &c, &f, &r, &u, 0, 0);
    dir = f;
  }
  dir = norm(v3(dir.x, dir.y * 0.6f, dir.z));
  if (!cam_init) look_dir = dir;
  look_dir = norm(add(mul(look_dir, 0.8f), mul(dir, 0.2f)));
  V3 want = add(sub(p, mul(look_dir, 7.0f)), v3(0, 3.0f, 0));
  if (want.y < 1.2f) want.y = 1.2f;
  cam = cam_init ? add(mul(cam, 0.65f), mul(want, 0.35f)) : want;
  cam_init = 1;
  V3 target = add(add(p, mul(look_dir, 4.0f)), v3(0, 0.3f, 0));
  cam_f = norm(sub(target, cam));
  cam_r = norm(cross(v3(0, 1, 0), cam_f));
  cam_u = cross(cam_f, cam_r);
}
static inline V3 to_cam(V3 p) {
  V3 d = sub(p, cam);
  return v3(dot(d, cam_r), dot(d, cam_u), dot(d, cam_f));
}

/* ---------- les polygones ---------- */
typedef struct {
  int16_t x[8], y[8]; /* en quarts de pixel */
  int16_t y0, y1, next;
  uint16_t c;
  uint8_t n;
} Poly;
static Poly polys[MAXPOLY];
static int npoly;
static int16_t bucket[NBUCKET];

static void add_poly(const V3 *cv, int n, uint16_t color) {
  if (npoly >= MAXPOLY) return;
  /* coupé au plan proche */
  V3 in[10];
  int m = 0;
  for (int i = 0; i < n; i++) {
    V3 a = cv[i], b = cv[(i + 1) % n];
    int ia = a.z >= ZNEAR, ib = b.z >= ZNEAR;
    if (ia) in[m++] = a;
    if (ia != ib && m < 10) {
      float t = (ZNEAR - a.z) / (b.z - a.z);
      in[m++] = add(a, mul(sub(b, a), t));
    }
  }
  if (m < 3 || m > 8) return;
  Poly *P = &polys[npoly];
  float zs = 0, minx = 1e9f, maxx = -1e9f, miny = 1e9f, maxy = -1e9f;
  for (int i = 0; i < m; i++) {
    float sx = W / 2 + FOCAL * in[i].x / in[i].z, sy = H / 2 - FOCAL * in[i].y / in[i].z;
    sx = clampf(sx, -1900, 2200), sy = clampf(sy, -1900, 2100);
    if (sx < minx) minx = sx;
    if (sx > maxx) maxx = sx;
    if (sy < miny) miny = sy;
    if (sy > maxy) maxy = sy;
    P->x[i] = (int16_t)(sx * 4), P->y[i] = (int16_t)(sy * 4);
    zs += in[i].z;
  }
  if (maxx < 0 || minx > W || maxy < 0 || miny > H) return;
  P->n = (uint8_t)m;
  P->c = color;
  P->y0 = (int16_t)(miny < 0 ? 0 : miny);
  P->y1 = (int16_t)(maxy > H ? H : maxy + 1);
  int b = (int)(zs / m * 3.0f);
  if (b >= NBUCKET) b = NBUCKET - 1;
  P->next = bucket[b];
  bucket[b] = (int16_t)npoly++;
}

static uint16_t band[W * BAND];
static int band_y;

static void fill_poly(const Poly *P) {
  int ya = P->y0 > band_y ? P->y0 : band_y, yb = P->y1 < band_y + BAND ? P->y1 : band_y + BAND;
  for (int y = ya; y < yb; y++) {
    int Y = y * 4 + 2;
    float xl = 1e9f, xr = -1e9f;
    for (int i = 0, j = P->n - 1; i < P->n; j = i++) {
      int y0 = P->y[j], y1 = P->y[i];
      if ((Y < y0) == (Y < y1)) continue;
      float x = P->x[j] + (float)(Y - y0) * (P->x[i] - P->x[j]) / (float)(y1 - y0);
      if (x < xl) xl = x;
      if (x > xr) xr = x;
    }
    if (xl > xr) continue;
    int a = (int)ceilf((xl - 2) / 4), b = (int)floorf((xr - 2) / 4);
    if (a < 0) a = 0;
    if (b > W - 1) b = W - 1;
    uint16_t *row = band + (y - band_y) * W, c = P->c;
    for (int x = a; x <= b; x++) row[x] = c;
  }
}

/* le tube : anneaux de STRIPS+1 points, du fond aux bords */
static V3 ring[2][STRIPS + 1];
static float strip_ang[STRIPS + 1];
static uint32_t fog_col;
static void build_scene(float t_anim) {
  npoly = 0;
  for (int i = 0; i < NBUCKET; i++) bucket[i] = -1;
  static const float ANG[STRIPS + 1] = {-SIDE, -1.56f, -1.08f, -0.55f, 0, 0.55f, 1.08f, 1.56f, SIDE};
  for (int j = 0; j <= STRIPS; j++) strip_ang[j] = ANG[j];
  int s0 = (int)R[0].s - 4;
  if (R[0].fly || R[0].state != R_RACE) s0 = nearest_sample(R[0].p) - 10;
  if (s0 < 0) s0 = 0;
  int s1 = s0 + VIEW_AHEAD + 4;
  if (s1 > T.n - 1) s1 = T.n - 1;
  int flow = (int)(t_anim * 12);
  int cur = 0, have = 0, prev_i = 0;
  for (int i = s0; i <= s1;) {
    V3 f, r, u, c = tpos(i);
    frame_i(i, &f, &r, &u);
    for (int j = 0; j <= STRIPS; j++) {
      float a = strip_ang[j];
      ring[cur][j] = to_cam(add(c, mul(add(mul(r, sinf(a)), mul(u, -cosf(a))), TUBE_R)));
    }
    if (have) {
      float dist = ring[cur][STRIPS / 2].z;
      float fog = clampf((dist - 40) / 110, 0, 0.75f);
      const uint32_t *pal = PAL[T.pal[prev_i]];
      for (int j = 0; j < STRIPS; j++) {
        float a = 0.5f * (strip_ang[j] + strip_ang[j + 1]);
        float light = j == 0 || j == STRIPS - 1 ? 1.0f : 0.62f + 0.38f * cosf(a) + 0.12f * sinf(a);
        uint32_t base;
        if (j == 0 || j == STRIPS - 1) base = 0xF4F7FA;                                   /* bords blancs */
        else if (j >= 3 && j <= 4) base = ((prev_i + flow) & 3) < 2 ? WATER_A : WATER_B; /* l'eau qui coule */
        else base = (prev_i / 3) & 1 ? pal[1] : pal[0];
        V3 q[4] = {ring[cur ^ 1][j], ring[cur ^ 1][j + 1], ring[cur][j + 1], ring[cur][j]};
        add_poly(q, 4, shade(mix(base, fog_col, fog), light));
      }
    }
    have = 1;
    prev_i = i;
    cur ^= 1;
    i += i - s0 < 40 ? 1 : i - s0 < 80 ? 2 : 3;
  }
  /* la piscine */
  {
    V3 pv[8];
    for (int k = 0; k < 8; k++) {
      float a = k * 6.2831853f / 8;
      pv[k] = to_cam(add(pool_c, v3(cosf(a) * POOL_R, 0.02f, sinf(a) * POOL_R)));
    }
    add_poly(pv, 8, rgb(0x6FE0EE));
  }
  /* les concurrents : une bouée et une tête */
  for (int i = 0; i < NR; i++) {
    Rider *q = &R[i];
    V3 p = rider_pos(q);
    if (q->state == R_OUT || (q->state == R_DONE && !q->fly)) p.y = 0.25f + 0.1f * sinf(q->bob * 4 + i);
    V3 c = to_cam(p);
    if (c.z < ZNEAR + 0.5f || c.z > 160) continue;
    V3 e[8];
    for (int k = 0; k < 8; k++) {
      float a = k * 6.2831853f / 8;
      e[k] = v3(c.x + cosf(a) * 0.75f, c.y + sinf(a) * 0.32f, c.z - 0.6f);
    }
    add_poly(e, 8, rgb(RIDER_COL[i]));
    for (int k = 0; k < 8; k++) {
      float a = k * 6.2831853f / 8;
      e[k] = v3(c.x + cosf(a) * 0.38f, c.y + 0.25f + sinf(a) * 0.16f, c.z - 0.7f);
    }
    add_poly(e, 8, rgb(mix(RIDER_COL[i], 0xFFFFFF, 0.45f)));
    for (int k = 0; k < 8; k++) {
      float a = k * 6.2831853f / 8;
      e[k] = v3(c.x + cosf(a) * 0.24f, c.y + 0.62f + sinf(a) * 0.24f, c.z - 0.8f);
    }
    add_poly(e, 8, rgb(0xFFCC99));
  }
}

/* ---------- le texte (5 x 7) ---------- */
static const char GLYPHS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ!:/.-<>";
static const uint8_t FONT[][7] = {
  {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},     {14, 17, 1, 2, 4, 8, 31},     {31, 2, 4, 2, 1, 17, 14},
  {2, 6, 10, 18, 31, 2, 2},     {31, 16, 30, 1, 1, 17, 14},  {6, 8, 16, 30, 17, 17, 14},   {31, 1, 2, 4, 8, 8, 8},
  {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},  {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30},
  {14, 17, 16, 16, 16, 17, 14}, {28, 18, 17, 17, 17, 18, 28}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
  {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14},      {7, 2, 2, 2, 2, 18, 12},
  {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31}, {17, 27, 21, 21, 17, 17, 17}, {17, 17, 25, 21, 19, 17, 17},
  {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
  {15, 16, 16, 14, 1, 1, 30},   {31, 4, 4, 4, 4, 4, 4},      {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},
  {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17}, {17, 17, 17, 10, 4, 4, 4},    {31, 1, 2, 4, 8, 16, 31},
  {4, 4, 4, 4, 4, 0, 4},        {0, 12, 12, 0, 12, 12, 0},   {1, 1, 2, 4, 8, 16, 16},      {0, 0, 0, 0, 0, 12, 12},
  {0, 0, 0, 31, 0, 0, 0},       {2, 4, 8, 16, 8, 4, 2},      {8, 4, 2, 1, 2, 4, 8}};

static void text_raw(const char *s, int x, int y, int sc, uint16_t c) {
  if (y + 7 * sc <= band_y || y >= band_y + BAND) return;
  for (; *s; s++, x += 6 * sc) {
    const char *g = strchr(GLYPHS, *s);
    if (*s == ' ' || !g) continue;
    const uint8_t *b = FONT[g - GLYPHS];
    for (int r = 0; r < 7; r++)
      for (int k = 0; k < 5; k++)
        if (b[r] >> (4 - k) & 1)
          for (int dy = 0; dy < sc; dy++) {
            int yy = y + r * sc + dy - band_y;
            if (yy < 0 || yy >= BAND) continue;
            for (int dx = 0; dx < sc; dx++) {
              int xx = x + k * sc + dx;
              if (xx >= 0 && xx < W) band[yy * W + xx] = c;
            }
          }
  }
}
static int text_w(const char *s, int sc) { return (int)strlen(s) * 6 * sc - sc; }
static void text(const char *s, int x, int y, int sc, uint16_t c) { /* avec une ombre */
  if (x < 0) x = (W - text_w(s, sc)) / 2;
  int o = sc < 3 ? 1 : 2;
  text_raw(s, x + o, y + o, sc, rgb(0x10243A));
  text_raw(s, x, y, sc, c);
}
static void rect(int x, int y, int w, int h, uint16_t c) {
  for (int yy = y; yy < y + h; yy++) {
    if (yy < band_y || yy >= band_y + BAND) continue;
    for (int xx = x < 0 ? 0 : x; xx < x + w && xx < W; xx++) band[(yy - band_y) * W + xx] = c;
  }
}
static void num(char *o, int n) {
  char t[12];
  int k = 0;
  if (n == 0) t[k++] = '0';
  while (n > 0) t[k++] = (char)('0' + n % 10), n /= 10;
  while (k) *o++ = t[--k];
  *o = 0;
}

/* ---------- une image ---------- */
static float horizon_y;
static uint16_t sky_row[H];
static int frames;
static void hud(void) {
  char b[32];
  if (game_state == G_TITLE) {
    rect(0, 40, W, 92, rgb(0x0B3F70));
    text("SPLASH", -1, 50, 6, rgb(0xFFFFFF));
    text("OK : JOUER", -1, 104, 2, rgb(0xFFE066));
    text("<  > : GLISSER   OK : TURBO", -1, 196, 1, rgb(0xFFFFFF));
    text("SORS DU TUBE DANS LES SPIRALES POUR COUPER !", -1, 210, 1, rgb(0xFFFFFF));
    text("RETOUR : QUITTER", -1, 224, 1, rgb(0xC8E6FF));
    return;
  }
  /* la course : place, barre d'avancement, turbos */
  int pl = game_state == G_END && place_shown ? place_shown : player_place();
  num(b, pl);
  strcat(b, pl == 1 ? "ER" : "E");
  text(b, 8, 8, 3, rgb(0xFFFFFF));
  char t[8];
  num(t, NR);
  strcpy(b, "/"), strcat(b, t);
  text(b, 8 + text_w(pl == 1 ? "1ER" : (pl >= 10 ? "10E" : "2E"), 3) + 6, 22, 1, rgb(0xFFFFFF));
  rect(90, 10, 140, 5, rgb(0xFFFFFF));
  for (int i = NR - 1; i >= 0; i--) {
    float s = R[i].state == R_DONE ? T.n : R[i].s;
    int x = 90 + (int)(140 * clampf(s / (T.n - 1), 0, 1));
    rect(x - 2, i ? 8 : 6, 5, i ? 9 : 13, rgb(RIDER_COL[i]));
  }
  strcpy(b, "TURBO ");
  num(b + 6, R[0].turbo);
  text(b, W - 8 - text_w(b, 1), 10, 1, rgb(0xFFFFFF));
  if (game_state == G_COUNT) {
    int n = countdown_f / 30 + 1;
    num(b, n);
    rect(130, 70, 60, 60, rgb(0x0B3F70));
    text(b, -1, 79, 6, rgb(0xFFE066));
  } else if (game_state == G_RACE && race_time < 0.8f) {
    rect(90, 70, 140, 60, rgb(0x0B3F70));
    text("GO !", -1, 83, 5, rgb(0xFFE066));
  }
  else if (game_state == G_RACE && R[0].fly && R[0].state == R_RACE) text("EN L AIR !", -1, 60, 2, rgb(0xFFFFFF));
  if (game_state == G_END) {
    rect(0, 70, W, 96, rgb(0x0B3F70));
    if (place_shown) {
      num(b, place_shown);
      strcat(b, place_shown == 1 ? "ER !" : "E");
      text(b, -1, 80, 6, rgb(place_shown == 1 ? 0xFFD600 : 0xFFFFFF));
      text(place_shown <= 3 ? "BRAVO !" : "PRESQUE !", -1, 130, 2, rgb(0xFFFFFF));
    } else {
      text("PLOUF !", -1, 84, 5, rgb(0xFFFFFF));
      text("TOMBE A L EAU", -1, 130, 2, rgb(0xFFFFFF));
    }
    if (end_t > 30) text("OK : REJOUER   RETOUR : MENU", -1, 152, 1, rgb(0xFFE066));
  }
}

static void render(void) {
  camera_update();
  /* l'horizon : un point très loin devant, au niveau de la mer */
  V3 far = add(cam, mul(norm(v3(cam_f.x, 0, cam_f.z)), 4000));
  far.y = 0;
  V3 fc = to_cam(far);
  horizon_y = fc.z > 1 ? H / 2 - FOCAL * fc.y / fc.z : -1000;
  fog_col = SKY_LOW;
  for (int y = 0; y < H; y++) {
    float d = y - horizon_y;
    sky_row[y] = d < 0 ? rgb(mix(SKY_TOP, SKY_LOW, clampf(1 + d / 160, 0, 1))) : rgb(mix(SEA_HI, SEA_LO, clampf(d / 140, 0, 1)));
  }
  build_scene(race_time + frames * 0.01f);
  for (band_y = 0; band_y < H; band_y += BAND) {
    for (int y = 0; y < BAND; y++) {
      uint16_t c = sky_row[band_y + y], *row = band + y * W;
      for (int x = 0; x < W; x++) row[x] = c;
    }
    for (int b = NBUCKET - 1; b >= 0; b--)
      for (int i = bucket[b]; i >= 0; i = polys[i].next)
        if (polys[i].y1 > band_y && polys[i].y0 < band_y + BAND) fill_poly(&polys[i]);
    hud();
    sp_push(band_y, BAND, band);
  }
  frames++;
}

void splash_info(SplashInfo *i) {
  i->state = game_state, i->place = player_place(), i->finished = R[0].state == R_DONE, i->out = R[0].state == R_OUT;
  i->nfinished = nfinished, i->s = R[0].s, i->v = R[0].v, i->a = R[0].a, i->len = (float)T.n, i->race_time = race_time;
  i->fly = R[0].fly;
  i->nout = 0;
  for (int k = 0; k < NR; k++) i->nout += R[k].state == R_OUT;
}

static void start(void) {
  new_race();
  cam_init = 0;
  game_state = G_COUNT;
  countdown_f = 90;
}

int splash_run(void) {
  memset(&T, 0, sizeof T);
  new_race();
  game_state = G_TITLE;
  cam_init = 0;
  frames = 0;
  uint32_t last = sp_ms();
  float acc = 0;
  prev_keys = keys = sp_keys();
  for (;;) {
    uint32_t now = sp_ms();
    acc += (now - last) / 1000.0f;
    last = now;
    if (acc > 0.2f) acc = 0.2f;
    keys = sp_keys();
    if (keys & K_HOME) return 0;
    uint32_t pressed = keys & ~prev_keys;
    if (game_state == G_TITLE) {
      if (pressed & K_OK) start();
      else if (pressed & K_BACK) return 0;
    } else if (game_state == G_END && end_t > 30) {
      if (pressed & K_OK) splash_seed++, start();
      else if (pressed & K_BACK) splash_seed++, new_race(), game_state = G_TITLE, cam_init = 0;
    } else if (pressed & K_BACK) new_race(), game_state = G_TITLE, cam_init = 0;
    int n = 0;
    while (acc >= DT && n < 4) {
      step();
      prev_keys = keys;
      acc -= DT;
      n++;
    }
    prev_keys = keys;
    if (n) render();
    else sp_sleep(2);
  }
}
