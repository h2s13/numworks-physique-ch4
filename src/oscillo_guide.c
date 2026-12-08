#include "oscillo_guide.h"
#include "ui.h"

static const double PI_V = 3.14159265358979323846;

// Oscilloscope canvas bounds: 8 cols x 6 rows (each div = 36px x 16px -> 288 x 96)
#define GX0 16
#define GY0 34
#define DIV_W 36
#define DIV_H 16
#define NCOLS 8
#define NROWS 6
#define GW (NCOLS * DIV_W)
#define GH (NROWS * DIV_H)
#define GCX (GX0 + (NCOLS / 2) * DIV_W)
#define GCY (GY0 + (NROWS / 2) * DIV_H)

static void draw_scope_grid(void) {
  ui_draw_box(GX0 - 1, GY0 - 1, GW + 2, GH + 2, COL_WHITE, COL_AXIS);

  // Grid lines
  for (int c = 1; c < NCOLS; c++) {
    int x = GX0 + c * DIV_W;
    ui_fill_rect((uint16_t)x, GY0, 1, GH, (c == NCOLS / 2) ? COL_AXIS : COL_GRID);
  }
  for (int r = 1; r < NROWS; r++) {
    int y = GY0 + r * DIV_H;
    ui_fill_rect(GX0, (uint16_t)y, GW, 1, (r == NROWS / 2) ? COL_AXIS : COL_GRID);
  }

  // Sub-division ticks (5 ticks per div -> 1 tick = 0.2 div) on center axes
  for (int c = 0; c < NCOLS; c++) {
    for (int t = 1; t < 5; t++) {
      int tx = GX0 + c * DIV_W + (t * DIV_W) / 5;
      ui_fill_rect((uint16_t)tx, (uint16_t)(GCY - 2), 1, 5, COL_AXIS);
    }
  }
  for (int r = 0; r < NROWS; r++) {
    for (int t = 1; t < 5; t++) {
      int ty = GY0 + r * DIV_H + (t * DIV_H) / 5;
      ui_fill_rect((uint16_t)(GCX - 2), (uint16_t)ty, 5, 1, COL_AXIS);
    }
  }
}

static void draw_sine_wave(double period_divs, double amp_divs, double phase_rad) {
  int prev_x = GX0;
  int prev_y = GCY;
  for (int i = 0; i <= GW; i++) {
    double div_x = (double)(i - GW / 2) / (double)DIV_W;
    double angle = 2.0 * PI_V * (div_x / period_divs) + phase_rad;
    double y_f = (double)GCY - amp_divs * (double)DIV_H * ui_sin(angle);
    int px = GX0 + i;
    int py = (int)(y_f + 0.5);
    if (py < GY0 + 1) py = GY0 + 1;
    if (py > GY0 + GH - 2) py = GY0 + GH - 2;
    if (i > 0) {
      ui_draw_thick_line(prev_x, prev_y, px, py, COL_WAVE);
    }
    prev_x = px;
    prev_y = py;
  }
}

static void draw_arrow_v(int x, int y_top, int y_bot, eadk_color_t col) {
  ui_fill_rect((uint16_t)(x - 1), (uint16_t)y_top, 3, (uint16_t)(y_bot - y_top), col);
  // Top arrowhead
  ui_draw_line(x, y_top, x - 4, y_top + 5, col);
  ui_draw_line(x, y_top, x + 4, y_top + 5, col);
  // Bottom arrowhead
  ui_draw_line(x, y_bot, x - 4, y_bot - 5, col);
  ui_draw_line(x, y_bot, x + 4, y_bot - 5, col);
}

static void draw_arrow_h(int x_left, int x_right, int y, eadk_color_t col) {
  ui_fill_rect((uint16_t)x_left, (uint16_t)(y - 1), (uint16_t)(x_right - x_left), 3, col);
  // Left arrowhead
  ui_draw_line(x_left, y, x_left + 5, y - 4, col);
  ui_draw_line(x_left, y, x_left + 5, y + 4, col);
  // Right arrowhead
  ui_draw_line(x_right, y, x_right - 5, y - 4, col);
  ui_draw_line(x_right, y, x_right - 5, y + 4, col);
}

static void draw_info_card(const char *l1, const char *l2, const char *l3, const char *l4) {
  ui_draw_box(8, 136, 304, 80, COL_CARD, COL_BORDER);
  ui_draw_text(l1, 14, 142, false, COL_HEADER, COL_CARD);
  ui_draw_text(l2, 14, 160, false, COL_TEXT, COL_CARD);
  ui_draw_text(l3, 14, 178, false, COL_TEXT, COL_CARD);
  ui_draw_text(l4, 14, 196, false, COL_ERR, COL_CARD);
}

