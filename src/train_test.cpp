#include "train_test.hpp"
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <iostream>

/*
* Pour utiliser la fonction, envoyer l'image source dans detecterT (de preference pleine resolution, echelle = 1.0f).
* Elle retourne true si le score de correlation depasse le seuil (le 'T' d'entrainement est present).
*/

using namespace cv;
using namespace std;

bool detecterT(const Mat& imgSource, float echelle) {
    if (imgSource.empty()) {
        return false;
    }

    // Chargement de T.png (63x72 px) et mise a l'echelle du 'T' imprime (~41 px de haut en pleine resolution)
    Mat modeleT = imread("../T.png", IMREAD_GRAYSCALE);
    if (modeleT.empty()) {
        cout << "Erreur de chargement du modèle du T" << endl;
        exit(1);
    }
    double facteur = 0.66 * echelle;
    resize(modeleT, modeleT, Size(), facteur, facteur, INTER_AREA);

    Mat gray;
    if (imgSource.channels() == 3) {
        cvtColor(imgSource, gray, COLOR_BGR2GRAY);
    } else {
        gray = imgSource;
    }

    // Zone de recherche haut-gauche relative aux dimensions de l'image
    int zx = static_cast<int>(0.05 * gray.cols);
    int zy = static_cast<int>(0.12 * gray.rows);
    int zw = std::max(modeleT.cols + 10, static_cast<int>(0.30 * gray.cols));
    int zh = std::max(modeleT.rows + 10, static_cast<int>(0.13 * gray.rows));
    Rect zoneT = Rect(zx, zy, zw, zh) & Rect(0, 0, gray.cols, gray.rows);
    Mat imageCropee = gray(zoneT);

    if (imageCropee.cols < modeleT.cols || imageCropee.rows < modeleT.rows) {
        return false;
    }

    Mat resultat;
    matchTemplate(imageCropee, modeleT, resultat, TM_CCOEFF_NORMED);

    double seuil = 0.80;
    double maxVal = 0.0;
    double minVal = 0.0;
    Point minLoc;
    Point maxLoc;
    minMaxLoc(resultat, &minVal, &maxVal, &minLoc, &maxLoc);

    return maxVal > seuil;
}