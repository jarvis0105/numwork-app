/* Aperçu PC des intros : écrit des images brutes RGB 320x240 (scène, temps en ms) -> fichier.
   Usage : intro_preview SCENE T1 T2 ... > frames.rgb */
#include <stdio.h>
#include <stdlib.h>
#include <eadk.h>
#include "intro.h"
static unsigned char fb[240][320][3];
void eadk_display_push_rect(eadk_rect_t r, const eadk_color_t *px) {
  for (int y = 0; y < r.height; y++)
    for (int x = 0; x < r.width; x++) {
      eadk_color_t c = px[y * r.width + x];
      unsigned char *p = fb[r.y + y][r.x + x];
      p[0] = ((c >> 11) & 31) * 255 / 31, p[1] = ((c >> 5) & 63) * 255 / 63, p[2] = (c & 31) * 255 / 31;
    }
}
bool eadk_display_wait_for_vblank(void) { return true; }
uint64_t eadk_keyboard_scan(void) { return 0; }
uint64_t eadk_timing_millis(void) { return 0; }
void eadk_timing_msleep(uint32_t ms) { (void)ms; }
int main(int argc, char **argv) {
  void *m = malloc(intro_scratch_size());
  intro_set_scene(atoi(argv[1]));
  intro_init(m);
  int ti = 2;
  for (int t = 0; t <= 8950 && ti < argc; t += 33) {
    intro_frame(m, (float)t);
    while (ti < argc && atoi(argv[ti]) <= t) fwrite(fb, 1, sizeof fb, stdout), ti++;
  }
  fprintf(stderr, "scratch %zu octets\n", intro_scratch_size());
  return 0;
}