void screen_oscillo_guide(void) {
  int page = 0;
  const int TOTAL = 4;

  for (;;) {
    ui_clear(COL_BG);
    char badge[12];
    ui_str_reset(badge, sizeof(badge));
    ui_str_cat_int(badge, sizeof(badge), (long)(page + 1));
    ui_str_cat_char(badge, sizeof(badge), '/');
    ui_str_cat_int(badge, sizeof(badge), (long)TOTAL);

    if (page == 0) {
      ui_draw_header("1. Compter Umax (Vert.)", badge);
      draw_scope_grid();
      // Wave with period = 4 divs, amp = 2.5 divs, peak at x = +1 div from center
      draw_sine_wave(4.0, 2.5, 0.0);

      // Highlight center axis 0 in blue
      ui_fill_rect(GX0, (uint16_t)(GCY - 1), GW, 2, COL_SELECT_BD);
      // Highlight vertical arrow from 0 up to peak at GCX + 1*DIV_W
      int x_peak = GCX + DIV_W;
      int y_peak = GCY - (int)(2.5 * DIV_H);
      draw_arrow_v(x_peak, y_peak, GCY, COL_OK);
      ui_draw_text("Umax", (uint16_t)(x_peak + 6), (uint16_t)(y_peak + 10), false, COL_OK, COL_WHITE);
      ui_draw_text("0", (uint16_t)(GX0 + 3), (uint16_t)(GCY - 12), false, COL_SELECT_BD, COL_WHITE);

      draw_info_card(
        "DEPART: Ligne horiz. 0 (au milieu)",
        "ARRIVEE: Le sommet d'une bosse (en haut)",
        "FORMULE: Umax = nb_carreaux x ech_V",
        "PIEGE: Ne pars JAMAIS du creux en bas !"
      );
    } else if (page == 1) {
      ui_draw_header("2. Compter Periode T", badge);
      draw_scope_grid();
      // Period = 4 divs, peak at -3 div and +1 div (distance = 4 divs!)
      draw_sine_wave(4.0, 2.2, 0.0);

      int x1 = GCX - 3 * DIV_W;
      int x2 = GCX + 1 * DIV_W;
      int y_top = GCY - (int)(2.2 * DIV_H);

      // Vertical dashed/solid markers at both peaks
      ui_fill_rect((uint16_t)x1, (uint16_t)(GY0 + 2), 2, (uint16_t)(y_top - GY0 + 14), COL_OK);
      ui_fill_rect((uint16_t)x2, (uint16_t)(GY0 + 2), 2, (uint16_t)(y_top - GY0 + 14), COL_OK);
      draw_arrow_h(x1, x2, GY0 + 9, COL_OK);
      ui_draw_text("T = 4 div", (uint16_t)((x1 + x2) / 2 - 28), (uint16_t)(GY0 + 14), false, COL_OK, COL_WHITE);

      draw_info_card(
        "DEPART: Un sommet (ou un creux)",
        "ARRIVEE: Le sommet suivant (1 motif)",
        "T = div_H x ech_ms -> convertir en SEC !",
        "PIEGE: Il faut 1 bosse + 1 creux entier!"
      );
    } else if (page == 2) {
      ui_draw_header("3. Compter t1 (Phase)", badge);
      draw_scope_grid();
      // Shifted wave: zero-crossing going UP is at x = GCX + 1*DIV_W -> phase = -pi/2
      draw_sine_wave(4.0, 2.2, -PI_V * 0.5);

      // Highlight vertical axis t=0 in blue
      ui_fill_rect((uint16_t)(GCX - 1), GY0, 2, GH, COL_SELECT_BD);
      ui_draw_text("t=0", (uint16_t)(GCX + 3), (uint16_t)(GY0 + 3), false, COL_SELECT_BD, COL_WHITE);

      // Mark ascending zero crossing at GCX + DIV_W
      int xt1 = GCX + DIV_W;
      ui_fill_rect((uint16_t)(xt1 - 3), (uint16_t)(GCY - 3), 7, 7, COL_OK);
      draw_arrow_h(GCX, xt1, GCY + 14, COL_OK);
      ui_draw_text("t1>0", (uint16_t)(GCX + 4), (uint16_t)(GCY + 20), false, COL_OK, COL_WHITE);

      draw_info_card(
        "DEPART: Axe vertical t=0 (au milieu)",
        "ARRIVEE: Croisement de 0 EN MONTANT",
        "Droite => t1 > 0 | Gauche => t1 < 0",
        "Formule: phi = -2 * pi * (t1 / T) (rad)"
      );
    } else {
      ui_draw_header("4. Petits traits & Echelle", badge);
      ui_draw_box(8, 34, 304, 182, COL_CARD, COL_BORDER);

      ui_draw_text("LIRE LES 2 VALEURS EN BAS A GAUCHE :", 14, 40, false, COL_HEADER, COL_CARD);
      ui_draw_text("ex: 200 mV (ou 5V) = Echelle VERTICALE", 14, 58, false, COL_TEXT, COL_CARD);
      ui_draw_text("ex: 0.05 ms        = Echelle HORIZONTALE", 14, 74, false, COL_TEXT, COL_CARD);

      ui_fill_rect(14, 94, 292, 1, COL_BORDER);
      ui_draw_text("LIRE LES PETITS TRAITS (GRADUATIONS) :", 14, 100, false, COL_HEADER, COL_CARD);
      ui_draw_text("Chaque carreau est coupe en 5 morceaux :", 14, 118, false, COL_TEXT, COL_CARD);
      ui_draw_text("* 1 petit trait  = 0.2 carreau", 14, 136, false, COL_OK, COL_CARD);
      ui_draw_text("* 2 petits traits = 0.4 carreau", 14, 152, false, COL_TEXT, COL_CARD);
      ui_draw_text("* Milieu exact    = 0.5 carreau", 14, 168, false, COL_TEXT, COL_CARD);
      ui_draw_text("* 3 traits = 0.6  |  4 traits = 0.8", 14, 184, false, COL_TEXT, COL_CARD);
      ui_draw_text("Ex: 2 carreaux + 3 traits = 2.6 div !", 14, 200, false, COL_WARN, COL_CARD);
    }

    ui_draw_footer("G/D:changer schema (1-4) | BACK:menu");

    ui_key_event_t ev = ui_wait_key(NULL);
    if (ev == UI_KEY_HOME || ev == UI_KEY_BACK) return;
    if (ev == UI_KEY_RIGHT || ev == UI_KEY_DOWN || ev == UI_KEY_OK) {
      page = (page + 1) % TOTAL;
    } else if (ev == UI_KEY_LEFT || ev == UI_KEY_UP) {
      page = (page - 1 + TOTAL) % TOTAL;
    }
  }
}
