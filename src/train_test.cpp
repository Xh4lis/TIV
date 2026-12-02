#include "train_test.hpp"
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <iostream>

/*
*Pour utiliser la fonction, il faut d'abord effectuer la rotation et envoyer la nouvelle image dans la fonction detecterT
*Elle retourne un booléen en fonction du matching qui a été fait, si le max est en dessous d'un seuil alors le T est présent dans l'image
*La detection du T permet de savoir si le scan est un scan de training, s'il y a un T, c'est un scan d'entrainement
*/

using namespace cv;
using namespace std;

bool detecterT(const Mat& imageRedressee, float echelle) {
    if (imageRedressee.empty()) {
        return false;
    }

    // Chargement du T (en pleine résolution) et mise à l'échelle de l'image redressée
    Mat modeleT = imread("../T.png", IMREAD_GRAYSCALE);
    if (modeleT.empty()) {
        cout << "Erreur de chargement du modèle du T" << endl;
        exit(1);
    }
    if (echelle != 1.0f) {
        resize(modeleT, modeleT, Size(), echelle, echelle, INTER_AREA);
    }

    Mat gray;
    cvtColor(imageRedressee, gray, COLOR_BGR2GRAY);

    // Zone de recherche relative aux dimensions de l'image recadrée (coin haut-gauche)
    int zx = static_cast<int>(0.02 * gray.cols);
    int zy = static_cast<int>(0.0 * gray.rows);
    int zw = std::max(modeleT.cols + 10, static_cast<int>(0.25 * gray.cols));
    int zh = std::max(modeleT.rows + 10, static_cast<int>(0.20 * gray.rows));
    Rect zoneT = Rect(zx, zy, zw, zh) & Rect(0, 0, gray.cols, gray.rows);
    Mat imageCropee = gray(zoneT);

    if (imageCropee.cols < modeleT.cols || imageCropee.rows < modeleT.rows) {
        return false;
    }

    Mat resultat;
    matchTemplate(imageCropee, modeleT, resultat, TM_CCOEFF_NORMED);

    cout << gray.cols/8 << endl;
    cout << gray.rows/8 << endl;


    //imshow("zone cadre", imageCropee);

    double seuil = 0.5;
    double max;
    double min;
    Point minLoc;
    Point maxLoc;
    minMaxLoc(resultat, &min, &max, &minLoc, &maxLoc);

    cout << max << endl;
    cout << min << endl;
    cout << minLoc << endl;
    cout << maxLoc << endl;

    if (max > seuil) {
        return true;
    }

    return false;
}