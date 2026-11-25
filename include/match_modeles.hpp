#ifndef MATCH_MODELES_HPP
#define MATCH_MODELES_HPP

#include "opencv2/core.hpp"
#include "detect_imagettes.hpp"
#include <string>
#include <vector>

struct Modele {
    std::string label;  // ex: "accident", "firebrigade"...
    cv::Mat gris;       // image du modèle en niveaux de gris
};

struct ResultatModele {
    int indice;         // indice du modèle reconnu (-1 si échec)
    double score;       // meilleur score TM_CCOEFF_NORMED
    double score2;      // score du 2e meilleur modèle (pour juger la marge)
};

// Charge les 14 modèles (Accident.png, Bomb.png, ...) depuis un dossier
std::vector<Modele> chargerModeles(const std::string& dossier);

// Cherche quel modèle apparait dans 'region' (niveaux de gris), en testant plusieurs échelles
// 'hauteurRef' = hauteur d'une case de la grille dans la même résolution que 'region'
ResultatModele reconnaitreModele(const cv::Mat& region, const std::vector<Modele>& modeles, int hauteurRef);

// Test sur un scan : affiche le label trouvé pour chaque ligne
std::vector<Vignette> testMatchModeles(const std::string &chemin, const std::string &dossierModeles);

#endif