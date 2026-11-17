# Projet_TIV 

## Installation et Exécution

### Prérequis
* **Langage & Compilateur :** C++ (standard C++14) avec GCC / G++
* **Outil de build :** CMake (>= 3.14) et Make
* **Bibliothèque :** OpenCV 4.x (avec modules `core`, `imgproc`, `highgui`, `imgcodecs`)
* **Environnement recommandé :** CLion IDE (Linux)

---
Depuis la racine du projet `projet_tiv/` :

```bash
# 1. Créer le dossier de build et s'y déplacer
mkdir -p build && cd build

# 2. Générer le Makefile avec CMake
cmake ..

# 3. Compiler le projet
make -j4

# 4. Exécuter le programme
./Projet_OpenCV_CMake
```

> **Note :** L'exécutable doit être lancé depuis un sous-dossier (`build/` ou `cmake-build-debug/`) afin que les chemins relatifs vers la base d'images `../NicIcon/all-scans/` soient valides.



## 1. Méthodologie de traitement
*A REVOIR*
* **Prétraitement de la grille:** Convertir l'image en niveau de gris, morpho travaillée sur la grille, d'abord une selon les horizontals puis une selon les verticals
* **Prétraitement des imagettes:**  Conversion de la page en HSV (selon la composante S de part la couleur bleue des imagettes), quel type de seuillage (ici binaire car il permet de rendre noir les pixel en dessous d'un certain seuil) 
on a choisi et pourquoi.
* **Détection et suppression des cases :** comment on a localisé les bordures carrées et comment on les a effacé sans altérer le tracé.
* **Extraction des ROI :** calcul des boîtes englobantes autour du tracé pour générer les imagettes.
* **Extraction des ROI:** extraction des metadonnnées associées à la grille pour en extraire les coordonnées.
* **Génération de la Vérité Terrain :** Création des couples `.png` et `.txt` avec la bonne nomenclature.** 


Vignette à gauche ==> label des imagettes
- rotation (1 paramètre) bien extraire sur les infos des croix
- Trier la bdd (garder des images normales des images à problème). 
- 
- Comment on reconnait le label (sans ia, pas un pb qui se fait avec ia)


## 2. Évaluation et Performances
* **Taux de réussite global :** 
* **Qualité d'extraction :** 
* **Analyse des cas d'échec :**
