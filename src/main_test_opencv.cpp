#include "opencv2/imgproc.hpp"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"
#include <unistd.h>
#include <iostream>
#include <opencv2/opencv.hpp>
#include "rotation.hpp"
#include "grille.hpp"
#include "trace.hpp"
#include "roi.hpp"
#include "page_code.hpp"
#include "match_modeles.hpp"
using namespace cv;
using namespace std;
String winName="False color";
static const String ColorMaps[] = { "Autumn", "Bone", "Jet", "Winter", "Rainbow", "Ocean", "Summer", "Spring",
                                    "Cool", "HSV", "Pink", "Hot", "Parula", "Magma", "Inferno", "Plasma", "Viridis",
                                    "Cividis", "Twilight", "Twilight Shifted", "Turbo", "User defined (random)" };

int main(int argc, char** argv)
{
    // Chargement des images
    string chemin = "../NicIcon/all-scans/03310.png";
    if (argc > 1){
        chemin = argv[1];
    }
    Mat img = imread(chemin, IMREAD_COLOR);
    Mat croix = imread("../croix.png", IMREAD_GRAYSCALE);
    /*Mat imgTreated = rotation(img, croix);

    int numeroPage = detecterPage(imgTreated);
    cout << "Numéro de Page : " << numeroPage << endl;

    //template matching sur le T 
    //bool training = test(imgTreated);

    // Grille & Cases
    Mat grille = extraireGrille(imgTreated);
    vector<Rect> cases = localiserCases(grille);

    // Trace manuscrit
    Mat trace = extraireTrace(imgTreated, 80);

    float echelle = 0.3f;
    string scripter = "033";
    string pageStr =  to_string(numeroPage);

    // Extraction & Export
    exporterSnippets(img, cases, trace, echelle, scripter, pageStr);*/
    //template matching vignettes
    vector<Vignette> vignettes = testMatchModeles(chemin, "../raw_imagettes");
    return 0;

    /*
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
    */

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