#ifndef TRACE_HPP
#define TRACE_HPP
#include <opencv2/opencv.hpp>
//Etape 2 : Détection de l'encre
//Extrait le masque binaire de l'encre (HSV canal S + seuil 80 + fermeture 3x3)
cv::Mat extraireTrace(const cv::Mat& imageReduite, int seuil = 80);
#endif