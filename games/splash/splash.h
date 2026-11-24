/* Splash : course de bouées sur un toboggan géant. Jeu original de NumR.
 * Le jeu (splash.c) ne parle à la machine que par ces fonctions : plat_eadk.c sur la calculatrice,
 * host.c sur PC (tests, captures). */
#ifndef SPLASH_H
#define SPLASH_H
#include <stdint.h>

#define SCREEN_W 320
#define SCREEN_H 240

enum { K_LEFT = 1, K_RIGHT = 2, K_OK = 4, K_BACK = 8, K_HOME = 16, K_UP = 32, K_DOWN = 64 };

uint32_t sp_keys(void);                               /* touches tenues */
uint32_t sp_ms(void);                                 /* horloge en ms */
void sp_sleep(uint32_t ms);
void sp_push(int y, int h, const uint16_t *px);       /* h lignes complètes à partir de y */

/* la partie ; rend la main quand on quitte (Retour sur l'écran titre, ou Home) */
int splash_run(void);

/* (tests sur PC) */
typedef struct {
  int state, place, finished, out, nfinished;
  float s, v, a, len, race_time;
  int fly, nout;
} SplashInfo;
void splash_info(SplashInfo *i);
extern int splash_autopilot;   /* PC : le joueur conduit comme un adversaire */
extern uint32_t splash_seed;
#endif
