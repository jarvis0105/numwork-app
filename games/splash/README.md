# Splash

Course de bouées sur un toboggan géant, jeu original de NumR (code, piste et dessins faits pour NumR).
Le genre (glisser dans un tube, se bousculer, sauter hors du tube) vient des jeux de toboggan pour téléphone ;
rien n'est repris d'un jeu existant.

- `splash.c` : le jeu (piste tirée au hasard, physique, adversaires, rendu 3D par bandes de 40 lignes) ;
- `plat_eadk.c` : la calculatrice (dans NumR, `main` devient `rn_splash_main`, voir tools/games.sh) ;
- `host.c` : sur PC, pour les tests et les captures :
  `cc -std=gnu11 -O2 splash.c host.c -lm -o host && ./host --seed 3 --auto --frames 2000 --keys "3:ok" --shots 300 --out .`

Mesures : 25 Ko dans NumR, 95,6 Ko de RAM, 30 images/s dans l'émulateur du N0120 (10 ms de calcul par image).
Sur 12 courses en pilote automatique : environ 50 s, 7 concurrents sur 8 à l'arrivée en moyenne, des raccourcis
de 60 à 330 m en sautant d'une spirale.
