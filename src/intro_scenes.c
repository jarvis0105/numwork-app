/* Les six autres intros de Nova, dans le style du papillon (inclus par intro.c : mêmes points 3D, même lumière,
 * mêmes caractères). Chaque scène dure jusqu'à 8,95 s ; Nova enchaîne alors en fondu sur l'œuvre du thème.
 *   Méduse   : assemblage, nage, dissolution          Galaxie : explosion en spirale, puis un trou noir l'absorbe
 *   Cœur     : pulsation, battement, dispersion en mots  Planète : poussière, formation des anneaux, ombre
 *   ADN      : double hélice, rotation, ouverture      Carpe koï : bulles, nage circulaire, dissolution
 * Repère : x à droite, y en haut, z vers nous ; l'écran montre à peu près x dans [-2,2 ; 2,2], y dans [-1,6 ; 1,6]. */

/* un point : position, normale, couleur ; vol = il part en lettres ; glow : il brille de lui-même */
static void pt(Mem *M, float x, float y, float z, float nx, float ny, float nz, float r, float g, float b, float fade, int vol,
               uint32_t id, float glow) {
  float p[3] = {x, y, z}, n[3] = {nx, ny, nz}, c[3] = {r, g, b};
  point(M, p, n, c, 1.0f, fade, vol, hash(id * 5 + 11) % 10000, glow);
}
static inline float lerpf(float a, float b, float k) { return a + (b - a) * k; }

/* ---------- Méduse ---------- */
static void jellyfish(Mem *M, float t) {
  float build = ss(1.0f, 3.0f, t), dis = ss(7.3f, 8.9f, t);
  float pulse = 0.5f + 0.5f * sinf((t - 3.0f) * 2.6f) * ss(2.8f, 3.4f, t); /* la cloche se contracte et se relâche */
  float rise = 0.18f * sinf((t - 3) * 0.9f) * ss(3.0f, 4.0f, t) + 0.25f * ss(3.0f, 8.9f, t);
  Rot R = rot(0.6f * sinf(t * 0.5f), 0.25f, 0.12f * sinf(t * 0.8f));
  uint32_t id = 0;
  /* la cloche : un dôme large, son bord se replie et ondule */
  for (int i = 0; i < 24; i++)
    for (int j = 0; j < 48; j++, id++) {
      float th = (float)i / 23 * 1.75f, ph = 2 * PI * j / 48;
      float rr = 0.95f * sinf(fminf(th, 1.5708f)) * (1 - 0.2f * pulse) * (1 + 0.05f * sinf(ph * 8 + t * 3) * (th > 1.3f));
      float yy = 0.5f * cosf(th) * (1 + 0.15f * pulse) + 0.45f;
      float P[3] = {rr * cosf(ph), yy, rr * sinf(ph)}, N[3] = {sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)};
      apply(&R, P), apply(&R, N);
      /* assemblage : chaque point arrive d'un nuage autour */
      float a = clampf(build * 1.6f - h01(id) * 0.6f, 0, 1), d = 1 - a * a * (3 - 2 * a);
      float x = P[0] + hgauss(id * 3 + 1) * 1.6f * d + hgauss(id * 3 + 4) * 0.9f * dis;
      float y = P[1] + rise + hgauss(id * 3 + 2) * 1.2f * d + 0.6f * dis * h01(id + 9);
      float z = P[2] + hgauss(id * 3 + 3) * 1.0f * d;
      float k = clampf((float)i / 20, 0, 1); /* du rose au sommet au cyan sur le bord */
      float fade = (0.25f + 0.75f * a) * (1 - dis * (h01(id + 17) < dis ? 1 : 0.3f));
      pt(M, x, y, z, N[0], N[1], N[2], lerpf(0.95f, 0.30f, k), lerpf(0.35f, 0.85f, k), lerpf(0.85f, 1.0f, k), fade,
         dis > 0.3f && h01(id + 5) < dis, id, k > 0.9f ? 0.6f : 0.1f);
    }
  /* les tentacules : 10 fils fins depuis le bord, qui s'écartent, et 4 bras plus épais au centre */
  for (int f = 0; f < 14; f++) {
    int arm = f >= 10;
    float ph = arm ? 2 * PI * (f - 10) / 4 + 0.4f : 2 * PI * f / 10, r0 = arm ? 0.18f : 0.85f, len = arm ? 1.1f : 1.7f;
    for (int s2 = 0; s2 < 44; s2++, id++) {
      float u = (float)s2 / 43, lag = t * 2.6f - u * 5.5f + f * 0.7f;
      float rr = r0 * (1 - 0.2f * pulse) * (1 + (arm ? -0.3f : 0.25f) * u) + 0.22f * u * sinf(lag);
      float P[3] = {rr * cosf(ph) + 0.25f * u * u * sinf(lag * 0.7f), 0.4f - u * len * (0.9f + 0.15f * pulse), rr * sinf(ph)};
      apply(&R, P);
      float a = clampf(build * 1.4f - 0.3f - u * 0.4f, 0, 1), fade = a * (1 - u * 0.5f) * (1 - dis * 0.9f);
      float x = P[0] + hgauss(id * 3 + 4) * dis * 0.8f, y = P[1] + rise + dis * 0.5f * u, z = P[2];
      pt(M, x, y, z, cosf(ph), 0.3f, sinf(ph), arm ? 0.95f : 0.55f, arm ? 0.55f : 0.78f, 1.0f, fade, dis > 0.4f && h01(id) < dis, id,
         arm ? 0.2f : 0.45f);
    }
  }
}

