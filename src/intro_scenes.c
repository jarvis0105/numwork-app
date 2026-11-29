/* Les autres intros de Nova, dans le style du papillon (inclus par intro.c : mêmes points 3D, même lumière, mêmes
 * caractères). Elles tournent sans fin, jusqu'à une touche : le cœur bat, la planète tourne, les carpes nagent.
 * Repère : x à droite, y en haut, z vers nous ; l'écran montre à peu près x dans [-2,2 ; 2,2], y dans [-1,6 ; 1,6]. */

/* un point : position, normale, couleur ; vol = il part en lettres ; glow : il brille de lui-même */
static void pt(Mem *M, float x, float y, float z, float nx, float ny, float nz, float r, float g, float b, float fade, int vol,
               uint32_t id, float glow) {
  float p[3] = {x, y, z}, n[3] = {nx, ny, nz}, c[3] = {r, g, b};
  point(M, p, n, c, 1.0f, fade, vol, hash(id * 5 + 11) % 10000, glow);
}
static inline float lerpf(float a, float b, float k) { return a + (b - a) * k; }

/* ---------- Cœur ---------- */
static void heart(Mem *M, float t) {
  float appear = ss(1.0f, 2.3f, t), burst = 0; /* (il bat sans fin : plus de dispersion) */
  float ph = fmodf(t * 1.2f, 1.0f); /* « boum-boum » : deux battements rapprochés */
  float beat = expf(-powf((ph - 0.10f) / 0.05f, 2)) + 0.6f * expf(-powf((ph - 0.28f) / 0.05f, 2));
  float sc = (0.075f + 0.012f * beat * ss(2.3f, 2.8f, t)) * (1 + 0.15f * burst);
  Rot R = rot(0.45f * sinf(t * 0.8f), 0.1f, 0);
  uint32_t id = 0;
  for (int i = 0; i < 64; i++)
    for (int j = 0; j < 30; j++, id++) {
      float u = 2 * PI * i / 64, v = -1 + 2.0f * (j + 0.5f) / 30; /* le contour, puis l'épaisseur (bombée) */
      float hx = 16 * powf(sinf(u), 3), hy = 13 * cosf(u) - 5 * cosf(2 * u) - 2 * cosf(3 * u) - cosf(4 * u);
      float w = sqrtf(fmaxf(0, 1 - v * v));
      float P[3] = {hx * w * sc, (hy * w + 2) * sc, v * 7 * sc}, N[3] = {hx * w, hy * w, v * 22};
      apply(&R, P), apply(&R, N);
      /* dispersion : chaque morceau part en lettres, vers l'extérieur et vers le haut */
      float d = clampf(burst * 1.5f - h01(id) * 0.5f, 0, 1);
      float x = P[0] * (1 + 1.6f * d) + hgauss(id + 1) * 0.6f * d, y = P[1] * (1 + 1.2f * d) + 0.8f * d * d, z = P[2] + d;
      float fade = appear * (h01(id + 3) < appear * 1.2f ? 1 : 0) * (1 - 0.6f * d);
      pt(M, x, y, z, N[0], N[1], N[2], 0.95f + 0.05f * beat, 0.18f + 0.1f * beat, 0.30f, fade, d > 0.15f, id, 0.25f * beat);
    }
}

