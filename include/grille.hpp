#ifndef GRILLE_HPP
#define GRILLE_HPP
#include <opencv2/opencv.hpp>
#include <vector>
//Etape 1 : Détection de la grille
//Extrait l'image binaire de la grille (Otsu + morpho 40x1 et 1x40 + fusion)
cv::Mat extraireGrille(const cv::Mat& imageReduite);
//Détecte les cases et les trie par ligne (Y) puis colonne (X)
std::vector<cv::Rect> localiserCases(const cv::Mat& grilleBinaire);
#endif