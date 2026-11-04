# Workflow d'Analyse d'Image — Partie 1 : Prétraitement & Vérité Terrain

Ce document décrit le pipeline complet de traitement d'images mis en œuvre pour extraire les symboles manuscrits (base NicIcon) à partir de formulaires numérisés et constituer la base de vérité terrain (Ground Truth).

---

## 1. Diagramme du Pipeline (Mermaid)

```mermaid
flowchart TD
    %% Entrée
    Start["Formulaire scanné brut (Image BGR)\nNicIcon (ex: 00103.png)"] --> Resize["Prétraitement : Redimensionnement\n(cv::resize 0.3)"]

    %% Branche A : Extraction de la grille
    subgraph S1 ["Branche A : Extraction & Localisation de la Grille"]
        Resize --> Gray["Niveaux de gris\n(COLOR_BGR2GRAY)"]
        Gray --> Otsu["Binarisation inverse Otsu\n(THRESH_BINARY_INV | THRESH_OTSU)"]
        
        Otsu --> MorphH["Ouverture morphologique horizontale\n(Kernel 40x1)"]
        Otsu --> MorphV["Ouverture morphologique verticale\n(Kernel 1x40)"]
        
        MorphH --> Fuse["Fusion des axes\n(cv::add)"]
        MorphV --> Fuse
        
        Fuse --> GridClean["Grille binaire propre isolée"]
        GridClean --> GridDetect["Localisation des cases\nCalcul des coordonnées (row, column)"]
    end

    %% Branche B : Extraction du tracé manuscrit
    subgraph S2 ["Branche B : Isolement du Tracé Manuscrit (Encre Bleue)"]
        Resize --> HSV["Conversion espace HSV\n(COLOR_BGR2HSV)"]
        HSV --> Split["Séparation des canaux\n(cv::split)"]
        Split --> S_Chan["Sélection du Canal S (Saturation)\n(Encre bleue saturée vs noir/blanc neutres)"]
        
        S_Chan --> ThreshS["Seuillage binaire (seuil = 80)\nÉlimination bordures noires & fond blanc"]
        ThreshS --> Close["Fermeture morphologique (Kernel 3x3)\nComblement des micro-coupures de stylo"]
        Close --> CleanStroke["Tracés manuscrits nettoyés"]
    end

    %% Convergence
    subgraph S3 ["Convergence : Extraction des ROI & Vérité Terrain"]
        GridDetect --> CropCell["Association spatiale : case (row, col) / tracé"]
        CleanStroke --> CropCell
        
        CropCell --> BoundingBox["Détection contours & Boîte englobante\n(cv::findContours + cv::boundingRect)"]
        BoundingBox --> ExtractROI["Découpage et recadrage de l'imagette (Snippet)"]
        
        ExtractROI --> OutPNG["Fichier image :\niconeID_scripter_page_row_col.png"]
        ExtractROI --> OutTXT["Fichier descripteur :\niconeID_scripter_page_row_col.txt"]
    end

    OutPNG --> Dataset[("Base de Vérité Terrain (Ground Truth)")]
    OutTXT --> Dataset
```

---

## 2. Détail des étapes de traitement

### Étape 0 : Normalisation initiale
- **Objectif** : Uniformiser la taille d'analyse et accélérer les calculs morphologiques.
- **Opération** : `cv::resize(img, imageReduite, cv::Size(), 0.3, 0.3)`.

---

### Branche A : Détection spatiale des cases (Localisation de la grille)
L'objectif est d'extraire la géométrie du tableau pour associer chaque symbole à sa ligne (`row`) et sa colonne (`column`).

1. **Conversion en niveaux de gris** : `cv::cvtColor(..., COLOR_BGR2GRAY)`.
2. **Binarisation inverse Otsu** : `cv::threshold(..., THRESH_BINARY_INV | THRESH_OTSU)`. Les tracés et bordures deviennent blancs (255) sur fond noir (0).
3. **Filtrage morphologique directionnel** :
   - **Lignes horizontales** : Ouverture morphologique (`MORPH_OPEN`) avec un élément structurant rectangulaire `Size(40, 1)`. Tous les éléments plus fins ou verticaux (tracés du stylo, colonnes) disparaissent.
   - **Lignes verticales** : Ouverture morphologique (`MORPH_OPEN`) avec un élément structurant vertical `Size(1, 40)`.
4. **Fusion** : Addition binaire `cv::add(horizontal, vertical, grille)` pour reconstituer un maillage propre des cases sans aucun tracé manuscrit résiduel.
5. **Localisation des cellules** : Segmentation des intersections et délimitation des contours des cases.

---

### Branche B : Isolement du tracé manuscrit (Suppression de la grille et du fond)
L'objectif est d'extraire le symbole dessiné au stylo sans altérer sa forme tout en supprimant totalement les bordures imprimées.

1. **Conversion en espace HSV** : `cv::cvtColor(..., COLOR_BGR2HSV)`.
2. **Sélection du Canal S (Saturation)** :
   - *Justification* : L'encre bleue du stylo possède une saturation chromatique élevée. À l'inverse, l'encre noire des bordures imprimées et le fond blanc de la feuille présentent une saturation quasi nulle (niveaux de gris).
   - Le canal **S** rend le tracé manuscrit éclatant tout en atténuant naturellement les lignes noires du formulaire.
3. **Seuillage binaire** : `cv::threshold(channels[1], imageSeuillage, 80, 255, THRESH_BINARY)`.
   - Les pixels à faible saturation (< 80) passent à 0 (fond + bordures éliminés).
   - Les pixels à forte saturation (>= 80) passent à 255 (tracé manuscrit préservé).
4. **Fermeture morphologique** : `cv::morphologyEx(..., MORPH_CLOSE, kernel 3x3)`.
   - Comble les petites discontinuités causées par les variations de pression du stylo à bille sans épaissir excessivement le trait.

---

### Étape de convergence : Découpage ROI & Génération de la Vérité Terrain
1. **Intersection cellule / tracé** : Pour chaque case indexée `(row, column)`, on applique le masque de la case sur l'image du tracé manuscrit.
2. **Calcul de la Bounding Box (ROI)** : `cv::findContours` puis `cv::boundingRect` pour encadrer au plus juste le symbole manuscrit.
3. **Génération des fichiers** :
   - Image : `iconeID_scripterNumber_pageNumber_row_column.png`
   - Descripteur : `iconeID_scripterNumber_pageNumber_row_column.txt` contenant :
     ```text
     # Description file
     label <labelName>
     form <formNumber>
     scripter <scripterNumber>
     page <pageNumber>
     row <rowNumber>
     column <columnNumber>
     size <small/medium/large>
     ```