/* ---------- Planète ---------- */
static void planet(Mem *M, float t) {
  float form = 1, rings = 1; /* (déjà formée dès le début : elle tourne, c'est tout) */
  Rot R = rot(0.15f * t, 0.42f, -0.28f);
  float L[3] = {M->LN[0], M->LN[1], M->LN[2]};
  uint32_t id = 0;
  /* une sphère à bandes */
  for (int i = 0; i < 28; i++)
    for (int j = 0; j < 52; j++, id++) {
      float th = PI * (i + 0.5f) / 28, phi = 2 * PI * j / 52 + t * 0.3f;
      float N[3] = {sinf(th) * cosf(phi), cosf(th), sinf(th) * sinf(phi)}, P[3] = {0.72f * N[0], 0.72f * N[1], 0.72f * N[2]};
      apply(&R, P), apply(&R, N);
      float a = clampf(form * 1.5f - h01(id) * 0.5f, 0, 1), d = 1 - a * a * (3 - 2 * a);
      float x = P[0] + hgauss(id * 3 + 1) * 1.8f * d, y = P[1] + hgauss(id * 3 + 2) * 1.2f * d, z = P[2] + hgauss(id * 3 + 3) * d;
      float band = 0.5f + 0.5f * sinf(cosf(th) * 11 + sinf(phi * 2) * 0.4f);
      pt(M, x, y, z, N[0], N[1], N[2], lerpf(0.75f, 0.95f, band), lerpf(0.5f, 0.75f, band), lerpf(0.3f, 0.45f, band), 0.3f + 0.7f * a, 0,
         id, 0);
    }
  /* les anneaux : la poussière s'aplatit dans le plan de l'équateur ; l'ombre de la planète les coupe */
  for (int k = 0; k < 1300; k++, id++) {
    float rr = 1.0f + 0.65f * h01(id + 1), a = 2 * PI * h01(id + 2) + t * (0.9f / rr);
    if (rr > 1.33f && rr < 1.40f) continue; /* une division, comme sur Saturne */
    float flat = rings * rings;
    float P[3] = {rr * cosf(a), hgauss(id + 3) * 0.5f * (1 - flat), rr * sinf(a)};
    apply(&R, P);
    /* dans l'ombre si la planète est entre le point et la lumière */
    float dl = P[0] * L[0] + P[1] * L[1] + P[2] * L[2], q[3] = {P[0] - dl * L[0], P[1] - dl * L[1], P[2] - dl * L[2]};
    int shadow = dl < 0 && q[0] * q[0] + q[1] * q[1] + q[2] * q[2] < 0.72f * 0.72f;
    float lum = shadow ? 0.18f : 1.0f, fade = 0.5f + 0.5f * h01(id + 5);
    pt(M, P[0], P[1], P[2], 0, 1, 0.2f, 0.85f * lum, 0.78f * lum, 0.62f * lum, fade, 0, id, shadow ? 0 : 0.2f);
  }
}

/* ---------- Carpe koï ---------- */
/* Deux carpes enroulées en yin-yang (une bleue, une blanche tachée d'or), chacune avec l'œil de l'autre couleur,
   dans un cercle de points ; le tout grandit depuis un point, puis tourne sans fin. */
