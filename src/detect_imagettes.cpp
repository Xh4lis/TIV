#include "opencv2/imgproc.hpp"
#include "opencv2/imgcodecs.hpp"
#include "opencv2/highgui.hpp"
#if __has_include("opencv2/geometry/2d.hpp")
#include "opencv2/geometry/2d.hpp"
#endif
#include "detect_imagettes.hpp"
#include <algorithm>
#include <iostream>
#include <sys/stat.h>

using namespace cv;
using namespace std;

static const int NB_COLONNES = 5; // 5 cases manuscrites par ligne (+ le modèle imprimé)

static double mediane(vector<int> v) {
    if (v.empty()) return 0;
    sort(v.begin(), v.end());
    return v[v.size() / 2];
}

// Étape 1 : extraction de la grille (traits noirs horizontaux + verticaux)
static Mat extraireGrille(const Mat& petite) {
    Mat gray, binInv;
    cvtColor(petite, gray, COLOR_BGR2GRAY);
    threshold(gray, binInv, 0, 255, THRESH_BINARY_INV | THRESH_OTSU);

    // longueur du noyau relative à la taille de l'image (robuste au facteur d'échelle)
    int lon = max(20, petite.cols / 25);
    Mat horizontal, vertical;
    morphologyEx(binInv, horizontal, MORPH_OPEN, getStructuringElement(MORPH_RECT, Size(lon, 1)));
    morphologyEx(binInv, vertical, MORPH_OPEN, getStructuringElement(MORPH_RECT, Size(1, lon)));

    Mat grille;

    add(horizontal, vertical, grille);
    // on épaissit un peu pour boucher les petites coupures dans les traits
    dilate(grille, grille, getStructuringElement(MORPH_RECT, Size(3, 3)));
    return grille;
}

// Étape 2 : cases = composantes connexes de l'inverse de la grille
static vector<Rect> trouverCases(const Mat& grille) {
    Mat inv, labels, stats, centroids;
    bitwise_not(grille, inv);
    int n = connectedComponentsWithStats(inv, labels, stats, centroids, 4);

    double aireImg = (double)grille.rows * grille.cols;
    vector<Rect> candidates;
    for (int i = 1; i < n; i++) {
        Rect r(stats.at<int>(i, CC_STAT_LEFT), stats.at<int>(i, CC_STAT_TOP),
               stats.at<int>(i, CC_STAT_WIDTH), stats.at<int>(i, CC_STAT_HEIGHT));
        double aire = stats.at<int>(i, CC_STAT_AREA);
        double ratio = (double)r.width / r.height;
        // cases à peu près carrées, ni minuscules (bruit) ni énormes (fond / page)
        if (aire > aireImg * 0.0015 && aire < aireImg * 0.05 && ratio > 0.6 && ratio < 1.7)
            candidates.push_back(r);
    }
    if (candidates.empty()) return candidates;

    // on ne garde que les cases dont la taille est proche de la taille médiane
    vector<int> ws, hs;
    for (auto& r : candidates) { ws.push_back(r.width); hs.push_back(r.height); }
    double mw = mediane(ws), mh = mediane(hs);
    vector<Rect> cases;
    for (auto& r : candidates)
        if (abs(r.width - mw) < 0.3 * mw && abs(r.height - mh) < 0.3 * mh)
            cases.push_back(r);
    return cases;
}

// Étape 3 : regroupement en lignes, cases triées de gauche à droite (rien n'est retiré)
static vector<vector<Rect>> grouperLignes(vector<Rect> cases) {
    vector<vector<Rect>> lignes;
    if (cases.empty()) return lignes;

    sort(cases.begin(), cases.end(), [](const Rect& a, const Rect& b) {
        return a.y + a.height / 2 < b.y + b.height / 2;
    });
    int hMed = cases[0].height;
    for (auto& c : cases) {
        int cy = c.y + c.height / 2;
        if (lignes.empty()) { lignes.push_back({c}); continue; }
        const Rect& ref = lignes.back()[0];
        if (abs(cy - (ref.y + ref.height / 2)) < hMed / 2) lignes.back().push_back(c);
        else lignes.push_back({c});
    }
    for (auto& l : lignes)
        sort(l.begin(), l.end(), [](const Rect& a, const Rect& b) { return a.x < b.x; });
    return lignes;
}

