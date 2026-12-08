#ifndef UI_H
#define UI_H

#include "eadk.h"
#include <stdbool.h>
#include <stddef.h>

// RGB565 helper macro
#define RGB565(r, g, b) ((eadk_color_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

// Clean modern palette (Physics Blue + NumWorks Amber accents)
#define COL_BG          RGB565(248, 250, 252)
#define COL_CARD        RGB565(255, 255, 255)
#define COL_CARD_ALT    RGB565(241, 245, 249)
#define COL_BORDER      RGB565(203, 213, 225)
#define COL_HEADER      RGB565(25, 78, 150)
#define COL_ACCENT      RGB565(245, 158, 11)
#define COL_SELECT_BG   RGB565(219, 234, 254)
#define COL_SELECT_BD   RGB565(37, 99, 235)
#define COL_TEXT        RGB565(15, 23, 42)
#define COL_MUTED       RGB565(100, 116, 139)
#define COL_WHITE       RGB565(255, 255, 255)
#define COL_OK          RGB565(22, 163, 74)
#define COL_OK_BG       RGB565(220, 252, 231)
#define COL_ERR         RGB565(220, 38, 38)
#define COL_ERR_BG      RGB565(254, 226, 226)
#define COL_FOOTER_BG   RGB565(226, 232, 240)

// Key events returned by ui_wait_key
typedef enum {
  UI_KEY_NONE = 0,
  UI_KEY_UP,
  UI_KEY_DOWN,
  UI_KEY_LEFT,
  UI_KEY_RIGHT,
  UI_KEY_OK,
  UI_KEY_BACK,
  UI_KEY_HOME,
  UI_KEY_DEL,
  UI_KEY_CLEAR,
  UI_KEY_CHAR
} ui_key_event_t;

// Form field descriptor
typedef struct {
  const char *label;
  const char *unit;
  char buf[16];
  bool allow_negative;
} ui_field_t;

// Global flag set if Home is pressed to exit app cleanly
extern bool g_should_exit;

// Drawing primitives
void ui_clear(eadk_color_t color);
void ui_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, eadk_color_t color);
void ui_draw_box(uint16_t x, uint16_t y, uint16_t w, uint16_t h, eadk_color_t bg, eadk_color_t border);
void ui_draw_text(const char *text, uint16_t x, uint16_t y, bool large, eadk_color_t fg, eadk_color_t bg);
void ui_draw_header(const char *title, const char *right_badge);
void ui_draw_footer(const char *hint);

// Keyboard
ui_key_event_t ui_wait_key(char *out_char);
void ui_wait_release(void);

// Number formatting & parsing (no -u _printf_float required)
void ui_fmt_num(char *buf, size_t size, double val, int max_dec);
void ui_fmt_sci(char *buf, size_t size, double val);
bool ui_parse_double(const char *str, double *out);

// Interactive form screen: returns true if user pressed Calculate, false if Back/Home
bool ui_run_form(const char *title, const char *subtitle, ui_field_t *fields, int count, const char *action_label);

#endif
