//
// Created by avel on 18/11/2026.
//

#ifndef PROJET_OPENCV_CMAKE_TRAIN_TEST_H
#define PROJET_OPENCV_CMAKE_TRAIN_TEST_H
#include <opencv2/core/cvstd.hpp>


namespace cv {
    class Mat;
}

class train_test {
public:
    train_test();
    bool detecterT(cv::Mat ima);
};


#endif //PROJET_OPENCV_CMAKE_TRAIN_TEST_H
