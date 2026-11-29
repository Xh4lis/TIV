
#include "opencv2/imgproc.hpp"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"
#include <unistd.h>
#include <iostream>
#include <opencv2/opencv.hpp>

using namespace cv;
using namespace std;


int grille(){

    char repertoire[1024];
    if (getcwd(repertoire, sizeof(repertoire)) != NULL) {
        cout << "Le répertoire de travail actuel est : " << repertoire << endl;
    }

    Mat img = imread("../NicIcon/all-scans/00103.png", IMREAD_COLOR);
    if (img.empty()) {
        cout << "Erreur de chargement de l'image" << endl;
        return -1;
    }
    
    Mat imageReduite;
    imshow("image", img);
    resize(img, imageReduite, Size(), 0.3, 0.3);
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
    //réalisation d'un seuillage imparfait
    //l'extraction en amont de la grille va permettre d'extraire les coordonnées pour associé les imagettes à leur coordonnées respectives
    //Choix du canal S au vu de l'encre bleue sur l'image originale (encre bleue est une encre très saturée contrairement au noir)
    //Le canal S met donc en avant le bleu et efface le noir
    // ==> ce qu'on souhaite car on veut faire disparaitre les contours
    //Choix sur seuillage binaire : Comme après on cherche à isoler les images, le seuillage binaire
    // permet de faire tomber à 0 la faible saturation et ) 255 la saturation élevée.
    //Après le seuillage il faudra detecter les contours pour isoler nos imagettes
    //Paramètres du seuillage peut être à améliorer
    //j'ai essayé une fermeture après
}

int main(){
    int i = grille();
    
    return 0;
}