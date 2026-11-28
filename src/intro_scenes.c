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
  float form = ss(1.0f, 3.4f, t), rings = ss(3.0f, 6.2f, t);
  Rot R = rot(0.15f * t, 0.42f, -0.28f);
  float L[3] = {M->LN[0], M->LN[1], M->LN[2]};
  uint32_t id = 0;
  /* la poussière se rassemble en une sphère à bandes */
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
    float lum = shadow ? 0.18f : 1.0f, fade = ss(2.6f, 3.8f, t) * (0.5f + 0.5f * h01(id + 5));
    pt(M, P[0], P[1], P[2], 0, 1, 0.2f, 0.85f * lum, 0.78f * lum, 0.62f * lum, fade, 0, id, shadow ? 0 : 0.2f);
  }
}

/* ---------- Carpe koï ---------- */
static void koi(Mem *M, float t) {
  float appear = ss(1.4f, 2.6f, t), dis = 0; /* (elles nagent sans fin : plus de dissolution) */
  Rot R = rot(0, 0.85f, 0); /* le bassin vu de haut, un peu de biais */
  uint32_t id = 0;
  for (int fish = 0; fish < 2; fish++) { /* deux carpes qui se poursuivent (kohaku et ogon) */
    float alpha = (t - 1.4f) * 1.1f + fish * PI, RC = 1.05f;
    for (int s = 0; s < 48; s++) {
      float u = (float)s / 47; /* de la tête (0) à la queue (1) */
      float a = alpha - u * 1.35f, wave = 0.14f * sinf(u * 5 - t * 6 + fish) * u * u;
      float rc = RC + wave, cx = rc * cosf(a), cz = rc * sinf(a), tx = -sinf(a), tz = cosf(a);
      float rad = u < 0.22f ? 0.27f * sqrtf(u / 0.22f * 0.9f + 0.1f) : 0.27f * (1 - (u - 0.22f) / 0.78f * 0.8f);
      for (int q = 0; q < 14; q++, id++) {
        float o = 2 * PI * q / 14, ny = sinf(o), ns = cosf(o);
        float P[3] = {cx + tz * ns * rad, ny * rad * 0.7f, cz - tx * ns * rad}, N[3] = {tz * ns, ny, -tx * ns};
        apply(&R, P), apply(&R, N);
        int spot = h01((uint32_t)(s / 6) * 7 + (uint32_t)(q / 4) + fish * 101) < 0.5f && u > 0.06f;
        float cr = fish ? 1.0f : (spot ? 1.0f : 0.96f), cg = fish ? 0.78f : (spot ? 0.36f : 0.95f), cb = fish ? 0.3f : (spot ? 0.12f : 0.92f);
        float d = clampf(dis * 1.6f - h01(id) * 0.6f, 0, 1);
        pt(M, P[0] + hgauss(id + 1) * 0.4f * d, P[1] + d * 0.9f * h01(id + 2), P[2] + hgauss(id + 3) * 0.4f * d, N[0], N[1], N[2], cr, cg,
           cb, appear * (1 - d * 0.8f), d > 0.3f, id, 0);
      }
    }
    for (int q = 0; q < 120; q++, id++) { /* la queue, en éventail qui bat */
      float a = alpha - 1.35f, fan = (-0.7f + 1.4f * (q % 12) / 11) + 0.35f * sinf(t * 6 + fish), len = 0.04f + 0.36f * (q / 12) / 9.0f;
      float tx = -sinf(a), tz = cosf(a), cx = RC * cosf(a) - tx * len, cz = RC * sinf(a) - tz * len;
      float P[3] = {cx + tz * fan * len, 0, cz - tx * fan * len};
      apply(&R, P);
      pt(M, P[0], P[1], P[2], 0, 1, 0.3f, 1.0f, fish ? 0.8f : 0.55f, fish ? 0.4f : 0.35f, appear * (1 - dis) * 0.9f, dis > 0.3f, id, 0.15f);
    }
  }
  /* les bulles : de petits anneaux qui montent */
  for (int b = 0; b < 18; b++)
    for (int q = 0; q < 10; q++, id++) {
      float life = fmodf(t * 0.35f + h01((uint32_t)b * 13), 1.0f), bx = -1.9f + 3.8f * h01((uint32_t)b * 17);
      float by = -1.7f + 3.4f * life, rr = 0.03f + 0.05f * h01((uint32_t)b * 19), o = 2 * PI * q / 10;
      pt(M, bx + rr * cosf(o) + 0.05f * sinf(t * 3 + b), by + rr * sinf(o), 0.6f, cosf(o), sinf(o), 0.6f, 0.75f, 0.9f, 1.0f,
         ss(1.0f, 1.6f, t) * (0.4f + 0.6f * sinf(life * PI)) * (1 - 0.5f * dis), 0, id, 0.5f);
    }
}
