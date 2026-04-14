## Devoir 3 — IMN504 : Animation et rendu temps réel

Université de Sherbrooke
Faculté des sciences — Département d’informatique

Fait dans le cadre du cours IMN504 pour Guillaume Gilet et Arthur Delon

### Auteur des modifications
Nicolas Claveau-Chaput

Sherbrooke, 17 avril 2026

---
### Exécution

Rouler ***.\src\application\Application.cpp"***

---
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
- *".\src\camera.hpp"*

---
### Références utilisé
Pour l'implémentation du *frustum culling*, je me suis référer à ces sites webs:
- https://learnopengl.com/Guest-Articles/2021/Scene/Frustum-Culling
- https://bruop.github.io/frustum_culling/
- https://iquilezles.org/articles/frustumcorrect/

---
### Screenshot

Vue globale de la scène:

<img width="1420" height="958" alt="Screenshot 2026-04-14 182728" src="https://github.com/user-attachments/assets/19ae193d-69e2-4356-855e-cd14bae0df04" />


Comparaison *camera principale* et *camera virtuelle*

| *camera principale* | *camera virtuelle* |
|---------------------|-------------------|
| ![](https://github.com/user-attachments/assets/2d15eac1-ce03-4b9b-bc43-39728ea3156a) | ![](https://github.com/user-attachments/assets/d536dfe0-1d17-4de5-952f-c34b992f5054) |
