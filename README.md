# Tower Defense

Projet réalisé en C++ dans le cadre d'un cours de programmation à l'ESIEE Paris, utilisant la librairie graphique **G2D**.

---

## 🎮 Description

Tower Defense est un jeu de stratégie dans lequel le joueur doit défendre sa base contre des vagues d'ennemis en plaçant des tours de défense sur la carte. Les ennemis suivent un chemin prédéfini et attaquent la base s'ils atteignent la fin du parcours. La partie est gagnée lorsque toutes les vagues sont éliminées, et perdue lorsque la base n'a plus de vie.

---

## 🕹️ Comment jouer

- **Acheter une tour** : cliquer sur le bouton **Buy** dans le menu à droite (coût : 50 pièces)
- **Placer une tour** : après l'achat, cliquer sur une case valide de la carte (en vert)
  - Les cases en **vert** sont disponibles (adjacentes au chemin)
  - Les cases en **rouge** sont invalides (sur le chemin ou déjà occupées)
- **Quitter** : touche **ESC**

---

## ⚔️ Mécaniques de jeu

### Ennemis
3 types d'ennemis apparaissent progressivement selon les vagues :

| Type | Vie | Puissance d'attaque | Vitesse de recharge |
|------|-----|----------------------|----------------------|
| 0 (petit)  | 3  | 1.0 | 1.5s |
| 1 (moyen)  | 5  | 3.0 | 2.0s |
| 2 (grand)  | 10 | 5.0 | 3.0s |

Les ennemis clignotent en blanc lorsqu'ils sont touchés par une tour.

### Vagues
Le jeu comporte **3 vagues** d'ennemis de difficulté croissante :

| Vague | Ennemis type 0 | Ennemis type 1 | Ennemis type 2 |
|-------|----------------|----------------|----------------|
| 1     | 4              | 1              | 0              |
| 2     | 10             | 3              | 0              |
| 3     | 13             | 2              | 1              |

Un nouvel ennemi apparaît toutes les **2 secondes**. La vague suivante commence dès que tous les ennemis de la vague en cours sont éliminés.

### Tours
- **Rayon de détection** : 60 pixels
- **Temps de rechargement** : 1 seconde par tir
- **Récompense** : +5 pièces par ennemi tué
- Le canon de la tour s'oriente automatiquement vers l'ennemi le plus proche dans son rayon

### Base
- **Vie totale** : 30 points
- Chaque ennemi arrivant à la base attaque selon sa puissance et son temps de recharge
- La barre de vie de la base est affichée en temps réel

---

## 🏗️ Structure du code

Le projet est organisé autour d'une structure centrale `GameData` contenant toutes les données du jeu, ainsi que deux fonctions principales appelées par la boucle de jeu :

- **`Logic()`** — appelée 50 fois par seconde, gère la logique du jeu (déplacement des ennemis, détection des tours, achats, conditions de victoire/défaite)
- **`render()`** — gère l'affichage de tous les éléments graphiques

Les structures internes notables :
- `GameData::Enemy` — représente un ennemi avec sa position, sa vie, sa direction et son type
- `GameData::Tower` — représente une tour avec son orientation, son rayon et son historique de tir

---

## 🛠️ Compilation

### Prérequis
- Compilateur C++11 ou supérieur
- Librairie G2D (incluse dans le projet)

### Compilation
```bash
g++ -std=c++11 Eleve.cpp -o TowerDefense
```

---