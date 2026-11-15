# Workflow d'Analyse d'Image — Partie 1 : Prétraitement & Vérité Terrain

Ce document décrit le pipeline complet de traitement d'images mis en œuvre pour extraire les symboles manuscrits (base NicIcon) à partir de formulaires numérisés et constituer la base de vérité terrain (Ground Truth).

---

## 1. Analyse et Problèmes de la Base de Données

Une analyse approfondie du corpus NicIcon (720 scans bruts dans `all-scans/`, 806 scans dans les dossiers scripteurs `w000-scans/` à `w034-scans/`)


| Catégorie | Fichiers attendus (35 scripteurs) | Présents dans `all-scans/` | Présents dans `wXXX-scans/` | Statut pour le pipeline icônes |
| :--- | :---: | :---: | :---: | :--- |
| **Entraînement** (pages 00 et 01) | **70** (35 × 2) | 62 | **70** | Exploitable (14 icônes ordre fixe, sans consigne de taille) |
| **Données Icônes** (pages 02 à 21) | **700** (35 × 20) | 625 | **700** | **Cœur de cible** (14 icônes aléatoires × 5 cases, taille spécifiée) |
| **Texte manuscrit libre** (pages 22 : `xxx22.png`) | **35** (35 × 1) | 32 | **35** | **ANOMALIE** : Texte libre, aucune icône |
| **Page manuscrite unique** (page 23 : `02123.png`) | **1** (scripteur 021) | 1 | **1** | **ANOMALIE** : Texte manuscrit court isolé |
| **Total** | **806** | **720** | **806** | **86 scans récupérés** depuis `wXXX-scans/` |

---

## 2. Détail des problèmes identifiés

#### 2.1 Formulaires de texte libre sur les `xxx22.png` et `02123.png` (Non-icônes)
- Tous les formulaires de page 22 (`00022.png` à `03422.png`) ainsi que `02123.png` ne contiennent aucune icône d'urgence ni grille de cases 14×5. Il s'agit de feuilles de papier ligné sur lesquelles les scripteurs ont rédigé du texte manuscrit libre (phrases et paragraphes continus).
- Si ces images sont injectées dans le pipeline d'extraction de grille, les algorithmes morphologiques échouent ou détectent des faux positifs aberrants (lignes du lignage au lieu de cases carrées).
- Ces 36 formulaires sont classés en **anomalies / hors-périmètre** et automatiquement écartés du traitement d'extraction d'icônes.

