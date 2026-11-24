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
#define STRIPS 10
#define GRAV 9.8f
#define DT (1.0f / 30)
#define FOCAL 190.0f
#define ZNEAR 0.35f
#define MAXPOLY 1000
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
static uint32_t mix(uint32_t a, uint32_t b, float t) {
  int ra = (a >> 16) & 255, ga = (a >> 8) & 255, ba = a & 255, rb = (b >> 16) & 255, gb = (b >> 8) & 255, bb = b & 255;
  return (uint32_t)((int)(ra + (rb - ra) * t) << 16 | (int)(ga + (gb - ga) * t) << 8 | (int)(ba + (bb - ba) * t));
}
/* les tubes (intérieur) : couleur, rayure plus claire ; l'extérieur est blanc */
static const uint32_t PAL[5][2] = {{0xFF7F6E, 0xFF9C8E}, {0xFFC24A, 0xFFD579}, {0x4ECFA6, 0x79DDBD},
                                   {0xA98BF7, 0xC0A9FA}, {0x4FA9F7, 0x7CC0FA}};
static const uint32_t RIDER_COL[NR] = {0xFF3B5C, 0x2F7BFF, 0x19C37D, 0xFFC21A, 0x9B5CFF, 0xFF7A1A, 0x14C2D9, 0xFF5CB3};

/* ---------- la piste ---------- */
static struct {
  float px[NMAX], py[NMAX], pz[NMAX], yaw[NMAX], pitch[NMAX], k[NMAX];
  uint8_t pal[NMAX];
  int n;
} T;
static V3 pool_c;
#define NISLE 4
static struct { float x, z, r; } isle[NISLE];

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
  /* des îles au loin, autour de la piste */
  float cx = 0, cz = 0;
  for (int i = 0; i < T.n; i += 10) cx += T.px[i], cz += T.pz[i];
  cx /= (T.n + 9) / 10, cz /= (T.n + 9) / 10;
  for (int k = 0; k < NISLE; k++) {
    float a = k * 1.5708f + frange(-0.5f, 0.5f), d = frange(380, 600);
    isle[k].x = cx + sinf(a) * d, isle[k].z = cz + cosf(a) * d, isle[k].r = frange(30, 60);
  }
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
  uint8_t n, alpha; /* alpha : 255 opaque, sinon mélangé */
} Poly;
static Poly polys[MAXPOLY];
static int npoly;
static int16_t bucket[NBUCKET];

/* bucket < 0 : rangé selon la profondeur moyenne ; sinon dans ce tiroir (dans un même tiroir, le dernier ajouté
   est dessiné le premier) */
static void add_poly_b(const V3 *cv, int n, uint16_t color, int alpha, int b) {
  if (npoly >= MAXPOLY) return;
  V3 in[10];
  int m = 0;
  for (int i = 0; i < n; i++) { /* coupé au plan proche */
    V3 a = cv[i], c = cv[(i + 1) % n];
    int ia = a.z >= ZNEAR, ic = c.z >= ZNEAR;
    if (ia) in[m++] = a;
    if (ia != ic && m < 10) {
      float t = (ZNEAR - a.z) / (c.z - a.z);
      in[m++] = add(a, mul(sub(c, a), t));
    }
  }
  if (m < 3) return;
  if (m > 8) m = 8;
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
  P->alpha = (uint8_t)alpha;
  P->y0 = (int16_t)(miny < 0 ? 0 : miny);
  P->y1 = (int16_t)(maxy > H ? H : maxy + 1);
  if (b < 0) b = (int)(zs / m * 3.0f);
  if (b >= NBUCKET) b = NBUCKET - 1;
  P->next = bucket[b];
  bucket[b] = (int16_t)npoly++;
}
static void add_poly(const V3 *cv, int n, uint16_t color) { add_poly_b(cv, n, color, 255, -1); }

static uint16_t band[W * BAND];
static int band_y;

static inline uint16_t blend(uint16_t d, uint16_t s, int a) { /* a : 0..256 */
  uint32_t dd = (d | (uint32_t)d << 16) & 0x07E0F81Fu, ss = (s | (uint32_t)s << 16) & 0x07E0F81Fu;
  uint32_t r = (dd + (((ss - dd) * (uint32_t)(a >> 3)) >> 5)) & 0x07E0F81Fu;
  return (uint16_t)(r | r >> 16);
}

