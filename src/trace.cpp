#include "opencv2/imgproc.hpp"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"
#include <unistd.h>
#include <iostream>
#include <opencv2/opencv.hpp>

using namespace cv;
using namespace std;


int trace(){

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
    //PARTIE 2 : ETUDE DES COMPOSANTES HSV
    //décomposition HSV
    Mat hsvImg;
    cvtColor(imageReduite, hsvImg, COLOR_BGR2HSV);

    //séparer les canaux
    vector<Mat> channels;
    split(hsvImg, channels);

    //affichage
    //imshow("Canal S", channels[1]);
    //Observation : Le canal S isole le bleu grace à la forte saturation et atténue les bordures (ce que l'on souhaite)
    Mat imageSeuillage;
    cv::threshold(channels[1], imageSeuillage, 80, 255, cv::THRESH_BINARY);
    //imshow("Image seuillée", imageSeuillage);

    //element structurant pour faire une fermeture
    Mat kernel = getStructuringElement(MORPH_RECT, Size(3, 3));
    Mat imageFermee;
    morphologyEx(imageSeuillage,imageFermee,MORPH_CLOSE,kernel);
    imshow("imageFermee", imageFermee);

    waitKey(0);
    return 0;
}

int main() {
    return trace();
}