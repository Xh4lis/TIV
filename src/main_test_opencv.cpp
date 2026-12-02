#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <opencv2/opencv.hpp>
#include <opencv2/core/utils/filesystem.hpp>

#include "detect_imagettes.hpp"
#include "grille.hpp"
#include "match_modeles.hpp"
#include "page_code.hpp"
#include "roi.hpp"
#include "rotation.hpp"
#include "trace.hpp"
#include "train_test.hpp"

using namespace cv;
using namespace std;

static vector<string> collecterScans(const string& dossierRacine) {
    vector<cv::String> cvFiles;
    if (utils::fs::exists(dossierRacine)) {
        utils::fs::glob(dossierRacine, "*.png", cvFiles, true);
    }

    // Fallback si sorted-scans n'existe pas : parcourir w000-scans .. w034-scans
    if (cvFiles.empty() && utils::fs::exists("../NicIcon")) {
        for (int s = 0; s <= 34; ++s) {
            ostringstream dir;
            dir << "../NicIcon/w" << setw(3) << setfill('0') << s << "-scans";
            if (utils::fs::exists(dir.str())) {
                vector<cv::String> sub;
                utils::fs::glob(dir.str(), "*.png", sub, false);
                cvFiles.insert(cvFiles.end(), sub.begin(), sub.end());
            }
        }
    }

    vector<string> paths(cvFiles.begin(), cvFiles.end());
    sort(paths.begin(), paths.end());
    return paths;
}

int main(int argc, char** argv)
{
    // Chargement de l'image source et de la croix de référence
    string chemin = "../NicIcon/all-scans/03310.png";
    if (argc > 1){
        chemin = argv[1];
        vector<string> fichiers;
        if (argc > 1) {
            string arg = argv[1];
            if (utils::fs::isDirectory(arg)) {
                fichiers = collecterScans(arg);
            } else {
                fichiers.push_back(arg);
            }
        } else {
            fichiers = collecterScans("../NicIcon/sorted-scans");
        }
        if (fichiers.empty()) {cerr << "Aucun fichier .png trouve." << endl; return -1;}
        cout << "Traitement de " << fichiers.size() << " fichier(s)" << endl;
        // J'ai bougé les deux en dessous car ne servent à rien d'être rechargés à chaque itération
        vector<Modele> modeles = chargerModeles("../raw_imagettes");
        Mat croix = imread("../croix.png", IMREAD_GRAYSCALE);
        for (size_t idx = 0; idx < fichiers.size(); ++idx) {
            const string& chemin = fichiers[idx];
            Mat img = imread(chemin, IMREAD_COLOR);
            if (img.empty()) {cerr << "Erreur de chargement : " << chemin << endl; continue;}
            float echelle = 1.0f;
            // Etape 0 : Pre-traitement, Redressement et Recentrage sur les croix
            Mat imgTreated = rotation(img, croix, echelle);
            if (imgTreated.empty()) continue;
            // Etape 3 : Detection Training (T)
            bool training = detecterT(imgTreated, echelle);
            // Etape 4 : Extraction du code binaire (numero de formulaire / scripteur / page)
            int codeForm = detecterPage(imgTreated);
            int numeroPage = (codeForm >= 100) ? (codeForm % 100) : codeForm;
            int numeroScripteur = (codeForm >= 100) ? (codeForm / 100) : 0;
            cout << "[" << (idx + 1) << "/" << fichiers.size() << "] " << chemin
                << " | Training : " << training
                << " | Code : " << codeForm
                << " | Scripteur : " << numeroScripteur
                << " | Page : " << numeroPage << endl;
            // Filtrage des anomalies (workflow.md 2.1 : pages 22 et 23 = texte libre, aucune icone)
            if (numeroPage == 22 || numeroPage == 23) {cout << "  -> Page d'anomalie (" << numeroPage << "), formulaire ignore." << endl; continue;}
            // Etape 1 : Detection de la grille & localisation des cases
            Mat grille = extraireGrille(imgTreated);
            vector<Rect> cases = localiserCases(grille);
            // Etape 2 : Extraction du trace manuscrit (encre bleue)
            Mat trace = extraireTrace(imgTreated, 80);
            // Etape 3 : Identification des modeles (colonne 0) si page de donnees
            vector<string> labels;
            if (!training) {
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
                // Etapes 5 & 6 : Extraction des ROI & Exportation Verite Terrain (.png + .txt)
                ostringstream ssScripter, ssPage;
                if (codeForm >= 100) {
                    ssScripter << setw(3) << setfill('0') << numeroScripteur;
                    ssPage << setw(2) << setfill('0') << max(0, numeroPage);
                } else {
                    ssScripter << "unk";
                    ssPage << setw(2) << setfill('0') << (idx % 100);
                }
                exporterSnippets(imgTreated, cases, trace, 1.0f, ssScripter.str(), ssPage.str(), labels);
            }
        }
    }
    return 0;
}
        