static void fill_poly(const Poly *P) {
  int ya = P->y0 > band_y ? P->y0 : band_y, yb = P->y1 < band_y + BAND ? P->y1 : band_y + BAND;
  int al = P->alpha == 255 ? 256 : P->alpha;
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
    if (al == 256)
      for (int x = a; x <= b; x++) row[x] = c;
    else
      for (int x = a; x <= b; x++) row[x] = blend(row[x], c, al);
  }
}

/* ---------- la scène ---------- */
/* le tube : du bord gauche au bord droit ; le premier et le dernier ruban sont le rebord blanc, les deux du milieu
   l'eau qui coule */
#define NANG (STRIPS + 1)
static const float ANG[NANG] = {-SIDE, -1.58f, -1.22f, -0.82f, -0.40f, 0, 0.40f, 0.82f, 1.22f, 1.58f, SIDE};
static V3 ring[2][NANG];
static float sin_a[NANG], cos_a[NANG], light_in[STRIPS], light_out[STRIPS];
static V3 sun_dir; /* vers le soleil */
static uint32_t haze_col;

static uint16_t fogged(uint32_t c, float k, float z) {
  uint32_t lit = mix(c, k > 1 ? 0xFFFFFF : 0x000000, k > 1 ? k - 1 : 1 - k);
  return rgb(mix(lit, haze_col, clampf((z - 45) / 150, 0, 0.8f)));
}

/* un disque face à la caméra (rayons rx, ry en mètres) : n points */
static void disc(V3 c, float rx, float ry, int n, uint16_t col, int alpha, int b) {
  V3 e[8];
  for (int k = 0; k < n; k++) {
    float a = k * 6.2831853f / n;
    e[k] = v3(c.x + cosf(a) * rx, c.y + sinf(a) * ry, c.z);
  }
  add_poly_b(e, n, col, alpha, b);
}

static const uint32_t SKIN[4] = {0xFFD2AE, 0xE8B48A, 0xC98B62, 0x8D5A3B}, HAIR[4] = {0x3B2A20, 0xE0B04A, 0x6B3A1E, 0x1E1E28};

static void rider_draw(int i) {
  Rider *q = &R[i];
  V3 p = rider_pos(q);
  int in_water = q->state == R_OUT || (q->state == R_DONE && !q->fly);
  if (in_water) p.y = 0.15f + 0.08f * sinf(q->bob * 4 + i);
  V3 c = to_cam(p);
  if (c.z < ZNEAR + 0.6f || c.z > 170) return;
  int b = (int)((c.z - 0.5f) * 3.0f);
  if (b < 0) b = 0;
  uint32_t col = RIDER_COL[i];
  float z = c.z - 0.3f;
  /* (ajoutés du plus proche au plus loin : dans un tiroir, le dernier ajouté passe dessous) */
  if (i == 0 && q->state == R_RACE && game_state != G_TITLE) { /* une flèche au-dessus du joueur */
    V3 t[3] = {v3(c.x - 0.22f, c.y + 1.55f, z), v3(c.x + 0.22f, c.y + 1.55f, z), v3(c.x, c.y + 1.25f, z)};
    add_poly_b(t, 3, rgb(0xFFFFFF), 255, b);
  }
  disc(v3(c.x, c.y + 0.93f, z), 0.17f, 0.08f, 6, rgb(HAIR[i & 3]), 255, b);           /* cheveux */
  disc(v3(c.x, c.y + 0.80f, z), 0.19f, 0.19f, 8, rgb(SKIN[(i * 3) & 3]), 255, b);     /* tête */
  disc(v3(c.x, c.y + 0.80f, z), 0.23f, 0.23f, 8, rgb(0x3A2A2A), 255, b);              /* contour */
  disc(v3(c.x, c.y + 0.42f, z), 0.25f, 0.30f, 8, rgb(mix(col, 0xFFFFFF, 0.75f)), 255, b); /* t-shirt */
  disc(v3(c.x, c.y + 0.42f, z), 0.29f, 0.34f, 8, rgb(0x3A2A2A), 255, b);
  disc(v3(c.x, c.y + 0.06f, z), 0.34f, 0.12f, 8, rgb(0x1C6E8A), 255, b);              /* trou de la bouée */
  disc(v3(c.x, c.y + 0.12f, z), 0.58f, 0.13f, 8, rgb(mix(col, 0xFFFFFF, 0.5f)), 255, b); /* reflet */
  disc(v3(c.x, c.y, z), 0.80f, 0.36f, 8, rgb(col), 255, b);                           /* bouée */
  disc(v3(c.x, c.y - 0.02f, z), 0.86f, 0.42f, 8, rgb(mix(col, 0x000000, 0.55f)), 255, b);
  if (in_water) disc(v3(c.x, c.y - 0.12f, z + 0.1f), 1.25f, 0.30f, 8, rgb(0xFFFFFF), 120, b); /* éclaboussure */
  else if (!q->fly) disc(v3(c.x, c.y - 0.28f, z + 0.1f), 0.90f, 0.22f, 8, rgb(0x0A2A40), 90, b); /* ombre */
}

