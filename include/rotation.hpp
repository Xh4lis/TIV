#ifndef ROTATION_HPP
#define ROTATION_HPP
#include <opencv2/opencv.hpp>

// Etape 0 : Pré-traitement & Redressement
cv::Mat rotation(const cv::Mat& img, const cv::Mat& modeleCroix, float& echelle);

#endif