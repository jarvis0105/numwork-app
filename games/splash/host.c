/* Splash sur PC : touches d'un script, temps simulé, captures PPM, résumé de la course.
 *   host [--seed N] [--frames N] [--auto] [--keys "a-b:left,c:ok,..."] [--shots 10,50] [--out DIR] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "splash.h"

static uint16_t fb[SCREEN_W * SCREEN_H];
static uint32_t now_ms;
static int frame, max_frames = 600, nkeys, shots[64], nshots;
static struct { int a, b; uint32_t k; } ks[64];
static const char *out = ".";

uint32_t sp_ms(void) { return now_ms; }
void sp_sleep(uint32_t ms) { now_ms += ms; }
uint32_t sp_keys(void) {
  uint32_t k = 0;
  int f = (int)(now_ms / 33);
  for (int i = 0; i < nkeys; i++)
    if (f >= ks[i].a && f <= ks[i].b) k |= ks[i].k;
  if (frame >= max_frames) k |= K_HOME;
  return k;
}
static void save(int n) {
  char p[512];
  snprintf(p, sizeof p, "%s/shot_%04d.ppm", out, n);
  FILE *f = fopen(p, "wb");
  if (!f) return;
  fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
  for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
    uint16_t c = fb[i];
    unsigned char rgb[3] = {(unsigned char)((c >> 11) * 255 / 31), (unsigned char)(((c >> 5) & 63) * 255 / 63), (unsigned char)((c & 31) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}
void sp_push(int y, int h, const uint16_t *px) {
  memcpy(fb + y * SCREEN_W, px, sizeof(uint16_t) * SCREEN_W * h);
  if (y + h >= SCREEN_H) {
    for (int i = 0; i < nshots; i++)
      if (shots[i] == frame) save(frame);
    frame++;
    now_ms += 33;
    if (frame % 30 == 0 && getenv("TRACE")) {
      SplashInfo s;
      splash_info(&s);
      printf("f %d state %d s %.0f/%.0f v %.1f a %.2f fly %d place %d\n", frame, s.state, s.s, s.len, s.v, s.a, s.fly, s.place);
    }
  }
}
int main(int argc, char **argv) {
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--seed")) splash_seed = (uint32_t)atoi(argv[++i]);
    else if (!strcmp(argv[i], "--frames")) max_frames = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--auto")) splash_autopilot = 1;
    else if (!strcmp(argv[i], "--out")) out = argv[++i];
    else if (!strcmp(argv[i], "--shots")) {
      char *s = argv[++i];
      while (*s && nshots < 64) { shots[nshots++] = (int)strtol(s, &s, 10); if (*s == ',') s++; }
    } else if (!strcmp(argv[i], "--keys")) {
      char *s = argv[++i];
      while (*s && nkeys < 64) {
        int a = (int)strtol(s, &s, 10), b = a + 3;
        if (*s == '-') b = (int)strtol(s + 1, &s, 10);
        s++;
        uint32_t k = !strncmp(s, "left", 4) ? K_LEFT : !strncmp(s, "right", 5) ? K_RIGHT : !strncmp(s, "ok", 2) ? K_OK : !strncmp(s, "back", 4) ? K_BACK : 0;
        ks[nkeys].a = a, ks[nkeys].b = b, ks[nkeys++].k = k;
        while (*s && *s != ',') s++;
        if (*s == ',') s++;
      }
    }
  }
  splash_run();
  SplashInfo s;
  splash_info(&s);
  printf("END state %d place %d finished %d out %d nfinished %d nout %d s %.0f/%.0f time %.1f\n", s.state, s.place, s.finished, s.out,
         s.nfinished, s.nout, s.s, s.len, s.race_time);
  return 0;
}
