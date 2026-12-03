#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <opencv4/opencv2/imgcodecs.hpp>
#include <opencv4/opencv2/imgproc.hpp>
#include <opencv4/opencv2/opencv.hpp>
#include <opencv4/opencv2/core/cvstd.hpp>
#include <opencv4/opencv2/core/fast_math.hpp>
#include <opencv4/opencv2/core/mat.hpp>
#include <opencv4/opencv2/core/types.hpp>
#include <opencv4/opencv2/core/utils/filesystem.hpp>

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

static int extraireCodeAttendu(const string& chemin) {
    size_t slash = chemin.find_last_of("/\\");
    string nom = (slash == string::npos) ? chemin : chemin.substr(slash + 1);
    size_t dot = nom.find_last_of('.');
    if (dot != string::npos) nom = nom.substr(0, dot);
    if (nom.size() != 5) return -1;
    for (char c : nom) {
        if (c < '0' || c > '9') return -1;
    }
    return stoi(nom);
}

int main(int argc, char** argv)
{
    vector<string> fichiers;
    if (argc > 1) {
        string arg = argv[1];
        if (utils::fs::isDirectory(arg)) {
            fichiers = collecterScans(arg);
        } else {
            fichiers.push_back(arg);
        }
    } else {
        fichiers = collecterScans("../echantillon100");
    }
    if (fichiers.empty()) {cerr << "Aucun fichier .png trouve." << endl; return -1;}
    cout << "Traitement de " << fichiers.size() << " fichier(s)" << endl;

    // Compteurs statistiques
    int nbTraitees = 0, nbErreurs = 0, failCrop = 0; // dû aux détrompeurs
    int nbCodesLus = 0, nbCodesEchec = 0, nbCodesExacts = 0, nbAvecNomValide = 0; //codes lu/fail lu/vrai code (nom image)
    int nbEcarteesTexte = 0; // Texte ou training
    int nbRoiAppelees = 0, nbGrilles35 = 0, nbGrillesPartielles = 0, nbGrillesVides = 0; //Traitement grille
    int nbTotalCases = 0, nbLabelsTotal = 0, nbLabelsUnknown = 0; // Trouver les cases et les labels
    int nbVraiesTraining = 0, nbTrainingDetectees = 0, nbFauxPositifsT = 0;
    int nbVraiesTexte = 0, nbTexteDetectees = 0;

    // J'ai bougé les deux en dessous car ne servent à rien d'être rechargés à chaque itération
    vector<Modele> modeles = chargerModeles("../raw_imagettes");
    Mat croix = imread("../croix.png", IMREAD_GRAYSCALE);

    for (size_t idx = 0; idx < fichiers.size(); ++idx) {
        const string& chemin = fichiers[idx];
        Mat img = imread(chemin, IMREAD_COLOR);
        if (img.empty()) {cerr << "Erreur de chargement : " << chemin << endl; nbErreurs++; continue;}
        nbTraitees++;
        float echelle = 1.0f;
        // Etape 0 : Pre-traitement, Redressement et Recentrage sur les croix
        Mat imgTreated = rotation(img, croix, echelle);
        if (imgTreated.empty()) {failCrop++; continue;}
        // Etape 3 : Detection Training (T)
        bool training = detecterT(img, 1.0f);
        // Etape 4 : Extraction du code binaire (numero de formulaire / scripteur / page)
        // TESTS SUR LES CODES
        int codeForm = detecterPage(imgTreated);
        if (codeForm >= 0) nbCodesLus++; else nbCodesEchec++;
        int codeBon = extraireCodeAttendu(chemin);
        if (codeBon >= 0) {
            nbAvecNomValide++;
            if (codeBon==codeForm) nbCodesExacts++;
        }
        int pageBonne = codeBon%100; // la vraie page
        int numeroPage = codeForm%100; //notre page
        int numeroScripteur = (codeForm >= 100) ? (codeForm / 100) : 0; //notre scripteu!r
        if (pageBonne==0 || pageBonne==1) {
            nbVraiesTraining++;
        } else if (pageBonne==22 || pageBonne==23){
            nbVraiesTexte++;
        } else if (training && !(numeroPage == 22 || numeroPage == 23)){
            nbFauxPositifsT++;
        }
        cout << "[" << (idx + 1) << "/" << fichiers.size() << "] " << chemin
            << " | Training : " << training
            << " | Code : " << codeForm
            << " | Scripteur : " << numeroScripteur
            << " | Page : " << numeroPage << endl;
        // Filtrage des anomalies (workflow.md 2.1 : pages 22 et 23 = texte libre, aucune icone)
        //if (numeroPage == 22 || numeroPage == 23) {cout << "  -> Page d'anomalie (" << numeroPage << "), formulaire ignore." << endl; nbEcarteesTexte++; nbTexteDetectees++; continue;}
        // Etape 1 : Detection de la grille & localisation des cases
        Mat grille = extraireGrille(imgTreated);
        vector<Rect> cases = localiserCases(grille);
        // Etape 2 : Extraction du trace manuscrit (encre bleue)
        Mat trace = extraireTrace(imgTreated, 80);
        // Etape 3 : Identification des modeles (colonne 0) si page de donnees
        vector<string> labels;
        if (!training) {
            nbTotalCases += static_cast<int>(cases.size());
            if (cases.empty()) nbGrillesVides++;
            else if (cases.size() == 35) nbGrilles35++;
            else nbGrillesPartielles++;

            vector<Vignette> vignettes = detecterVignettes(img, echelle, false);
            if (vignettes.empty()) {
                nbEcarteesTexte++;
                nbTexteDetectees++;
                continue;
            }
            Mat petite, gris;
            resize(img, petite, Size(), echelle, echelle, INTER_AREA);
            cvtColor(petite, gris, COLOR_BGR2GRAY);
            for (const auto& v : vignettes) {
                Rect z(cvRound(v.zone.x * echelle), cvRound(v.zone.y * echelle),
                    cvRound(v.zone.width * echelle), cvRound(v.zone.height * echelle));
                z &= Rect(0, 0, gris.cols, gris.rows);
                if (z.width < 20 || z.height < 20 || modeles.empty()) {
                    labels.push_back("unknown");
                    nbLabelsUnknown++;
                    nbLabelsTotal++;
                    continue;
                }
                ResultatModele r = reconnaitreModele(gris(z), modeles, cvRound(v.hauteurCase * echelle));
                string lbl = r.indice >= 0 ? modeles[r.indice].label : "unknown";
                if (lbl == "unknown") nbLabelsUnknown++;
                nbLabelsTotal++;
                labels.push_back(lbl);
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
            nbRoiAppelees++;
            exporterSnippets(imgTreated, cases, trace, 1.0f, ssScripter.str(), ssPage.str(), labels);
        } else {
            cout << "  -> Page d'entrainement (T = 1), ecartee de la ROI." << endl;
            nbTrainingDetectees++;
        }
    }

    vector<cv::String> snippetsPng;
    if (utils::fs::exists("snippets")) {
        utils::fs::glob("snippets", "*.png", snippetsPng, true);
    }

    cout << "\nStats Réultats" << endl;
    cout << "- Images trouvees : " << fichiers.size() << " (traitees: " << nbTraitees << ", erreurs: " << nbErreurs << ", crop vide/fail (pas réussi à charger): " << failCrop << ")" << endl;
    cout << "- Code page (detecterPage) : " << nbCodesLus << " lus, " << nbCodesEchec << " echecs (-1), " << nbCodesExacts << "codes bons (par rapport au nom du fichier)" << endl;
    cout << "- Pages ecartees (pas des formulaires): " << (nbEcarteesTexte + nbTrainingDetectees) << " (texte 22/23 (1 23 seulement normalement): " << nbEcarteesTexte << ", training T trouvé avec template matching: " << nbTrainingDetectees << ")" << endl;
    cout << "- Pages envoyées dans le traitement : " << nbRoiAppelees << " (grilles de 35 cases: " << nbGrilles35 << ", partielles (différent de 35 cases): " << nbGrillesPartielles << ", 0 case: " << nbGrillesVides << ")" << endl;
    cout << "- Cases detectees / Labels : " << nbTotalCases << " cases, " << (nbLabelsTotal - nbLabelsUnknown) << "/" << nbLabelsTotal << " labels reconnus (labels unknown: " << nbLabelsUnknown << ")" << endl;
    cout << "- Imagettes extraites dans ./snippets/ : " << snippetsPng.size() << endl;
    if (nbAvecNomValide > 0) { //Stats seulement avec un nom détecté
        cout << "\nVérité terrain stats :" << endl;
        cout << "- Codes bons ratio: " << nbCodesExacts << "/" << nbAvecNomValide << endl;
        cout << "- Detection Training (T)      : " << nbTrainingDetectees << "/" << nbVraiesTraining << " (faux positifs sur donnees: " << nbFauxPositifsT << ")" << endl;
        cout << "- Detection Texte (22/23)     : " << nbTexteDetectees << "/" << nbVraiesTexte << endl;
        cout << "- Codes exacts (pages 02..21) : " << nbCodesExacts << "/" << nbCodesLus+nbCodesEchec << endl;
    }

    return 0;
}
