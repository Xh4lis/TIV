#include "opencv2/imgproc.hpp"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"
#include "match_modeles.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <map>
#include <sys/stat.h>

using namespace cv;
using namespace std;

struct EntreeModele { const char* fichier; const char* label; };
static const EntreeModele ENTREES[] = {
    {"Accident.png", "accident"},   {"Bomb.png", "bomb"},           {"Car.png", "car"},
    {"Casuality.png", "casualty"},  {"Electricity.png", "electricity"}, {"Fire.png", "fire"},
    {"Fire_brigade.png", "firebrigade"}, {"Flood.png", "flood"},    {"Gas.png", "gas"},
    {"Injury.png", "injury"},       {"Paramedics.png", "paramedics"}, {"Person.png", "person"},
    {"Police.png", "police"},       {"Road_block.png", "roadblock"}
};

// seuils pour signaler une reconnaissance douteuse dans le rapport
static const double SCORE_MIN = 0.45;
static const double MARGE_MIN = 0.05;

vector<Modele> chargerModeles(const string& dossier) {
    vector<Modele> modeles;
    for (const auto& e : ENTREES) {
        Mat g = imread(dossier + "/" + e.fichier, IMREAD_GRAYSCALE);
        if (g.empty()) {
            cout << "Modele introuvable : " << dossier << "/" << e.fichier << endl;
            continue;
        }
        modeles.push_back({e.label, g});
    }
    return modeles;
}

ResultatModele reconnaitreModele(const Mat& region, const vector<Modele>& modeles, int hauteurRef) {
    const int NB_ECHELLES = 10;
    vector<double> meilleur(modeles.size(), -1.0);

    for (size_t i = 0; i < modeles.size(); i++) {
        for (int s = 0; s < NB_ECHELLES; s++) {
            // hauteur du modèle testée : de 30% à 100% de la hauteur d'une case
            double h = hauteurRef * (0.3 + 0.7 * s / (NB_ECHELLES - 1));
            double f = h / modeles[i].gris.rows;
            Mat t;
            resize(modeles[i].gris, t, Size(), f, f, INTER_AREA);
            if (t.cols < 8 || t.rows < 8 || t.cols >= region.cols || t.rows >= region.rows) continue;

            Mat res;
            matchTemplate(region, t, res, TM_CCOEFF_NORMED);
            double mx;
            minMaxLoc(res, nullptr, &mx);
            if (std::isfinite(mx)) meilleur[i] = max(meilleur[i], mx);
        }
    }

    ResultatModele r{-1, -1.0, -1.0};
    for (size_t i = 0; i < modeles.size(); i++) {
        if (meilleur[i] > r.score) { r.score2 = r.score; r.score = meilleur[i]; r.indice = (int)i; }
        else if (meilleur[i] > r.score2) r.score2 = meilleur[i];
    }
    return r;
}

// Reconnaissance du modèle de chaque ligne, dans la colonne de gauche uniquement.
// Renvoie ligne -> résultat.
static map<int, ResultatModele> etiqueterLignes(const Mat& gris, const vector<Vignette>& vignettes,
                                                const vector<Modele>& modeles, double echelle,
                                                map<int, Rect>* zones = nullptr) {
    map<int, ResultatModele> resultats;
    for (const auto& v : vignettes) {
        Rect z(cvRound(v.zone.x * echelle), cvRound(v.zone.y * echelle),
               cvRound(v.zone.width * echelle), cvRound(v.zone.height * echelle));
        z &= Rect(0, 0, gris.cols, gris.rows);
        if (z.width < 20 || z.height < 20) { resultats[v.ligne] = {-1, -1.0, -1.0}; continue; }
        if (zones) (*zones)[v.ligne] = z;
        resultats[v.ligne] = reconnaitreModele(gris(z), modeles, cvRound(v.hauteurCase * echelle));
    }
    return resultats;
}

static bool douteux(const ResultatModele& r) {
    return r.indice < 0 || r.score < SCORE_MIN || (r.score - r.score2) < MARGE_MIN;
}

vector<Vignette> testMatchModeles(const string &chemin, const string &dossierModeles) {
    Mat img = imread(chemin, IMREAD_COLOR);
    if (img.empty()) { cout << "Erreur de chargement : " << chemin << endl; throw runtime_error("Erreur de chargement"); }
    vector<Modele> modeles = chargerModeles(dossierModeles);
    if (modeles.empty()) throw runtime_error("Aucun modèle chargé");

    const double echelle = 0.3;
    vector<Vignette> vignettes = detecterVignettes(img, echelle, false);

    Mat petite, gris;
    resize(img, petite, Size(), echelle, echelle, INTER_AREA);
    cvtColor(petite, gris, COLOR_BGR2GRAY);

    map<int, Rect> zones;
    map<int, ResultatModele> res = etiqueterLignes(gris, vignettes, modeles, echelle, &zones);

    for (auto& kv : res) {
        const ResultatModele& r = kv.second;
        string nom = r.indice >= 0 ? modeles[r.indice].label : "???";
        cout << "Ligne " << kv.first << " : " << nom << " (score " << r.score << ", 2e " << r.score2 << ")"
             << (douteux(r) ? "  INCERTAIN" : "") << endl;
        if (zones.count(kv.first)) {
            rectangle(petite, zones[kv.first], Scalar(255, 0, 0), 1);
            putText(petite, nom, zones[kv.first].tl() + Point(0, -3), FONT_HERSHEY_SIMPLEX, 0.5,
                    douteux(r) ? Scalar(0, 0, 255) : Scalar(0, 150, 0), 1);
        }
    }
    imshow("Modeles reconnus", petite);
    waitKey(0);
    return vignettes;
}

