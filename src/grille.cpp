#include "grille.hpp"
#include "opencv2/imgproc.hpp"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"
#include <algorithm>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <unistd.h>

using namespace cv;
using namespace std;

cv::Mat extraireGrille(const cv::Mat& imageReduite){
    // 1 : EXTRACTION DE LA GRILLE
    Mat gray, binInverse;
    cvtColor(imageReduite, gray, COLOR_BGR2GRAY);
    threshold(gray, binInverse, 0, 255, THRESH_BINARY_INV | THRESH_OTSU);
    imshow("gris", gray);
    imshow("binInverse", binInverse);
    Mat horizontal;
    Mat horizontalKernel = getStructuringElement(MORPH_RECT, Size(40,1));
    morphologyEx(binInverse,horizontal,MORPH_OPEN, horizontalKernel);

    Mat vertical;
    Mat verticalKernel = getStructuringElement(MORPH_RECT, Size(1,40));
    morphologyEx(binInverse,vertical,MORPH_OPEN, verticalKernel);

    imshow("grille ligne", horizontal);
    imshow("grille col", vertical);

    Mat grille;
    add(horizontal, vertical, grille); // fusion de la grille vertical-horizontal
    imshow("Grille Propre", grille);

    waitKey(0);
    return grille;
}

std::vector<cv::Rect> localiserCases(const cv::Mat& grilleBinaire) {
    vector<Rect> cases;
    if (grilleBinaire.empty()) return cases;

    // Inversion pour que l'intérieur blanc de chaque case devienne une composante connexe
    Mat inv, labels, stats, centroids;
    bitwise_not(grilleBinaire, inv);
    int n = connectedComponentsWithStats(inv, labels, stats, centroids, 8);

    double aireImg = static_cast<double>(grilleBinaire.rows) * grilleBinaire.cols;
    vector<Rect> candidates;
    for (int i = 1; i < n; ++i) {
        int x = stats.at<int>(i, CC_STAT_LEFT);
        int y = stats.at<int>(i, CC_STAT_TOP);
        int w = stats.at<int>(i, CC_STAT_WIDTH);
        int h = stats.at<int>(i, CC_STAT_HEIGHT);
        double aire = static_cast<double>(stats.at<int>(i, CC_STAT_AREA));
        double ratio = static_cast<double>(w) / max(1, h);

        if (aire > aireImg * 0.0015 && aire < aireImg * 0.05 && ratio > 0.6 && ratio < 1.7) {
            candidates.push_back(Rect(x, y, w, h));
        }
    }
    if (candidates.empty()) return cases;

    // Filtrage autour de la taille médiane d'une case
    vector<int> ws, hs;
    ws.reserve(candidates.size());
    hs.reserve(candidates.size());
    for (const auto& r : candidates) {
        ws.push_back(r.width);
        hs.push_back(r.height);
    }
    sort(ws.begin(), ws.end());
    sort(hs.begin(), hs.end());
    double mw = ws[ws.size() / 2];
    double mh = hs[hs.size() / 2];

    for (const auto& r : candidates) {
        if (abs(r.width - mw) < 0.3 * mw && abs(r.height - mh) < 0.3 * mh) {
            cases.push_back(r);
        }
    }

    // Tri par ligne (Y avec tolérance d'une demi-case) puis colonne (X)
    int tolY = max(1, static_cast<int>(mh * 0.5));
    sort(cases.begin(), cases.end(), [tolY](const Rect& a, const Rect& b) {
        int cyA = a.y + a.height / 2;
        int cyB = b.y + b.height / 2;
        if (abs(cyA - cyB) > tolY) return cyA < cyB;
        return a.x < b.x;
    });

    return cases;
}


