#include "roi.hpp"
#include <iostream>

using namespace cv;
using namespace std;

int main() {
    // charger une vraie image pleine résolution
    Mat img = imread("NicIcon/all-scans/01103.png", IMREAD_COLOR);
    if (img.empty()) {
        cerr << "Erreur chargement 01103.png" << endl;
        return -1;
    }
    // simuler le masque de tracé bleu à l'échelle 0.3 (canal S > 80)
    float echelle = 0.3f;
    Mat imgReduite, hsv;
    resize(img, imgReduite, Size(), echelle, echelle);
    cvtColor(imgReduite, hsv, COLOR_BGR2HSV);
    vector<Mat> canaux;
    split(hsv, canaux);
    Mat masqueTrace;
    threshold(canaux[1], masqueTrace, 80, 255, THRESH_BINARY);
    // simuler les 5 vraies cases dessinées de la 1ère ligne de 01103.png (à l'échelle 0.3)
    vector<Rect> casesTest = {
        Rect(182, 215, 76, 77),
        Rect(287, 215, 76, 77),
        Rect(391, 215, 76, 77),
        Rect(496, 215, 76, 77),
        Rect(601, 215, 76, 77)
    };
    exporterSnippets(img, casesTest, masqueTrace, echelle, "011", "03");
    return 0;
}