// ---------------------------------------------------------------------------
// Détection des vignettes (modèles imprimés) : uniquement la colonne de gauche
// ---------------------------------------------------------------------------
vector<Vignette> detecterVignettes(const Mat& imgOrig, double echelle, bool debug) {
    vector<Vignette> resultat;

    Mat petite;
    resize(imgOrig, petite, Size(), echelle, echelle, INTER_AREA);

    // la grille ne sert qu'à connaitre la position verticale des lignes
    // et la limite gauche des cases manuscrites
    Mat grille = extraireGrille(petite);
    vector<Rect> cases = trouverCases(grille);
    vector<vector<Rect>> lignes = grouperLignes(cases);
    if (lignes.empty()) return resultat;

    // 1) on ne garde que la colonne de gauche : tout ce qui est à gauche
    //    de la case manuscrite la plus à gauche de la page
    int xMin = petite.cols;
    for (const auto& c : cases) xMin = min(xMin, c.x);
    int xBande = max(10, xMin - 2);
    Mat bande = petite(Rect(0, 0, xBande, petite.rows));

    // 2) encre imprimée = sombre ET peu saturée (le bleu manuscrit est exclu)
    Mat gris, hsv, sombre, peuSature, encre;
    cvtColor(bande, gris, COLOR_BGR2GRAY);
    cvtColor(bande, hsv, COLOR_BGR2HSV);
    vector<Mat> ch;
    split(hsv, ch);
    threshold(gris, sombre, 0, 255, THRESH_BINARY_INV | THRESH_OTSU);
    threshold(ch[1], peuSature, 80, 255, THRESH_BINARY_INV);
    bitwise_and(sombre, peuSature, encre);

    Mat dbg;
    if (debug) {
        dbg = petite.clone();
        line(dbg, Point(xBande, 0), Point(xBande, dbg.rows), Scalar(0, 0, 255), 1);
    }

    double k = 1.0 / echelle;
    Rect limites(0, 0, imgOrig.cols, imgOrig.rows);

    for (size_t i = 0; i < lignes.size(); i++) {
        // 3) bande verticale de la ligne : centre et hauteur médians de ses cases
        vector<int> cys, hs;
        for (const auto& c : lignes[i]) { cys.push_back(c.y + c.height / 2); hs.push_back(c.height); }
        int cy = cvRound(mediane(cys));
        int h = cvRound(mediane(hs));

        Rect zone(0, cy - cvRound(0.55 * h), xBande, cvRound(1.1 * h));
        zone &= Rect(0, 0, bande.cols, bande.rows);

        Vignette v;
        v.ligne = (int)i + 1;
        v.trouvee = false;
        v.zone = Rect(0, cvRound(zone.y * k), cvRound(zone.width * k), cvRound(zone.height * k)) & limites;
        v.hauteurCase = cvRound(h * k);
        if (zone.width < 10 || zone.height < 10) { resultat.push_back(v); continue; }

        // 4) la vignette = tout l'encre de la zone (icone + texte "medium"...),
        //    on regroupe les traits par dilatation
        Mat e = encre(zone).clone();
        int taille = max(3, zone.height / 12);
        dilate(e, e, getStructuringElement(MORPH_ELLIPSE, Size(taille, taille)));
        vector<vector<Point>> contours;
        findContours(e, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

        Rect englobant;
        for (auto& c : contours) {
            Rect b = boundingRect(c);
            if (b.area() < 10) continue; // poussières
            englobant = englobant.area() == 0 ? b : (englobant | b);
        }
        if (englobant.area() > 0.02 * zone.area()) {
            Rect rp(englobant.x + zone.x, englobant.y + zone.y, englobant.width, englobant.height);
            int pad = cvRound(3 * k);
            Rect r(cvRound(rp.x * k) - pad, cvRound(rp.y * k) - pad,
                   cvRound(rp.width * k) + 2 * pad, cvRound(rp.height * k) + 2 * pad);
            v.rect = r & limites;
            v.image = imgOrig(v.rect).clone();
            v.trouvee = true;
            if (debug) rectangle(dbg, rp, Scalar(0, 200, 0), 1);
        }
        if (debug) rectangle(dbg, zone, Scalar(255, 0, 0), 1);
        resultat.push_back(v);
    }

    if (debug) {
        imshow("encre imprimee", encre);
        imshow("vignettes", dbg);
        cout << lignes.size() << " lignes, bande gauche de largeur " << xBande << " px (image reduite)" << endl;
    }
    return resultat;
}

int testVignettes(const string& chemin) {
    Mat img = imread(chemin, IMREAD_COLOR);
    if (img.empty()) {
        cout << "Erreur de chargement de l'image : " << chemin << endl;
        return -1;
    }
    vector<Vignette> vignettes = detecterVignettes(img, 0.3, true);

    mkdir("../vignettes_test", 0777);
    int n = 0;
    for (auto& v : vignettes) {
        if (!v.trouvee) { cout << "Ligne " << v.ligne << " : vignette NON trouvee" << endl; continue; }
        imwrite("../vignettes_test/vignette_" + to_string(v.ligne) + ".png", v.image);
        n++;
    }
    cout << n << "/" << vignettes.size() << " vignettes sauvegardees dans ../vignettes_test" << endl;
    waitKey(0);
    return 0;
}