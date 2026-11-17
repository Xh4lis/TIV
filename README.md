**_# Projet_TIV 



## Getting started

To make it easy for you to get started with GitLab, here's a list of recommended next steps.

Already a pro? Just edit this README.md and make it your own. Want to make it easy? [Use the template at the bottom](#editing-this-readme)!

## Add your files

* [Create](https://docs.gitlab.com/user/project/repository/web_editor/#create-a-file) or [upload](https://docs.gitlab.com/user/project/repository/web_editor/#upload-a-file) files
* [Add files using the command line](https://docs.gitlab.com/topics/git/add_files/#add-files-to-a-git-repository) or push an existing Git repository with the following command:

```
cd existing_repo
git remote add origin https://gitlab.insa-rennes.fr/hgrannec/projet_tiv.git
git branch -M main
git push -uf origin main
```

## Integrate with your tools

* [Set up project integrations](https://gitlab.insa-rennes.fr/hgrannec/projet_tiv/-/settings/integrations)

## Collaborate with your team

* [Invite team members and collaborators](https://docs.gitlab.com/user/project/members/)
* [Create a new merge request](https://docs.gitlab.com/user/project/merge_requests/creating_merge_requests/)
* [Automatically close issues from merge requests](https://docs.gitlab.com/user/project/issues/managing_issues/#closing-issues-automatically)
* [Enable merge request approvals](https://docs.gitlab.com/user/project/merge_requests/approvals/)
* [Set auto-merge](https://docs.gitlab.com/user/project/merge_requests/auto_merge/)

## Test and Deploy

Use the built-in continuous integration in GitLab.

* [Get started with GitLab CI/CD](https://docs.gitlab.com/ci/quick_start/)
* [Analyze your code for known vulnerabilities with Static Application Security Testing (SAST)](https://docs.gitlab.com/user/application_security/sast/)
* [Deploy to Kubernetes, Amazon EC2, or Amazon ECS using Auto Deploy](https://docs.gitlab.com/topics/autodevops/requirements/)
* [Use pull-based deployments for improved Kubernetes management](https://docs.gitlab.com/user/clusters/agent/)
* [Set up protected environments](https://docs.gitlab.com/ci/environments/protected_environments/)

***

# Editing this README
When you're ready to make this README your own, just edit this file and use the handy template below (or feel free to structure it however you want - this is just a starting point!). Thanks to [makeareadme.com](https://www.makeareadme.com/) for this template.

## Suggestions for a good README
Every project is different, so consider which of these sections apply to yours. The sections used in the template are suggestions for most open source projects. Also keep in mind that while a README can be too long and detailed, too long is better than too short. If you think your README is too long, consider utilizing another form of documentation rather than cutting out information.

## Name
Choose a self-explaining name for your project.

## Description
This project is part of the Image Analysis elective (4INFO). 
The objective of this first phase (Semester 7) is to design an image processing pipeline to extract handwritten symbols 
(14 classes of emergency icons from the Nicicon database) from scanned forms, and to generate a ground truth dataset.

## Badges
On some READMEs, you may see small images that convey metadata, such as whether or not all the tests are passing for the project. You can use Shields to add some to your README. Many services also have instructions for adding a badge.

## Visuals
Depending on what you are making, it can be a good idea to include screenshots or even a video (you'll frequently see GIFs rather than actual videos). Tools like ttygif can help, but check out Asciinema for a more sophisticated method.

## Installation
* **Environment:** C++, CLion IDE (Linux)
* **Library:** OpenCV 4.1.2
* **Execution:**


## 1. Méthodologie de traitement
*A REVOIR*
* **Prétraitement de la grille:** Convertir l'image en niveau de gris, morpho travaillée sur la grille, d'abord une selon les horizontals puis une selon les verticals
* **Prétraitement des imagettes:**  Conversion de la page en HSV (selon la composante S de part la couleur bleue des imagettes), quel type de seuillage (ici binaire car il permet de rendre noir les pixel en dessous d'un certain seuil) 
on a choisi et pourquoi.
* **Détection et suppression des cases :** comment on a localisé les bordures carrées et comment on les a effacé sans altérer le tracé.
* **Extraction des ROI :** calcul des boîtes englobantes autour du tracé pour générer les imagettes.
* **Extraction des ROI:** extraction des metadonnnées associées à la grille pour en extraire les coordonnées.
* **Génération de la Vérité Terrain :** Création des couples `.png` et `.txt` avec la bonne nomenclature.** 



Vignette à gauche ==> label des imagettes
- rotation (1 paramètre) bien extraire sur les infos des croix
- Trier la bdd (garder des images normales des images à problème). 
- 
- Comment on reconnait le label (sans ia, pas un pb qui se fait avec ia)
- 










## 2. Évaluation et Performances
* **Taux de réussite global :** 
* **Qualité d'extraction :** 
* **Analyse des cas d'échec :**


## Usage
Use examples liberally, and show the expected output if you can. It's helpful to have inline the smallest example of usage that you can demonstrate, while providing links to more sophisticated examples if they are too long to reasonably include in the README.

## Support
Tell people where they can go to for help. It can be any combination of an issue tracker, a chat room, an email address, etc.

## Roadmap
If you have ideas for releases in the future, it is a good idea to list them in the README.

## Contributing
State if you are open to contributions and what your requirements are for accepting them.

For people who want to make changes to your project, it's helpful to have some documentation on how to get started. Perhaps there is a script that they should run or some environment variables that they need to set. Make these steps explicit. These instructions could also be useful to your future self.

You can also document commands to lint the code or run tests. These steps help to ensure high code quality and reduce the likelihood that the changes inadvertently break something. Having instructions for running tests is especially helpful if it requires external setup, such as starting a Selenium server for testing in a browser.

## Authors and acknowledgment
Show your appreciation to those who have contributed to the project.

## License
For open source projects, say how it is licensed.

## Project status
If you have run out of energy or time for your project, put a note at the top of the README saying that development has slowed down or stopped completely. Someone may choose to fork your project or volunteer to step in as a maintainer or owner, allowing your project to keep going. You can also make an explicit request for maintainers.
