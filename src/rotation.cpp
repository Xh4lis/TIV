#include "opencv2/imgproc.hpp"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"
#if __has_include("opencv2/geometry/2d.hpp")
#include "opencv2/geometry/2d.hpp"
#endif
#include "rotation.hpp"
#include <iostream>
#include <unistd.h>

using namespace cv;
using namespace std;

int rotation()
{
    // Image à redresser
    Mat img = imread("../NicIcon/w033-scans/03310.png", IMREAD_COLOR);
    if (img.empty()) {
        cout << "Erreur de chargement du formulaire" << endl;
        return -1;
    }
    //on réduit l'image pour la voir
    Mat imageReduite;
    resize(img, imageReduite, Size(), 0.3, 0.3);
    imshow("imageReduite", imageReduite);
    // Conversion du formulaire en niveaux de gris
    Mat gray;
    cvtColor(imageReduite, gray, COLOR_BGR2GRAY); //mettre l'image en niveau de gris

    // Chargement de la croix
    Mat modeleCroix = imread("../croix.png", IMREAD_GRAYSCALE);
    if (modeleCroix.empty()) {
        cout << "Erreur de chargement du modèle de croix" << endl;
        return -1;
    }

    //Recherche croix haut droite
    Rect zoneHautDroite(gray.cols / 2, 0, gray.cols / 2, gray.rows / 2); //Objet
    //math d'OpenCV représentant un rectangle
    Mat rechercheHD = gray(zoneHautDroite); //mettre en niveau de gris le rectangle

    // Application du Template Matching
    Mat resultatHD;
    matchTemplate(rechercheHD, modeleCroix, resultatHD, TM_CCOEFF_NORMED); //Sert à associer
    //la croix avec celle de l'image (soustrait pixel par pixel la partie haut droite à l'image pour calculer la ressemblance)

    // Extraction du meilleur score et de sa position
    double minVal, maxVal;
    Point minLoc, maxLoc;
    minMaxLoc(resultatHD, &minVal, &maxVal, &minLoc, &maxLoc);

    // Calcul des coordonnées globales du CENTRE de la croix
    Point centreCroixHD(maxLoc.x + zoneHautDroite.x + (modeleCroix.cols / 2), 
                        maxLoc.y + zoneHautDroite.y + (modeleCroix.rows / 2));

    cout << "Croix Haut-Droite trouvée en : " << centreCroixHD.x << ", " << centreCroixHD.y 
         << " (Score de confiance : " << maxVal << ")" << endl;

    // Définition de la zone de recherche (quart en bas à gauche)
    Rect zoneBasGauche(0, gray.rows / 2, gray.cols / 2, gray.rows / 2);
    Mat rechercheBG = gray(zoneBasGauche);

    // Application du Template Matching
    Mat resultatBG;
    matchTemplate(rechercheBG, modeleCroix, resultatBG, TM_CCOEFF_NORMED);

    // Extraction du meilleur score
    double minValBG, maxValBG;
    Point minLocBG, maxLocBG;
    minMaxLoc(resultatBG, &minValBG, &maxValBG, &minLocBG, &maxLocBG);

    // Calcul des coordonnées globales du CENTRE de la croix Bas-Gauche
    Point centreCroixBG(maxLocBG.x + zoneBasGauche.x + (modeleCroix.cols / 2), 
                        maxLocBG.y + zoneBasGauche.y + (modeleCroix.rows / 2));

    cout << "Croix Bas-Gauche trouvée en : " << centreCroixBG.x << ", " << centreCroixBG.y 
        << " (Score de confiance : " << maxValBG << ")" << endl;

    //Calcul de l'angle de la diagonale sur ce scan
    double dy = centreCroixHD.y - centreCroixBG.y;
    double dx = centreCroixHD.x - centreCroixBG.x;
    double angleActuel = atan2(dy, dx) * 180.0 / CV_PI; // Conversion de radians en degrés

    // Définition de l'angle de référence
    double angleReference = -54.7; 

    // Calcul de la correction à appliquer
    double angleCorrection = angleActuel - angleReference;
    cout << "Correction de rotation : " << angleCorrection << " degrés" << endl;

    // Création de la matrice mathématique de rotation
    // On prend la croix Bas-Gauche comme point de pivot central pour faire tourner la feuille
    Mat matriceRotation = getRotationMatrix2D(centreCroixBG, angleCorrection, 1.0);

    // Application du redressement (Warp)
    Mat imageRedressee;
    warpAffine(imageReduite, imageRedressee, matriceRotation, imageReduite.size(), INTER_LINEAR, BORDER_CONSTANT, Scalar(255, 255, 255));

    imshow("Formulaire redresse", imageRedressee);

    /////////////////////////////////////////////////////
    //recalcule les coordonnées des croix post rotation//
    /////////////////////////////////////////////////////

    int x_prime_BG = matriceRotation.at<double>(0,0) * centreCroixBG.x + matriceRotation.at<double>(0,1) * centreCroixBG.y + matriceRotation.at<double>(0,2);
    int y_prime_BG = matriceRotation.at<double>(1,0) * centreCroixBG.x + matriceRotation.at<double>(1,1) * centreCroixBG.y + matriceRotation.at<double>(1,2);


    int x_prime_HD = matriceRotation.at<double>(0,0) * centreCroixHD.x + matriceRotation.at<double>(0,1) * centreCroixHD.y + matriceRotation.at<double>(0,2);
    int y_prime_HD = matriceRotation.at<double>(1,0) * centreCroixHD.x + matriceRotation.at<double>(1,1) * centreCroixHD.y + matriceRotation.at<double>(1,2);

    Point BG_prime(x_prime_BG,y_prime_BG);
    Point HD_prime(x_prime_HD, y_prime_HD);

    

    // Resize la page en fonction des extrémités des croix
    int xMin = std::min(HD_prime.x, BG_prime.x) - modeleCroix.cols/2;
    int xMax = std::max(HD_prime.x, BG_prime.x) + modeleCroix.cols/2;
    int yMin = std::min(HD_prime.y, BG_prime.y) - modeleCroix.rows/2;
    int yMax = std::max(HD_prime.y, BG_prime.y)+ modeleCroix.rows/2;

    int largeur = xMax - xMin;
    int hauteur = yMax - yMin;

    int marge = 0; // on garde une marge de 20 pixels au cas ou pour tester

    int x = std::max(0, xMin - marge);
    int y = std::max(0, yMin - marge);
    int w = std::min(imageRedressee.cols - x, largeur + (marge * 2));
    int h = std::min(imageRedressee.rows - y, hauteur + (marge * 2));

    cv::Rect recadrage(x, y, w, h); // Rectangle definissant la nouvelle page

    Mat imageResize = imageRedressee(recadrage);

    imshow("Image recadree", imageResize);

    waitKey(0);
    return 0;

}

int main() {
    rotation();
}
