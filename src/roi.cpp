#include "roi.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <sys/stat.h>
using namespace cv;
using namespace std;
// Liste standard des 14 icônes (ordre officiel des pages d'entraînement 00 et 01)
static const vector<string> LABELS_DEFAUT = {"Accident", "Bomb", "Car", "Casualty", "Electricity", "Fire", "Fire_brigade", "Flood", "Gas", "Injury", "Paramedics", "Person", "Police", "Road_block"};

void exporterSnippets(const cv::Mat& imgCouleurPleineRes, const std::vector<cv::Rect>& cases, const cv::Mat& masqueTrace, float echelle, const std::string& scripter, const std::string& page, const std::vector<std::string>& labels = {}){
    //création du dossier + init
    mkdir("snippets",0777);
    float invScale = 1.0f/echelle;
    int nbCasesTotales = static_cast<int>(cases.size());
    int nbCols = (nbCasesTotales%6==0)?6:5; //5col de dessins mais 6 si la colonne modele est incluse (jsp trop)
    int snippetsExportes = 0;
    //on parcourt les colonnes
    for(int i=0; i<nbCasesTotales; i++){
        int row,col;
        if(nbCols==6){
            row=(i/6)+1;
            col=i%6;
            if(col==0) continue; //ignore la colonne 0
        } else {
            row=(i/5)+1;
            col=i%5+1;
        }
        //label de la ligne
        string labelName = "unknown";
        if (!labels.empty() && (row - 1) < static_cast<int>(labels.size())) {
            labelName = labels[row - 1];
        } else if ((row - 1) < static_cast<int>(LABELS_DEFAUT.size())) {
            labelName = LABELS_DEFAUT[row - 1];
        }
        //marge intérieure pour qu'on ait plus la bordure de la grille
        Rect caseRect = cases[i];
        int marge=4; //hardcodé en flat
        Rect innerCase(caseRect.x+marge,caseRect.y+marge, caseRect.width-2*marge, caseRect.height-2*marge);
        innerCase = innerCase & Rect(0, 0, masqueTrace.cols, masqueTrace.rows); //une par default
        //extraction du masque de tracé
        Mat traceDansCase=masqueTrace(innerCase);
        vector<Point> pointsTrace;
    }

}