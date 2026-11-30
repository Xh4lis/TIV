#include "roi.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <sys/stat.h>
#if __has_include("opencv2/geometry/2d.hpp")
#include <opencv2/geometry/2d.hpp>
#endif
using namespace cv;
using namespace std;
// Liste standard des 14 icônes (ordre officiel des pages d'entraînement 00 et 01)
static const vector<string> LABELS_DEFAUT = {"Accident", "Bomb", "Car", "Casualty", "Electricity", "Fire", "Fire_brigade", "Flood", "Gas", "Injury", "Paramedics", "Person", "Police", "Road_block"};

void exporterSnippets(const cv::Mat& imgCouleurPleineRes, const std::vector<cv::Rect>& cases, const cv::Mat& masqueTrace, float echelle, const std::string& scripter, const std::string& page, const std::vector<std::string>& labels){
    if (imgCouleurPleineRes.empty() || masqueTrace.empty() || cases.empty()) {
        cerr << "[exporterSnippets] Entrees vides ou invalides." << endl;
        return;
    }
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
        if (innerCase.width <= 0 || innerCase.height <= 0) continue;
        //extraction du masque de tracé
        Mat traceDansCase=masqueTrace(innerCase);
        vector<Point> pointsTrace;
        findNonZero(traceDansCase, pointsTrace);
        int seuilPointsBleus = 20; //définir le nombre de pixels max de couleur bleue (dans l'image)
        if (pointsTrace.size() < seuilPointsBleus) continue;

        //bounding box
        Rect bbox = cv::boundingRect(pointsTrace);
        Rect bboxRed(innerCase.x+bbox.x, innerCase.y+bbox.y,bbox.width, bbox.height);
        //remise à l'echelle        
        int fullX = static_cast<int>(bboxRed.x * invScale);
        int fullY = static_cast<int>(bboxRed.y * invScale);
        int fullW = static_cast<int>(bboxRed.width * invScale);
        int fullH = static_cast<int>(bboxRed.height * invScale);
        int pad = 3;
        fullX = max(0, fullX - pad);
        fullY = max(0, fullY - pad);
        fullW = min(imgCouleurPleineRes.cols - fullX, fullW + 2 * pad);
        fullH = min(imgCouleurPleineRes.rows - fullY, fullH + 2 * pad);
        if (fullW <= 0 || fullH <= 0) continue;
        Rect fullROI(fullX,fullY,fullW,fullH);
        Mat snippet = imgCouleurPleineRes(fullROI);
        //formatage iconeID_scripter_page_row_col
        stringstream baseName;
        baseName << "snippets/" << labelName << "_" << scripter << "_" << page << "_" << row << "_" << col;
        string imgPath = baseName.str() + ".png";
        string txtPath = baseName.str() + ".txt";
        //sauvegarde de l'image
        imwrite(imgPath, snippet);
        //sauvegarde du fichier descriptif .txt
        ofstream txtFile(txtPath);
        if (txtFile.is_open()) {
            txtFile << "# NicIcon Ground Truth Annotation" << endl;
            txtFile << "label " << labelName << endl;
            txtFile << "form " << scripter << page << endl;
            txtFile << "scripter " << scripter << endl;
            txtFile << "page " << page << endl;
            txtFile << "row " << row << endl;
            txtFile << "column " << col << endl;
            txtFile.close();
        }
        snippetsExportes++;
    }
    cout << "[exporterSnippets] " << snippetsExportes << " imagettes exportees dans ./snippets/" << endl;
}