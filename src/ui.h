#ifndef UI_H
#define UI_H

#include "eadk.h"
#include <stdbool.h>
#include <stddef.h>

#define RGB565(r, g, b) ((eadk_color_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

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
#define COL_WARN_BG     RGB565(254, 243, 199)
#define COL_WARN        RGB565(180, 83, 9)
#define COL_FOOTER_BG   RGB565(226, 232, 240)
#define COL_GRID        RGB565(215, 223, 234)
#define COL_AXIS        RGB565(71, 85, 105)
#define COL_WAVE        RGB565(220, 38, 38)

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

typedef struct {
  const char *label;
  const char *unit;
  char buf[16];
  bool allow_negative;
} ui_field_t;

extern bool g_should_exit;

// Drawing primitives
void ui_clear(eadk_color_t color);
void ui_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, eadk_color_t color);
void ui_draw_box(uint16_t x, uint16_t y, uint16_t w, uint16_t h, eadk_color_t bg, eadk_color_t border);
void ui_draw_pixel(int x, int y, eadk_color_t color);
void ui_draw_line(int x0, int y0, int x1, int y1, eadk_color_t color);
void ui_draw_thick_line(int x0, int y0, int x1, int y1, eadk_color_t color);
void ui_draw_text(const char *text, uint16_t x, uint16_t y, bool large, eadk_color_t fg, eadk_color_t bg);
void ui_draw_header(const char *title, const char *right_badge);
void ui_draw_footer(const char *hint);

// Keyboard
ui_key_event_t ui_wait_key(char *out_char);
void ui_wait_release(void);

// Zero-dependency string, math & formatting
size_t ui_strlen(const char *s);
void ui_str_reset(char *buf, size_t size);
void ui_str_cat(char *buf, size_t size, const char *src);
void ui_str_cat_char(char *buf, size_t size, char c);
void ui_str_cat_int(char *buf, size_t size, long val);
void ui_fmt_num(char *buf, size_t size, double val, int max_dec);
void ui_fmt_sci(char *buf, size_t size, double val);
bool ui_parse_double(const char *str, double *out);

double ui_fabs(double x);
double ui_sqrt(double x);
double ui_sin(double x);
double ui_acos01(double x);

// Interactive form screen
bool ui_run_form(const char *title, const char *subtitle, ui_field_t *fields, int count, const char *action_label);

#endif
