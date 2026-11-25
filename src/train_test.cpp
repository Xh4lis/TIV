#include "../include/train_test.hpp"
#include "../include/rotation.hpp"
#include <opencv2/opencv.hpp>
#include <iostream>

/*
*Pour utiliser la fonction, il faut d'abord effectuer la rotation et envoyer la nouvelle image dans la fonction detecterT
*Elle retourne un booléen en fonction du matching qui a été fait, si le max est en dessous d'un seuil alors le T est présent dans l'image
*La detection du T permet de savoir si le scan est un scan de training, s'il y a un T, c'est un scan d'entrainement
*/

using namespace cv;
using namespace std;

bool detecterT(const Mat& imageRedressee) {
    if (imageRedressee.empty()) {
        return false;
    }

    // Chargement du T

    Mat modeleT = imread("../T.png", IMREAD_GRAYSCALE);
    if (modeleT.empty()) {
        cout << "Erreur de chargement du modèle du T" << endl;
        exit(1);
    }

    Mat gray;
    cvtColor(imageRedressee, gray, COLOR_BGR2GRAY);

    Rect zoneT(130, 170, 30, 30);
    Mat imageCropee = gray(zoneT);

    Mat resultat;
    matchTemplate(imageCropee, modeleT, resultat, TM_CCOEFF_NORMED);

    cout << gray.cols/8 << endl;
    cout << gray.rows/8 << endl;


    imshow("zone cadre", imageCropee);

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

    if (max < seuil) {
        return true;
    }

    return false;
}