/* ---------- Galaxie ---------- */
static void galaxy(Mem *M, float t) {
  float bang = ss(1.0f, 1.6f, t), grow = ss(1.3f, 4.2f, t), hole = ss(4.8f, 5.8f, t), suck = ss(5.2f, 8.9f, t);
  Rot R = rot(0.3f * t, 1.05f, 0.25f);
  uint32_t id = 0;
  for (int k = 0; k < 2200; k++, id++) {
    float arm = (float)(k % 3), rad = 0.08f + 1.9f * powf(h01(id + 1), 0.7f);
    float spin = t * 0.9f + suck * suck * 7.0f / (0.3f + rad); /* le trou noir fait tourner l'intérieur de plus en plus vite */
    float r = rad * grow * (1 - suck * suck * clampf(1.4f - rad * 0.4f + suck, 0, 1)); /* aspiré vers le centre */
    float ang = arm * 2 * PI / 3 + rad * 2.3f + spin + hgauss(id + 2) * 0.25f;
    float P[3] = {r * cosf(ang), hgauss(id + 3) * 0.05f * (1 + rad), r * sinf(ang)};
    apply(&R, P);
    float hr = 0.16f * hole; /* l'horizon : ce qui y entre disparaît */
    if (r < hr) continue;
    float warm = clampf(1 - rad / 0.7f, 0, 1), heat = suck * clampf(1 - (r - hr) / 0.5f, 0, 1);
    float cr = lerpf(0.45f, 1.0f, warm) + heat, cg = lerpf(0.55f, 0.9f, warm) + heat * 0.5f, cb = lerpf(1.0f, 0.65f, warm);
    float fade = bang * (0.5f + 0.5f * h01(id + 7));
    pt(M, P[0], P[1], P[2], 0, 0, 1, cr, cg, cb, fade, suck > 0.6f && h01(id + 4) < suck - 0.5f, id, 0.5f + heat);
  }
  /* le premier éclat, au centre */
  if (t < 2.2f)
    for (int k = 0; k < 160; k++, id++) {
      float rr = 0.15f * h01(id) * (1 + 3 * bang), a = 2 * PI * h01(id + 1), b = PI * h01(id + 2);
      pt(M, rr * cosf(a) * sinf(b), rr * cosf(b), rr * sinf(a) * sinf(b), 0, 0, 1, 1, 0.95f, 0.8f, 1 - ss(1.6f, 2.2f, t), 0, id, 1);
    }
  /* le disque d'accrétion autour du trou noir */
  if (hole > 0)
    for (int k = 0; k < 260; k++, id++) {
      float a = 2 * PI * k / 260 + t * 5, rr = 0.2f + 0.05f * h01(id);
      float P[3] = {rr * cosf(a), 0, rr * sinf(a)};
      apply(&R, P);
      pt(M, P[0], P[1], P[2], 0, 0, 1, 1.0f, 0.6f, 0.2f, hole, 0, id, 1);
    }
}

/* ---------- Cœur ---------- */
static void heart(Mem *M, float t) {
  float appear = ss(1.0f, 2.3f, t), burst = ss(6.6f, 8.9f, t);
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

/* ---------- ADN ---------- */
static void dna(Mem *M, float t) {
  float build = ss(1.0f, 2.8f, t), open = ss(6.0f, 8.9f, t);
  Rot R = rot(0.2f * sinf(t * 0.4f), 0.35f, 0.18f);
  uint32_t id = 0;
  for (int s = 0; s < 120; s++) {
    float x = -2.0f + 4.0f * s / 119; /* l'axe, de gauche à droite */
    if ((float)s / 119 > build * 1.05f) break;
    float th = x * 3.3f + t * 1.8f, sep = clampf(open * 2.2f - (2.0f - x) / 4.0f * 1.2f, 0, 1); /* ça s'ouvre depuis la droite */
    float rr = 0.40f + 0.35f * sep;
    for (int b = 0; b < 2; b++) { /* les deux brins : des perles */
      float a = th + b * PI, drift = (b ? 1 : -1) * 0.45f * sep * sep;
      for (int q = 0; q < 6; q++, id++) {
        float o = 2 * PI * q / 6, rp = 0.055f;
        float P[3] = {x, rr * cosf(a) + rp * cosf(o) + drift, rr * sinf(a) + rp * sinf(o)}, N[3] = {0, cosf(a) + cosf(o), sinf(a) + sinf(o)};
        apply(&R, P), apply(&R, N);
        pt(M, P[0], P[1], P[2], N[0], N[1], N[2], b ? 0.95f : 0.25f, b ? 0.35f : 0.55f, b ? 0.75f : 1.0f, 1, open > 0.7f && h01(id) < open - 0.6f,
           id, 0.1f);
      }
    }
    if (s % 4) continue;
    for (int q = 0; q < 14; q++, id++) { /* les barreaux : deux moitiés (A-T, C-G), qui se séparent à l'ouverture */
      float u = -1 + 2.0f * q / 13, half = u < 0 ? -1 : 1;
      float gap = sep * 0.6f * half, uu = u * (1 - 0.15f * sep);
      float P[3] = {x, rr * uu * cosf(th) + gap, rr * uu * sinf(th)};
      apply(&R, P);
      int pair = (s / 4) % 4;
      float cr = pair < 2 ? 1.0f : 0.3f, cg = pair < 2 ? (half < 0 ? 0.75f : 0.5f) : (half < 0 ? 0.95f : 0.8f), cb = pair < 2 ? 0.25f : 0.6f;
      pt(M, P[0], P[1], P[2], 0, 0, 1, cr, cg, cb, 0.9f, 0, id, 0.15f);
    }
  }
}

/* ---------- Carpe koï ---------- */
static void koi(Mem *M, float t) {
  float appear = ss(1.4f, 2.6f, t), dis = ss(7.3f, 8.9f, t);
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
