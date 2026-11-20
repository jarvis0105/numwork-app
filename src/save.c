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
#else
#include <stdint.h>

#define USERLAND_MAGIC 0xDEC0EDFEu /* 0xFEEDC0DE en mémoire little-endian */
#define STORAGE_MAGIC 0xEE0BDDBAu  /* 0xBADD0BEE */

/* L'en-tête est dans la mémoire flash externe (0x90000000, 8 Mo) : on ne lit jamais ailleurs. */
static const uint8_t *header_at(uint32_t a) {
  if (a < 0x90000000u || a > 0x90800000u - 0x20u || (a & 3)) return NULL;
  return *(const volatile uint32_t *)a == USERLAND_MAGIC ? (const uint8_t *)a : NULL;
}

/* En-tête « userland » : contient l'adresse et la taille du stockage (scripts, réglages...). */
static const uint8_t *userland(void) {
  uint32_t probe;
  uint32_t sp = (uint32_t)&probe;
  if (sp >= 0x24000000u && sp <= 0x2404FFFFu) /* N0120 */
    return header_at(*(volatile uint32_t *)0x24000004u + 0x20000u - 8u);
  if (sp >= 0x20000000u && sp <= 0x2003FFFFu) { /* N0110 / N0115 : l'écart dépend de la version */
    const uint8_t *u = header_at(*(volatile uint32_t *)0x20000004u + 0x20000u - 8u);
    return u ? u : header_at(*(volatile uint32_t *)0x20000004u + 0x10000u - 8u);
  }
  return NULL; /* modèle inconnu : on ne touche à rien */
}

static uint8_t *storage(uint32_t *size) {
  const uint8_t *u = userland();
  if (!u) return NULL;
  uint8_t *s = (uint8_t *)*(const volatile uint32_t *)(u + 0xC);
  *size = *(const volatile uint32_t *)(u + 0x10);
  uint32_t a = (uint32_t)s;
  int in_ram = (a >= 0x20000000u && a < 0x20040000u) || (a >= 0x24000000u && a < 0x24050000u);
  if (!in_ram || *size < 1024 || *size > 0x40000u || *(volatile uint32_t *)s != STORAGE_MAGIC) return NULL;
  return s;
}

/* Parcourt les fichiers : chaque fichier = taille (2 octets, tout compris), nom terminé par 0, contenu.
   Renvoie le fichier cherché (ou NULL) ; *free_at = début de la zone libre. */
static uint8_t *find(uint8_t *s, uint32_t size, const char *name, uint8_t **free_at) {
  uint8_t *p = s + 4, *end = s + size, *hit = NULL;
  while (p + 2 <= end) {
    uint16_t len = (uint16_t)(p[0] | p[1] << 8);
    if (len == 0) break;
    if (len < 3 || p + len > end) { *free_at = NULL; return NULL; } /* stockage incohérent : on abandonne */
    if (!hit && !strcmp((const char *)p + 2, name)) hit = p;
    p += len;
  }
  *free_at = p;
  return hit;
}

int save_read(const char *name, char *buf, int cap) {
  uint32_t size;
  uint8_t *s = storage(&size), *free_at;
  if (!s) return -1;
  uint8_t *r = find(s, size, name, &free_at);
  if (!r || !free_at) return -1;
  int nl = (int)strlen(name) + 1, n = (r[0] | r[1] << 8) - 2 - nl;
  if (n < 0) return -1;
  if (n > cap - 1) n = cap - 1;
  memcpy(buf, r + 2 + nl, n);
  buf[n] = 0;
  return n;
}

int save_write(const char *name, const char *data, int len) {
  uint32_t size;
  uint8_t *s = storage(&size), *free_at;
  if (!s) return 0;
  int nl = (int)strlen(name) + 1, total = 2 + nl + len;
  uint8_t *r = find(s, size, name, &free_at);
  if (!free_at) return 0;
  if (r) { /* déjà là : réécriture sur place si la taille est la même */
    int old = r[0] | r[1] << 8;
    if (old == total) { memcpy(r + 2 + nl, data, len); return 1; }
    if (r + old != free_at) return 0; /* taille différente et d'autres fichiers après : on ne déplace rien */
    free_at = r; /* dernier fichier : on le réécrit à sa place avec sa nouvelle taille */
  }
  if (free_at + total + 2 > s + size) return 0; /* plus de place */
  free_at[0] = (uint8_t)(total & 0xFF);
  free_at[1] = (uint8_t)(total >> 8);
  memcpy(free_at + 2, name, nl);
  memcpy(free_at + 2 + nl, data, len);
  free_at[total] = free_at[total + 1] = 0; /* fin de liste */
  return 1;
}
#endif