static void build_scene(float t_anim) {
  npoly = 0;
  for (int i = 0; i < NBUCKET; i++) bucket[i] = -1;
  for (int j = 0; j < NANG; j++) sin_a[j] = sinf(ANG[j]), cos_a[j] = cosf(ANG[j]);
  int s0 = (int)R[0].s - 4;
  if (R[0].fly || R[0].state != R_RACE) s0 = nearest_sample(R[0].p) - 10;
  if (s0 < 0) s0 = 0;
  int s1 = s0 + VIEW_AHEAD + 4;
  if (s1 > T.n - 1) s1 = T.n - 1;
  int flow = (int)(t_anim * 14);
  int cur = 0, have = 0, prev_i = 0;
  V3 pf = v3(0, 0, 1), pr = v3(1, 0, 0), pu = v3(0, 1, 0);
  for (int i = s0; i <= s1;) {
    V3 f, r, u, c = tpos(i);
    frame_i(i, &f, &r, &u);
    for (int j = 0; j < NANG; j++) ring[cur][j] = to_cam(add(c, mul(add(mul(r, sin_a[j]), mul(u, -cos_a[j])), TUBE_R)));
    if (have) {
      /* l'éclairage de chaque ruban, dedans et dehors */
      for (int j = 0; j < STRIPS; j++) {
        float a = 0.5f * (ANG[j] + ANG[j + 1]);
        V3 n_in = add(mul(pr, -sinf(a)), mul(pu, cosf(a)));
        float d = dot(n_in, sun_dir);
        light_in[j] = 0.66f + 0.36f * (d > 0 ? d : 0) + 0.14f * cosf(a); /* les flancs plus sombres que le fond */
        light_out[j] = 0.80f + 0.30f * (-d > 0 ? -d : 0);
      }
      const uint32_t *pal = PAL[T.pal[prev_i]];
      V3 mid = ring[cur][STRIPS / 2];
      for (int j = 0; j < STRIPS; j++) {
        V3 q[4] = {ring[cur ^ 1][j], ring[cur ^ 1][j + 1], ring[cur][j + 1], ring[cur][j]};
        /* vu de l'intérieur ou de l'extérieur ? (la normale intérieure vers la caméra) */
        V3 e1 = sub(q[1], q[0]), e2 = sub(q[3], q[0]), nn = cross(e1, e2);
        int inside = dot(nn, q[0]) > 0;
        uint32_t base;
        float k;
        if (j == 0 || j == STRIPS - 1) base = 0xFFFFFF, k = inside ? 1.0f : 0.92f; /* le rebord */
        else if (!inside) base = 0xEEF3F8, k = light_out[j];
        else if (j == STRIPS / 2 - 1 || j == STRIPS / 2) {                     /* l'eau */
          int streak = ((prev_i + flow) % 9) == 0 && (j + prev_i) % 2 == 0;
          base = streak ? 0xF2FFFF : mix(0x7FDDF5, pal[0], 0.12f), k = 0.95f + 0.1f * light_in[j];
        } else base = (prev_i / 4) & 1 ? pal[1] : pal[0], k = light_in[j];
        add_poly(q, 4, fogged(base, k, mid.z));
      }
      /* un pilier tous les 18 m */
      if (prev_i % 18 == 0 && T.py[prev_i] > TUBE_R + 1) {
        V3 bot = add(tpos(prev_i), mul(pu, -TUBE_R)), side = mul(cam_r, 0.22f);
        V3 base_pt = v3(bot.x, 0, bot.z);
        V3 q[4] = {to_cam(sub(bot, side)), to_cam(add(bot, side)), to_cam(add(base_pt, side)), to_cam(sub(base_pt, side))};
        add_poly(q, 4, fogged(0xDCE6EE, 0.95f, q[0].z));
      }
    }
    have = 1;
    prev_i = i;
    pf = f, pr = r, pu = u;
    cur ^= 1;
    i += i - s0 < 30 ? 1 : i - s0 < 70 ? 2 : 3;
  }
  (void)pf;
  /* la piscine : l'eau puis la plage (dans le même tiroir, la plage passe dessous) */
  {
    V3 pv[8], dv[8];
    for (int k = 0; k < 8; k++) {
      float a = k * 6.2831853f / 8;
      pv[k] = to_cam(add(pool_c, v3(cosf(a) * POOL_R, 0.05f, sinf(a) * POOL_R)));
      dv[k] = to_cam(add(pool_c, v3(cosf(a) * (POOL_R + 2.5f), 0.04f, sinf(a) * (POOL_R + 2.5f))));
    }
    V3 cc = to_cam(pool_c);
    int b = (int)(cc.z * 3);
    if (b < 0) b = 0;
    add_poly_b(pv, 8, fogged(0x7CE8F4, 1, cc.z), 255, b);
    add_poly_b(dv, 8, fogged(0xFFFFFF, 0.97f, cc.z), 255, b);
  }
  /* les îles au loin */
  for (int k = 0; k < NISLE; k++) {
    V3 ic = to_cam(v3(isle[k].x, 0, isle[k].z));
    if (ic.z < 20) continue;
    float rr = isle[k].r;
    V3 hill[8];
    for (int j = 0; j < 8; j++) {
      float a = 3.14159265f * j / 7;
      hill[j] = v3(ic.x + cosf(a) * rr, ic.y + sinf(a) * rr * 0.32f, ic.z);
    }
    add_poly_b(hill, 8, fogged(0x3E9F6E, 1, ic.z * 0.7f), 255, NBUCKET - 2);
    V3 sand[4] = {v3(ic.x - rr * 1.15f, ic.y + 1.5f, ic.z), v3(ic.x + rr * 1.15f, ic.y + 1.5f, ic.z),
                  v3(ic.x + rr * 1.25f, ic.y, ic.z), v3(ic.x - rr * 1.25f, ic.y, ic.z)};
    add_poly_b(sand, 4, fogged(0xF2DDB0, 1, ic.z * 0.7f), 255, NBUCKET - 2);
  }
  for (int i = NR - 1; i >= 0; i--) rider_draw(i);
}

