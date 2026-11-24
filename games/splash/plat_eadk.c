/* Splash sur la calculatrice. Dans NumR, main devient rn_splash_main (tools/games.sh). */
#include <eadk.h>
#include "splash.h"

#ifdef SPLASH_STANDALONE /* (appli à part, pour les mesures dans l'émulateur) */
const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Splash";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;
#endif

uint32_t perf_frames __attribute__((used)); /* (lu par l'émulateur de NumPlay) */
#define KEY(k) ((uint64_t)1 << (k))
uint32_t sp_keys(void) {
  uint64_t k = eadk_keyboard_scan();
  uint32_t r = 0;
  if (k & KEY(eadk_key_left)) r |= K_LEFT;
  if (k & KEY(eadk_key_right)) r |= K_RIGHT;
  if (k & KEY(eadk_key_up)) r |= K_UP;
  if (k & KEY(eadk_key_down)) r |= K_DOWN;
  if (k & (KEY(eadk_key_ok) | KEY(eadk_key_exe))) r |= K_OK;
  if (k & KEY(eadk_key_back)) r |= K_BACK;
  if (k & (KEY(eadk_key_home) | KEY(eadk_key_on_off))) r |= K_HOME;
  return r;
}
uint32_t sp_ms(void) { return (uint32_t)eadk_timing_millis(); }
void sp_sleep(uint32_t ms) { eadk_timing_msleep(ms); }
void sp_push(int y, int h, const uint16_t *px) {
  eadk_display_push_rect((eadk_rect_t){0, (uint16_t)y, SCREEN_W, (uint16_t)h}, (const eadk_color_t *)px);
  if (y + h >= SCREEN_H) perf_frames++;
}
int main(void) { return splash_run(); }
