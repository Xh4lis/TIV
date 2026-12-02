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

Mat rotation(const cv::Mat& img, const cv::Mat& modeleCroix, float& echelle)
{
    echelle = 0.3f;
    //on réduit l'image pour la voir
    Mat imageReduite;
    resize(img, imageReduite, Size(), echelle, echelle);
    //imshow("imageReduite", imageReduite);
    
    // Conversion du formulaire en niveaux de gris
    vector<Mat> bgr;
    split(imageReduite, bgr);
    Mat gray = bgr[0].clone();
    Mat diffBleu = bgr[0] - bgr[2];
    Mat masqueBleu;
    threshold(diffBleu, masqueBleu, 30, 255, THRESH_BINARY);
    gray.setTo(255, masqueBleu);

    //imshow("sans bleu", gray);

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

    
    //Calcul de l'angle de la diagonale sur ce scan
    double dy = centreCroixHD.y - centreCroixBG.y;
    double dx = centreCroixHD.x - centreCroixBG.x;
    double angleActuel = atan2(dy, dx) * 180.0 / CV_PI; // Conversion de radians en degrés

    // Définition de l'angle de référence
    double angleReference = -54.7; 

    // Calcul de la correction à appliquer
    double angleCorrection = angleActuel - angleReference;

    // Création de la matrice mathématique de rotation
    // On prend la croix Bas-Gauche comme point de pivot central pour faire tourner la feuille
    Mat matriceRotation = getRotationMatrix2D(centreCroixBG, angleCorrection, 1.0);

    // Application du redressement (Warp)
    Mat imageRedressee;
    warpAffine(imageReduite, imageRedressee, matriceRotation, imageReduite.size(), INTER_LINEAR, BORDER_CONSTANT, Scalar(255, 255, 255));

    //imshow("Formulaire redresse", imageRedressee);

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

    int x = std::max(0, xMin);
    int y = std::max(0, yMin);
    int w = std::min(imageRedressee.cols - x, largeur);
    int h = std::min(imageRedressee.rows - y, hauteur);

    if (w <= 0 || h <= 0) {
        return imageRedressee;
    }

    cv::Rect recadrage(x, y, w, h); // Rectangle definissant la nouvelle page

    Mat imageResize = imageRedressee(recadrage).clone();

    //imshow("Image recadree", imageResize);
    //waitKey(0);
    return imageResize;
    
}

