#include "eadk.h"
#include "lessons.h"
#include "oscillo_guide.h"
#include "physique.h"
#include "ui.h"

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Physique Ch4";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

typedef struct {
  const char *title;
  const char *desc;
} menu_item_t;

static const menu_item_t MENU[] = {
  {"1. Puissances (U, I, S, P, k)", "Solveur + redaction + norme EDF"},
  {"2. Oscilloscope & Sonde",       "Umax, Ueff, T, f, w, phi, u(t), I"},
  {"3. Schemas: Compter carreaux",  "Dessins Umax, T, t1 + petits traits"},
  {"4. Convertisseur Express",      "Max<->Eff, mA/kW, T<->f, f<->w"},
  {"5. Groupe Electrogene (Ex17)",  "Ptot = N*P1+P2 & S_min = P/k"},
  {"6. Fiches Cours Completes",     "12 fiches Ch4 + phrases + pieges"},
  {"7. Exos Corriges du PDF",       "Ex 1, Ex 2 (M1-5), Ex 9, 16, 17"}
};

#define MENU_COUNT ((int)(sizeof(MENU) / sizeof(MENU[0])))
#define VISIBLE_ROWS 5

int main(void) {
  int sel = 0;
  int scroll = 0;
  ui_wait_release();

  while (!g_should_exit) {
    if (sel < scroll) scroll = sel;
    if (sel >= scroll + VISIBLE_ROWS) scroll = sel - VISIBLE_ROWS + 1;

    ui_clear(COL_BG);
    char badge[12];
    ui_str_reset(badge, sizeof(badge));
    ui_str_cat_int(badge, sizeof(badge), (long)(sel + 1));
    ui_str_cat_char(badge, sizeof(badge), '/');
    ui_str_cat_int(badge, sizeof(badge), (long)MENU_COUNT);
    ui_draw_header("Physique Ch 4", badge);

    uint16_t y = 34;
    for (int row = 0; row < VISIBLE_ROWS; row++) {
      int i = scroll + row;
      if (i >= MENU_COUNT) break;
      bool active = (i == sel);
      eadk_color_t bg = active ? COL_SELECT_BG : COL_CARD;
      eadk_color_t bd = active ? COL_SELECT_BD : COL_BORDER;
      eadk_color_t tc = active ? COL_HEADER : COL_TEXT;

      ui_draw_box(8, y, 296, 34, bg, bd);
      if (active) {
        ui_fill_rect(8, y, 4, 34, COL_ACCENT);
      }
      ui_draw_text(MENU[i].title, 18, (uint16_t)(y + 3), false, tc, bg);
      ui_draw_text(MENU[i].desc, 18, (uint16_t)(y + 18), false, COL_MUTED, bg);
      y += 37;
    }

    // Minimalist scrollbar on right
    uint16_t sb_x = 309;
    uint16_t sb_y = 34;
    uint16_t sb_h = 182;
    ui_fill_rect(sb_x, sb_y, 5, sb_h, COL_BORDER);
    uint16_t thumb_h = (uint16_t)((sb_h * VISIBLE_ROWS) / MENU_COUNT);
    uint16_t thumb_y = (uint16_t)(sb_y + ((sb_h - thumb_h) * scroll) / (MENU_COUNT - VISIBLE_ROWS));
    ui_fill_rect(sb_x, thumb_y, 5, thumb_h, COL_HEADER);

    ui_draw_footer("H/B:defiler (7 outils) | OK:ouvrir");

    ui_key_event_t ev = ui_wait_key(NULL);
    if (ev == UI_KEY_HOME || ev == UI_KEY_BACK) {
      break;
    } else if (ev == UI_KEY_UP) {
      sel = (sel - 1 + MENU_COUNT) % MENU_COUNT;
    } else if (ev == UI_KEY_DOWN) {
      sel = (sel + 1) % MENU_COUNT;
    } else if (ev == UI_KEY_OK) {
      if (sel == 0) screen_power_solver();
      else if (sel == 1) screen_oscillo_solver();
      else if (sel == 2) screen_oscillo_guide();
      else if (sel == 3) screen_converter();
      else if (sel == 4) screen_group_elec_solver();
      else if (sel == 5) screen_lessons();
      else if (sel == 6) screen_examples();
    }
  }

  return 0;
}
