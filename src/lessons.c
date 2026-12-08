#include "lessons.h"
#include "ui.h"

typedef struct {
  const char *title;
  const char *lines[10];
} fiche_page_t;

// 12 ultra-complete lesson fiches (every line <= 42 chars!)
static const fiche_page_t LESSON_PAGES[] = {
  {
    "1. Signaux sinusoidaux",
    {
      "Tension prise secteur : 230 V - 50 Hz",
      "Contrairement a une pile (continu), elle",
      "est variable et possede 3 proprietes :",
      "* Periodique : se repete dans le temps.",
      "* Alternative : valeur moyenne nulle.",
      "* Sinusoidale : suit une fonction sinus.",
      "",
      "Expression instantanee (laisser t!) :",
      "* u(t) = Umax * sin(w * t + phi)",
      "* i(t) = Imax * sin(w * t + phi)"
    }
  },
  {
    "2. Oscillo: Les echelles",
    {
      "En bas a gauche de l'ecran : 2 valeurs.",
      "* En V ou mV : sensibilite VERTICALE",
      "  (valeur d'un carreau en hauteur)",
      "* En ms ou s : base de temps HORIZONTALE",
      "  (duree d'un carreau en largeur)",
      "",
      "Graduations sur les 2 axes du milieu :",
      "* 1 carreau est coupe en 5 petits traits",
      "* 1 petit trait = 0.2 carreau",
      "  (ex: 2 carreaux + 3 traits = 2.6 div)"
    }
  },
  {
    "3. Compter les carreaux",
    {
      "1) Amplitude Umax (VERTICAL) :",
      "* De l'axe horiz. 0 -> jusqu'au SOMMET.",
      "  PIEGE: jamais du creux au sommet !",
      "2) Periode T (HORIZONTAL) :",
      "* D'un sommet -> au sommet SUIVANT.",
      "  (doit contenir 1 bosse + 1 creux).",
      "3) Instant t1 pour phi (HORIZONTAL) :",
      "* De l'axe t=0 -> passage par 0 MONTANT.",
      "  A droite: t1 > 0 | A gauche: t1 < 0.",
      "  (Voir menu 3 pour les schemas visuels)"
    }
  },
  {
    "4. T, f, pulsation & phi",
    {
      "A partir des 3 lectures a l'oscillo :",
      "* Periode T (s) = div_H * ech_temps",
      "  (Attention: 1 ms = 0.001 s = 10^-3 s)",
      "* Frequence f (Hz) = 1 / T",
      "  = nb de periodes par seconde (T en s!)",
      "* Pulsation w (rad/s) = 2 * pi * f",
      "  (ou w = 2 * pi / T)",
      "* Phase a l'origine phi (rad) :",
      "  phi = -2 * pi * (t1 / T)",
      "  Si la courbe monte a t=0 -> phi = 0."
    }
  },
  {
    "5. Val. efficace & Mesure",
    {
      "Definition de la valeur efficace U (V) :",
      "Valeur continue qui produirait le MEME",
      "effet sur une resistance chauffante.",
      "",
      "* U = Umax / sqrt(2)   (et I = Imax/V2)",
      "* Umax = U * sqrt(2)   (V2 ~ 1.414)",
      "  Ex: 230 V eff <-> 325 V max (prise)",
      "",
      "APPAREILS DE MESURE A CONNAITRE :",
      "* U eff : Voltmetre AC | P : Wattmetre"
    }
  },
  {
    "6. Sonde de courant",
    {
      "Un oscillo mesure des tensions, pas des",
      "courants. On utilise une SONDE DE COURANT",
      "qui donne une tension IMAGE de i(t).",
      "",
      "Sensibilite donnee en mV/A :",
      "Ex: 100 mV/A signifie 100 mV pour 1 A.",
      "",
      "* Imax (A) = Umax (mV) / sensibilite",
      "* I eff (A) = U eff (mV) / sensibilite",
      "  (Verifier que U est bien en mV !)"
    }
  },
  {
    "7. Puissance instantanee",
    {
      "Puissance instantanee p(t) : puissance",
      "consommee par l'appareil a chaque instant",
      "",
      "* Formule : p(t) = u(t) * i(t)",
      "",
      "En regime sinusoidal :",
      "* p(t) est aussi une fonction sinusoidale",
      "* Sa frequence est le double (2 * f).",
      "* Selon l'appareil (moteur, bobine), p(t)",
      "  peut etre NEGATIVE par moments !"
    }
  },
  {
    "8. Active P & Apparente S",
    {
      "1) PUISSANCE ACTIVE P (en Watt, W) :",
      "* Valeur moyenne de p(t).",
      "* P = U * I * cos(phi) = k * S",
      "* Mesuree avec un WATTMETRE.",
      "* Definit la CONSOMMATION electrique.",
      "",
      "2) PUISSANCE APPARENTE S (en VA) :",
      "* S = U * I   (toujours S >= P)",
      "* Sert a DIMENSIONNER un appareil ou une",
      "  installation (cable, groupe, transfo)."
    }
  },
  {
    "9. Facteur k, EDF & Pertes",
    {
      "Facteur de puissance : k = P / S",
      "* Nombre SANS UNITE, toujours 0 <= k <= 1",
      "* En sinusoidal pur : k = cos(phi).",
      "* Resistance chauffante : k = 1.",
      "* Moteur electrique : k ~ 0.7 a 0.8.",
      "* Norme EDF minimum : k >= 0.93",
      "  (amendes en industrie si k < 0.93).",
      "",
      "Plus k est faible, plus I est eleve, et",
      "plus les pertes en ligne (R*I^2) montent!"
    }
  },
  {
    "10. Toutes les Formules",
    {
      "PUISSANCES :   S = U*I  |  P = k*S",
      "  U = S / I    |  I = S / U",
      "  S = P / k    |  k = P / S = cos(phi)",
      "  P = U * I * cos(phi)",
      "  Ptot = N*P1 + P2   |   Smin = Ptot / k",
      "",
      "SINUSOIDAL :   U = Umax/V2 | I = Imax/V2",
      "  T = div_H * ech_H  |  f = 1 / T(s)",
      "  w = 2 * pi * f     |  phi = -2pi*t1/T",
      "  u(t) = Umax * sin(w*t + phi)"
    }
  },
  {
    "11. Conversions & Unites",
    {
      "CONVERTIR AVANT CHAQUE FORMULE :",
      "* 1 kW  = 1000 W     | 1 kVA = 1000 VA",
      "* 1 mA  = 0.001 A    | 250 mA = 0.25 A",
      "* 1 mV  = 0.001 V    | 600 mV = 0.6 V",
      "* 1 ms  = 0.001 s    | 0.2 ms = 2e-4 s",
      "* 1 us  = 10^-6 s    | 1 kHz = 1000 Hz",
      "",
      "UNITES OBLIGATOIRES SUR LA COPIE :",
      "U: V | I: A | P: W | S: VA | f: Hz",
      "T: s | w: rad/s | phi: rad | k: AUCUNE !"
    }
  },
  {
    "12. Phrases & Anti-Pieges",
    {
      "PHRASES TYPES A RECOPIER :",
      "* EDF: k >= 0.93 donc conforme a EDF.",
      "* k bas: Plus k est faible, plus I appele",
      "  est grand et les pertes augmentent.",
      "* Groupe: S_groupe >= S_min (+ autonomie)",
      "",
      "5 VERIFS AVANT DE RENDRE LA COPIE :",
      "1) T bien en SECONDES dans f = 1/T ?",
      "2) Umax/Imax divises par V2 avant S=U*I ?",
      "3) S >= P et k <= 1 ?  4) Toutes unites ?"
    }
  }
};

