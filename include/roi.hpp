#ifndef ROI_HPP
#define ROI_HPP
#include <opencv2/opencv.hpp>
#include <vector>
#include <string>
//Etape 5 & 6
//Croiser à la fois cases et tracé pour trouver la boite englobante au plus rès, découper dans l'image la couleur originale puis la sauvegarder.
void exporterSnippets(const cv::Mat& imgCouleurPleineRes, const std::vector<cv::Rect>& cases, const cv::Mat& masqueTrace, float echelle, const std::string& scripter, const std::string& page, const std::vector<std::string>& labels = {});
#endif