# NumWorks Physique Ch4 — Puissance électrique & Signaux sinusoïdaux (`.nwa`)

Application native en C (SDK EADK, cible NumWorks N0120) dédiée à l'étude des **signaux sinusoïdaux**, de la **lecture d'oscillogrammes** et des **puissances électriques** en régime alternatif (niveau Terminale STI2D).

## Fonctionnalités
1. **Solveur de puissances (U, I, S, P, k)** : résolution automatique à partir des grandeurs connues, calcul de Q et phi, affichage des étapes intermédiaires et vérification du facteur de puissance (k >= 0,93).
2. **Oscilloscope & sonde de courant** : calcul de Umax, Ueff, T, f, w, phi, expression u(t) et intensités Imax / Ieff via la sensibilité de sonde (mV/A).
3. **Guide visuel d'oscillogramme (4 schémas)** : tracé sinusoïdal en temps réel pour visualiser la lecture de Umax, T, t1 et des sous-graduations.
4. **Convertisseur express (6 modes)** : max <-> efficace (sqrt(2)), préfixes milli/kilo, période <-> fréquence <-> pulsation.
5. **Dimensionnement de groupe électrogène** : calcul de Ptot, Smin et du courant appelé.
6. **Fiches de cours (12 pages) & Exercices corrigés (6 études de cas)**.

## Installation & Compilation
- **Via GitHub Actions** : téléchargez l'artefact `physique-ch4-nwa` (`output/physique-ch4.nwa`) dans l'onglet **Actions**, puis transférez-le sur [my.numworks.com/apps](https://my.numworks.com/apps).
- **En local** (avec `arm-none-eabi-gcc` et Node.js) :
```bash
make
make run
```

## Architecture
- `src/main.c` : menu principal et routage des modules
- `src/physique.c` / `src/physique.h` : solveurs de puissances, oscilloscope, convertisseur et dimensionnement
- `src/oscillo_guide.c` / `src/oscillo_guide.h` : rendu graphique d'oscillogrammes pédagogiques
- `src/lessons.c` / `src/lessons.h` : 12 fiches de cours et 6 exercices détaillés
- `src/ui.c` / `src/ui.h` : interface, formulaires et fonctions mathématiques autonomes (`sin`, `acos`, `sqrt`)

## Licence
Distribué sous licence [MIT](LICENSE).