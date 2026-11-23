/* Sauvegarde des réglages dans un fichier de la mémoire de la calculatrice (avec les scripts Python).
   L'API officielle des applis n'a pas de stockage : on suit la structure documentée par la communauté
   (nwagyu.org, « NumWorks Extapp Storage » de Yaya-Cout) mais ce code est réécrit et volontairement minimal :
   - on n'écrit que si tous les repères (« magic ») sont reconnus, sinon on ne touche à rien ;
   - le fichier a une taille fixe : une fois créé, on le réécrit sur place (rien n'est déplacé) ;
     s'il a changé de taille, on ne le réécrit que s'il est le dernier de la liste. */
#include "save.h"
#include <string.h>

#ifdef REVIA_SIM
#include <stdio.h>
/* Aperçu PC : un vrai fichier à côté de l'exécutable. */
int save_read(const char *name, char *buf, int cap) {
  FILE *f = fopen(name, "rb");
  if (!f) return -1;
  int n = (int)fread(buf, 1, cap - 1, f);
  fclose(f);
  buf[n] = 0;
  return n;
}
int save_write(const char *name, const char *data, int len) {
  FILE *f = fopen(name, "wb");
  if (!f) return 0;
  fwrite(data, 1, len, f);
  fclose(f);
  return 1;
}
void rn_app_begin(void) {}
int rn_home_pressed(void) { return 0; }
int rn_app_end(void) { return 0; }
#else
/* Calculatrice : le stockage d'Epsilon et la touche Home, avec les fonctions éprouvées de NumPlay
   (elles trouvent le système de fichiers sur toutes les versions récentes d'Epsilon et d'Upsilon, N0110 à N0120,
   et savent déplacer un fichier sans casser la liste). */
#include <eadk.h>
#include "np_epsilon_app.h"
#include "np_epsilon_files.h"

int save_read(const char *name, char *buf, int cap) {
  uint32_t len;
  const uint8_t *p = ef_read(name, &len);
  if (!p) return -1;
  int n = (int)len < cap - 1 ? (int)len : cap - 1;
  memcpy(buf, p, (size_t)n);
  buf[n] = 0;
  return n;
}
int save_write(const char *name, const char *data, int len) { return ef_write(name, data, (uint32_t)len); }

/* Home : sans précaution, Home quitte l'appli sur-le-champ et Epsilon reprend sa RAM telle quelle, ce qui peut
   faire planter la calculatrice plus tard (voir np_epsilon_app.h). Epsilon retient donc Home pendant que NumR tourne
   (appel système 10) ; NumR le voit comme une touche, quitte proprement, vide sa RAM puis le rend (13). */
static bool rn_held;
void rn_app_begin(void) {
  bool upsilon = false;
  if (!epsilon_userland_of(&upsilon) || upsilon) return; /* Upsilon : pas ces appels, Home y reste normal */
  __asm__ volatile("svc 10" ::: "r0", "r1", "r2", "r3", "r12", "memory");
  rn_held = true;
}
int rn_home_pressed(void) { return rn_held && (eadk_keyboard_scan() & ((uint64_t)1 << eadk_key_home)); }
__attribute__((noinline)) int rn_app_end(void) {
  for (int i = 0; i < 200 && eadk_keyboard_scan(); i++) eadk_timing_msleep(10); /* touches lâchées d'abord */
  bool unlock = rn_held;
  for (volatile uint32_t *p = (volatile uint32_t *)(void *)_data_section_start_ram; p < (volatile uint32_t *)(void *)_heap_end; p++)
    *p = 0;
  if (unlock) __asm__ volatile("svc 13" ::: "r0", "r1", "r2", "r3", "r12", "memory");
  return 0;
}
#endif
