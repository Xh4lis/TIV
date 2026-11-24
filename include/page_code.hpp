#ifndef PAGE_CODE_HPP
#define PAGE_CODE_HPP

#include <opencv2/opencv.hpp>
//decouper le code binaire et projeter en 1D
int detecterPage(const cv::Mat& imgRedresseee);

#endif