/* ---------- le texte (Geist) ---------- */
#include "font_data.h"
static const SGlyph *glyph(const SFont *f, unsigned code) {
  for (int i = 0; i < f->n; i++)
    if (f->g[i].code == code) return &f->g[i];
  return 0;
}
static unsigned next_code(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  unsigned c = *p++;
  if (c >= 0xC0 && (*p & 0xC0) == 0x80) c = ((c & 0x1F) << 6) | (*p++ & 0x3F);
  *s = (const char *)p;
  return c;
}
static int text_w(const SFont *f, const char *s) {
  int w = 0;
  while (*s) {
    const SGlyph *g = glyph(f, next_code(&s));
    if (g) w += g->adv;
  }
  return w;
}
/* x < 0 : centré ; y : le haut de la ligne */
static int text_at(const SFont *f, const char *s, int x, int y, uint16_t col) {
  int w = text_w(f, s);
  if (x < 0) x = (W - w) / 2;
  if (y + f->height <= band_y || y >= band_y + BAND) return w;
  while (*s) {
    const SGlyph *g = glyph(f, next_code(&s));
    if (!g) continue;
    const uint8_t *bits = f->bits + g->off;
    for (int r = 0; r < g->h; r++) {
      int yy = y + g->y + r - band_y;
      if (yy < 0 || yy >= BAND) continue;
      uint16_t *row = band + yy * W;
      for (int k = 0; k < g->w; k++) {
        int xx = x + g->x + k, i = r * g->w + k;
        if ((unsigned)xx >= W) continue;
        int v = i & 1 ? bits[i >> 1] & 15 : bits[i >> 1] >> 4;
        if (v) row[xx] = v == 15 ? col : blend(row[xx], col, v * 17);
      }
    }
    x += g->adv;
  }
  return w;
}
static int text_sh(const SFont *f, const char *s, int x, int y, uint16_t col) { /* avec une ombre douce */
  if (x < 0) x = (W - text_w(f, s)) / 2;
  text_at(f, s, x + 1, y + 2, rgb(0x0B2238));
  return text_at(f, s, x, y, col);
}
/* rectangle arrondi, opaque (alpha 256) ou mélangé */
static void rrect(int x, int y, int w, int h, int r, uint16_t c, int alpha) {
  for (int yy = y; yy < y + h; yy++) {
    if (yy < band_y || yy >= band_y + BAND) continue;
    int d = yy - y < r ? r - (yy - y) : yy >= y + h - r ? yy - (y + h - r) + 1 : 0, in = 0;
    if (d) in = r - (int)sqrtf((float)(r * r - (d - 0.5f) * (d - 0.5f)));
    uint16_t *row = band + (yy - band_y) * W;
    for (int xx = x + in < 0 ? 0 : x + in; xx < x + w - in && xx < W; xx++) row[xx] = alpha >= 256 ? c : blend(row[xx], c, alpha);
  }
}
static void circle(int cx, int cy, int r, uint16_t c, int alpha) {
  for (int yy = cy - r; yy <= cy + r; yy++) {
    if (yy < band_y || yy >= band_y + BAND) continue;
    int dx = (int)sqrtf((float)(r * r - (yy - cy) * (yy - cy)));
    uint16_t *row = band + (yy - band_y) * W;
    for (int xx = cx - dx < 0 ? 0 : cx - dx; xx <= cx + dx && xx < W; xx++) row[xx] = alpha >= 256 ? c : blend(row[xx], c, alpha);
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

/* ---------- le ciel ---------- */
#define NCLOUD 6
static const float CLOUD[NCLOUD][3] = {{0.3f, 0.10f, 1.0f}, {1.2f, 0.16f, 0.8f}, {2.3f, 0.08f, 1.2f},
                                       {3.4f, 0.13f, 0.9f}, {4.4f, 0.09f, 1.1f}, {5.5f, 0.15f, 0.8f}};
static float horizon_y;
static uint16_t sky_row[H];
static int sun_x, sun_y, sun_on, cloud_x[NCLOUD], cloud_y[NCLOUD], cloud_s[NCLOUD], cloud_on[NCLOUD];
static int frames;

static int project_dir(V3 d, int *x, int *y) { /* une direction à l'infini */
  float cx = dot(d, cam_r), cy = dot(d, cam_u), cz = dot(d, cam_f);
  if (cz < 0.05f) return 0;
  *x = (int)(W / 2 + FOCAL * cx / cz), *y = (int)(H / 2 - FOCAL * cy / cz);
  return 1;
}
static void sky_setup(void) {
  V3 far = add(cam, mul(norm(v3(cam_f.x, 0, cam_f.z)), 4000));
  far.y = 0;
  V3 fc = to_cam(far);
  horizon_y = fc.z > 1 ? H / 2 - FOCAL * fc.y / fc.z : -1000;
  for (int y = 0; y < H; y++) {
    float d = y - horizon_y;
    uint32_t c;
    if (d < 0) c = mix(0x5DB8F2, 0xFFF0DA, clampf(1 + d / 170, 0, 1));
    else if (d < 3) c = 0xE8F6F6;
    else c = mix(0x48C6DA, 0x0D6FA6, clampf((d - 3) / 120, 0, 1));
    sky_row[y] = rgb(c);
  }
  sun_on = project_dir(sun_dir, &sun_x, &sun_y);
  for (int k = 0; k < NCLOUD; k++) {
    float az = CLOUD[k][0], el = CLOUD[k][1];
    V3 d = norm(v3(sinf(az) * cosf(el), sinf(el), cosf(az) * cosf(el)));
    cloud_on[k] = project_dir(d, &cloud_x[k], &cloud_y[k]);
    cloud_s[k] = (int)(14 * CLOUD[k][2]);
  }
}
static void sky_band(void) {
  for (int y = 0; y < BAND; y++) {
    uint16_t c = sky_row[band_y + y], *row = band + y * W;
    for (int x = 0; x < W; x++) row[x] = c;
  }
  if (sun_on && sun_y < horizon_y + 8) {
    circle(sun_x, sun_y, 34, rgb(0xFFF3C4), 70);
    circle(sun_x, sun_y, 22, rgb(0xFFF6D6), 120);
    circle(sun_x, sun_y, 14, rgb(0xFFFDF2), 256);
  }
  for (int k = 0; k < NCLOUD; k++) {
    if (!cloud_on[k] || cloud_y[k] > horizon_y) continue;
    int x = cloud_x[k], y = cloud_y[k], s = cloud_s[k];
    if (x < -4 * s || x > W + 4 * s) continue;
    uint16_t c = rgb(0xFFFFFF);
    circle(x - s, y + s / 3, s * 2 / 3, c, 210);
    circle(x + s, y + s / 3, s * 3 / 4, c, 210);
    circle(x, y, s, c, 230);
    rrect(x - 2 * s, y + s / 3, 4 * s, s * 2 / 3 + 1, s / 3, c, 210);
  }
}

/* ---------- l'interface ---------- */
static const SFont *const FS = &FONT_S, *const FM = &FONT_M, *const FL = &FONT_L;
#define NAVY 0x0F2A44
static void bolt(int x, int y, uint16_t c) { /* un éclair (turbo) */
  static const int8_t P[][2] = {{4, 0}, {0, 7}, {3, 7}, {2, 12}, {7, 4}, {4, 4}, {5, 0}};
  for (int yy = 0; yy < 13; yy++) {
    if (y + yy < band_y || y + yy >= band_y + BAND) continue;
    for (int xx = 0; xx < 8; xx++) {
      int in = 0;
      for (int i = 0, j = 6; i < 7; j = i++) {
        float yi = P[i][1], yj = P[j][1], xi = P[i][0], xj = P[j][0];
        if ((yi > yy + 0.5f) != (yj > yy + 0.5f) && xx + 0.5f < (xj - xi) * (yy + 0.5f - yi) / (yj - yi) + xi) in = !in;
      }
      if (in && x + xx >= 0 && x + xx < W) band[(y + yy - band_y) * W + x + xx] = c;
    }
  }
}
static void hud(void) {
  char b[32], t[8];
  if (game_state == G_TITLE) {
    rrect(-20, 20, W + 40, 104, 0, rgb(NAVY), 150);
    text_sh(FL, "SPLASH", -1, 30, rgb(0xFFFFFF));
    text_sh(FM, "La course de bouées", -1, 80, rgb(0xBFE9FF));
    rrect(98, 104, 124, 32, 16, rgb(0x0B2238), 120);
    rrect(96, 100, 128, 32, 16, rgb(0xFFD23F), 256);
    text_at(FM, "OK  Jouer", -1, 107, rgb(0x2A1A00));
    rrect(40, 190, 240, 42, 12, rgb(NAVY), 150);
    text_at(FS, "Flèches : se pencher     OK : turbo", -1, 195, rgb(0xFFFFFF));
    text_at(FS, "Dans les spirales, saute pour couper !", -1, 213, rgb(0xBFE9FF));
    return;
  }
  /* la place */
  int pl = game_state == G_END && place_shown ? place_shown : player_place();
  rrect(6, 6, 74, 46, 12, rgb(NAVY), 150);
  num(b, pl);
  int w = text_sh(FL, b, 14, 6, rgb(0xFFFFFF));
  text_at(FM, pl == 1 ? "er" : "e", 14 + w + 1, 10, rgb(0xFFFFFF));
  num(t, NR);
  strcpy(b, "/"), strcat(b, t);
  text_at(FS, b, 14 + w + 2, 32, rgb(0xBFE9FF));
  /* l'avancement */
  rrect(96, 12, 128, 8, 4, rgb(NAVY), 130);
  float me = R[0].state == R_DONE ? 1 : clampf(R[0].s / (T.n - 1), 0, 1);
  rrect(96, 12, 8 + (int)(120 * me), 8, 4, rgb(0xFFD23F), 256);
  for (int i = NR - 1; i >= 1; i--) {
    float s = R[i].state == R_DONE ? 1 : clampf(R[i].s / (T.n - 1), 0, 1);
    if (R[i].state == R_OUT) continue;
    circle(100 + (int)(120 * s), 16, 3, rgb(RIDER_COL[i]), 256);
  }
  circle(100 + (int)(120 * me), 16, 6, rgb(0xFFFFFF), 256);
  circle(100 + (int)(120 * me), 16, 4, rgb(RIDER_COL[0]), 256);
  /* les turbos */
  rrect(W - 62, 6, 56, 26, 13, rgb(NAVY), 150);
  for (int k = 0; k < 2; k++) bolt(W - 52 + k * 14, 13, k < R[0].turbo ? rgb(0xFFD23F) : rgb(0x5A6B7C));
  text_at(FS, "OK", W - 26, 11, rgb(0xBFE9FF));
  if (R[0].boost > 0) /* des traits de vitesse */
    for (int k = 0; k < 10; k++) {
      uint32_t h = (uint32_t)(k * 2654435761u + frames * 40503u);
      int y = 40 + (int)(h % 180), x = (h >> 8) & 1 ? 0 : W - 60, len = 30 + (int)((h >> 12) % 30);
      rrect(x + ((h >> 8) & 1 ? 0 : 60 - len), y, len, 2, 1, rgb(0xFFFFFF), 150);
    }
  if (game_state == G_COUNT) {
    num(b, countdown_f / 30 + 1);
    circle(W / 2, 100, 34, rgb(NAVY), 170);
    text_sh(FL, b, -1, 74, rgb(0xFFD23F));
  } else if (game_state == G_RACE && race_time < 0.8f) {
    rrect(W / 2 - 60, 74, 120, 52, 26, rgb(NAVY), 170);
    text_sh(FL, "GO!", -1, 78, rgb(0xFFD23F));
  } else if (game_state == G_RACE && R[0].fly && R[0].state == R_RACE) {
    rrect(W / 2 - 50, 60, 100, 26, 13, rgb(NAVY), 150);
    text_at(FM, "En l'air !", -1, 64, rgb(0xFFFFFF));
  }
  if (game_state == G_END) {
    rrect(42, 52, 236, 130, 18, rgb(0x0B2238), 110);
    rrect(40, 48, 240, 130, 18, rgb(0xFFFFFF), 240);
    if (place_shown) {
      num(b, place_shown);
      int tw = text_w(FL, b) + text_w(FM, place_shown == 1 ? "er" : "e"), x = (W - tw) / 2;
      int ww = text_at(FL, b, x, 56, rgb(place_shown == 1 ? 0xF2A900 : NAVY));
      text_at(FM, place_shown == 1 ? "er" : "e", x + ww + 1, 60, rgb(place_shown == 1 ? 0xF2A900 : NAVY));
      text_at(FM, place_shown == 1 ? "Victoire !" : place_shown <= 3 ? "Sur le podium !" : "Presque !", -1, 106,
              rgb(0x2A3B4C));
    } else {
      text_at(FL, "PLOUF", -1, 56, rgb(0x1C8FD0));
      text_at(FM, "Tombé à l'eau", -1, 106, rgb(0x2A3B4C));
    }
    if (end_t > 30) {
      rrect(60, 138, 96, 28, 14, rgb(0xFFD23F), 256);
      text_at(FS, "OK  Rejouer", 60 + (96 - text_w(FS, "OK  Rejouer")) / 2, 144, rgb(0x2A1A00));
      rrect(164, 138, 96, 28, 14, rgb(0xE3EAF1), 256);
      text_at(FS, "Retour  Menu", 164 + (96 - text_w(FS, "Retour  Menu")) / 2, 144, rgb(0x2A3B4C));
    }
  }
}

static void render(void) {
  camera_update();
  sun_dir = norm(v3(-0.35f, 0.32f, 1.0f));
  haze_col = 0xEAF3F2;
  sky_setup();
  build_scene(race_time + frames * 0.01f);
  for (band_y = 0; band_y < H; band_y += BAND) {
    sky_band();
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
