#include "lessons.h"
#include "ui.h"

typedef struct {
  const char *title;
  const char *lines[10];
} lesson_page_t;

static const lesson_page_t PAGES[] = {
  {
    "1. Signaux sinusoidaux",
    {
      "Secteur (prise) : 230 V eff - 50 Hz",
      "- Periodique : se repete dans le temps",
      "- Alternative : valeur moyenne nulle",
      "- Sinusoidale : u(t)=Umax*sin(w*t+phi)",
      "",
      "Mesures a l'oscilloscope :",
      "* Periode T (s) = div_H * ech_temps",
      "* Frequence f (Hz) = 1 / T  (T en s!)",
      "* Pulsation w (rad/s) = 2 * pi * f",
      "* Phase phi (rad) = -2 * pi * (t1 / T)"
    }
  },
  {
    "2. Val. efficace & Sonde",
    {
      "Amplitude (max) : Umax (V) ou Imax (A)",
      "* U = Umax / sqrt(2)  | Umax = U*sqrt(2)",
      "* I = Imax / sqrt(2)  | Imax = I*sqrt(2)",
      "",
      "Appareils de mesure :",
      "- Tension eff U : Voltmetre position AC",
      "- Puissance active P : Wattmetre",
      "",
      "Sonde courant (ex: 100 mV/A -> 100mV=1A):",
      "* Imax = Umax(mV)/100 | I = U(mV)/100"
    }
  },
  {
    "3. Puissances P, S, p(t)",
    {
      "* Puissance instantanee : p(t)=u(t)*i(t)",
      "  (peut etre negative par moments)",
      "",
      "* Puissance ACTIVE P (en Watt, W) :",
      "  P = U * I * cos(phi) = k * S",
      "  -> Consommation reelle (Wattmetre)",
      "",
      "* Puissance APPARENTE S (en VA) :",
      "  S = U * I   (toujours S >= P)",
      "  -> Sert a DIMENSIONNER l'installation"
    }
  },
  {
    "4. Facteur k & Pertes",
    {
      "Facteur de puissance : k = P/S = cos(phi)",
      "* Sans unite, toujours <= 1.",
      "* Resistance chauffante : k = 1",
      "* Moteur electrique : k ~ 0.7 a 0.8",
      "* Norme EDF minimum : k >= 0.93",
      "",
      "PHRASE TYPE D'EVAL (Influence de k) :",
      "Plus le facteur de puissance k baisse,",
      "plus le courant I appele est eleve,",
      "et plus les pertes en ligne augmentent !"
    }
  },
  {
    "5. Toutes les formules",
    {
      "S = U * I       |  P = k * S",
      "U = S / I       |  S = P / k",
      "I = S / U       |  k = P / S = cos(phi)",
      "",
      "Si on a U, P et k (Moteurs 4 & 5) :",
      "  1) S = P / k    2) I = S / U",
      "",
      "Oscilloscope :",
      "* Umax = div_V * ech_V | U = Umax/sqrt(2)",
      "* T = div_H * ech_H    | f = 1 / T(s)"
    }
  },
  {
    "6. Conversions & Pieges",
    {
      "CONVERTIR AVANT DE CALCULER :",
      "* 1 kW = 1000 W     | 1 kVA = 1000 VA",
      "* 1 mA = 0.001 A    | 250 mA = 0.25 A",
      "* 1 mV = 0.001 V    | 1 ms = 0.001 s",
      "",
      "PIEGES CLASSIQUES EN EVAL :",
      "1) T doit etre en SECONDES pour f = 1/T !",
      "2) U en Volts et I en Amperes pour S=U*I",
      "3) Plusieurs app : Ptot = N*P1 + P2",
      "4) Groupe elec : choisir S_groupe >= P/k"
    }
  }
};

#define NUM_PAGES ((int)(sizeof(PAGES) / sizeof(PAGES[0])))

void screen_lessons(void) {
  int idx = 0;

  for (;;) {
    ui_clear(COL_BG);
    char badge[16];
    ui_str_reset(badge, sizeof(badge));
    ui_str_cat_int(badge, sizeof(badge), (long)(idx + 1));
    ui_str_cat_char(badge, sizeof(badge), '/');
    ui_str_cat_int(badge, sizeof(badge), (long)NUM_PAGES);
    ui_draw_header(PAGES[idx].title, badge);

    ui_draw_box(6, 32, 308, 184, COL_CARD, COL_BORDER);

    uint16_t y = 38;
    for (int i = 0; i < 10; i++) {
      const char *ln = PAGES[idx].lines[i];
      if (ln && ln[0] != '\0') {
        eadk_color_t col = (ln[0] == '*') ? COL_HEADER : COL_TEXT;
        ui_draw_text(ln, 12, y, false, col, COL_CARD);
      }
      y += 17;
    }

    ui_draw_footer("G/D ou H/B:changer fiche | BACK:menu");

    ui_key_event_t ev = ui_wait_key(NULL);
    if (ev == UI_KEY_HOME || ev == UI_KEY_BACK) return;
    if (ev == UI_KEY_RIGHT || ev == UI_KEY_DOWN || ev == UI_KEY_OK) {
      idx = (idx + 1) % NUM_PAGES;
    } else if (ev == UI_KEY_LEFT || ev == UI_KEY_UP) {
      idx = (idx - 1 + NUM_PAGES) % NUM_PAGES;
    }
  }
}
