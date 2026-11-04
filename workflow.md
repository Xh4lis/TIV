# Workflow d'Analyse d'Image — Partie 1 : Prétraitement & Vérité Terrain

Ce document décrit le pipeline complet de traitement d'images mis en œuvre pour extraire les symboles manuscrits (base NicIcon) à partir de formulaires numérisés et constituer la base de vérité terrain (Ground Truth).

## Base de travail à retravailler

## Problèmes de base de données 
- Rotation
- Détection de texte / none pour ceux qui n'ont pas de taille associée.
- Texte sur les xxx22.png (détecter les binaires)
- 

## Répartition du travail à faire

```mermaid
flowchart TD
    Start["Formulaire scanné brut (Image BGR)\nNicIcon"] --> Resize["Redimensionnement del'image avec les croix\n"] 

    subgraph S6 ["TODO : Étape 6 : Analyse et BDD"]
        Iterate["Analyse et association"] --> OutPNG["Extraction d'un .png"] 
        Iterate --> OutTXT["Extraction d'un .txt descriptif"]
        OutPNG --> Dataset[("BDD")]
        OutTXT --> Dataset
    end

    subgraph S1 ["Étape 1 : Pré-traitement de la grille"]
        Resize --> Gray["Conversion en niveaux de gris\n"]
        Gray --> Invert["Inversion des niveaux de gris\n"]
        Invert --> Vertical["Extraction des lignes verticales\n"]
        Invert --> Horizontal["Extraction des lignes horizontales\n"]
        Vertical --> Fuse["Fusion des axes\n"]
        Horizontal --> Fuse
    end

    Start --> HSV["Conversion en espace HSV\n"]
    subgraph S2 ["Étape 2 : Extraction des imagettes"]
        HSV --> Split["Séparation des canaux\n"]
        Split --> S_Chan["Sélection du Canal S (Saturation)\n"]
        S_Chan --> ThreshS["Seuillage binaire (seuil = 80)\nÉlimination bordures noires & fond blanc"]
        ThreshS --> Close["Fermeture morphologique (Kernel 3x3)\nComblement des micro-coupures de stylo"]
        Close --> CleanStroke["Tracés manuscrits nettoyés"]
    end

    subgraph S3 ["TODO : Étape 3 : Extraction des pictogrammes"]
        Invert --> Crop["Redimensionnement de l'image\nautour des pictogrammes"]
        Crop --> BoundingBoxPicto["Détection contours & Boîte englobante\n"]
        BoundingBoxPicto --> ExtractROIimage["Découpage et recadrage de l'imagette individuellement"]
        BoundingBoxPicto --> ExtractROItext["Découpage et recadrage du texte pour chaque"]
        ExtractROIimage --> LocalisationPicto["Localisation des cases\nCalcul des coordonnées (row, column)"]
        ExtractROItext --> LocalisationPicto
        LocalisationPicto --> Iterate
    end


    subgraph S4 ["TODO : Étape 4 : Extraction du numéro de page"]
        Invert --> CropPage["Redimensionnement de l'image\nautour du numéro de page"]
        CropPage --> BoundingBoxPage["Détection contours & Boîte englobante\n"]
        BoundingBoxPage --> Iterate        

    end

    subgraph S5 ["TODO : Étape 5 : Extraction des ROI & Vérité Terrain"]
        Fuse --> Localisation["Localisation des cases\nCalcul des coordonnées (row, column)"]
        Localisation --> CropCell["Association spatiale : case (row, col) / tracé"]
        CleanStroke --> CropCell
        CropCell --> BoundingBox["Détection contours & Boîte englobante\n"]
        BoundingBox --> ExtractROI["Découpage et recadrage de l'imagette individuellement"]
        ExtractROI --> Iterate
    end

    
    
```