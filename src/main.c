#include "eadk.h"
#include "ui.h"
#include "physique.h"
#include "oscillo_guide.h"
#include "lessons.h"

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Physique Ch4";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

static const char *MENU_ITEMS[7] = {
  "1. Puissances (U, I, S, P, k)",
  "2. Oscilloscope & Sonde",
  "3. Guide lecture oscillogramme",
  "4. Convertisseur Max <-> Eff",
  "5. Dimensionnement groupe elec.",
  "6. Fiches de cours (12 pages)",
  "7. Exercices corriges (6 exos)"
};

static void draw_main_menu(int sel) {
  ui_clear(COL_BG);
  ui_draw_header("Physique Ch4 - Puissance", "N0120");

  for (int i = 0; i < 7; i++) {
    uint16_t y = (uint16_t)(35 + i * 25);
    bool active = (i == sel);
    eadk_color_t bg = active ? COL_SELECT_BG : COL_CARD;
    eadk_color_t bd = active ? COL_SELECT_BD : COL_BORDER;
    eadk_color_t fg = active ? COL_SELECT_BD : COL_TEXT;

    ui_draw_box(8, y, 304, 22, bg, bd);
    if (active) ui_fill_rect(8, y, 4, 22, COL_SELECT_BD);
    ui_draw_text(MENU_ITEMS[i], 16, (uint16_t)(y + 4), false, fg, bg);
  }

  ui_draw_footer("Haut/Bas:choisir | OK:ouvrir | HOME:quitter");
}

int main(void) {
  int sel = 0;
  g_should_exit = false;
  ui_wait_release();

  while (!g_should_exit) {
    draw_main_menu(sel);
    ui_key_event_t ev = ui_wait_key(NULL);

    if (ev == UI_KEY_HOME || ev == UI_KEY_BACK) {
      break;
    } else if (ev == UI_KEY_UP) {
      sel = (sel == 0) ? 6 : sel - 1;
    } else if (ev == UI_KEY_DOWN) {
      sel = (sel + 1) % 7;
    } else if (ev == UI_KEY_OK) {
      switch (sel) {
        case 0: screen_power_solver(); break;
        case 1: screen_oscillo_solver(); break;
        case 2: screen_oscillo_guide(); break;
        case 3: screen_converter(); break;
        case 4: screen_group_elec_solver(); break;
        case 5: screen_lessons(); break;
        case 6: screen_examples(); break;
      }
    }
  }
  return 0;
}