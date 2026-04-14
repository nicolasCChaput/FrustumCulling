## Devoir 3 — IMN504 : Animation et rendu temps réel

Université de Sherbrooke
Faculté des sciences — Département d’informatique

Fait dans le cadre du cours IMN504 pour Guillaume Gilet et Arthur Delon

### Auteur des modifications
Nicolas Claveau-Chaput

Sherbrooke, 17 avril 2026

### Résumé du travail fait
Les modifications pour la création de la scène, 
l'implémentation basé GPU et 
le *frustum culling* se retrouve entièrement dans les fichiers: 
- *".\src\drawSamples\DrawIndexed\SubAppDrawIndexed.hpp"*
- *".\src\drawSamples\DrawIndexed\shaders\draw_indexed.vert"*.

Des modifications ont aussi été apporté aux fichiers suivant pour l'implémentation des couleurs aléatoires:
- *".\src\drawSamples\DrawIndexed\SubAppDrawIndexed.hpp"*
- *".\src\drawSamples\DrawIndexed\shaders\draw_indexed.frag"*

Finalement, afin d'être capable de voir concrètement l'implémentation du *frustum culling*, une ***caméra virtuelle*** a été implémenté.
En gros, la scène est rendu selon le point de vue de la ***camera principale***.
Par conséquent, la ***camera virtuelle*** sert a observé la scène rendu par le point de vue de la ***camera principale*** et de donc observé clairement le *frustum culling*.

Pour cette implémentation, des modifications ont été apporté aux fichier suivant:
- *".\src\drawSamples\DrawIndexed\SubAppDrawIndexed.hpp"*
- *".\IMN504_TP3\src\camera.hpp"*

### Screenshot
