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
#include "train_test.hpp"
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
    Mat imgTreated = rotation(img, croix);

    int numeroPage = detecterPage(imgTreated);
    cout << "Numéro de Page : " << numeroPage << endl;

    //template matching sur le T 
    bool training = detecterT(imgTreated);

    // Grille & Cases
    Mat grille = extraireGrille(imgTreated);
    vector<Rect> cases = localiserCases(grille);

    // Trace manuscrit
    Mat trace = extraireTrace(imgTreated, 80);

    float echelle = 0.3f;
    string scripter = "033";
    string pageStr =  to_string(numeroPage);

    // Extraction & Export
    exporterSnippets(img, cases, trace, echelle, scripter, pageStr);

    //template matching vignettes
    vector<Vignette> vignettes = testMatchModeles(chemin, "../raw_imagettes");
    return 0;

}