#### 2.2 Bandeau binaire en haut de page (Détection automatique du formulaire)
- Chaque formulaire comporte dans sa marge supérieure (`y ~ 590:650, x ~ 1400:2000`) une mire sous forme de bandeau binaire (alternance de barres noires et blanches).
- Ce code binaire encode directement l'identifiant du formulaire et son type.
- La lecture par projection verticale de ce bandeau permet de détecter automatiquement le type de formulaire (ex. distinguer à coup sûr une page de texte d'une page de grille) et de valider le numéro de page indépendamment du nom du fichier.

#### 2.3 Détection de texte de taille (`size`) : pages 00-01 vs pages 02-21
- **Pages 00 et 01 (Entraînement)** :
  - Les 14 icônes sont disposées dans l'ordre fixe officiel.
  - Aucune consigne de taille n'est imprimée sous le modèle de l'icône dans la colonne 0.
  - Dans le fichier descripteur `.txt`, la métadonnée `size` doit être absente ou définie à `none` / vide s'il n'y en a pas.
- **Pages 02 à 21 (Données)** :
  - L'ordre des icônes est aléatoire sur les 14 lignes.
  - Une étiquette textuelle (`small`, `medium`, ou `large`) est imprimée sous chaque vignette modèle dans la colonne 0.
  - Le pipeline doit réaliser une extraction de cette zone textuelle suivie d'un algo reconnaissance de mot pour renseigner le champ `size` du fichier `.txt`.

#### 2.4 Rotation et inclinaison (Skew) & Recalage par les croix de calage (+)
- Les formulaires numérisés présentent de légères inclinaisons (skew de 0.5° à 2°) dues au scanner.
- Les éléments structurants rectilignes stricts (`40×1` horizontal et `1×40` vertical) perdent leur efficacité lorsque les lignes sont inclinées (lignes tronquées ou affaiblies).
- Les formulaires possèdent donc des mires de calage en forme de croix (`+`) situées aux coins extérieurs du document. La détection de ces repères permet de redresser l'image (rotation affine / homographie) avant l'application des filtres morphologiques.

#### 2.5 Scans manquants dans `all-scans/` (86 scans récupérés)
- `all-scans/` ne contenait que 720 scans sur les 806 existants :
  - Scripteur **003** : entièrement absent (23 formulaires manquants).
  - Scripteurs **000**, **001**, **002** : quasiment absents (respectivement 22, 19 et 22 formulaires manquants).
- Donc tous les formulaires manquants ont été restaurés et intégrés proprement dans le tri depuis les répertoires sources `NicIcon/w000-scans/` à `NicIcon/w034-scans/`.

#### 2.6 Fichier anormalement volumineux (`01316.png`)
- Le scan `01316.png` pèse **2 526 KB** (plus du double de la moyenne ~1 175 KB), ce qui signale une densité de noir très élevée (ratures, artefacts de numérisation ou bruit fort). Une attention particulière au seuillage binaire est requise pour ce formulaire.

---

## 3. Organisation et Tri Réalisé de la Base (`sorted-scans/`)

La base de données a été intégralement triée et structurée dans `NicIcon/sorted-scans/` à l'aide de liens physiques (hard links, 0 octet supplémentaire consommé) :

```text
NicIcon/sorted-scans/
├── 01_training_icons/          # 70 formulaires d'entraînement (pages 00-01)
│   ├── scripter_000/           # 14 icônes dans l'ordre fixe
│   │   ├── 00000.png           # SANS consigne de taille (size = none)
│   │   └── 00001.png
│   └── (pareil pour les autres scripteurs 001 à 034)
│
├── 02_data_icons/              # 700 formulaires de données exploitables (pages 02-21)
│   ├── scripter_000/           # Grille 14 lignes x 5 cases manuscrites
│   │   ├── 00002.png           # Ordre aléatoire des icônes
│   │   └── ... (jusqu'à 00021.png) # AVEC consigne de taille (small/medium/large)
│   └── (pareil pour les autres scripteurs 001 à 034)
│
├── 03_anomalies_and_text/      # 36 formulaires exclus du pipeline icônes
│   ├── text_freehand_page22/   # 35 formulaires de texte libre (pages 22)
│   │   ├── scripter_000/       # 00022.png à 03422.png (phrases manuscrites)
│   │   └── ...
│   └── extra_pages/            # 1 formulaire unique anomalie
│       └── scripter_021/
│           └── 02123.png       # Page 23 unique (texte manuscrit court)
│
└── DATASET_REPORT.json         # Rapport d'intégrité et inventaire des fichiers
```

---

## 3. Workflow Complet d'Analyse d'Image (Mermaid)

```mermaid
flowchart TD
    Start["Formulaire scanné brut (Image BGR)\nNicIcon (les 806 formulaires)"] --> Resize["Redimensionnement del'image avec les croix\n"] 

    subgraph S6 ["TODO : Étape 6 : Analyse et BDD"]
        Iterate["Analyse et association"] --> OutPNG["Extraction d'un .png"] 
        Iterate --> OutTXT["Extraction d'un .txt descriptif"]
        OutPNG --> Dataset[("BDD")]
        OutTXT --> Dataset
    end

    subgraph S1 ["Étape 1 : Pré-traitement de la grille"]
        Resize --> Gray["Conversion en niveaux de gris\n(Transformation linéaire de luminance Y)"]
        Gray --> Invert["Inversion des niveaux de gris\n(Seuillage automatique d'Otsu)"]
        Invert --> Vertical["Extraction des lignes verticales\n(Ouverture morphologique - Élément 1x40)"]
        Invert --> Horizontal["Extraction des lignes horizontales\n(Ouverture morphologique - Élément 40x1)"]
        Vertical --> Fuse["Fusion des axes\n(Addition d'images / Opérateur logique OU)"]
        Horizontal --> Fuse
        Fuse --> Localisation["Localisation des cases\n(Étiquetage en composantes connexes 8-connectivité)"]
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
        Localisation --> CropCell["Association spatiale : case (row, col) / tracé"]
        CleanStroke --> CropCell
        CropCell --> BoundingBox["Détection contours & Boîte englobante\n"]
        BoundingBox --> ExtractROI["Découpage et recadrage de l'imagette individuellement"]
        ExtractROI --> Iterate
    end

    
    
```

## 4. Format des Fichiers de Vérité Terrain Produits

Pour chaque case manuscrite extraite `(row, col)` d'un formulaire valide (pages 00 à 21) :

### Fichier Image (`.png`)
- **Nom** : `iconeID_scripterNumber_pageNumber_row_column.png`
- **Exemple** : `fire_004_02_1_2.png`
- **Règle** : Sous-image rognée au plus près du tracé manuscrit, sans bordure noire résiduelle de la case, issue de l'image couleur originale non modifiée.

### Fichier Descriptif (`.txt`)
- **Nom** : `iconeID_scripterNumber_pageNumber_row_column.txt`
- **Contenu** :
```text
# NicIcon Ground Truth Annotation
label fire
form 00402
scripter 004
page 02
row 1
column 2
size medium
```
*(Pour les pages 00 et 01, la ligne `size` est omise ou laissée vide).*