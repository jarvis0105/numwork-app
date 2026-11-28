/* Sauvegarde des réglages dans un fichier de la mémoire de la calculatrice (avec les scripts Python).
   L'API officielle des applis n'a pas de stockage : on suit la structure documentée par la communauté
   (nwagyu.org, « NumWorks Extapp Storage » de Yaya-Cout) mais ce code est réécrit et volontairement minimal :
   - on n'écrit que si tous les repères (« magic ») sont reconnus, sinon on ne touche à rien ;
   - le fichier a une taille fixe : une fois créé, on le réécrit sur place (rien n'est déplacé) ;
     s'il a changé de taille, on ne le réécrit que s'il est le dernier de la liste. */
#include "save.h"
#include <string.h>

#if defined(REVIA_SIM) && defined(REVIA_WEB)
/* Navigateur : les fichiers vont dans le stockage de la page (localStorage), par web/numr.js. */
__attribute__((import_module("env"), import_name("js_save_read"))) int js_save_read(const char *name, char *buf, int cap);
__attribute__((import_module("env"), import_name("js_save_write"))) int js_save_write(const char *name, const char *data, int len);
int save_read(const char *name, char *buf, int cap) {
  int n = js_save_read(name, buf, cap - 1);
  if (n >= 0) buf[n] = 0;
  return n;
}
int save_write(const char *name, const char *data, int len) { return js_save_write(name, data, len); }
#define SAVE_DONE
#endif
#ifdef REVIA_SIM
#include <stdio.h>
#ifndef SAVE_DONE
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
#endif
/* Aperçu PC : une mémoire d'exemple (des scripts, des sauvegardes de jeux, dont ceux qui ne sont plus dans Nova). */
static SaveEntry sim_files[12] = {{"ryannote.py", 19}, {"numrfav.py", 48}, {"rider_saves.py", 2730}, {"rider.sav", 2032},
                                  {"motox3m_saves.py", 412}, {"motox3m.sav", 296}, {"snowrider.sav", 1604},
                                  {"snowrider_saves.py", 2160}, {"devoir.py", 1210}, {"suites.py", 640}};
static int sim_n = 10;
int save_list(SaveEntry *e, int max, int *used, int *cap) {
  int u = 2;
  for (int i = 0; i < sim_n; i++) { u += sim_files[i].size; if (i < max) e[i] = sim_files[i]; }
  *used = u, *cap = 32768;
  return sim_n < max ? sim_n : max;
}
int save_remove(const char *name) {
  for (int i = 0; i < sim_n; i++)
    if (!strcmp(sim_files[i].name, name)) { memmove(sim_files + i, sim_files + i + 1, sizeof sim_files[0] * (size_t)(sim_n - i - 1)); sim_n--; return 1; }
  return 1;
}
void rn_app_begin(void) {}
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
int save_list(SaveEntry *e, int max, int *used, int *cap) {
  ef_fs_t fs;
  if (!ef_open(&fs)) return -1;
  int end = ef_end(&fs), n = 0;
  if (end < 0) return -1;
  for (uint32_t p = 0; (int)p < end && n < max; p += ef_rd16(fs.buf + p)) {
    uint16_t sz = ef_rd16(fs.buf + p);
    int k = 0;
    while (k < (int)sizeof e[n].name - 1 && 2 + k < sz && fs.buf[p + 2 + k]) { e[n].name[k] = (char)fs.buf[p + 2 + k]; k++; }
    e[n].name[k] = 0;
    e[n].size = sz;
    n++;
  }
  *used = end + 2, *cap = (int)fs.size;
  return n;
}
int save_remove(const char *name) { return ef_remove(name); }

/* Home : sans précaution, Home quitte l'appli sur-le-champ et Epsilon reprend sa RAM telle quelle, ce qui peut
   faire planter la calculatrice plus tard (voir np_epsilon_app.h). Epsilon retient donc Home pendant que Nova tourne
   (appel système 10) ; Nova le voit comme une touche, quitte proprement, vide sa RAM puis le rend (13). */
static bool rn_held;
void rn_app_begin(void) {
  bool upsilon = false;
  if (!epsilon_userland_of(&upsilon) || upsilon) return; /* Upsilon : pas ces appels, Home y reste normal */
  __asm__ volatile("svc 10" ::: "r0", "r1", "r2", "r3", "r12", "memory");
  rn_held = true;
}
__attribute__((noinline)) int rn_app_end(void) {
  for (int i = 0; i < 200 && eadk_keyboard_scan(); i++) eadk_timing_msleep(10); /* touches lâchées d'abord */
  bool unlock = rn_held;
  for (volatile uint32_t *p = (volatile uint32_t *)(void *)_data_section_start_ram; p < (volatile uint32_t *)(void *)_heap_end; p++)
    *p = 0;
  if (unlock) __asm__ volatile("svc 13" ::: "r0", "r1", "r2", "r3", "r12", "memory");
  return 0;
}
#endif
