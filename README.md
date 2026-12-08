# Physique Ch4 - Puissance électrique (NumWorks N0120)

Application C (.nwa) pour NumWorks couvrant tout le chapitre 4 de Physique-Chimie (Terminale STI2D) :

1. **Puissances (U, I, S, P, k)** : solveur automatique (moteurs, pompe EDF avec vérification k >= 0.93, angle phi, formules affichées).
2. **Oscilloscope & Sonde de courant** : calcule Umax, Ueff, T, f, w, phi, expression u(t), et Imax/Ieff avec sonde (ex: 100 mV/A).
3. **Convertisseur Max <-> Efficace** : conversion instantanée /sqrt(2) et *sqrt(2).
4. **Groupe électrogène** : Ptot = N*P1 + P2 et S_min = Ptot/k.
5. **Fiches Cours & Formules** : 6 fiches synthétiques + conversions et pièges d'évaluation.

## Compilation via GitHub Actions
1. Crée un dépôt GitHub et importe tous les fichiers de ce dossier (en gardant `.github/workflows/build.yml`).
2. Va dans l'onglet **Actions** -> attends ~20s -> télécharge l'artefact `physique-ch4-nwa`.
3. Installe `physique-ch4.nwa` sur la calculatrice via l'interface web NumWorks ou `npx nwlink@0.0.19 install-nwa physique-ch4.nwa`.
