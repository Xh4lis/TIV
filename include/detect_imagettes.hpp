#ifndef DETECT_IMAGETTES_HPP
#define DETECT_IMAGETTES_HPP

#include "opencv2/core.hpp"
#include <string>
#include <vector>

struct Imagette {
    cv::Rect cellule;   // case de la grille, en coordonnées de l'image ORIGINALE
    cv::Rect encre;     // boite englobant le tracé, en coordonnées de l'image ORIGINALE
    int ligne;          // 1..n (de haut en bas)
    int colonne;        // 1..5 (de gauche à droite)
    bool vide;          // true si aucun tracé détecté dans la case
    cv::Mat image;      // sous-image extraite de l'image originale non modifiée
};

// Vignette = modèle imprimé situé dans la colonne de gauche d'une ligne du formulaire
struct Vignette {
    cv::Rect rect;      // position de la vignette dans l'image ORIGINALE
    cv::Rect zone;      // bande de recherche de la ligne (colonne de gauche), image ORIGINALE
    int hauteurCase;    // hauteur d'une case de la grille (image ORIGINALE), sert d'échelle de référence
    int ligne;          // 1..n (de haut en bas)
    bool trouvee;       // false si aucune vignette détectée sur cette ligne
    cv::Mat image;      // sous-image extraite de l'image originale non modifiée
};

// Détecte uniquement les vignettes de la colonne de gauche (une par ligne)
std::vector<Vignette> detecterVignettes(const cv::Mat& imgOrig, double echelle = 0.3, bool debug = false);

// Test sur un scan : affiche la détection et sauvegarde les vignettes dans ../vignettes_test
int testVignettes(const std::string& chemin);

#endif