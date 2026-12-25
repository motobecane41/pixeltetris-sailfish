# PixelTetris sur Sailfish OS

Depuis ce dossier, lancer `sfdk build` avec la cible Sailfish OS 5.1 aarch64.
Le paquet est produit dans `RPMS/`. Il inclut les polices Munro et leurs licences.

Le jeu démarre en portrait. Dans le menu, Landscape passe en paysage et Portrait rétablit le mode vertical. Toucher Play puis attendre le décompte.

La musique est un arrangement chiptune de Korobeïniki, un air traditionnel russe. Elle démarre après le décompte et se coupe en pause. Les effets sonores accompagnent les déplacements, les rotations, la réserve, la pose, les lignes effacées et la fin de partie. Le jeu fonctionne aussi sans périphérique audio.

- Pouce gauche — les deux flèches déplacent la pièce. Maintenir pour répéter.
- Pouce droit — la flèche circulaire tourne la pièce. La flèche vers le bas
  descend d’une case ou accélère la chute si on la maintient.
- Glisser rapidement vers le bas sur le plateau pour poser la pièce.
- Toucher HOLD pour réserver ou échanger la pièce, et II pour la pause.
- NEXT montre la prochaine pièce. LINES compte les lignes effacées.

L’ombre est désactivée par défaut. Ghost Block permet de la réactiver
dans les options. Après Game Over, toucher le plateau pour revenir au menu.

Manette SDL2 — croix directionnelle pour naviguer, A pour valider ou tourner,
B pour poser, X pour réserver, Start pour mettre en pause et Back pour revenir.

## Déploiement

Lancer `./deploy.sh` pour compiler, installer le RPM par SSH et démarrer le jeu.
La variable `PHONE` est prioritaire sur la première ligne de `.phone`.

## Score et record

SCORE affiche les points de la partie, BEST le meilleur score local et LINES le nombre de lignes effacées. Le record est enregistré dès qu’il augmente dans le fichier highscore du dossier de préférences SDL de PixelTetris.

| Lignes effacées en une pose | Points | Animation |
| --- | ---: | --- |
| 1 | 100 | Étincelles turquoise |
| 2 | 300 | Étincelles bleues |
| 3 | 500 | Étincelles violettes |
| 4 | 800 | Pluie multicolore et bonus MAX! |

Chaque combinaison possède sa propre mélodie. Les animations laissent les commandes actives.
