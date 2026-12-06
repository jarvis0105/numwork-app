# Débloque tous les personnages de Crossy Road, tous les skins et 150 niveaux de Stickman Hook, toutes les motos / couleurs de Rider (copie des sources NumPlay).
# Usage : python3 tools/unlock.py <jeu> <dossier_du_jeu_copié>. S'arrête si le code attendu n'est pas trouvé.
import sys, os
game, d = sys.argv[1], sys.argv[2]
PATCHES = {
  'crossyroad': [('src/crossy.c', '  load_save();\n  build_char(chr);',
                  '  load_save();\n  owned = (1u << NCHARS) - 1; /* Nova : tous les personnages dès le début */\n  build_char(chr);')],
  'stickman': [('src/main.c', '  save_load(&prof);\n',
                '  save_load(&prof);\n  if (prof.done < 150) prof.done = 150; /* Nova : tous les skins (le dernier s\'ouvre au niveau 150) et 150 niveaux au choix */\n'),
               # Nova : la difficulté monte avec le niveau : la gravité passe de 1 (niveau 10) à 2,2 (niveau 90 et au-delà)
               ('src/game.c', 'static void hook(sh_game *g, sh_vec h) {',
                'static float nova_g(const sh_game *g) { float d = g->level < 9 ? 0 : (float)(g->level - 9); return 1 + 0.015f * (d < 80 ? d : 80); }\nstatic void hook(sh_game *g, sh_vec h) {'),
               ('src/game.c', '    g->omega += -sinf(g->theta) / g->r * t;', '    g->omega += -sinf(g->theta) / g->r * t * nova_g(g);'),
               ('src/game.c', '    if (!g->completed) g->vy += t;   /* gravity (0, 1); none after the finish */',
                '    if (!g->completed) g->vy += t * nova_g(g);   /* gravity (0, 1), plus forte aux niveaux élevés (Nova) ; none after the finish */'),
               # Nova : « grosse tête » sur le skin d'origine si face.h existe (tools/face.py, photo personnelle hors du dépôt)
               ('src/draw.c', 'static void put(int sprite, float x, float y, float angle, float scale, bool flip, int mode) {\n  const sh_sprite *s = &sh_sprites[sprite];',
                '#if __has_include("face.h")\n#include "face.h"\n#define FACE_ID 0xFFFF\nstatic const sh_sprite face_spr = {0, 0, FACE_W, FACE_H, -FACE_W / 2, -FACE_H / 2};\n#define SPR(i) ((i) == FACE_ID ? &face_spr : &sh_sprites[i])\n#else\n#define SPR(i) (&sh_sprites[i])\n#endif\n'
                'static void put(int sprite, float x, float y, float angle, float scale, bool flip, int mode) {\n  const sh_sprite *s = SPR(sprite);'),
               ('src/draw.c', '  const uint8_t *px = pixels(s);\n  if (!px) return;\n  cmd *c',
                '#ifdef FACE_ID\n  const uint8_t *px = sprite == FACE_ID ? (const uint8_t *)face_px : pixels(s);\n#else\n  const uint8_t *px = pixels(s);\n#endif\n  if (!px) return;\n  cmd *c'),
               ('src/draw.c', '  const sh_sprite *s = &sh_sprites[c->sprite];\n  const uint8_t *px = c->px;',
                '  const sh_sprite *s = SPR(c->sprite);\n  const uint8_t *px = c->px;'),
               ('src/draw.c', '      if ((unsigned)tx >= s->w || (unsigned)ty >= s->h) continue;\n',
                '      if ((unsigned)tx >= s->w || (unsigned)ty >= s->h) continue;\n      if (c->mode == 4) { uint16_t q = ((const uint16_t *)(const void *)px)[ty * s->w + tx]; if (q) row[x] = q; continue; }\n'),
               ('src/draw.c', '  if (G->spawn_fx) put(SPR_SPAWN0',
                '#ifdef FACE_ID\n  if (V->skin == 0) put(FACE_ID, x, y - 6 * z, G->rotation, z, G->facing, 4); /* la grosse tête */\n#endif\n  if (G->spawn_fx) put(SPR_SPAWN0')],
  'rider': [('src/main.c', 'static bool owned(int b) { return sv.owned[b >> 3] >> (b & 7) & 1; }',
             'static bool owned(int b) { (void)b; return true; } /* Nova : toutes les motos dès le début */'),
            ('src/main.c', 'static bool scape_open(int k) { return k < 3 || (scape_unlock[k] && sv.challenges >= scape_unlock[k]); }',
             'static bool scape_open(int k) { (void)k; return true; } /* Nova : toutes les couleurs dès le début */'),
            # la sauvegarde n'est valide que si la moto choisie est marquée gagnée : on la marque en la choisissant
            ('src/main.c', '} else if (owned(bike_sel)) sv.bike = (uint8_t)bike_sel, save();',
             '} else if (owned(bike_sel)) own(bike_sel), sv.bike = (uint8_t)bike_sel, save(); /* Nova */')],
}
for f, old, new in PATCHES[game]:
    p = os.path.join(d, f)
    s = open(p, encoding='utf8').read()
    if s.count(old) != 1: sys.exit(f'unlock.py : code attendu introuvable dans {game}/{f} (NumPlay a changé ?)')
    open(p, 'w', encoding='utf8').write(s.replace(old, new))
print(f'{game} : tout débloqué')