// 6 complete worked exercises from the user's PDFs (every line <= 42 chars!)
static const fiche_page_t EXAMPLE_PAGES[] = {
  {
    "Ex 1 (Cours): Oscillo V",
    {
      "Donnees bas ecran: 5.0 V/div | 0.5 ms/div",
      "1) 5.0 V = ech. verticale (par carreau)",
      "   0.5 ms = ech. horizontale (par carreau)",
      "2) Lecture: 2 div haut -> Umax = 2x5 = 10V",
      "   1 motif = 2 div -> T = 2x0.5 = 1.0 ms",
      "   (soit T = 1.0 x 10^-3 s)",
      "3) f = 1 / 0.001 = 1000 Hz",
      "   w = 2 * pi * 1000 = 6283 rad/s",
      "   U = 10 / sqrt(2) = 7.07 V",
      "4) u(t) = 10 * sin(6283*t + phi)"
    }
  },
  {
    "Ex 2: Moteurs 1, 2 et 3",
    {
      "* Moteur 1 (U=230V, I=250mA=0.25A, k=0.75)",
      "  S = U*I = 230 * 0.25 = 57.5 VA",
      "  P = k*S = 0.75 * 57.5 = 43.1 W",
      "",
      "* Moteur 2 (U=230V, S=3000VA, P=2000W)",
      "  k = P/S = 2000 / 3000 = 0.67",
      "  I = S/U = 3000 / 230 = 13.0 A",
      "",
      "* Moteur 3 (S=2.5kVA=2500, k=0.89, I=20A)",
      "  U = S/I = 2500/20 = 125 V | P = 2.225 kW"
    }
  },
  {
    "Ex 2: Moteurs 4 & 5",
    {
      "* Moteur 4 (U=230V, P=4kW=4000W, k=0.81)",
      "  S = P/k = 4000 / 0.81 = 4938 VA (4.94k)",
      "  I = S/U = 4938 / 230 = 21.5 A",
      "",
      "* Moteur 5 (U=230V, P=4kW=4000W, k=0.5)",
      "  S = P/k = 4000 / 0.5 = 8000 VA (8 kVA)",
      "  I = S/U = 8000 / 230 = 34.8 A",
      "",
      "CONCLUSION (pour meme P=4kW) : Plus k est",
      "faible, plus le courant I appele est grand"
    }
  },
  {
    "Ex 9 p.75: Oscillo+Sonde",
    {
      "Ecran: 200 mV/div, 0.05 ms/div | 100 mV/A",
      "1) 200 mV = ech. vert. | 0.05 ms = horiz.",
      "2) 3 carreaux de 0 au sommet :",
      "   Umax = 3 * 200 = 600 mV",
      "   U = 600 / sqrt(2) = 424 mV",
      "3) Sonde 100 mV/A (100 mV pour 1 A) :",
      "   Imax = 600 / 100 = 6 A",
      "   I = 424 / 100 = 4.24 A",
      "4) T = 4 div = 4*0.05 = 0.2 ms = 2e-4 s",
      "   f = 1 / (2e-4) = 5000 Hz"
    }
  },
  {
    "Ex 16 p.77: Pompe EDF",
    {
      "Plaque pompe: 230 V, 50 Hz, 1.9 A, 430 W",
      "Norme EDF imposee: k >= 0.93",
      "",
      "1) Puissance apparente :",
      "   S = U * I = 230 * 1.9 = 437 VA",
      "2) Relation : k = P / S  (ou P = k * S)",
      "3) Facteur de puissance :",
      "   k = 430 / 437 = 0.98",
      "4) Conclusion : k = 0.98 >= 0.93, la pompe",
      "   repond bien aux exigences d'EDF."
    }
  },
  {
    "Ex 17 p.78: Groupe Elec",
    {
      "1) Puissance active mesuree au wattmetre.",
      "2) U_A = 325/V2 = 230 V",
      "   I_A = 60/V2 = 42.4 mA = 0.0424 A",
      "3) S_A = 230 * 0.0424 = 9.75 VA",
      "4) k = P/S = 6 / 9.75 = 0.615",
      "5) 50 ampoules (6W) + chaine (500W) :",
      "   Ptot = 50*6 + 500 = 800 W",
      "6) S = P/k = 800 / 0.91 = 879 VA",
      "7) Choix: eliminer S < 879 VA, puis garder",
      "   celui avec la plus grande autonomie."
    }
  }
};

