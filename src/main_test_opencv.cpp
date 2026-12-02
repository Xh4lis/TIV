#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <opencv2/opencv.hpp>
#include "rotation.hpp"
#include "grille.hpp"
#include "trace.hpp"
#include "roi.hpp"
#include "page_code.hpp"
#include "train_test.hpp"
#include "detect_imagettes.hpp"
#include "match_modeles.hpp"
using namespace cv;
using namespace std;

int main(int argc, char** argv)
{
    // Chargement de l'image source et de la croix de référence
    string chemin = "../NicIcon/all-scans/03310.png";
    if (argc > 1){
        chemin = argv[1];
    }
  
  
    Mat img = imread(chemin, IMREAD_COLOR);
    Mat croix = imread("../croix.png", IMREAD_GRAYSCALE);
    float echelle = 1.0f;
    // Etape 0 : Pre-traitement, Redressement et Recentrage sur les croix
    Mat imgTreated = rotation(img, croix, echelle);

    // Etape 3 : Detection Training (T) & Identification des modeles (colonne 0)
    bool training = detecterT(imgTreated, echelle);
    cout << "Training : " << training << endl;
    
    // Etape 4 : Extraction du code binaire (numero de formulaire / scripteur / page)
    int codeForm = detecterPage(imgTreated);
    int numeroPage = (codeForm >= 100) ? (codeForm % 100) : codeForm;
    int numeroScripteur = (codeForm >= 100) ? (codeForm / 100) : 0;
    cout << "Code lu : " << codeForm
         << " | Scripteur : " << numeroScripteur
         << " | Page : " << numeroPage << endl;

    // Filtrage des anomalies (workflow.md 2.1 : pages 22 et 23 = texte libre, aucune icone)
    if (numeroPage == 22 || numeroPage == 23) {
        cout << "Page d'anomalie (texte libre) detectee (" << numeroPage << "), formulaire ignore." << endl;
        return 0;
    }
    // Etape 1 : Detection de la grille & localisation des cases
    Mat grille = extraireGrille(imgTreated);
    vector<Rect> cases = localiserCases(grille);

    // Etape 2 : Extraction du trace manuscrit (encre bleue)
    Mat trace = extraireTrace(imgTreated, 80);

    
    vector<string> labels;
    if (!training) {
        // Pages 02..21 : ordre aleatoire, on reconnait les modeles de chaque ligne
        vector<Modele> modeles = chargerModeles("../raw_imagettes");
        vector<Vignette> vignettes = detecterVignettes(img, echelle, false);

        Mat petite, gris;
        resize(img, petite, Size(), echelle, echelle, INTER_AREA);
        cvtColor(petite, gris, COLOR_BGR2GRAY);

        for (const auto& v : vignettes) {
            Rect z(cvRound(v.zone.x * echelle), cvRound(v.zone.y * echelle),
                   cvRound(v.zone.width * echelle), cvRound(v.zone.height * echelle));
            z &= Rect(0, 0, gris.cols, gris.rows);
            if (z.width < 20 || z.height < 20 || modeles.empty()) {
                labels.push_back("unknown");
                continue;
            }
            ResultatModele r = reconnaitreModele(gris(z), modeles, cvRound(v.hauteurCase * echelle));
            labels.push_back(r.indice >= 0 ? modeles[r.indice].label : "unknown");
        }
    }
    // Note : si training == true (pages 00..01), labels reste vide et exporterSnippets
    // utilise l'ordre officiel fixe (LABELS_DEFAUT).
    // Etapes 5 & 6 : Extraction des ROI & Exportation Verite Terrain (.png + .txt)
    ostringstream ssScripter, ssPage;
    ssScripter << setw(3) << setfill('0') << numeroScripteur;
    ssPage << setw(2) << setfill('0') << max(0, numeroPage);

    exporterSnippets(imgTreated, cases, trace, 1.0f, ssScripter.str(), ssPage.str(), labels);

    return 0;
}