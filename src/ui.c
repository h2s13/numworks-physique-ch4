#include "ui.h"

static const double PI_CONST = 3.14159265358979323846;

bool g_should_exit = false;
static eadk_keyboard_state_t s_prev_kbd = 0;

size_t ui_strlen(const char *s) {
  size_t n = 0;
  if (!s) return 0;
  while (s[n] != '\0') n++;
  return n;
}

static bool has_char(const char *s, char c) {
  for (size_t i = 0; s[i] != '\0'; i++) {
    if (s[i] == c) return true;
  }
  return false;
}

double ui_fabs(double x) {
  return (x < 0.0) ? -x : x;
}

double ui_sqrt(double x) {
  if (x <= 0.0) return 0.0;
  double g = (x > 1.0) ? x * 0.5 : 1.0;
  for (int i = 0; i < 20; i++) {
    g = 0.5 * (g + x / g);
  }
  return g;
}

// Pure C sin(x) via range reduction + Taylor series
double ui_sin(double x) {
  double two_pi = 2.0 * PI_CONST;
  while (x > PI_CONST) x -= two_pi;
  while (x < -PI_CONST) x += two_pi;
  // Further fold to [-pi/2, pi/2]
  if (x > PI_CONST * 0.5) x = PI_CONST - x;
  else if (x < -PI_CONST * 0.5) x = -PI_CONST - x;
  double x2 = x * x;
  double term = x;
  double sum = x;
  term *= -x2 / 6.0;    sum += term;
  term *= -x2 / 20.0;   sum += term;
  term *= -x2 / 42.0;   sum += term;
  term *= -x2 / 72.0;   sum += term;
  term *= -x2 / 110.0;  sum += term;
  return sum;
}

// Pure C acos on [0, 1] (Abramowitz & Stegun 4.4.45)
double ui_acos01(double x) {
  if (x <= 0.0) return PI_CONST * 0.5;
  if (x >= 1.0) return 0.0;
  double p = (((-0.0187293 * x + 0.0742610) * x - 0.2121144) * x + 1.5707288);
  return ui_sqrt(1.0 - x) * p;
}

void ui_str_reset(char *buf, size_t size) {
  if (size > 0) buf[0] = '\0';
}

void ui_str_cat(char *buf, size_t size, const char *src) {
  if (!buf || !src || size == 0) return;
  size_t len = ui_strlen(buf);
  size_t i = 0;
  while (src[i] != '\0' && len + 1 < size) {
    buf[len++] = src[i++];
  }
  buf[len] = '\0';
}

void ui_str_cat_char(char *buf, size_t size, char c) {
  if (!buf || size == 0) return;
  size_t len = ui_strlen(buf);
  if (len + 1 < size) {
    buf[len++] = c;
    buf[len] = '\0';
  }
}

static void cat_ulong(char *buf, size_t size, unsigned long val, int min_digits) {
  char rev[24];
  int n = 0;
  if (val == 0) {
    rev[n++] = '0';
  } else {
    while (val > 0 && n < 22) {
      rev[n++] = (char)('0' + (val % 10UL));
      val /= 10UL;
    }
  }
  while (n < min_digits && n < 22) {
    rev[n++] = '0';
  }
  while (n > 0) {
    ui_str_cat_char(buf, size, rev[--n]);
  }
}

void ui_str_cat_int(char *buf, size_t size, long val) {
  if (val < 0) {
    ui_str_cat_char(buf, size, '-');
    unsigned long uv = (unsigned long)(-(val + 1L)) + 1UL;
    cat_ulong(buf, size, uv, 1);
  } else {
    cat_ulong(buf, size, (unsigned long)val, 1);
  }
}

void ui_clear(eadk_color_t color) {
  eadk_rect_t r = {0, 0, EADK_SCREEN_WIDTH, EADK_SCREEN_HEIGHT};
  eadk_display_push_rect_uniform(r, color);
}

void ui_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, eadk_color_t color) {
  eadk_rect_t r = {x, y, w, h};
  eadk_display_push_rect_uniform(r, color);
}

void ui_draw_box(uint16_t x, uint16_t y, uint16_t w, uint16_t h, eadk_color_t bg, eadk_color_t border) {
  ui_fill_rect(x, y, w, h, border);
  if (w > 2 && h > 2) {
    ui_fill_rect((uint16_t)(x + 1), (uint16_t)(y + 1), (uint16_t)(w - 2), (uint16_t)(h - 2), bg);
  }
}