static void run_fiche_viewer(const fiche_page_t *pages, int count, const char *footer_hint) {
  int idx = 0;

  for (;;) {
    ui_clear(COL_BG);
    char badge[16];
    ui_str_reset(badge, sizeof(badge));
    ui_str_cat_int(badge, sizeof(badge), (long)(idx + 1));
    ui_str_cat_char(badge, sizeof(badge), '/');
    ui_str_cat_int(badge, sizeof(badge), (long)count);
    ui_draw_header(pages[idx].title, badge);

    ui_draw_box(6, 32, 308, 184, COL_CARD, COL_BORDER);

    uint16_t y = 38;
    for (int i = 0; i < 10; i++) {
      const char *ln = pages[idx].lines[i];
      if (ln && ln[0] != '\0') {
        eadk_color_t col = (ln[0] == '*') ? COL_HEADER : COL_TEXT;
        ui_draw_text(ln, 12, y, false, col, COL_CARD);
      }
      y += 17;
    }

    ui_draw_footer(footer_hint);

    ui_key_event_t ev = ui_wait_key(NULL);
    if (ev == UI_KEY_HOME || ev == UI_KEY_BACK) return;
    if (ev == UI_KEY_RIGHT || ev == UI_KEY_DOWN || ev == UI_KEY_OK) {
      idx = (idx + 1) % count;
    } else if (ev == UI_KEY_LEFT || ev == UI_KEY_UP) {
      idx = (idx - 1 + count) % count;
    }
  }
}

void screen_lessons(void) {
  run_fiche_viewer(LESSON_PAGES, (int)(sizeof(LESSON_PAGES) / sizeof(LESSON_PAGES[0])),
                   "G/D ou H/B:fiche (1-12) | BACK:menu");
}

void screen_examples(void) {
  run_fiche_viewer(EXAMPLE_PAGES, (int)(sizeof(EXAMPLE_PAGES) / sizeof(EXAMPLE_PAGES[0])),
                   "G/D ou H/B:exo (1-6) | BACK:menu");
}