static void koi(Mem *M, float t) {
  float grow = ss(0.3f, 2.4f, t), sc = (0.15f + 0.85f * grow) * 1.22f;
  float spin = 0.35f * t, yaw = 0.4f * sinf(t * 0.45f);
  Rot R = rot(yaw, 0.2f * sinf(t * 0.3f), 0);
  uint32_t id = 0;
  for (int fish = 0; fish < 2; fish++) {
    float base = spin + fish * PI;
    for (int s = 0; s < 64; s++) {
      float u = (float)s / 63; /* du nez (0) à la queue (1) : une spirale qui suit le bord du cercle */
      float th = base + 2.0f - u * 3.6f, rc = 0.30f + 0.62f * u;
      float th2 = th - 0.02f, rc2 = 0.30f + 0.62f * (u + 0.016f);
      float wave = 0.06f * sinf(u * 6 - t * 4 + fish * 2) * u * u; /* la nage : la queue ondule */
      float cx = (rc + wave) * cosf(th), cy = (rc + wave) * sinf(th);
      float tx = rc2 * cosf(th2) - cx, ty = rc2 * sinf(th2) - cy, tl = sqrtf(tx * tx + ty * ty) + 1e-6f;
      float nx = -ty / tl, ny = tx / tl; /* dans le plan, perpendiculaire au corps */
      float rad = u < 0.18f ? 0.46f * sqrtf(fmaxf(0, 1 - powf(1 - u / 0.18f, 2))) : 0.46f * powf(1 - (u - 0.18f) / 0.82f, 0.9f) + 0.02f;
      int ring = 18;
      for (int q = 0; q < ring; q++, id++) {
        float o = 2 * PI * q / ring, co = cosf(o), so = sinf(o);
        float P[3] = {(cx + nx * co * rad) * sc, (cy + ny * co * rad) * sc, so * rad * 0.45f * sc};
        float N[3] = {nx * co, ny * co, so * 1.4f};
        apply(&R, P), apply(&R, N);
        /* l'œil : le point du yin-yang, de l'autre couleur */
        float ex = cx + nx * co * rad - 0.45f * cosf(base + 1.14f), ey = cy + ny * co * rad - 0.45f * sinf(base + 1.14f);
        int eye = ex * ex + ey * ey < 0.19f * 0.19f && so > -0.2f;
        int gold = !fish && h01((uint32_t)(s / 7) * 7 + (uint32_t)(q / 5) + 31) < 0.35f && u > 0.25f && so > 0;
        int white = fish ? eye : !eye;
        float cr = white ? (gold ? 0.98f : 0.95f) : 0.22f, cg = white ? (gold ? 0.66f : 0.95f) : 0.42f,
              cb = white ? (gold ? 0.32f : 0.98f) : 1.0f;
        pt(M, P[0], P[1], P[2], N[0], N[1], N[2], cr, cg, cb, grow, 0, id, eye ? 0.5f : 0);
      }
    }
    /* la queue : un éventail qui bat au bout de la spirale ; les nageoires : deux petits éventails près de la tête */
    for (int q = 0; q < 140; q++, id++) {
      int fin = q >= 100;
      float uu = fin ? 0.2f : 1.0f, th = base + 2.0f - uu * 3.6f, rc = 0.30f + 0.62f * uu;
      float k = fin ? (q - 100) % 20 / 19.0f : (q % 14) / 13.0f, len = fin ? 0.05f + 0.15f * ((q - 100) / 20 % 2 ? 1 : 0.6f) : 0.05f + 0.25f * (q / 14) / 6.0f;
      float side = fin ? ((q - 100) / 20 % 2 ? 1.0f : -1.0f) : 0;
      float dir = th - PI / 2 + (fin ? side * 1.3f + 0.4f * (k - 0.5f) : 0.9f * (k - 0.5f) + 0.25f * sinf(t * 4 + fish));
      float ox = rc * cosf(th) + (fin ? side * 0.2f * cosf(th) : 0), oy = rc * sinf(th) + (fin ? side * 0.2f * sinf(th) : 0);
      if (!fin && q >= 98) continue;
      float P[3] = {(ox + len * cosf(dir)) * sc, (oy + len * sinf(dir)) * sc, 0};
      apply(&R, P);
      float w = fish ? 0.9f : 1.0f;
      pt(M, P[0], P[1], P[2], 0, 0, 1, fish ? 0.3f : 1.0f * w, fish ? 0.5f : 0.7f, fish ? 1.0f : 0.4f, grow * 0.9f, 0, id, 0.2f);
    }
  }
  /* le cercle : un anneau de points bleus, un peu scintillants */
  for (int k = 0; k < 90; k++, id++) {
    float a = 2 * PI * k / 90 - spin * 0.5f, rr = 1.2f * sc;
    float P[3] = {rr * cosf(a), rr * sinf(a), 0};
    apply(&R, P);
    float tw = 0.5f + 0.5f * sinf(t * 3 + k * 0.7f);
    pt(M, P[0], P[1], P[2], 0, 0, 1, 0.35f, 0.6f, 1.0f, grow * tw, 2, id, 0.5f);
  }
}
