/* Nova dans un navigateur (aperçu sur téléphone) : WebAssembly. L'écran est un tableau RGB565 que la page recopie
   dans un <canvas> ; les touches arrivent par une file tenue par la page. Les attentes (touche, pause d'animation)
   rendent la main au navigateur grâce à Asyncify (wasm-opt --asyncify) : voir web/numr.js. */
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <eadk.h>
#include "simfont.h"

#define W 320
#define H 240
#define IMPORT(name) __attribute__((import_module("env"), import_name(#name)))
IMPORT(js_wait) void js_wait(int32_t ms, int32_t wake_on_key); /* attend ms (ou une touche) : rend la main */
IMPORT(js_key) int32_t js_key(void);                         /* prochaine touche de la file, -1 si vide */
IMPORT(js_held) uint32_t js_held_lo(void);                   /* touches tenues (bits 0-31, puis 32-63) */
IMPORT(js_held_hi) uint32_t js_held_hi(void);
IMPORT(js_now) double js_now(void);
IMPORT(js_present) void js_present(void);
IMPORT(js_flush) void js_flush(void);
/* l'intro se passe d'un appui : cet appui ne doit pas compter ensuite dans Nova */
void web_intro_done(void) { js_flush(); }

static uint16_t numr_fb[H * W];
__attribute__((export_name("numr_fb"))) void *numr_fb_addr(void) { return numr_fb; }
/* la pile d'Asyncify (sauvegarde des appels en cours pendant une attente) */
static uint32_t async_buf[16384];
__attribute__((export_name("numr_async_buf"))) void *numr_async_buf(void) {
  async_buf[0] = (uint32_t)(uintptr_t)(async_buf + 2);
  async_buf[1] = (uint32_t)(uintptr_t)(async_buf + sizeof async_buf / sizeof async_buf[0]);
  return async_buf;
}

void eadk_display_push_rect_uniform(eadk_rect_t r, eadk_color_t c) {
  for (int y = r.y; y < r.y + r.height; y++)
    for (int x = r.x; x < r.x + r.width; x++)
      if (x >= 0 && x < W && y >= 0 && y < H) numr_fb[y * W + x] = c;
}
void eadk_display_pull_rect(eadk_rect_t r, eadk_color_t *px) { /* (relire l'écran : le texte posé sur du verre) */
  for (int y = 0; y < r.height; y++)
    for (int x = 0; x < r.width; x++) {
      int X = r.x + x, Y = r.y + y;
      px[y * r.width + x] = X >= 0 && X < W && Y >= 0 && Y < H ? numr_fb[Y * W + X] : 0;
    }
}
void eadk_display_push_rect(eadk_rect_t r, const eadk_color_t *px) {
  for (int y = 0; y < r.height; y++)
    for (int x = 0; x < r.width; x++)
      if (r.x + x >= 0 && r.x + x < W && r.y + y >= 0 && r.y + y < H) numr_fb[(r.y + y) * W + r.x + x] = px[y * r.width + x];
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
static uint16_t blend(uint16_t f, uint16_t b, int k) {
  int fr = f >> 11, fg = f >> 5 & 63, fb = f & 31, br = b >> 11, bg = b >> 5 & 63, bb = b & 31;
  return (uint16_t)(((fr * k + br * (255 - k)) / 255) << 11 | ((fg * k + bg * (255 - k)) / 255) << 5 | (fb * k + bb * (255 - k)) / 255);
}
void eadk_display_draw_string(const char *s, eadk_point_t p, bool large, eadk_color_t fg, eadk_color_t bg) {
  int cw = large ? 10 : 7, ch = large ? 18 : 14, x = p.x;
  while (*s) {
    unsigned cp = decode(&s);
    while ((unsigned char)*s == 0xCC || (unsigned char)*s == 0xCD) {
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
        if (X >= 0 && X < W && Y >= 0 && Y < H) numr_fb[Y * W + X] = blend(fg, bg, a[yy * cw + xx]);
      }
    x += cw;
  }
}

static double t0 = -1;
uint64_t eadk_timing_millis(void) {
  if (t0 < 0) t0 = js_now();
  return (uint64_t)(js_now() - t0);
}
void eadk_timing_msleep(uint32_t ms) { js_present(); js_wait((int32_t)ms, 0); }
void eadk_timing_usleep(uint32_t us) { eadk_timing_msleep(us / 1000); }
uint32_t eadk_random(void) { static int s; if (!s) s = 1, srand((unsigned)(js_now() * 1000.0)); return (uint32_t)rand() << 16 ^ (uint32_t)rand(); }
bool eadk_usb_is_plugged(void) { return true; }
eadk_keyboard_state_t eadk_keyboard_scan(void) { return (uint64_t)js_held_hi() << 32 | js_held_lo(); }
bool eadk_display_wait_for_vblank(void) { js_present(); js_wait(30, 0); return true; }
void eadk_backlight_set_brightness(uint8_t b) { (void)b; }
uint8_t eadk_backlight_brightness(void) { return 255; }
/* Une touche, ou « aucune » (216) quand le délai est écoulé. */
eadk_event_t eadk_event_get(int32_t *timeout) {
  js_present();
  int32_t k = js_key();
  if (k >= 0) return (eadk_event_t)k;
  int32_t t = timeout ? *timeout : -1;
  js_wait(t < 0 ? 1 << 30 : t, 1);
  k = js_key();
  if (timeout) *timeout = 0;
  return k >= 0 ? (eadk_event_t)k : (eadk_event_t)216;
}

int numr_main(int argc, char *argv[]);
int web_force_intro; /* « Allumer » sur la page : l'intro joue toujours, même réglée sur Non */
__attribute__((export_name("numr_force_intro"))) void numr_force_intro(void) { web_force_intro = 1; }
__attribute__((export_name("numr_run"))) int numr_run(void) { return numr_main(0, 0); }