void ui_draw_pixel(int x, int y, eadk_color_t color) {
  if (x < 0 || y < 0 || x >= EADK_SCREEN_WIDTH || y >= EADK_SCREEN_HEIGHT) return;
  eadk_rect_t r = {(uint16_t)x, (uint16_t)y, 1, 1};
  eadk_display_push_rect_uniform(r, color);
}

void ui_draw_line(int x0, int y0, int x1, int y1, eadk_color_t color) {
  int dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
  int sx = (x0 < x1) ? 1 : -1;
  int dy = (y1 > y0) ? -(y1 - y0) : -(y0 - y1);
  int sy = (y0 < y1) ? 1 : -1;
  int err = dx + dy;
  for (;;) {
    ui_draw_pixel(x0, y0, color);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

void ui_draw_thick_line(int x0, int y0, int x1, int y1, eadk_color_t color) {
  ui_draw_line(x0, y0, x1, y1, color);
  ui_draw_line(x0, y0 + 1, x1, y1 + 1, color);
  ui_draw_line(x0 + 1, y0, x1 + 1, y1, color);
}

void ui_draw_text(const char *text, uint16_t x, uint16_t y, bool large, eadk_color_t fg, eadk_color_t bg) {
  eadk_point_t p = {x, y};
  eadk_display_draw_string(text, p, large, fg, bg);
}

void ui_draw_header(const char *title, const char *right_badge) {
  ui_fill_rect(0, 0, EADK_SCREEN_WIDTH, 26, COL_HEADER);
  ui_fill_rect(0, 26, EADK_SCREEN_WIDTH, 2, COL_ACCENT);
  ui_draw_text(title, 8, 5, true, COL_WHITE, COL_HEADER);
  if (right_badge && right_badge[0] != '\0') {
    size_t len = ui_strlen(right_badge);
    uint16_t bw = (uint16_t)(len * 7 + 8);
    uint16_t bx = (bw < EADK_SCREEN_WIDTH - 6) ? (uint16_t)(EADK_SCREEN_WIDTH - bw - 4) : 4;
    ui_draw_text(right_badge, bx, 6, false, COL_ACCENT, COL_HEADER);
  }
}

void ui_draw_footer(const char *hint) {
  ui_fill_rect(0, 222, EADK_SCREEN_WIDTH, 18, COL_FOOTER_BG);
  ui_fill_rect(0, 221, EADK_SCREEN_WIDTH, 1, COL_BORDER);
  ui_draw_text(hint, 6, 224, false, COL_MUTED, COL_FOOTER_BG);
}

void ui_wait_release(void) {
  while (eadk_keyboard_scan() != 0) {
    eadk_timing_msleep(15);
  }
  s_prev_kbd = 0;
}

static bool key_just_pressed(eadk_keyboard_state_t cur, eadk_keyboard_state_t prev, eadk_key_t k) {
  return eadk_keyboard_key_down(cur, k) && !eadk_keyboard_key_down(prev, k);
}

ui_key_event_t ui_wait_key(char *out_char) {
  if (out_char) *out_char = '\0';

  for (;;) {
    eadk_timing_msleep(18);
    eadk_keyboard_state_t cur = eadk_keyboard_scan();
    eadk_keyboard_state_t prev = s_prev_kbd;
    s_prev_kbd = cur;

    if (cur == prev) continue;

    if (key_just_pressed(cur, prev, eadk_key_home)) {
      g_should_exit = true;
      return UI_KEY_HOME;
    }
    if (key_just_pressed(cur, prev, eadk_key_back)) return UI_KEY_BACK;
    if (key_just_pressed(cur, prev, eadk_key_ok) || key_just_pressed(cur, prev, eadk_key_exe)) return UI_KEY_OK;
    if (key_just_pressed(cur, prev, eadk_key_up)) return UI_KEY_UP;
    if (key_just_pressed(cur, prev, eadk_key_down)) return UI_KEY_DOWN;
    if (key_just_pressed(cur, prev, eadk_key_left)) return UI_KEY_LEFT;
    if (key_just_pressed(cur, prev, eadk_key_right)) return UI_KEY_RIGHT;
    if (key_just_pressed(cur, prev, eadk_key_backspace)) return UI_KEY_DEL;
    if (key_just_pressed(cur, prev, eadk_key_xnt) || key_just_pressed(cur, prev, eadk_key_var)) return UI_KEY_CLEAR;

    char ch = '\0';
    if (key_just_pressed(cur, prev, eadk_key_zero)) ch = '0';
    else if (key_just_pressed(cur, prev, eadk_key_one)) ch = '1';
    else if (key_just_pressed(cur, prev, eadk_key_two)) ch = '2';
    else if (key_just_pressed(cur, prev, eadk_key_three)) ch = '3';
    else if (key_just_pressed(cur, prev, eadk_key_four)) ch = '4';
    else if (key_just_pressed(cur, prev, eadk_key_five)) ch = '5';
    else if (key_just_pressed(cur, prev, eadk_key_six)) ch = '6';
    else if (key_just_pressed(cur, prev, eadk_key_seven)) ch = '7';
    else if (key_just_pressed(cur, prev, eadk_key_eight)) ch = '8';
    else if (key_just_pressed(cur, prev, eadk_key_nine)) ch = '9';
    else if (key_just_pressed(cur, prev, eadk_key_dot) || key_just_pressed(cur, prev, eadk_key_comma)) ch = '.';
    else if (key_just_pressed(cur, prev, eadk_key_minus)) ch = '-';

    if (ch != '\0') {
      if (out_char) *out_char = ch;
      return UI_KEY_CHAR;
    }
  }
}

void ui_fmt_num(char *buf, size_t size, double val, int max_dec) {
  ui_str_reset(buf, size);
  if (size == 0) return;

  if (val != val || val > 1e30 || val < -1e30) {
    ui_str_cat(buf, size, "Err");
    return;
  }
  if (max_dec < 0) max_dec = 0;
  if (max_dec > 5) max_dec = 5;

  bool neg = (val < 0.0);
  double a = neg ? -val : val;

  if (a >= 1e7) {
    ui_fmt_sci(buf, size, val);
    return;
  }

  unsigned long iscale = 1UL;
  for (int i = 0; i < max_dec; i++) iscale *= 10UL;

  unsigned long int_part = (unsigned long)a;
  double d_frac = (a - (double)int_part) * (double)iscale + 0.5;
  unsigned long frac_part = (unsigned long)d_frac;
  if (frac_part >= iscale) {
    int_part += 1UL;
    frac_part -= iscale;
  }
  if (int_part == 0UL && frac_part == 0UL) neg = false;

  if (neg) ui_str_cat_char(buf, size, '-');
  cat_ulong(buf, size, int_part, 1);

  if (max_dec > 0 && frac_part > 0UL) {
    char fbuf[16];
    ui_str_reset(fbuf, sizeof(fbuf));
    cat_ulong(fbuf, sizeof(fbuf), frac_part, max_dec);
    size_t flen = ui_strlen(fbuf);
    while (flen > 0 && fbuf[flen - 1] == '0') {
      fbuf[--flen] = '\0';
    }
    if (flen > 0) {
      ui_str_cat_char(buf, size, '.');
      ui_str_cat(buf, size, fbuf);
    }
  }
}

void ui_fmt_sci(char *buf, size_t size, double val) {
  ui_str_reset(buf, size);
  if (size == 0) return;
  if (val != val || val > 1e30 || val < -1e30) {
    ui_str_cat(buf, size, "Err");
    return;
  }
  if (val == 0.0) {
    ui_str_cat_char(buf, size, '0');
    return;
  }
  bool neg = (val < 0.0);
  double a = neg ? -val : val;
  int exp10 = 0;
  while (a >= 10.0 && exp10 < 30) {
    a /= 10.0;
    exp10++;
  }
  while (a < 1.0 && exp10 > -30) {
    a *= 10.0;
    exp10--;
  }
  char m[16];
  ui_fmt_num(m, sizeof(m), neg ? -a : a, 2);
  ui_str_cat(buf, size, m);
  ui_str_cat_char(buf, size, 'e');
  ui_str_cat_int(buf, size, (long)exp10);
}

bool ui_parse_double(const char *str, double *out) {
  if (!str || str[0] == '\0') return false;
  int i = 0;
  bool neg = false;
  if (str[i] == '-') {
    neg = true;
    i++;
  } else if (str[i] == '+') {
    i++;
  }
  if (str[i] == '\0') return false;

  double val = 0.0;
  double frac = 0.0;
  double div = 1.0;
  bool in_frac = false;
  bool has_digit = false;

  for (; str[i] != '\0'; i++) {
    char c = str[i];
    if (c >= '0' && c <= '9') {
      has_digit = true;
      if (!in_frac) {
        val = val * 10.0 + (double)(c - '0');
      } else {
        div *= 10.0;
        frac += (double)(c - '0') / div;
      }
    } else if (c == '.' && !in_frac) {
      in_frac = true;
    } else {
      return false;
    }
  }
  if (!has_digit) return false;
  double res = val + frac;
  *out = neg ? -res : res;
  return true;
}

bool ui_run_form(const char *title, const char *subtitle, ui_field_t *fields, int count, const char *action_label) {
  int focus = 0;

  for (;;) {
    ui_clear(COL_BG);
    ui_draw_header(title, "SAISIE");

    uint16_t y = 32;
    if (subtitle && subtitle[0] != '\0') {
      ui_draw_text(subtitle, 8, y, false, COL_MUTED, COL_BG);
      y += 16;
    }

    uint16_t row_h = (count <= 5) ? 26 : 22;
    for (int i = 0; i < count; i++) {
      bool sel = (focus == i);
      eadk_color_t bg = sel ? COL_SELECT_BG : COL_CARD;
      eadk_color_t bd = sel ? COL_SELECT_BD : COL_BORDER;

      ui_draw_box(8, y, 304, (uint16_t)(row_h - 3), bg, bd);
      ui_draw_text(fields[i].label, 14, (uint16_t)(y + 4), false, COL_TEXT, bg);

      char disp[24];
      ui_str_reset(disp, sizeof(disp));
      if (fields[i].buf[0] == '\0') {
        ui_str_cat(disp, sizeof(disp), sel ? "_" : "-");
      } else {
        ui_str_cat(disp, sizeof(disp), fields[i].buf);
        if (sel) ui_str_cat_char(disp, sizeof(disp), '_');
      }

      ui_draw_text(disp, 178, (uint16_t)(y + 4), false, sel ? COL_SELECT_BD : COL_TEXT, bg);

      if (fields[i].unit && fields[i].unit[0] != '\0') {
        ui_draw_text(fields[i].unit, 266, (uint16_t)(y + 4), false, COL_MUTED, bg);
      }

      y = (uint16_t)(y + row_h);
    }

    bool btn_sel = (focus == count);
    eadk_color_t btn_bg = btn_sel ? COL_HEADER : COL_CARD_ALT;
    eadk_color_t btn_fg = btn_sel ? COL_WHITE : COL_HEADER;
    eadk_color_t btn_bd = btn_sel ? COL_ACCENT : COL_HEADER;
    uint16_t btn_y = (y + 4 < 194) ? (uint16_t)(y + 4) : 194;
    ui_draw_box(55, btn_y, 210, 24, btn_bg, btn_bd);

    size_t alen = ui_strlen(action_label);
    uint16_t ax = (uint16_t)(160 - (alen * 7) / 2);
    ui_draw_text(action_label, ax, (uint16_t)(btn_y + 5), false, btn_fg, btn_bg);

    ui_draw_footer("0-9 . | DEL:eff | var:vider | OK:valider");

    char ch = '\0';
    ui_key_event_t ev = ui_wait_key(&ch);

    if (ev == UI_KEY_HOME || ev == UI_KEY_BACK) {
      return false;
    } else if (ev == UI_KEY_UP) {
      focus = (focus == 0) ? count : focus - 1;
    } else if (ev == UI_KEY_DOWN) {
      focus = (focus == count) ? 0 : focus + 1;
    } else if (ev == UI_KEY_OK) {
      if (focus == count) {
        return true;
      } else {
        focus++;
      }
    } else if (focus < count) {
      char *b = fields[focus].buf;
      size_t len = ui_strlen(b);
      if (ev == UI_KEY_DEL && len > 0) {
        b[len - 1] = '\0';
      } else if (ev == UI_KEY_CLEAR) {
        b[0] = '\0';
      } else if (ev == UI_KEY_CHAR && len < 11) {
        if (ch == '-') {
          if (fields[focus].allow_negative && len == 0) {
            b[0] = '-';
            b[1] = '\0';
          }
        } else if (ch == '.') {
          if (!has_char(b, '.')) {
            if (len == 0 || (len == 1 && b[0] == '-')) {
              b[len++] = '0';
            }
            b[len++] = '.';
            b[len] = '\0';
          }
        } else if (ch >= '0' && ch <= '9') {
          b[len++] = ch;
          b[len] = '\0';
        }
      }
    }
  }
}
