#include "eadk.h"
#include "lessons.h"
#include "physique.h"
#include "ui.h"
#include <stdio.h>

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Physique Ch4";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

typedef struct {
  const char *title;
  const char *desc;
} menu_item_t;

static const menu_item_t MENU[] = {
  {"1. Puissances (U, I, S, P, k)", "Moteurs, pompe EDF, cos(phi)"},
  {"2. Oscilloscope & Sonde",       "Umax, Ueff, T, f, w, phi, I"},
  {"3. Convertisseur Max <-> Eff",  "Direct /sqrt(2) et *sqrt(2)"},
  {"4. Groupe Electrogene",         "Ptot = N*P1+P2 & S_min = P/k"},
  {"5. Fiches Cours & Formules",    "6 fiches Ch 4 + pieges eval"}
};

#define MENU_COUNT ((int)(sizeof(MENU) / sizeof(MENU[0])))

int main(void) {
  int sel = 0;
  ui_wait_release();

  while (!g_should_exit) {
    ui_clear(COL_BG);
    ui_draw_header("Physique Ch 4", "STI2D");

    uint16_t y = 34;
    for (int i = 0; i < MENU_COUNT; i++) {
      bool active = (i == sel);
      eadk_color_t bg = active ? COL_SELECT_BG : COL_CARD;
      eadk_color_t bd = active ? COL_SELECT_BD : COL_BORDER;
      eadk_color_t tc = active ? COL_HEADER : COL_TEXT;

      ui_draw_box(8, y, 304, 34, bg, bd);
      if (active) {
        ui_fill_rect(8, y, 4, 34, COL_ACCENT);
      }
      ui_draw_text(MENU[i].title, 18, (uint16_t)(y + 3), false, tc, bg);
      ui_draw_text(MENU[i].desc, 18, (uint16_t)(y + 18), false, COL_MUTED, bg);
      y += 37;
    }

    ui_draw_footer("H/B:choisir | OK:ouvrir | HOME:quitter");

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
      else if (sel == 2) screen_max_eff_converter();
      else if (sel == 3) screen_group_elec_solver();
      else if (sel == 4) screen_lessons();
    }
  }

  return 0;
}
