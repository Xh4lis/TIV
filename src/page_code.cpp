#include "page_code.hpp"
#include <iostream>
#include <vector>
#include <numeric>
#include <algorithm>

using namespace cv;
using namespace std;


//cobe_binaire = 32767 - num_form
//num_form = scripteur * 100 + page
//num_form = 32767 - code_binaire
//page = num_form (mod 100)

//ex: 01103.png, scripteur 11, page 03
int detecterPage(const Mat& imgRedressee){
    //ROI
    //à voir à l'échelle mais entre 13% et 22% de l'image en Y 
    //et 45% et 98% en X
    int H = imgRedressee.rows;
    int W = imgRedressee.cols;
    int y1 = static_cast<int>(0.02*H);
    int y2 = static_cast<int>(0.22*H);
    int x1 = static_cast<int>(0.45*W);
    int x2 = static_cast<int>(0.98*W);
    Rect roiRect(x1,y1,x2-x1,y2-y1);
    roiRect = roiRect & Rect(0,0,W,H); //au moins quelque chose qui fait toute la page
    Mat roi = imgRedressee(roiRect);
    //niveaux de gris si pas fait;
    Mat grayRoi;
    if(roi.channels()==3){
        cvtColor(roi,grayRoi,COLOR_BGR2GRAY);
    }else{
        grayRoi = roi;
    }
    //Binarisation    
    Mat binInv;
    threshold(grayRoi, binInv, 140, 255, THRESH_BINARY_INV);
    //identification de la bande via composantes connexes
     Mat labels, stats, centroids;
    int nLabels = connectedComponentsWithStats(binInv, labels, stats, centroids);
    int roiW = roi.cols;
    int bestIdx = -1;
    int maxW = 0;
    for (int i = 1; i < nLabels; ++i) {
        int wComp = stats.at<int>(i, CC_STAT_WIDTH);
        int hComp = stats.at<int>(i, CC_STAT_HEIGHT);
        // La bande fait environ 34% de la largeur totale de la page et a un fort ratio d'aspect
        if (wComp > 0.45 * roiW && (static_cast<double>(wComp) / max(1, hComp)) > 6.0) {
            if (wComp > maxW) {
                maxW = wComp;
                bestIdx = i;
            }
        }
    }    
    if (bestIdx == -1) {
        cerr << "Bande code page non trouvee dans la ROI." << endl;
        return -1;
    }
    int bx = stats.at<int>(bestIdx, CC_STAT_LEFT);
    int by = stats.at<int>(bestIdx, CC_STAT_TOP);
    int bw = stats.at<int>(bestIdx, CC_STAT_WIDTH);
    int bh = stats.at<int>(bestIdx, CC_STAT_HEIGHT);
    //Projection 1D
    int yBandStart = by + static_cast<int>(0.25 * bh);
    int yBandEnd   = by + static_cast<int>(0.75 * bh);
    Rect stripRect = Rect(bx, yBandStart, bw, max(1, yBandEnd - yBandStart)) & Rect(0, 0, grayRoi.cols, grayRoi.rows);
    if (stripRect.width <= 0 || stripRect.height <= 0) {
        return -1;
    }
    Mat stripMat = grayRoi(stripRect);
    Mat proj1D;
    reduce(stripMat, proj1D, 0, REDUCE_AVG, CV_32F);
    //on sépare en 15 parties régulières
    double slotWidth = static_cast<double>(bw) / 15.0;
    int binaryCode = 0;
    for (int s = 0; s < 15; ++s) {
        int midX = static_cast<int>((s + 0.5) * slotWidth);
        midX = max(0, min(midX, bw - 1));
        // Moyenne locale sur 3 colonnes pour lisser d'éventuels bruits
        float val = 0.0f;
        int count = 0;
        for (int dx = -1; dx <= 1; ++dx) {
            int cx = midX + dx;
            if (cx >= 0 && cx < bw) {
                val += proj1D.at<float>(0, cx);
                count++;
            }
        }
        val = val / count;
        //<160 barre noir, sinon blanc
        int bit = (val<160.0f)?1:0;
        binaryCode = (binaryCode<<1)|bit;
    }
    //code
    int formId = 32767 - binaryCode;
    int pageNumber = formId%100;
    return formId;
}