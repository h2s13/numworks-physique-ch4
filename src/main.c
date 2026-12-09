/*
 * ============================================================================
 *  EXP MASTER — Maths Specialite Tle STI2D — Chapitre 2 : Exponentielle e^x
 *  Application native C (EADK) pour NumWorks N0120
 *  - Moteur de rendu mathematique custom (exposants, fractions, limites,
 *    symboles infini/fleches/quantificateurs, tableaux de variations, courbes)
 *  - 7 modules : Etude Complete (5 familles), Solveur Limites & Croissances
 *    comparees (6 modeles), Simplificateur algebrique, Equations/Inequations,
 *    10 Fiches Cours (I a V), 14 Exos Corriges de la classe, Quiz Infini
 *  - Autonome : zero dependance -lm, zero printf("%f"), zero malloc
 * ============================================================================
 */

#include <eadk.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Maths Ch2 Exp";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

/* ============================================================================
 * 1. PALETTE & CONSTANTES ECRAN (320 x 240, Theme Dark Cyber-Slate)
 * ============================================================================ */

#define SCR_W 320
#define SCR_H 240

#define RGB(r, g, b) ((eadk_color_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | (((b) & 0xF8) >> 3)))

#define COL_BG       RGB(13, 18, 30)    /* Fond principal ardoise nuit */
#define COL_HEADER   RGB(20, 29, 48)    /* Bandeau superieur */
#define COL_CARD     RGB(26, 37, 59)    /* Carte normale */
#define COL_CARD_HI  RGB(35, 52, 84)    /* Carte selectionnee */
#define COL_BORDER   RGB(52, 72, 108)   /* Bordure discrete */
#define COL_TEXT     RGB(240, 245, 255) /* Texte principal blanc */
#define COL_MUTED    RGB(148, 163, 184) /* Texte secondaire */
#define COL_CYAN     RGB(56, 189, 248)  /* Accent primaire cyan */
#define COL_GREEN    RGB(52, 211, 153)  /* Succes / Croissant / Positif */
#define COL_AMBER    RGB(251, 191, 36)  /* Avertissement / Asymptote / Titre */
#define COL_RED      RGB(251, 113, 133) /* Erreur / Decroissant / Piege */
#define COL_VIOLET   RGB(167, 139, 250) /* Formules / Math accent */
#define COL_DARK_BTN RGB(15, 23, 42)    /* Fond badge */
#define COL_GREEN_BG RGB(16, 62, 50)
#define COL_RED_BG   RGB(75, 24, 38)
#define COL_AMBER_BG RGB(72, 52, 16)
#define COL_CYAN_BG  RGB(18, 52, 78)

/* ============================================================================
 * 2. FONCTIONS MATH AUTONOMES (ZERO DEPENDANCE -lm)
 * ============================================================================ */

static double m_fabs(double x) { return x < 0.0 ? -x : x; }

static double m_exp(double x) {
  if (x > 80.0) return 5.54e34;
  if (x < -80.0) return 0.0;
  /* Reduction d'intervalle : e^x = 2^k * e^r, |r| <= ln(2)/2 */
  const double LN2 = 0.69314718055994530942;
  int k = (int)(x / LN2 + (x >= 0.0 ? 0.5 : -0.5));
  double r = x - (double)k * LN2;
  /* Serie de Taylor ordre 12 sur |r| <= 0.35 -> precision ~1e-13 */
  double sum = 1.0;
  double term = 1.0;
  for (int i = 1; i <= 12; i++) {
    term *= r / (double)i;
    sum += term;
  }
  if (k > 0) {
    for (int i = 0; i < k; i++) sum *= 2.0;
  } else if (k < 0) {
    for (int i = 0; i < -k; i++) sum *= 0.5;
  }
  return sum;
}

static double m_ln(double x) {
  if (x <= 0.0) return -1e30;
  const double LN2 = 0.69314718055994530942;
  int k = 0;
  while (x >= 2.0) { x *= 0.5; k++; }
  while (x < 0.5)  { x *= 2.0; k--; }
  /* ln(x) = 2 * (y + y^3/3 + y^5/5 + ...), y = (x-1)/(x+1) */
  double y = (x - 1.0) / (x + 1.0);
  double y2 = y * y;
  double term = y;
  double sum = y;
  for (int i = 3; i <= 25; i += 2) {
    term *= y2;
    sum += term / (double)i;
  }
  return 2.0 * sum + (double)k * LN2;
}

static int m_gcd(int a, int b) {
  if (a < 0) a = -a;
  if (b < 0) b = -b;
  while (b != 0) { int t = a % b; a = b; b = t; }
  return a == 0 ? 1 : a;
}

static bool is_zero(double x) { return m_fabs(x) < 1e-9; }
static bool is_int(double x) {
  double r = (double)((long)(x >= 0.0 ? x + 0.5 : x - 0.5));
  return m_fabs(x - r) < 1e-6;
}

/* Parseur de flottant sans strtod (evite bloat newlib) */
static double parse_num(const char *s, double fallback) {
  if (!s || s[0] == '\0') return fallback;
  int i = 0;
  bool neg = false;
  if (s[i] == '-') { neg = true; i++; }
  else if (s[i] == '+') { i++; }
  if (s[i] == '\0') return fallback;
  double val = 0.0;
  bool has_digit = false;
  while (s[i] >= '0' && s[i] <= '9') {
    val = val * 10.0 + (double)(s[i] - '0');
    has_digit = true;
    i++;
  }
  if (s[i] == '.' || s[i] == ',') {
    i++;
    double frac = 0.1;
    while (s[i] >= '0' && s[i] <= '9') {
      val += (double)(s[i] - '0') * frac;
      frac *= 0.1;
      has_digit = true;
      i++;
    }
  }
  if (!has_digit) return fallback;
  return neg ? -val : val;
}

/* Formatage propre d'un nombre sans printf("%f") */
static void fmt_num_prec(char *buf, int max_len, double val, int prec) {
  if (is_zero(val)) {
    snprintf(buf, (size_t)max_len, "0");
    return;
  }
  bool neg = val < 0.0;
  double a = neg ? -val : val;
  if (a >= 1e7) {
    snprintf(buf, (size_t)max_len, neg ? "-inf" : "+inf");
    return;
  }
  int scale = 1;
  for (int i = 0; i < prec; i++) scale *= 10;
  long long rounded = (long long)(a * (double)scale + 0.5);
  long long ipart = rounded / scale;
  long long fpart = rounded % scale;
  if (fpart == 0) {
    snprintf(buf, (size_t)max_len, "%s%lld", neg ? "-" : "", ipart);
    return;
  }
  char fbuf[16];
  if (prec == 1) snprintf(fbuf, sizeof(fbuf), "%01lld", fpart);
  else if (prec == 2) snprintf(fbuf, sizeof(fbuf), "%02lld", fpart);
  else snprintf(fbuf, sizeof(fbuf), "%03lld", fpart);
  int flen = (int)strlen(fbuf);
  while (flen > 0 && fbuf[flen - 1] == '0') { fbuf[--flen] = '\0'; }
  snprintf(buf, (size_t)max_len, "%s%lld,%s", neg ? "-" : "", ipart, fbuf);
}

static void fmt_num(char *buf, int max_len, double val) {
  fmt_num_prec(buf, max_len, val, 2);
}

/* Formate une fraction exacte p/q si a et b sont entiers, sinon decimal */
static void fmt_ratio(char *buf, int max_len, double num, double den) {
  if (is_zero(den)) { snprintf(buf, (size_t)max_len, "?"); return; }
  double q = num / den;
  if (is_int(q)) {
    fmt_num(buf, max_len, q);
    return;
  }
  if (is_int(num) && is_int(den)) {
    int p = (int)(num >= 0 ? num + 0.5 : num - 0.5);
    int d = (int)(den >= 0 ? den + 0.5 : den - 0.5);
    if (d < 0) { p = -p; d = -d; }
    int g = m_gcd(p, d);
    p /= g; d /= g;
    if (d == 1) snprintf(buf, (size_t)max_len, "%d", p);
    else snprintf(buf, (size_t)max_len, "%d/%d", p, d);
    return;
  }
  fmt_num(buf, max_len, q);
}

/* Formate ax + b proprement (ex: "3x-4", "-x+1", "2x", "5", "0") */
static void fmt_linear(char *buf, int max_len, double a, double b) {
  char nb[20];
  buf[0] = '\0';
  if (!is_zero(a)) {
    if (is_zero(a - 1.0)) snprintf(buf, (size_t)max_len, "x");
    else if (is_zero(a + 1.0)) snprintf(buf, (size_t)max_len, "-x");
    else { fmt_num(nb, sizeof(nb), a); snprintf(buf, (size_t)max_len, "%sx", nb); }
  }
  if (!is_zero(b)) {
    fmt_num(nb, sizeof(nb), m_fabs(b));
    int len = (int)strlen(buf);
    if (len == 0) {
      snprintf(buf, (size_t)max_len, "%s%s", b < 0 ? "-" : "", nb);
    } else {
      snprintf(buf + len, (size_t)(max_len - len), "%s%s", b < 0 ? "-" : "+", nb);
    }
  }
  if (buf[0] == '\0') snprintf(buf, (size_t)max_len, "0");
}

/* Formate ax^2 + bx + c pour un exposant (dans ^{...}) ou normal */
static void fmt_quad(char *buf, int max_len, double a, double b, double c, bool in_sup) {
  char nb[20];
  buf[0] = '\0';
  const char *x2 = in_sup ? "x2" : "x^{2}";
  if (!is_zero(a)) {
    if (is_zero(a - 1.0)) snprintf(buf, (size_t)max_len, "%s", x2);
    else if (is_zero(a + 1.0)) snprintf(buf, (size_t)max_len, "-%s", x2);
    else { fmt_num(nb, sizeof(nb), a); snprintf(buf, (size_t)max_len, "%s%s", nb, x2); }
  }
  if (!is_zero(b)) {
    int len = (int)strlen(buf);
    double ab = m_fabs(b);
    const char *sgn = (len == 0) ? (b < 0 ? "-" : "") : (b < 0 ? "-" : "+");
    if (is_zero(ab - 1.0)) snprintf(buf + len, (size_t)(max_len - len), "%sx", sgn);
    else { fmt_num(nb, sizeof(nb), ab); snprintf(buf + len, (size_t)(max_len - len), "%s%sx", sgn, nb); }
  }
  if (!is_zero(c)) {
    int len = (int)strlen(buf);
    fmt_num(nb, sizeof(nb), m_fabs(c));
    const char *sgn = (len == 0) ? (c < 0 ? "-" : "") : (c < 0 ? "-" : "+");
    snprintf(buf + len, (size_t)(max_len - len), "%s%s", sgn, nb);
  }
  if (buf[0] == '\0') snprintf(buf, (size_t)max_len, "0");
}

/* Formate a * e^{kx} */
static void fmt_a_ekx(char *buf, int max_len, double a, double k, double d) {
  char e_arg[32], nb[20];
  fmt_linear(e_arg, sizeof(e_arg), k, d);
  if (is_zero(a)) { snprintf(buf, (size_t)max_len, "0"); return; }
  if (is_zero(k) && is_zero(d)) { fmt_num(buf, max_len, a); return; }
  if (is_zero(a - 1.0)) snprintf(buf, (size_t)max_len, "e^{%s}", e_arg);
  else if (is_zero(a + 1.0)) snprintf(buf, (size_t)max_len, "-e^{%s}", e_arg);
  else {
    fmt_num(nb, sizeof(nb), a);
    snprintf(buf, (size_t)max_len, "%se^{%s}", nb, e_arg);
  }
}

/* ============================================================================
 * 3. PRIMITIVES GRAPHIQUES & MOTEUR MINI-LATEX (SYMBOLES + EXPOSANTS + FRACS)
 * ============================================================================ */

static void draw_rect(int x, int y, int w, int h, eadk_color_t col) {
  if (w <= 0 || h <= 0) return;
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x >= SCR_W || y >= SCR_H) return;
  if (x + w > SCR_W) w = SCR_W - x;
  if (y + h > SCR_H) h = SCR_H - y;
  if (w <= 0 || h <= 0) return;
  eadk_rect_t r = { (uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h };
  eadk_display_push_rect_uniform(r, col);
}

static void draw_px(int x, int y, eadk_color_t col) {
  if (x >= 0 && x < SCR_W && y >= 0 && y < SCR_H) {
    eadk_rect_t r = { (uint16_t)x, (uint16_t)y, 1, 1 };
    eadk_display_push_rect_uniform(r, col);
  }
}

static void draw_hline(int x, int y, int w, eadk_color_t col) { draw_rect(x, y, w, 1, col); }
static void draw_vline(int x, int y, int h, eadk_color_t col) { draw_rect(x, y, 1, h, col); }

static void draw_dashed_hline(int x, int y, int w, eadk_color_t col) {
  for (int i = 0; i < w; i += 6) {
    int seg = (i + 3 <= w) ? 3 : (w - i);
    draw_rect(x + i, y, seg, 1, col);
  }
}

static void draw_line(int x0, int y0, int x1, int y1, eadk_color_t col) {
  int dx = x1 - x0; if (dx < 0) dx = -dx;
  int sx = x0 < x1 ? 1 : -1;
  int dy = y1 - y0; if (dy > 0) dy = -dy;
  int sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  while (1) {
    draw_px(x0, y0, col);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

static void draw_thick_line(int x0, int y0, int x1, int y1, eadk_color_t col) {
  draw_line(x0, y0, x1, y1, col);
  draw_line(x0, y0 + 1, x1, y1 + 1, col);
}

static void draw_box(int x, int y, int w, int h, eadk_color_t bg, eadk_color_t border) {
  draw_rect(x, y, w, h, bg);
  draw_hline(x, y, w, border);
  draw_hline(x, y + h - 1, w, border);
  draw_vline(x, y, h, border);
  draw_vline(x + w - 1, y, h, border);
}

static void draw_str_raw(const char *txt, int x, int y, bool large, eadk_color_t fg, eadk_color_t bg) {
  if (!txt || txt[0] == '\0') return;
  if (x < 0 || y < 0 || x >= SCR_W || y >= SCR_H) return;
  eadk_point_t p = { (uint16_t)x, (uint16_t)y };
  eadk_display_draw_string(txt, p, large, fg, bg);
}

/* Micro-police 3x5 / 4x5 pour exposants et indices (pixel-perfect) */
static const uint8_t MICRO_FONT[][5] = {
  /* 0 */ {0x7,0x5,0x5,0x5,0x7}, /* 1 */ {0x2,0x6,0x2,0x2,0x7},
  /* 2 */ {0x7,0x1,0x7,0x4,0x7}, /* 3 */ {0x7,0x1,0x3,0x1,0x7},
  /* 4 */ {0x5,0x5,0x7,0x1,0x1}, /* 5 */ {0x7,0x4,0x7,0x1,0x7},
  /* 6 */ {0x7,0x4,0x7,0x5,0x7}, /* 7 */ {0x7,0x1,0x2,0x2,0x2},
  /* 8 */ {0x7,0x5,0x7,0x5,0x7}, /* 9 */ {0x7,0x5,0x7,0x1,0x7},
  /* + */ {0x0,0x2,0x7,0x2,0x0}, /* - */ {0x0,0x0,0x7,0x0,0x0},
  /* . */ {0x0,0x0,0x0,0x0,0x2}, /* , */ {0x0,0x0,0x0,0x2,0x4},
  /* ( */ {0x2,0x4,0x4,0x4,0x2}, /* ) */ {0x4,0x2,0x2,0x2,0x4},
  /* / */ {0x1,0x1,0x2,0x4,0x4}, /* = */ {0x0,0x7,0x0,0x7,0x0},
  /* x */ {0x0,0x5,0x2,0x5,0x0}, /* k */ {0x4,0x5,0x6,0x5,0x5},
  /* n */ {0x0,0x6,0x5,0x5,0x5}, /* a */ {0x0,0x3,0x5,0x5,0x3},
  /* b */ {0x4,0x6,0x5,0x5,0x6}, /* c */ {0x0,0x3,0x4,0x4,0x3},
  /* d */ {0x1,0x3,0x5,0x5,0x3}, /* e */ {0x0,0x7,0x7,0x4,0x3},
  /* u */ {0x0,0x5,0x5,0x5,0x7}, /* v */ {0x0,0x5,0x5,0x2,0x2},
  /* y */ {0x0,0x5,0x5,0x3,0x6}, /* t */ {0x2,0x7,0x2,0x2,0x1},
  /* ' */ {0x2,0x2,0x0,0x0,0x0}, /* sp*/ {0x0,0x0,0x0,0x0,0x0},
};

static int micro_idx(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  switch (c) {
    case '+': return 10; case '-': return 11; case '.': return 12; case ',': return 13;
    case '(': return 14; case ')': return 15; case '/': return 16; case '=': return 17;
    case 'x': case 'X': return 18; case 'k': return 19; case 'n': return 20;
    case 'a': return 21; case 'b': return 22; case 'c': return 23; case 'd': return 24;
    case 'e': return 25; case 'u': return 26; case 'v': return 27; case 'y': return 28;
    case 't': return 29; case '\'': return 30;
    default: return 31;
  }
}

/* Dessine un symbole micro special ou un caractere micro, renvoie largeur avancee */
static int draw_micro_char(int x, int y, char c, eadk_color_t fg) {
  if (c == 'I') { /* micro infini 7x5 */
    static const uint8_t inf5[5] = { 0x00, 0x36, 0x49, 0x36, 0x00 };
    for (int r = 0; r < 5; r++)
      for (int b = 0; b < 7; b++)
        if (inf5[r] & (1 << (6 - b))) draw_px(x + b, y + r, fg);
    return 8;
  }
  if (c == 'R') { /* micro fleche -> 6x5 */
    draw_hline(x, y + 2, 5, fg);
    draw_px(x + 3, y + 1, fg); draw_px(x + 4, y + 2, fg); draw_px(x + 3, y + 3, fg);
    return 6;
  }
  int idx = micro_idx(c);
  for (int r = 0; r < 5; r++) {
    uint8_t row = MICRO_FONT[idx][r];
    if (row & 4) draw_px(x,     y + r, fg);
    if (row & 2) draw_px(x + 1, y + r, fg);
    if (row & 1) draw_px(x + 2, y + r, fg);
  }
  return (c == ' ') ? 3 : 4;
}

static int draw_micro_str(int x, int y, const char *s, eadk_color_t fg) {
  int cx = x;
  for (int i = 0; s[i]; i++) {
    if (s[i] == '\\' && s[i + 1]) {
      i++;
      if (s[i] == 'i') cx += draw_micro_char(cx, y, 'I', fg);
      else if (s[i] == 'r') cx += draw_micro_char(cx, y, 'R', fg);
      else cx += draw_micro_char(cx, y, s[i], fg);
    } else {
      cx += draw_micro_char(cx, y, s[i], fg);
    }
  }
  return cx - x;
}

/* Symboles mathematiques taille normale (hauteur 14px) */
static int draw_math_sym(int x, int y, char code, eadk_color_t fg) {
  switch (code) {
    case 'i': { /* Infini 10x7 */
      static const uint16_t bmp[7] = {
        0x1CE, /* .###..###. */
        0x221, /* #...##...# (shifted) */
        0x000, 0x000, 0x000, 0x000, 0x000
      };
      (void)bmp;
      static const char *inf_art[7] = {
        " .##...##. ",
        ".#..#.#..#.",
        "#....#....#",
        "#....#....#",
        ".#..#.#..#.",
        " .##...##. ",
        "           "
      };
      for (int r = 0; r < 6; r++)
        for (int c = 0; c < 11; c++)
          if (inf_art[r][c] == '#') draw_px(x + c, y + 4 + r, fg);
      return 12;
    }
    case 'r': { /* Fleche -> 9px */
      draw_hline(x + 1, y + 7, 7, fg);
      draw_px(x + 5, y + 5, fg); draw_px(x + 6, y + 6, fg);
      draw_px(x + 6, y + 8, fg); draw_px(x + 5, y + 9, fg);
      return 10;
    }
    case 'o': { /* Equivalence <=> 11px */
      draw_hline(x + 2, y + 5, 7, fg);
      draw_hline(x + 2, y + 8, 7, fg);
      draw_px(x + 2, y + 4, fg); draw_px(x + 1, y + 6, fg); draw_px(x + 1, y + 7, fg); draw_px(x + 2, y + 9, fg);
      draw_px(x + 8, y + 4, fg); draw_px(x + 9, y + 6, fg); draw_px(x + 9, y + 7, fg); draw_px(x + 8, y + 9, fg);
      return 12;
    }
    case 'a': { /* Pour tout (V barre) 7x9 */
      draw_line(x + 1, y + 2, x + 3, y + 10, fg);
      draw_line(x + 6, y + 2, x + 4, y + 10, fg);
      draw_hline(x + 2, y + 5, 4, fg);
      return 8;
    }
    case 'e': { /* Appartient 7x9 */
      draw_hline(x + 2, y + 3, 4, fg);
      draw_hline(x + 1, y + 6, 5, fg);
      draw_hline(x + 2, y + 9, 4, fg);
      draw_vline(x + 1, y + 4, 5, fg);
      return 8;
    }
    case 'R': { /* IR (double barre) 8x10 */
      draw_vline(x + 1, y + 2, 9, fg);
      draw_vline(x + 3, y + 2, 9, fg);
      draw_hline(x + 1, y + 2, 5, fg);
      draw_hline(x + 3, y + 6, 3, fg);
      draw_vline(x + 6, y + 3, 3, fg);
      draw_line(x + 4, y + 6, x + 6, y + 10, fg);
      return 8;
    }
    case 'g': { /* >= */
      draw_line(x + 1, y + 3, x + 5, y + 5, fg);
      draw_line(x + 5, y + 5, x + 1, y + 7, fg);
      draw_hline(x + 1, y + 9, 5, fg);
      return 7;
    }
    case 'l': { /* <= */
      draw_line(x + 5, y + 3, x + 1, y + 5, fg);
      draw_line(x + 1, y + 5, x + 5, y + 7, fg);
      draw_hline(x + 1, y + 9, 5, fg);
      return 7;
    }
    case 'n': { /* != */
      draw_hline(x + 1, y + 5, 5, fg);
      draw_hline(x + 1, y + 8, 5, fg);
      draw_line(x + 5, y + 3, x + 1, y + 10, fg);
      return 7;
    }
    case 'x': { /* Multiplication x */
      draw_line(x + 1, y + 5, x + 5, y + 9, fg);
      draw_line(x + 5, y + 5, x + 1, y + 9, fg);
      return 7;
    }
    case 'p': { /* Environ egal */
      draw_px(x + 1, y + 5, fg); draw_px(x + 2, y + 4, fg); draw_px(x + 3, y + 5, fg);
      draw_px(x + 4, y + 6, fg); draw_px(x + 5, y + 5, fg);
      draw_px(x + 1, y + 8, fg); draw_px(x + 2, y + 7, fg); draw_px(x + 3, y + 8, fg);
      draw_px(x + 4, y + 9, fg); draw_px(x + 5, y + 8, fg);
      return 7;
    }
    default: return 0;
  }
}

static int math_sym_width(char code) {
  switch (code) {
    case 'i': case 'o': return 12;
    case 'r': return 10;
    case 'a': case 'e': case 'R': return 8;
    case 'g': case 'l': case 'n': case 'x': case 'p': return 7;
    default: return 0;
  }
}

static int measure_micro(const char *s, int len) {
  int w = 0;
  for (int i = 0; i < len; i++) {
    if (s[i] == '\\' && i + 1 < len) {
      i++;
      if (s[i] == 'i') w += 8;
      else if (s[i] == 'r') w += 6;
      else w += 4;
    } else {
      w += (s[i] == ' ') ? 3 : 4;
    }
  }
  return w;
}

/* Mesure la largeur en pixels d'une chaine mini-LaTeX */
static int measure_math(const char *s) {
  int w = 0;
  for (int i = 0; s[i]; ) {
    if (s[i] == '\\' && s[i + 1]) {
      w += math_sym_width(s[i + 1]);
      i += 2;
    } else if ((s[i] == '^' || s[i] == '_') && s[i + 1] == '{') {
      i += 2;
      int start = i;
      while (s[i] && s[i] != '}') i++;
      w += measure_micro(s + start, i - start) + 1;
      if (s[i] == '}') i++;
    } else {
      unsigned char c = (unsigned char)s[i];
      if ((c & 0xC0) != 0x80) w += 7; /* compte 1 glyphe par codepoint UTF-8 */
      i++;
    }
  }
  return w;
}

/* Rendu complet d'une chaine mini-LaTeX (texte + UTF-8 + symboles + ^{sup} + _{sub}) */
static int draw_math(int x, int y, const char *s, eadk_color_t fg, eadk_color_t bg) {
  int cx = x;
  char chunk[80];
  int clen = 0;
  int cglyphs = 0;

  for (int i = 0; s[i]; ) {
    bool is_esc = (s[i] == '\\' && s[i + 1]);
    bool is_scr = ((s[i] == '^' || s[i] == '_') && s[i + 1] == '{');

    if (is_esc || is_scr || clen >= 74) {
      if (clen > 0) {
        chunk[clen] = '\0';
        draw_str_raw(chunk, cx, y, false, fg, bg);
        cx += cglyphs * 7;
        clen = 0; cglyphs = 0;
      }
    }

    if (is_esc) {
      cx += draw_math_sym(cx, y, s[i + 1], fg);
      i += 2;
    } else if (is_scr) {
      bool is_sup = (s[i] == '^');
      i += 2;
      char sub[48];
      int slen = 0;
      while (s[i] && s[i] != '}' && slen < 46) sub[slen++] = s[i++];
      sub[slen] = '\0';
      if (s[i] == '}') i++;
      int sy = is_sup ? (y - 2) : (y + 9);
      cx += draw_micro_str(cx, sy, sub, fg) + 1;
    } else {
      unsigned char c = (unsigned char)s[i];
      chunk[clen++] = s[i++];
      if ((c & 0xC0) != 0x80) cglyphs++;
    }
  }
  if (clen > 0) {
    chunk[clen] = '\0';
    draw_str_raw(chunk, cx, y, false, fg, bg);
    cx += cglyphs * 7;
  }
  return cx - x;
}

/* Dessine une vraie fraction empilee centree verticalement autour de y_mid */
static int draw_frac(int x, int y_mid, const char *num, const char *den, eadk_color_t fg, eadk_color_t bg) {
  int wn = measure_math(num);
  int wd = measure_math(den);
  int w = (wn > wd ? wn : wd) + 6;
  draw_math(x + (w - wn) / 2, y_mid - 14, num, fg, bg);
  draw_hline(x + 1, y_mid, w - 2, fg);
  draw_math(x + (w - wd) / 2, y_mid + 2, den, fg, bg);
  return w;
}

/* Dessine "lim" avec "x->+inf" (ou -inf) en dessous, suivi de expr = res */
static void draw_lim_line(int x, int y, bool plus_inf, const char *expr, const char *res,
                          eadk_color_t fg, eadk_color_t res_col, eadk_color_t bg) {
  draw_str_raw("lim", x + 3, y, false, fg, bg);
  draw_micro_str(x, y + 13, plus_inf ? "x\\r+\\i" : "x\\r-\\i", COL_MUTED);
  int cx = x + 30;
  cx += draw_math(cx, y, expr, fg, bg);
  cx += draw_math(cx, y, " = ", COL_MUTED, bg);
  draw_math(cx, y, res, res_col, bg);
}

/* Badge colore compact */
static void draw_badge(int x, int y, const char *txt, eadk_color_t fg, eadk_color_t bg) {
  int w = measure_math(txt) + 10;
  draw_rect(x, y, w, 16, bg);
  draw_math(x + 5, y + 1, txt, fg, bg);
}

/* En-tete standard & Barre de touches en bas */
static void draw_header(const char *title, const char *right_badge) {
  draw_rect(0, 0, SCR_W, 24, COL_HEADER);
  draw_hline(0, 24, SCR_W, COL_CYAN);
  draw_math(8, 5, title, COL_TEXT, COL_HEADER);
  if (right_badge && right_badge[0]) {
    int rw = measure_math(right_badge) + 10;
    draw_rect(SCR_W - rw - 6, 4, rw, 16, COL_CYAN_BG);
    draw_math(SCR_W - rw - 1, 5, right_badge, COL_CYAN, COL_CYAN_BG);
  }
}

static void draw_footer(const char *hint) {
  draw_rect(0, SCR_H - 18, SCR_W, 18, COL_HEADER);
  draw_hline(0, SCR_H - 18, SCR_W, COL_BORDER);
  draw_math(6, SCR_H - 16, hint, COL_MUTED, COL_HEADER);
}

static void clear_body(void) {
  draw_rect(0, 25, SCR_W, SCR_H - 43, COL_BG);
}

/* ============================================================================
 * 4. GESTION CLAVIER PROPRE (FRONT MONTANT + ANTI-REBOND + QUITTER HOME)
 * ============================================================================ */

static eadk_keyboard_state_t g_prev_kbd = 0;
static bool g_quit_app = false;

static eadk_keyboard_state_t poll_keys(void) {
  eadk_timing_msleep(20);
  eadk_keyboard_state_t cur = eadk_keyboard_scan();
  eadk_keyboard_state_t pressed = cur & (~g_prev_kbd);
  g_prev_kbd = cur;
  if (eadk_keyboard_key_down(pressed, eadk_key_home)) {
    g_quit_app = true;
  }
  return pressed;
}

static bool key_p(eadk_keyboard_state_t p, eadk_key_t k) {
  return eadk_keyboard_key_down(p, k);
}

static void wait_key_release(void) {
  while (eadk_keyboard_scan() != 0) eadk_timing_msleep(15);
  g_prev_kbd = 0;
}

/* ============================================================================
 * 5. COMPOSANT FORMULAIRE NUMERIQUE REUTILISABLE
 * ============================================================================ */

typedef struct {
  const char *label;
  char val[16];
  double def_val;
} NumField;

/* Edite un champ texte numerique avec le clavier NumWorks, retourne true si modifie */
static bool handle_num_input(eadk_keyboard_state_t p, char *buf, int maxlen) {
  int len = (int)strlen(buf);
  char ch = 0;
  if (key_p(p, eadk_key_zero))  ch = '0';
  else if (key_p(p, eadk_key_one))   ch = '1';
  else if (key_p(p, eadk_key_two))   ch = '2';
  else if (key_p(p, eadk_key_three)) ch = '3';
  else if (key_p(p, eadk_key_four))  ch = '4';
  else if (key_p(p, eadk_key_five))  ch = '5';
  else if (key_p(p, eadk_key_six))   ch = '6';
  else if (key_p(p, eadk_key_seven)) ch = '7';
  else if (key_p(p, eadk_key_eight)) ch = '8';
  else if (key_p(p, eadk_key_nine))  ch = '9';
  else if (key_p(p, eadk_key_dot))   ch = '.';

  if (ch != 0) {
    if (ch == '.' && strchr(buf, '.') != NULL) return false;
    if (len < maxlen - 1) {
      buf[len] = ch;
      buf[len + 1] = '\0';
      return true;
    }
    return false;
  }
  if (key_p(p, eadk_key_minus)) {
    /* Inverse le signe du nombre en place (ultra pratique sur NumWorks) */
    if (len == 0) {
      buf[0] = '-'; buf[1] = '\0'; return true;
    } else if (buf[0] == '-') {
      memmove(buf, buf + 1, (size_t)len);
      return true;
    } else if (len < maxlen - 1) {
      memmove(buf + 1, buf, (size_t)(len + 1));
      buf[0] = '-';
      return true;
    }
  }
  if (key_p(p, eadk_key_backspace)) {
    if (len > 0) { buf[len - 1] = '\0'; return true; }
  }
  if (key_p(p, eadk_key_var) || key_p(p, eadk_key_xnt)) {
    if (len > 0) { buf[0] = '\0'; return true; }
  }
  if (key_p(p, eadk_key_left) || key_p(p, eadk_key_right)) {
    double v = parse_num(buf, 0.0);
    v += key_p(p, eadk_key_right) ? 1.0 : -1.0;
    fmt_num(buf, maxlen, v);
    /* Remplace ',' par '.' pour garder coherent */
    for (int i = 0; buf[i]; i++) if (buf[i] == ',') buf[i] = '.';
    return true;
  }
  return false;
}

/* Formulaire generique : retourne true si l'utilisateur valide (Calculer), false si BACK */
static bool run_form(const char *title, const char *formula_preview,
                     NumField *fields, int nfields, const char *btn_label) {
  int sel = 0;
  bool redraw = true;
  while (!g_quit_app) {
    if (redraw) {
      draw_header(title, "SAISIE");
      clear_body();
      /* Bandeau formule */
      draw_box(8, 29, SCR_W - 16, 22, COL_CARD, COL_VIOLET);
      draw_math(14, 33, formula_preview, COL_AMBER, COL_CARD);

      int row_h = (nfields <= 4) ? 26 : ((nfields <= 6) ? 21 : 19);
      int start_y = (nfields <= 6) ? 56 : 53;
      for (int i = 0; i < nfields; i++) {
        int y = start_y + i * row_h;
        bool active = (sel == i);
        eadk_color_t bg = active ? COL_CARD_HI : COL_CARD;
        eadk_color_t br = active ? COL_CYAN : COL_BORDER;
        draw_box(8, y, SCR_W - 16, row_h - 3, bg, br);
        draw_math(14, y + (row_h - 17) / 2, fields[i].label, active ? COL_CYAN : COL_TEXT, bg);
        /* Zone valeur a droite */
        int vx = 212, vw = 92;
        draw_rect(vx, y + 2, vw, row_h - 7, COL_DARK_BTN);
        char disp[20];
        snprintf(disp, sizeof(disp), "%s%s", fields[i].val, active ? "_" : "");
        draw_math(vx + 5, y + (row_h - 17) / 2, disp, active ? COL_AMBER : COL_TEXT, COL_DARK_BTN);
      }
      /* Bouton action */
      int by = start_y + nfields * row_h + 3;
      if (by > SCR_H - 42) by = SCR_H - 42;
      bool b_act = (sel == nfields);
      draw_box(50, by, SCR_W - 100, 21, b_act ? COL_GREEN : COL_GREEN_BG, COL_GREEN);
      int bw = measure_math(btn_label);
      draw_math((SCR_W - bw) / 2, by + 4, btn_label, b_act ? COL_BG : COL_GREEN, b_act ? COL_GREEN : COL_GREEN_BG);

      draw_footer("[0-9,-,.] Saisir  [</>] +/-1  [var] Vider  [OK] Valider");
      redraw = false;
    }

    eadk_keyboard_state_t p = poll_keys();
    if (key_p(p, eadk_key_back)) return false;
    if (key_p(p, eadk_key_up)) {
      sel = (sel == 0) ? nfields : sel - 1;
      redraw = true;
    } else if (key_p(p, eadk_key_down)) {
      sel = (sel == nfields) ? 0 : sel + 1;
      redraw = true;
    } else if (key_p(p, eadk_key_exe)) {
      return true;
    } else if (key_p(p, eadk_key_ok)) {
      if (sel == nfields) return true;
      sel++;
      redraw = true;
    } else if (sel < nfields) {
      if (handle_num_input(p, fields[sel].val, 16)) redraw = true;
    }
  }
  return false;
}

/* ============================================================================
 * 6. DESSINATEUR DE TABLEAU DE VARIATIONS & TRACEUR DE COURBE EN TEMPS REEL
 * ============================================================================ */

typedef struct {
  bool has_root;        /* true si f'(x) s'annule en x0 */
  double x0;            /* valeur d'annulation */
  char x0_str[22];      /* texte exact de x0 (ex: "0", "-1/3", "ln(2)") */
  char y0_str[22];      /* texte de f(x0) */
  int sign_left;        /* +1, -1, ou 0 */
  int sign_right;       /* +1, -1, ou 0 (identique a sign_left si !has_root) */
  char lim_minus[16];   /* limite en -inf */
  char lim_plus[16];    /* limite en +inf */
  bool has_asym_l;      /* asymptote horizontale en -inf */
  double asym_l;
  bool has_asym_r;      /* asymptote horizontale en +inf */
  double asym_r;
  bool has_vi;          /* valeur interdite (type quotient) */
  double vi_x;
} VarTableData;

static void draw_var_table(const VarTableData *vt, const char *expr_title) {
  draw_box(8, 30, SCR_W - 16, 20, COL_CARD, COL_VIOLET);
  draw_math(14, 33, expr_title, COL_AMBER, COL_CARD);

  int tx = 10, ty = 56, tw = 300, th = 148;
  int col0 = 56;
  int row_x = 24;
  int row_s = 30;
  /* Cadre */
  draw_box(tx, ty, tw, th, COL_CARD, COL_BORDER);
  draw_vline(tx + col0, ty, th, COL_BORDER);
  draw_hline(tx, ty + row_x, tw, COL_BORDER);
  draw_hline(tx, ty + row_x + row_s, tw, COL_BORDER);

  /* En-tetes de lignes */
  draw_math(tx + 22, ty + 5, "x", COL_CYAN, COL_CARD);
  draw_math(tx + 12, ty + row_x + 8, "f'(x)", COL_CYAN, COL_CARD);
  draw_math(tx + 14, ty + row_x + row_s + 38, "f(x)", COL_CYAN, COL_CARD);

  /* Ligne x : -inf ... x0 ... +inf */
  int x_left = tx + col0 + 6;
  int x_right = tx + tw - 28;
  int x_mid = tx + col0 + (tw - col0) / 2;

  draw_math(x_left, ty + 5, "-\\i", COL_TEXT, COL_CARD);
  draw_math(x_right, ty + 5, "+\\i", COL_TEXT, COL_CARD);

  int y_sign = ty + row_x + 8;
  int y_var_top = ty + row_x + row_s + 10;
  int y_var_bot = ty + th - 20;

  if (vt->has_root) {
    int w0 = measure_math(vt->x0_str);
    draw_math(x_mid - w0 / 2, ty + 5, vt->x0_str, COL_AMBER, COL_CARD);
    /* Barre verticale + 0 dans la ligne f'(x) */
    draw_vline(x_mid, ty + row_x, row_s, COL_BORDER);
    draw_rect(x_mid - 5, y_sign - 1, 11, 14, COL_CARD);
    draw_math(x_mid - 3, y_sign, "0", COL_AMBER, COL_CARD);

    /* Signes gauche / droite */
    int xm1 = (tx + col0 + x_mid) / 2;
    int xm2 = (x_mid + tx + tw) / 2;
    draw_math(xm1 - 3, y_sign, vt->sign_left > 0 ? "+" : "-",
              vt->sign_left > 0 ? COL_GREEN : COL_RED, COL_CARD);
    draw_math(xm2 - 3, y_sign, vt->sign_right > 0 ? "+" : "-",
              vt->sign_right > 0 ? COL_GREEN : COL_RED, COL_CARD);

    /* Variations gauche */
    int y_l_start = (vt->sign_left > 0) ? y_var_bot : y_var_top;
    int y_mid_val = (vt->sign_left > 0) ? y_var_top : y_var_bot;
    int y_r_end   = (vt->sign_right > 0) ? y_var_top : y_var_bot;

    draw_math(x_left, y_l_start, vt->lim_minus, COL_MUTED, COL_CARD);
    int wy0 = measure_math(vt->y0_str);
    draw_math(x_mid - wy0 / 2, y_mid_val, vt->y0_str, COL_AMBER, COL_CARD);
    int wr = measure_math(vt->lim_plus);
    draw_math(tx + tw - wr - 6, y_r_end, vt->lim_plus, COL_MUTED, COL_CARD);

    /* Fleche gauche */
    eadk_color_t cl = (vt->sign_left > 0) ? COL_GREEN : COL_RED;
    int ax1 = x_left + 26, ay1 = y_l_start + 7;
    int ax2 = x_mid - wy0 / 2 - 6, ay2 = y_mid_val + 7;
    if (ax2 > ax1 + 6) {
      draw_thick_line(ax1, ay1, ax2, ay2, cl);
      draw_line(ax2, ay2, ax2 - 6, ay2, cl);
      draw_line(ax2, ay2, ax2 - 3, ay2 + (vt->sign_left > 0 ? 5 : -5), cl);
    }
    /* Fleche droite */
    eadk_color_t cr = (vt->sign_right > 0) ? COL_GREEN : COL_RED;
    int bx1 = x_mid + wy0 / 2 + 6, by1 = y_mid_val + 7;
    int bx2 = tx + tw - wr - 10, by2 = y_r_end + 7;
    if (bx2 > bx1 + 6) {
      draw_thick_line(bx1, by1, bx2, by2, cr);
      draw_line(bx2, by2, bx2 - 6, by2, cr);
      draw_line(bx2, by2, bx2 - 3, by2 + (vt->sign_right > 0 ? 5 : -5), cr);
    }
  } else {
    /* Monotone sur IR */
    const char *sg = (vt->sign_left > 0) ? "+" : (vt->sign_left < 0 ? "-" : "0");
    eadk_color_t sc = (vt->sign_left > 0) ? COL_GREEN : (vt->sign_left < 0 ? COL_RED : COL_MUTED);
    draw_math(x_mid - 3, y_sign, sg, sc, COL_CARD);

    int y_start = (vt->sign_left > 0) ? y_var_bot : (vt->sign_left < 0 ? y_var_top : (y_var_top + y_var_bot) / 2);
    int y_end   = (vt->sign_left > 0) ? y_var_top : (vt->sign_left < 0 ? y_var_bot : (y_var_top + y_var_bot) / 2);

    draw_math(x_left, y_start, vt->lim_minus, COL_MUTED, COL_CARD);
    int wr = measure_math(vt->lim_plus);
    draw_math(tx + tw - wr - 6, y_end, vt->lim_plus, COL_MUTED, COL_CARD);

    int ax1 = x_left + 32, ay1 = y_start + 7;
    int ax2 = tx + tw - wr - 14, ay2 = y_end + 7;
    draw_thick_line(ax1, ay1, ax2, ay2, sc);
    draw_line(ax2, ay2, ax2 - 7, ay2, sc);
    if (vt->sign_left != 0)
      draw_line(ax2, ay2, ax2 - 4, ay2 + (vt->sign_left > 0 ? 6 : -6), sc);
  }
}

typedef double (*EvalFn)(double x, const double *p);

static void draw_function_graph(EvalFn fn, const double *params, const VarTableData *vt,
                                const char *expr_title, double zoom) {
  int gx = 10, gy = 30, gw = 300, gh = 178;
  draw_box(gx, gy, gw, gh, COL_DARK_BTN, COL_BORDER);

  /* Fenetre auto centree sur x0 si extremum, sinon 0 */
  double cx = vt->has_root ? vt->x0 : 0.0;
  double cy = vt->has_root ? fn(vt->x0, params) : fn(0.0, params);
  if (cy > 20.0 || cy < -20.0) cy = 0.0;

  double half_x = 4.5 * zoom;
  double half_y = 3.5 * zoom;
  double xmin = cx - half_x, xmax = cx + half_x;
  double ymin = cy - half_y, ymax = cy + half_y;

  /* Grille discrete */
  int ix0 = (int)(xmin) - 1, ix1 = (int)(xmax) + 1;
  for (int ix = ix0; ix <= ix1; ix++) {
    int px = gx + (int)(((double)ix - xmin) / (xmax - xmin) * (double)gw);
    if (px > gx + 1 && px < gx + gw - 1) draw_vline(px, gy + 1, gh - 2, RGB(24, 34, 54));
  }
  int iy0 = (int)(ymin) - 1, iy1 = (int)(ymax) + 1;
  for (int iy = iy0; iy <= iy1; iy++) {
    int py = gy + gh - (int)(((double)iy - ymin) / (ymax - ymin) * (double)gh);
    if (py > gy + 1 && py < gy + gh - 1) draw_hline(gx + 1, py, gw - 2, RGB(24, 34, 54));
  }

  /* Axes X et Y */
  int ox = gx + (int)((0.0 - xmin) / (xmax - xmin) * (double)gw);
  int oy = gy + gh - (int)((0.0 - ymin) / (ymax - ymin) * (double)gh);
  if (ox > gx + 1 && ox < gx + gw - 1) draw_vline(ox, gy + 1, gh - 2, COL_MUTED);
  if (oy > gy + 1 && oy < gy + gh - 1) draw_hline(gx + 1, oy, gw - 2, COL_MUTED);

  /* Asymptotes horizontales en pointilles ambre */
  if (vt->has_asym_l) {
    int ay = gy + gh - (int)((vt->asym_l - ymin) / (ymax - ymin) * (double)gh);
    if (ay > gy + 2 && ay < gy + gh - 2) {
      draw_dashed_hline(gx + 2, ay, gw - 4, COL_AMBER);
    }
  }
  if (vt->has_asym_r && (!vt->has_asym_l || !is_zero(vt->asym_r - vt->asym_l))) {
    int ay = gy + gh - (int)((vt->asym_r - ymin) / (ymax - ymin) * (double)gh);
    if (ay > gy + 2 && ay < gy + gh - 2) {
      draw_dashed_hline(gx + 2, ay, gw - 4, COL_AMBER);
    }
  }

  /* Courbe */
  int prev_y = -999;
  for (int px = 1; px < gw - 1; px++) {
    double x = xmin + ((double)px / (double)gw) * (xmax - xmin);
    double y = fn(x, params);
    if (y > ymax + 20.0 || y < ymin - 20.0) { prev_y = -999; continue; }
    int py = gy + gh - (int)((y - ymin) / (ymax - ymin) * (double)gh);
    if (py >= gy + 2 && py <= gy + gh - 2) {
      if (prev_y >= gy + 2 && prev_y <= gy + gh - 2 && m_fabs((double)(py - prev_y)) < 90.0) {
        draw_thick_line(gx + px - 1, prev_y, gx + px, py, COL_CYAN);
      } else {
        draw_rect(gx + px, py, 2, 2, COL_CYAN);
      }
    }
    prev_y = py;
  }

  /* Point extremum */
  if (vt->has_root) {
    int ex = gx + (int)((vt->x0 - xmin) / (xmax - xmin) * (double)gw);
    double eyv = fn(vt->x0, params);
    int ey = gy + gh - (int)((eyv - ymin) / (ymax - ymin) * (double)gh);
    if (ex > gx + 4 && ex < gx + gw - 4 && ey > gy + 4 && ey < gy + gh - 4) {
      draw_rect(ex - 3, ey - 3, 7, 7, COL_GREEN);
      draw_rect(ex - 1, ey - 1, 3, 3, COL_BG);
    }
  }

  /* Legende compacte en haut a gauche */
  draw_rect(gx + 4, gy + 3, measure_math(expr_title) + 8, 15, COL_CARD);
  draw_math(gx + 8, gy + 4, expr_title, COL_CYAN, COL_CARD);
  if (vt->has_asym_l || vt->has_asym_r) {
    char al[28], nb[16];
    fmt_num(nb, sizeof(nb), vt->has_asym_l ? vt->asym_l : vt->asym_r);
    snprintf(al, sizeof(al), "AH: y=%s", nb);
    int aw = measure_math(al) + 8;
    draw_rect(gx + gw - aw - 4, gy + 3, aw, 15, COL_AMBER_BG);
    draw_math(gx + gw - aw, gy + 4, al, COL_AMBER, COL_AMBER_BG);
  }
}

/* ============================================================================
 * 7. MODULE 1 : ETUDE COMPLETE (5 FAMILLES -> 4 PAGES : REDAC, VAR, TAB, COURBE)
 * ============================================================================ */

static double eval_fam1(double x, const double *p) { return p[0] * m_exp(p[1] * x) + p[2] * x + p[3]; }
static double eval_fam2(double x, const double *p) { return m_exp(p[0] * x * x + p[1] * x + p[2]); }
static double eval_fam3(double x, const double *p) { return (p[0] * x + p[1]) * m_exp(p[2] * x + p[3]) + p[4]; }
static double eval_fam4(double x, const double *p) { double e = m_exp(x); return p[0] * e * e + p[1] * e + p[2]; }
static double eval_fam5(double x, const double *p) {
  double e = m_exp(p[4] * x);
  double den = p[2] * e + p[3];
  if (m_fabs(den) < 1e-6) return 1e9;
  return (p[0] * e + p[1]) / den;
}

typedef struct {
  char title[128];
  char p1[10][128]; /* Page 1: Etape 1 (Derivee) + Etape 2 (Signe) */
  int  n1;
  eadk_color_t c1[10];
  char p2[10][128]; /* Page 2: Etape 3 (Variations) + Limites + Asymptote */
  int  n2;
  eadk_color_t c2[10];
  VarTableData vt;
  EvalFn eval;
  double params[6];
} StudyResult;

static void add_line(char arr[][128], eadk_color_t *cols, int *cnt, const char *txt, eadk_color_t col) {
  if (*cnt >= 10) return;
  snprintf(arr[*cnt], 128, "%s", txt);
  cols[*cnt] = col;
  (*cnt)++;
}

static void show_study_pages(const StudyResult *sr) {
  int page = 0; /* 0: Redac 1-2, 1: Redac 3+Lim, 2: Tableau, 3: Courbe */
  double zoom = 1.0;
  bool redraw = true;
  while (!g_quit_app) {
    if (redraw) {
      char badge[24];
      snprintf(badge, sizeof(badge), "Page %d/4", page + 1);
      if (page == 0)      draw_header("ETUDE : DERIVEE & SIGNE", badge);
      else if (page == 1) draw_header("ETUDE : VARIATIONS & LIM", badge);
      else if (page == 2) draw_header("TABLEAU DE VARIATIONS", badge);
      else                draw_header("COURBE & ASYMPTOTES", badge);
      clear_body();

      if (page == 0 || page == 1) {
        draw_box(8, 29, SCR_W - 16, 20, COL_CARD, COL_VIOLET);
        draw_math(14, 32, sr->title, COL_AMBER, COL_CARD);
        int n = (page == 0) ? sr->n1 : sr->n2;
        int y = 53;
        for (int i = 0; i < n; i++) {
          const char *line = (page == 0) ? sr->p1[i] : sr->p2[i];
          eadk_color_t col = (page == 0) ? sr->c1[i] : sr->c2[i];
          draw_math(10, y, line, col, COL_BG);
          y += 16;
        }
        draw_footer("[</>] Changer page (1-4)   [BACK] Modifier");
      } else if (page == 2) {
        draw_var_table(&sr->vt, sr->title);
        draw_footer("[</>] Page 4: Courbe   [BACK] Modifier");
      } else {
        draw_function_graph(sr->eval, sr->params, &sr->vt, sr->title, zoom);
        draw_footer("[</>] Pages  [+/-] Zoom  [OK] Reset zoom  [BACK]");
      }
      redraw = false;
    }

    eadk_keyboard_state_t p = poll_keys();
    if (key_p(p, eadk_key_back)) return;
    if (key_p(p, eadk_key_right)) { page = (page + 1) % 4; redraw = true; }
    if (key_p(p, eadk_key_left))  { page = (page + 3) % 4; redraw = true; }
    if (page == 3) {
      if (key_p(p, eadk_key_plus) && zoom > 0.25) { zoom *= 0.7; redraw = true; }
      if (key_p(p, eadk_key_minus) && zoom < 8.0) { zoom *= 1.4; redraw = true; }
      if (key_p(p, eadk_key_ok)) { zoom = 1.0; redraw = true; }
    }
  }
}

/* Famille 1 : f(x) = a*e^{kx} + bx + c */
static void solve_fam1(void) {
  NumField f[4] = {
    { "a (devant exp)", "1", 1 },
    { "k (dans e^{kx})", "1", 1 },
    { "b (devant x)", "-1", -1 },
    { "c (constante)", "0", 0 }
  };
  while (!g_quit_app) {
    if (!run_form("FAMILLE 1 : a e^{kx}+bx+c", "f(x) = a\\xe^{kx} + bx + c", f, 4, "ETUDIER f(x)")) return;
    double a = parse_num(f[0].val, 0), k = parse_num(f[1].val, 1);
    double b = parse_num(f[2].val, 0), c = parse_num(f[3].val, 0);

    StudyResult sr;
    memset(&sr, 0, sizeof(sr));
    sr.eval = eval_fam1;
    sr.params[0] = a; sr.params[1] = k; sr.params[2] = b; sr.params[3] = c;

    char ea[28], lin[24], s1[128], nb[20], nb2[20];
    fmt_a_ekx(ea, sizeof(ea), a, k, 0);
    fmt_linear(lin, sizeof(lin), b, c);
    if (is_zero(b) && is_zero(c)) snprintf(sr.title, sizeof(sr.title), "f(x) = %s", ea);
    else snprintf(sr.title, sizeof(sr.title), "f(x) = %s %s%s", ea, (lin[0] == '-' ? "" : "+ "), lin);

    double A = a * k;
    char d_ea[28];
    fmt_a_ekx(d_ea, sizeof(d_ea), A, k, 0);

    /* Etape 1 : Derivee */
    add_line(sr.p1, sr.c1, &sr.n1, "1ere etape : Calcul de la derivee", COL_CYAN);
    if (is_zero(b)) snprintf(s1, sizeof(s1), "f'(x) = %s  (\\a x \\e \\R)", d_ea);
    else {
      fmt_num(nb, sizeof(nb), m_fabs(b));
      snprintf(s1, sizeof(s1), "f'(x) = %s %s %s  (\\a x \\e \\R)", d_ea, b < 0 ? "-" : "+", nb);
    }
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);

    /* Etape 2 : Signe de f'(x) */
    add_line(sr.p1, sr.c1, &sr.n1, "2eme etape : Etude du signe de f'", COL_CYAN);
    if (is_zero(A)) {
      sr.vt.has_root = false;
      sr.vt.sign_left = sr.vt.sign_right = is_zero(b) ? 0 : (b > 0 ? 1 : -1);
      fmt_num(nb, sizeof(nb), b);
      snprintf(s1, sizeof(s1), "f'(x) = %s (constante)", nb);
      add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
    } else if (is_zero(b)) {
      sr.vt.has_root = false;
      sr.vt.sign_left = sr.vt.sign_right = (A > 0 ? 1 : -1);
      fmt_num(nb, sizeof(nb), A);
      fmt_a_ekx(nb2, sizeof(nb2), 1, k, 0);
      snprintf(s1, sizeof(s1), "Puisque %s %s 0 et %s > 0 (\\a x \\e \\R),", nb, A > 0 ? ">" : "<", nb2);
      add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
      snprintf(s1, sizeof(s1), "alors f'(x) %s 0 pour tout x \\e \\R.", A > 0 ? ">" : "<");
      add_line(sr.p1, sr.c1, &sr.n1, s1, A > 0 ? COL_GREEN : COL_RED);
    } else if (A * b > 0) {
      /* METHODE 1 : Meme signe */
      sr.vt.has_root = false;
      sr.vt.sign_left = sr.vt.sign_right = (A > 0 ? 1 : -1);
      add_line(sr.p1, sr.c1, &sr.n1, "[Methode 1 : signe constant]", COL_AMBER);
      fmt_a_ekx(nb2, sizeof(nb2), 1, k, 0);
      snprintf(s1, sizeof(s1), "On sait que %s > 0 pour tout reel x.", nb2);
      add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
      fmt_num(nb, sizeof(nb), b);
      snprintf(s1, sizeof(s1), "Donc %s %s 0, d'ou f'(x) %s %s %s 0.",
               d_ea, A > 0 ? ">" : "<", A > 0 ? ">" : "<", nb, A > 0 ? ">" : "<");
      add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
      snprintf(s1, sizeof(s1), "Par consequent f'(x) %s 0 sur \\R.", A > 0 ? ">" : "<");
      add_line(sr.p1, sr.c1, &sr.n1, s1, A > 0 ? COL_GREEN : COL_RED);
    } else {
      /* METHODE 2 : Changement de signe */
      sr.vt.has_root = true;
      double R = -b / A; /* > 0 */
      double x0 = m_ln(R) / k;
      sr.vt.x0 = x0;
      if (is_zero(R - 1.0)) {
        snprintf(sr.vt.x0_str, sizeof(sr.vt.x0_str), "0");
      } else {
        char rbuf[16]; fmt_ratio(rbuf, sizeof(rbuf), -b, A);
        if (is_zero(k - 1.0)) snprintf(sr.vt.x0_str, sizeof(sr.vt.x0_str), "ln(%s)", rbuf);
        else fmt_num(sr.vt.x0_str, sizeof(sr.vt.x0_str), x0);
      }
      fmt_num(sr.vt.y0_str, sizeof(sr.vt.y0_str), eval_fam1(x0, sr.params));
      sr.vt.sign_right = (A * m_exp(k * (x0 + 1.0)) + b > 0) ? 1 : -1;
      sr.vt.sign_left = -sr.vt.sign_right;

      add_line(sr.p1, sr.c1, &sr.n1, "[Methode 2 : resolution f'(x) > 0]", COL_AMBER);
      char rbuf[16]; fmt_ratio(rbuf, sizeof(rbuf), -b, A);
      fmt_a_ekx(nb2, sizeof(nb2), 1, k, 0);
      snprintf(s1, sizeof(s1), "f'(x) > 0 \\o %s %s %s", nb2, A > 0 ? ">" : "<", rbuf);
      add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
      if (is_zero(R - 1.0)) {
        snprintf(s1, sizeof(s1), "\\o %s %s e^{0} \\o x %s 0", nb2, A > 0 ? ">" : "<", sr.vt.sign_right > 0 ? ">" : "<");
        add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
      } else {
        fmt_num(nb, sizeof(nb), x0);
        snprintf(s1, sizeof(s1), "\\o x %s %s (\\p %s)", sr.vt.sign_right > 0 ? ">" : "<", sr.vt.x0_str, nb);
        add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
      }
      if (sr.vt.sign_right > 0)
        snprintf(s1, sizeof(s1), "f'(x)>0 sur ]%s;+\\i[, \\l0 sur ]-\\i;%s]", sr.vt.x0_str, sr.vt.x0_str);
      else
        snprintf(s1, sizeof(s1), "f'(x)>0 sur ]-\\i;%s[, \\l0 sur [%s;+\\i[", sr.vt.x0_str, sr.vt.x0_str);
      add_line(sr.p1, sr.c1, &sr.n1, s1, COL_GREEN);
    }

    /* Page 2 : Etape 3 (Variations) + Limites */
    add_line(sr.p2, sr.c2, &sr.n2, "3eme etape : Sens de variation de f", COL_CYAN);
    if (!sr.vt.has_root) {
      if (sr.vt.sign_left > 0)
        add_line(sr.p2, sr.c2, &sr.n2, "f'(x) > 0 \\a x \\e \\R, f strict. croissante sur \\R.", COL_GREEN);
      else if (sr.vt.sign_left < 0)
        add_line(sr.p2, sr.c2, &sr.n2, "f'(x) < 0 \\a x \\e \\R, f strict. decroissante sur \\R.", COL_RED);
      else
        add_line(sr.p2, sr.c2, &sr.n2, "f'(x) = 0, donc f est constante sur \\R.", COL_MUTED);
    } else {
      snprintf(s1, sizeof(s1), "f %s sur ]-\\i ; %s]",
               sr.vt.sign_left > 0 ? "croissante" : "decroissante", sr.vt.x0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, sr.vt.sign_left > 0 ? COL_GREEN : COL_RED);
      snprintf(s1, sizeof(s1), "f %s sur [%s ; +\\i[",
               sr.vt.sign_right > 0 ? "croissante" : "decroissante", sr.vt.x0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, sr.vt.sign_right > 0 ? COL_GREEN : COL_RED);
      snprintf(s1, sizeof(s1), "Extremum : f(%s) = %s", sr.vt.x0_str, sr.vt.y0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, COL_AMBER);
    }

    /* Limites en -inf et +inf */
    add_line(sr.p2, sr.c2, &sr.n2, "Limites aux bornes :", COL_CYAN);
    for (int side = 0; side < 2; side++) {
      bool pinf = (side == 1);
      bool exp_inf = (!is_zero(a)) && ((pinf && k > 0) || (!pinf && k < 0));
      char *dest = pinf ? sr.vt.lim_plus : sr.vt.lim_minus;
      char reason[48];
      if (exp_inf) {
        snprintf(dest, 16, a > 0 ? "+\\i" : "-\\i");
        if (!is_zero(b) && ((a > 0 && ((pinf && b < 0) || (!pinf && b > 0))) ||
                            (a < 0 && ((pinf && b > 0) || (!pinf && b < 0))))) {
          snprintf(reason, sizeof(reason), "(exp l'emporte sur bx)");
        } else {
          snprintf(reason, sizeof(reason), "(par somme/produit)");
        }
      } else {
        if (!is_zero(b)) {
          bool b_pos = (pinf ? (b > 0) : (b < 0));
          snprintf(dest, 16, b_pos ? "+\\i" : "-\\i");
          snprintf(reason, sizeof(reason), "(e^{kx}\\r0 et bx\\r%s)", b_pos ? "+\\i" : "-\\i");
        } else {
          fmt_num(dest, 16, c);
          snprintf(reason, sizeof(reason), "(e^{kx}\\r0 -> AH y=%s)", dest);
          if (pinf) { sr.vt.has_asym_r = true; sr.vt.asym_r = c; }
          else      { sr.vt.has_asym_l = true; sr.vt.asym_l = c; }
        }
      }
      snprintf(s1, sizeof(s1), "En %s : lim f(x) = %s %s", pinf ? "+\\i" : "-\\i", dest, reason);
      add_line(sr.p2, sr.c2, &sr.n2, s1, COL_TEXT);
    }
    show_study_pages(&sr);
  }
}

/* Famille 2 : f(x) = e^{ax^2 + bx + c} */
static void solve_fam2(void) {
  NumField f[3] = {
    { "a (devant x^{2})", "0", 0 },
    { "b (devant x)", "3", 3 },
    { "c (constante)", "-4", -4 }
  };
  while (!g_quit_app) {
    if (!run_form("FAMILLE 2 : e^{u(x)}", "f(x) = e^{ax2+bx+c}   (e^{u})' = u'e^{u}", f, 3, "ETUDIER f(x)")) return;
    double a = parse_num(f[0].val, 0), b = parse_num(f[1].val, 0), c = parse_num(f[2].val, 0);

    StudyResult sr;
    memset(&sr, 0, sizeof(sr));
    sr.eval = eval_fam2;
    sr.params[0] = a; sr.params[1] = b; sr.params[2] = c;

    char u_sup[32], u_norm[36], up[24], s1[128];
    fmt_quad(u_sup, sizeof(u_sup), a, b, c, true);
    fmt_quad(u_norm, sizeof(u_norm), a, b, c, false);
    fmt_linear(up, sizeof(up), 2.0 * a, b);
    snprintf(sr.title, sizeof(sr.title), "f(x) = e^{%s}", u_sup);

    add_line(sr.p1, sr.c1, &sr.n1, "1ere etape : Derivee (e^{u})' = u'\\xe^{u}", COL_CYAN);
    snprintf(s1, sizeof(s1), "u(x) = %s   \\r   u'(x) = %s", u_norm, up);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
    snprintf(s1, sizeof(s1), "f'(x) = (%s)e^{%s}", up, u_sup);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_AMBER);

    add_line(sr.p1, sr.c1, &sr.n1, "2eme etape : Signe de f'(x)", COL_CYAN);
    snprintf(s1, sizeof(s1), "Comme e^{%s} > 0 (\\a x \\e \\R),", u_sup);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
    snprintf(s1, sizeof(s1), "f'(x) est du meme signe que %s.", up);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);

    if (is_zero(a)) {
      sr.vt.has_root = false;
      sr.vt.sign_left = sr.vt.sign_right = is_zero(b) ? 0 : (b > 0 ? 1 : -1);
      snprintf(s1, sizeof(s1), "Ici %s %s 0 -> signe constant sur \\R.", up, b > 0 ? ">" : (b < 0 ? "<" : "="));
      add_line(sr.p1, sr.c1, &sr.n1, s1, b > 0 ? COL_GREEN : COL_RED);
    } else {
      sr.vt.has_root = true;
      double x0 = -b / (2.0 * a);
      sr.vt.x0 = x0;
      fmt_ratio(sr.vt.x0_str, sizeof(sr.vt.x0_str), -b, 2.0 * a);
      fmt_num(sr.vt.y0_str, sizeof(sr.vt.y0_str), eval_fam2(x0, sr.params));
      sr.vt.sign_right = (a > 0) ? 1 : -1;
      sr.vt.sign_left = -sr.vt.sign_right;
      snprintf(s1, sizeof(s1), "%s = 0 \\o x = %s", up, sr.vt.x0_str);
      add_line(sr.p1, sr.c1, &sr.n1, s1, COL_AMBER);
    }

    add_line(sr.p2, sr.c2, &sr.n2, "3eme etape : Variations de f", COL_CYAN);
    if (!sr.vt.has_root) {
      snprintf(s1, sizeof(s1), "f est %s sur \\R.",
               sr.vt.sign_left > 0 ? "strictement croissante" : (sr.vt.sign_left < 0 ? "strictement decroissante" : "constante"));
      add_line(sr.p2, sr.c2, &sr.n2, s1, sr.vt.sign_left > 0 ? COL_GREEN : COL_RED);
    } else {
      snprintf(s1, sizeof(s1), "f %s sur ]-\\i ; %s]", sr.vt.sign_left > 0 ? "croissante" : "decroissante", sr.vt.x0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, sr.vt.sign_left > 0 ? COL_GREEN : COL_RED);
      snprintf(s1, sizeof(s1), "f %s sur [%s ; +\\i[", sr.vt.sign_right > 0 ? "croissante" : "decroissante", sr.vt.x0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, sr.vt.sign_right > 0 ? COL_GREEN : COL_RED);
      snprintf(s1, sizeof(s1), "Extremum : f(%s) \\p %s", sr.vt.x0_str, sr.vt.y0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, COL_AMBER);
    }

    add_line(sr.p2, sr.c2, &sr.n2, "Limites aux bornes :", COL_CYAN);
    if (!is_zero(a)) {
      if (a > 0) {
        snprintf(sr.vt.lim_minus, 16, "+\\i"); snprintf(sr.vt.lim_plus, 16, "+\\i");
        add_line(sr.p2, sr.c2, &sr.n2, "u(x)\\r+\\i en \\pm\\i donc lim f = +\\i", COL_TEXT);
      } else {
        snprintf(sr.vt.lim_minus, 16, "0"); snprintf(sr.vt.lim_plus, 16, "0");
        sr.vt.has_asym_l = sr.vt.has_asym_r = true; sr.vt.asym_l = sr.vt.asym_r = 0;
        add_line(sr.p2, sr.c2, &sr.n2, "u(x)\\r-\\i en -\\i et +\\i donc lim f = 0", COL_TEXT);
        add_line(sr.p2, sr.c2, &sr.n2, "Asymptote horizontale y = 0.", COL_AMBER);
      }
    } else if (!is_zero(b)) {
      if (b > 0) {
        snprintf(sr.vt.lim_minus, 16, "0"); snprintf(sr.vt.lim_plus, 16, "+\\i");
        sr.vt.has_asym_l = true; sr.vt.asym_l = 0;
        add_line(sr.p2, sr.c2, &sr.n2, "En -\\i : lim = 0 (AH y=0) | En +\\i : +\\i", COL_TEXT);
      } else {
        snprintf(sr.vt.lim_minus, 16, "+\\i"); snprintf(sr.vt.lim_plus, 16, "0");
        sr.vt.has_asym_r = true; sr.vt.asym_r = 0;
        add_line(sr.p2, sr.c2, &sr.n2, "En -\\i : lim = +\\i | En +\\i : 0 (AH y=0)", COL_TEXT);
      }
    } else {
      fmt_num(sr.vt.lim_minus, 16, m_exp(c));
      fmt_num(sr.vt.lim_plus, 16, m_exp(c));
    }
    show_study_pages(&sr);
  }
}

/* Famille 3 : Produit f(x) = (ax + b)*e^{kx + d} + c (Ex 62, 63, 102) */
static void solve_fam3(void) {
  NumField f[5] = {
    { "a (dans ax+b)", "1", 1 },
    { "b (dans ax+b)", "0", 0 },
    { "k (dans e^{kx+d})", "3", 3 },
    { "d (dans e^{kx+d})", "1", 1 },
    { "c (+ constante)", "0", 0 }
  };
  while (!g_quit_app) {
    if (!run_form("FAMILLE 3 : (ax+b)e^{kx+d}+c", "f(x) = (ax+b)e^{kx+d} + c   (u\\xv)'", f, 5, "ETUDIER f(x)")) return;
    double a = parse_num(f[0].val, 1), b = parse_num(f[1].val, 0);
    double k = parse_num(f[2].val, 1), d = parse_num(f[3].val, 0), c = parse_num(f[4].val, 0);

    StudyResult sr;
    memset(&sr, 0, sizeof(sr));
    sr.eval = eval_fam3;
    sr.params[0] = a; sr.params[1] = b; sr.params[2] = k; sr.params[3] = d; sr.params[4] = c;

    char u_s[24], exp_s[24], fac_s[28], s1[128], nb[20];
    fmt_linear(u_s, sizeof(u_s), a, b);
    fmt_linear(exp_s, sizeof(exp_s), k, d);
    if (is_zero(c)) snprintf(sr.title, sizeof(sr.title), "f(x) = (%s)e^{%s}", u_s, exp_s);
    else {
      fmt_num(nb, sizeof(nb), m_fabs(c));
      snprintf(sr.title, sizeof(sr.title), "f(x) = (%s)e^{%s} %s %s", u_s, exp_s, c < 0 ? "-" : "+", nb);
    }

    double P = a * k;
    double Q = a + b * k;
    fmt_linear(fac_s, sizeof(fac_s), P, Q);

    add_line(sr.p1, sr.c1, &sr.n1, "1ere etape : Produit (u\\xv)' = u'v + uv'", COL_CYAN);
    fmt_num(nb, sizeof(nb), a);
    snprintf(s1, sizeof(s1), "u(x) = %s  \\r  u'(x) = %s", u_s, nb);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
    fmt_a_ekx(nb, sizeof(nb), k, k, d);
    snprintf(s1, sizeof(s1), "v(x) = e^{%s}  \\r  v'(x) = %s", exp_s, nb);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
    snprintf(s1, sizeof(s1), "f'(x) = (%s)e^{%s}", fac_s, exp_s);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_AMBER);

    add_line(sr.p1, sr.c1, &sr.n1, "2eme etape : Signe de f'(x)", COL_CYAN);
    snprintf(s1, sizeof(s1), "e^{%s} > 0 \\a x \\e \\R \\r signe de (%s)", exp_s, fac_s);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);

    if (is_zero(P)) {
      sr.vt.has_root = false;
      sr.vt.sign_left = sr.vt.sign_right = is_zero(Q) ? 0 : (Q > 0 ? 1 : -1);
    } else {
      sr.vt.has_root = true;
      double x0 = -Q / P;
      sr.vt.x0 = x0;
      fmt_ratio(sr.vt.x0_str, sizeof(sr.vt.x0_str), -Q, P);
      fmt_num(sr.vt.y0_str, sizeof(sr.vt.y0_str), eval_fam3(x0, sr.params));
      sr.vt.sign_right = (P > 0) ? 1 : -1;
      sr.vt.sign_left = -sr.vt.sign_right;
      snprintf(s1, sizeof(s1), "%s = 0 \\o x = %s", fac_s, sr.vt.x0_str);
      add_line(sr.p1, sr.c1, &sr.n1, s1, COL_GREEN);
    }

    add_line(sr.p2, sr.c2, &sr.n2, "3eme etape : Variations de f", COL_CYAN);
    if (!sr.vt.has_root) {
      snprintf(s1, sizeof(s1), "f %s sur \\R.", sr.vt.sign_left > 0 ? "croissante" : "decroissante");
      add_line(sr.p2, sr.c2, &sr.n2, s1, sr.vt.sign_left > 0 ? COL_GREEN : COL_RED);
    } else {
      snprintf(s1, sizeof(s1), "f %s sur ]-\\i ; %s]", sr.vt.sign_left > 0 ? "croissante" : "decroissante", sr.vt.x0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, sr.vt.sign_left > 0 ? COL_GREEN : COL_RED);
      snprintf(s1, sizeof(s1), "f %s sur [%s ; +\\i[", sr.vt.sign_right > 0 ? "croissante" : "decroissante", sr.vt.x0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, sr.vt.sign_right > 0 ? COL_GREEN : COL_RED);
      snprintf(s1, sizeof(s1), "Extremum : f(%s) \\p %s", sr.vt.x0_str, sr.vt.y0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, COL_AMBER);
    }

    add_line(sr.p2, sr.c2, &sr.n2, "Limites (avec croissance comparee) :", COL_CYAN);
    for (int side = 0; side < 2; side++) {
      bool pinf = (side == 1);
      char *dest = pinf ? sr.vt.lim_plus : sr.vt.lim_minus;
      bool exp_to_0 = (pinf && k < 0) || (!pinf && k > 0);
      if (is_zero(k)) {
        bool p_pos = (pinf ? (a > 0) : (a < 0));
        snprintf(dest, 16, p_pos ? "+\\i" : "-\\i");
      } else if (exp_to_0) {
        fmt_num(dest, 16, c);
        if (pinf) { sr.vt.has_asym_r = true; sr.vt.asym_r = c; }
        else      { sr.vt.has_asym_l = true; sr.vt.asym_l = c; }
        snprintf(s1, sizeof(s1), "En %s : lim = %s (croiss. comp., AH y=%s)", pinf ? "+\\i" : "-\\i", dest, dest);
        add_line(sr.p2, sr.c2, &sr.n2, s1, COL_TEXT);
      } else {
        double sgn_u = is_zero(a) ? b : (pinf ? a : -a);
        snprintf(dest, 16, sgn_u >= 0 ? "+\\i" : "-\\i");
        snprintf(s1, sizeof(s1), "En %s : lim = %s (produit direct)", pinf ? "+\\i" : "-\\i", dest);
        add_line(sr.p2, sr.c2, &sr.n2, s1, COL_TEXT);
      }
    }
    show_study_pages(&sr);
  }
}

/* Famille 4 : Quadratique en exp : f(x) = a*e^{2x} + b*e^x + c (Ex 122) */
static void solve_fam4(void) {
  NumField f[3] = {
    { "a (devant e^{2x})", "1", 1 },
    { "b (devant e^{x})", "-2", -2 },
    { "c (constante)", "1", 1 }
  };
  while (!g_quit_app) {
    if (!run_form("FAMILLE 4 : ae^{2x}+be^{x}+c", "f(x) = ae^{2x} + be^{x} + c  (Type Ex 122)", f, 3, "ETUDIER f(x)")) return;
    double a = parse_num(f[0].val, 1), b = parse_num(f[1].val, -2), c = parse_num(f[2].val, 1);

    StudyResult sr;
    memset(&sr, 0, sizeof(sr));
    sr.eval = eval_fam4;
    sr.params[0] = a; sr.params[1] = b; sr.params[2] = c;

    char na[16], nb[16], nc[16], s1[128];
    fmt_num(na, sizeof(na), a); fmt_num(nb, sizeof(nb), m_fabs(b)); fmt_num(nc, sizeof(nc), m_fabs(c));
    snprintf(sr.title, sizeof(sr.title), "f(x) = %se^{2x} %s %se^{x} %s %s",
             is_zero(a - 1) ? "" : na, b < 0 ? "-" : "+", is_zero(m_fabs(b) - 1) ? "" : nb, c < 0 ? "-" : "+", nc);

    double A = 2.0 * a;
    add_line(sr.p1, sr.c1, &sr.n1, "1ere etape : Derivee (e^{2x})' = 2e^{2x}", COL_CYAN);
    fmt_num(na, sizeof(na), A);
    snprintf(s1, sizeof(s1), "f'(x) = %se^{2x} %s %se^{x}", na, b < 0 ? "-" : "+", nb);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
    snprintf(s1, sizeof(s1), "f'(x) = e^{x}(%se^{x} %s %s)", na, b < 0 ? "-" : "+", nb);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_AMBER);

    add_line(sr.p1, sr.c1, &sr.n1, "2eme etape : Signe de f'(x)", COL_CYAN);
    add_line(sr.p1, sr.c1, &sr.n1, "Comme e^{x} > 0, signe de (2ae^{x} + b) :", COL_TEXT);

    if (A * b < 0) {
      sr.vt.has_root = true;
      double R = -b / A;
      double x0 = m_ln(R);
      sr.vt.x0 = x0;
      if (is_zero(R - 1.0)) snprintf(sr.vt.x0_str, sizeof(sr.vt.x0_str), "0");
      else {
        char rbuf[16]; fmt_ratio(rbuf, sizeof(rbuf), -b, A);
        snprintf(sr.vt.x0_str, sizeof(sr.vt.x0_str), "ln(%s)", rbuf);
      }
      fmt_num(sr.vt.y0_str, sizeof(sr.vt.y0_str), eval_fam4(x0, sr.params));
      sr.vt.sign_right = (A > 0) ? 1 : -1;
      sr.vt.sign_left = -sr.vt.sign_right;
      snprintf(s1, sizeof(s1), "2ae^{x}+b = 0 \\o e^{x} = %s \\o x = %s",
               is_zero(R - 1.0) ? "1=e^{0}" : "R", sr.vt.x0_str);
      add_line(sr.p1, sr.c1, &sr.n1, s1, COL_GREEN);
    } else {
      sr.vt.has_root = false;
      sr.vt.sign_left = sr.vt.sign_right = (A > 0 || (is_zero(A) && b > 0)) ? 1 : -1;
      add_line(sr.p1, sr.c1, &sr.n1, "Signe constant sur \\R (Methode 1).", COL_GREEN);
    }

    add_line(sr.p2, sr.c2, &sr.n2, "3eme etape : Variations & Factorisation", COL_CYAN);
    if (sr.vt.has_root) {
      snprintf(s1, sizeof(s1), "f %s sur ]-\\i ; %s], %s sur [%s ; +\\i[",
               sr.vt.sign_left > 0 ? "crois." : "decrois.", sr.vt.x0_str,
               sr.vt.sign_right > 0 ? "crois." : "decrois.", sr.vt.x0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, COL_TEXT);
      snprintf(s1, sizeof(s1), "Extremum : f(%s) = %s", sr.vt.x0_str, sr.vt.y0_str);
      add_line(sr.p2, sr.c2, &sr.n2, s1, COL_AMBER);
    } else {
      snprintf(s1, sizeof(s1), "f strict. %s sur \\R.", sr.vt.sign_left > 0 ? "croissante" : "decroissante");
      add_line(sr.p2, sr.c2, &sr.n2, s1, COL_GREEN);
    }

    /* Limites */
    fmt_num(sr.vt.lim_minus, 16, c);
    sr.vt.has_asym_l = true; sr.vt.asym_l = c;
    snprintf(sr.vt.lim_plus, 16, (a > 0 || (is_zero(a) && b > 0)) ? "+\\i" : "-\\i");

    add_line(sr.p2, sr.c2, &sr.n2, "Limites (factoriser e^{x} en +\\i) :", COL_CYAN);
    snprintf(s1, sizeof(s1), "En -\\i : e^{2x}\\r0 et e^{x}\\r0 \\r lim = %s (AH)", sr.vt.lim_minus);
    add_line(sr.p2, sr.c2, &sr.n2, s1, COL_TEXT);
    fmt_num(na, sizeof(na), a);
    snprintf(s1, sizeof(s1), "f(x) = e^{x}(%se^{x} %s %s) %s %s", na, b < 0 ? "-" : "+", nb, c < 0 ? "-" : "+", nc);
    add_line(sr.p2, sr.c2, &sr.n2, s1, COL_MUTED);
    snprintf(s1, sizeof(s1), "En +\\i : lim f(x) = %s (produit)", sr.vt.lim_plus);
    add_line(sr.p2, sr.c2, &sr.n2, s1, COL_TEXT);
    show_study_pages(&sr);
  }
}

/* Famille 5 : Quotient (a*e^{kx}+b)/(c*e^{kx}+d) (Ex 123) */
static void solve_fam5(void) {
  NumField f[5] = {
    { "a (num e^{kx})", "1", 1 },
    { "b (num const)", "1", 1 },
    { "c (den e^{kx})", "1", 1 },
    { "d (den const)", "4", 4 },
    { "k (exposant)", "1", 1 }
  };
  while (!g_quit_app) {
    if (!run_form("FAMILLE 5 : QUOTIENT EXP", "f(x) = (ae^{kx}+b) / (ce^{kx}+d)", f, 5, "ETUDIER f(x)")) return;
    double a = parse_num(f[0].val, 1), b = parse_num(f[1].val, 1);
    double c = parse_num(f[2].val, 1), d = parse_num(f[3].val, 4), k = parse_num(f[4].val, 1);

    StudyResult sr;
    memset(&sr, 0, sizeof(sr));
    sr.eval = eval_fam5;
    sr.params[0] = a; sr.params[1] = b; sr.params[2] = c; sr.params[3] = d; sr.params[4] = k;

    char ek[20], s1[128], nb[20], num_s[48], den_s[48];
    char fa[20], fb[20], fc[20], fd[20];
    fmt_a_ekx(ek, sizeof(ek), 1, k, 0);
    fmt_a_ekx(fa, sizeof(fa), a, k, 0); fmt_num(fb, sizeof(fb), m_fabs(b));
    fmt_a_ekx(fc, sizeof(fc), c, k, 0); fmt_num(fd, sizeof(fd), m_fabs(d));
    snprintf(num_s, sizeof(num_s), "%s%s%s", fa, b < 0 ? "-" : "+", fb);
    snprintf(den_s, sizeof(den_s), "%s%s%s", fc, d < 0 ? "-" : "+", fd);
    snprintf(sr.title, sizeof(sr.title), "f(x) = (%s)/(%s)", num_s, den_s);

    double det = k * (a * d - b * c);
    add_line(sr.p1, sr.c1, &sr.n1, "1ere etape : Quotient (u/v)' = (u'v-uv')/v^{2}", COL_CYAN);
    fmt_num(nb, sizeof(nb), det);
    snprintf(s1, sizeof(s1), "Numerateur : k(ad-bc)%s = %s%s", ek, nb, ek);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_TEXT);
    snprintf(s1, sizeof(s1), "f'(x) = (%s%s) / (%s)^{2}", nb, ek, den_s);
    add_line(sr.p1, sr.c1, &sr.n1, s1, COL_AMBER);

    add_line(sr.p1, sr.c1, &sr.n1, "2eme etape : Signe de f'(x)", COL_CYAN);
    add_line(sr.p1, sr.c1, &sr.n1, "Denominateur (v)^{2} > 0 et e^{kx} > 0.", COL_TEXT);
    sr.vt.has_root = false;
    sr.vt.sign_left = sr.vt.sign_right = is_zero(det) ? 0 : (det > 0 ? 1 : -1);
    snprintf(s1, sizeof(s1), "Donc f'(x) est du signe de %s (%s 0).", nb, det > 0 ? ">" : (det < 0 ? "<" : "="));
    add_line(sr.p1, sr.c1, &sr.n1, s1, det > 0 ? COL_GREEN : COL_RED);

    add_line(sr.p2, sr.c2, &sr.n2, "3eme etape : Variations & Asymptotes", COL_CYAN);
    snprintf(s1, sizeof(s1), "f est strict. %s.", det > 0 ? "croissante" : (det < 0 ? "decroissante" : "constante"));
    add_line(sr.p2, sr.c2, &sr.n2, s1, det > 0 ? COL_GREEN : COL_RED);

    /* Limites : quand e^{kx}->0 => b/d ; quand e^{kx}->+inf => a/c */
    char r_zero[16], r_inf[16];
    if (!is_zero(d)) fmt_ratio(r_zero, sizeof(r_zero), b, d); else snprintf(r_zero, 16, "\\i");
    if (!is_zero(c)) fmt_ratio(r_inf,  sizeof(r_inf),  a, c); else snprintf(r_inf,  16, "\\i");

    if (k > 0) {
      snprintf(sr.vt.lim_minus, 16, "%s", r_zero);
      snprintf(sr.vt.lim_plus,  16, "%s", r_inf);
      if (!is_zero(d)) { sr.vt.has_asym_l = true; sr.vt.asym_l = b / d; }
      if (!is_zero(c)) { sr.vt.has_asym_r = true; sr.vt.asym_r = a / c; }
    } else {
      snprintf(sr.vt.lim_minus, 16, "%s", r_inf);
      snprintf(sr.vt.lim_plus,  16, "%s", r_zero);
      if (!is_zero(c)) { sr.vt.has_asym_l = true; sr.vt.asym_l = a / c; }
      if (!is_zero(d)) { sr.vt.has_asym_r = true; sr.vt.asym_r = b / d; }
    }
    snprintf(s1, sizeof(s1), "En -\\i : lim = %s   |   En +\\i : lim = %s", sr.vt.lim_minus, sr.vt.lim_plus);
    add_line(sr.p2, sr.c2, &sr.n2, s1, COL_AMBER);
    add_line(sr.p2, sr.c2, &sr.n2, "Astuce : diviser num et den par e^{kx}", COL_MUTED);
    add_line(sr.p2, sr.c2, &sr.n2, "pour lever la FI \\i/\\i !", COL_MUTED);
    show_study_pages(&sr);
  }
}

static void run_module_study(void) {
  static const char *items[5] = {
    "1. a\\xe^{kx} + bx + c  (Ex 27, 61, 101)",
    "2. e^{ax2+bx+c}        (Ex 59 : e^{u})",
    "3. (ax+b)e^{kx+d} + c  (Ex 62, 63, 102)",
    "4. ae^{2x} + be^{x} + c  (Ex 122 complet)",
    "5. (ae^{kx}+b)/(ce^{kx}+d) (Ex 123)"
  };
  int sel = 0;
  bool redraw = true;
  while (!g_quit_app) {
    if (redraw) {
      draw_header("ETUDE COMPLETE (3 ETAPES)", "5 FAMILLES");
      clear_body();
      draw_math(10, 30, "Choisis la forme de ta fonction f(x) :", COL_MUTED, COL_BG);
      for (int i = 0; i < 5; i++) {
        int y = 48 + i * 32;
        bool act = (sel == i);
        draw_box(8, y, SCR_W - 16, 27, act ? COL_CARD_HI : COL_CARD, act ? COL_CYAN : COL_BORDER);
        if (act) draw_rect(8, y, 4, 27, COL_CYAN);
        draw_math(18, y + 6, items[i], act ? COL_TEXT : COL_MUTED, act ? COL_CARD_HI : COL_CARD);
      }
      draw_footer("[Haut/Bas] Choisir   [OK] Ouvrir   [BACK] Menu");
      redraw = false;
    }
    eadk_keyboard_state_t p = poll_keys();
    if (key_p(p, eadk_key_back)) return;
    if (key_p(p, eadk_key_up))   { sel = (sel + 4) % 5; redraw = true; }
    if (key_p(p, eadk_key_down)) { sel = (sel + 1) % 5; redraw = true; }
    if (key_p(p, eadk_key_ok) || key_p(p, eadk_key_exe)) {
      if (sel == 0) solve_fam1();
      else if (sel == 1) solve_fam2();
      else if (sel == 2) solve_fam3();
      else if (sel == 3) solve_fam4();
      else solve_fam5();
      redraw = true;
    }
  }
}

/* ============================================================================
 * 8. MODULE 2 : SOLVEUR LIMITES & CROISSANCES COMPAREES (6 MODELES)
 * ============================================================================ */

typedef struct {
  char expr[128];
  char res_m[20];
  char res_p[20];
  char tag_m[28];
  char tag_p[28];
  char redac[9][128];
  eadk_color_t rcol[9];
  int nredac;
} LimResult;

static void show_lim_result(const LimResult *lr) {
  int page = 0;
  bool redraw = true;
  while (!g_quit_app) {
    if (redraw) {
      draw_header("RESULTAT LIMITES", page == 0 ? "Page 1/2" : "Page 2/2");
      clear_body();
      if (page == 0) {
        draw_box(8, 30, SCR_W - 16, 22, COL_CARD, COL_VIOLET);
        draw_math(14, 34, lr->expr, COL_AMBER, COL_CARD);

        /* Carte -inf */
        draw_box(8, 58, SCR_W - 16, 62, COL_CARD, COL_BORDER);
        draw_badge(14, 63, "Limite en -\\i", COL_CYAN, COL_CYAN_BG);
        draw_badge(140, 63, lr->tag_m, COL_AMBER, COL_AMBER_BG);
        draw_lim_line(16, 86, false, "f(x)", lr->res_m, COL_TEXT, COL_GREEN, COL_CARD);

        /* Carte +inf */
        draw_box(8, 128, SCR_W - 16, 62, COL_CARD, COL_BORDER);
        draw_badge(14, 133, "Limite en +\\i", COL_CYAN, COL_CYAN_BG);
        draw_badge(140, 133, lr->tag_p, COL_AMBER, COL_AMBER_BG);
        draw_lim_line(16, 156, true, "f(x)", lr->res_p, COL_TEXT, COL_GREEN, COL_CARD);

        draw_footer("[</>] Page 2 : Redaction Copie   [BACK] Modifier");
      } else {
        draw_box(8, 29, SCR_W - 16, 20, COL_CARD, COL_GREEN);
        draw_math(14, 32, "REDACTION COPIE (PHRASES DU PROF)", COL_GREEN, COL_CARD);
        int y = 54;
        for (int i = 0; i < lr->nredac; i++) {
          draw_math(10, y, lr->redac[i], lr->rcol[i], COL_BG);
          y += 17;
        }
        draw_footer("[</>] Page 1 : Resultats   [BACK] Modifier");
      }
      redraw = false;
    }
    eadk_keyboard_state_t p = poll_keys();
    if (key_p(p, eadk_key_back)) return;
    if (key_p(p, eadk_key_left) || key_p(p, eadk_key_right)) { page = 1 - page; redraw = true; }
  }
}

static void add_r(LimResult *lr, const char *txt, eadk_color_t col) {
  if (lr->nredac >= 9) return;
  snprintf(lr->redac[lr->nredac], 128, "%s", txt);
  lr->rcol[lr->nredac] = col;
  lr->nredac++;
}

static void run_module_limits(void) {
  static const char *modes[6] = {
    "1. a\\xe^{kx} + b         (Ex 50, 107, 120a)",
    "2. a\\x(e^{x}/x^{n}) + bx+c (Ex 55, 56, 118a)",
    "3. a\\xx^{n}\\xe^{kx} + b   (Ex 51, 55, 119a)",
    "4. a\\xe^{kx} + b\\xx^{n}+c (Ex 51, 101, 108b)",
    "5. (ax + b)\\xe^{kx}      (Ex 107c, 108a)",
    "6. a / (e^{kx} + b)     (Ex 54)"
  };
  int sel = 0;
  bool redraw = true;
  while (!g_quit_app) {
    if (redraw) {
      draw_header("LIMITES & CROISS. COMP.", "6 MODELES");
      clear_body();
      for (int i = 0; i < 6; i++) {
        int y = 30 + i * 31;
        bool act = (sel == i);
        draw_box(8, y, SCR_W - 16, 27, act ? COL_CARD_HI : COL_CARD, act ? COL_CYAN : COL_BORDER);
        if (act) draw_rect(8, y, 4, 27, COL_CYAN);
        draw_math(16, y + 6, modes[i], act ? COL_TEXT : COL_MUTED, act ? COL_CARD_HI : COL_CARD);
      }
      draw_footer("[Haut/Bas] Choisir modele   [OK] Ouvrir   [BACK]");
      redraw = false;
    }
    eadk_keyboard_state_t p = poll_keys();
    if (key_p(p, eadk_key_back)) return;
    if (key_p(p, eadk_key_up))   { sel = (sel + 5) % 6; redraw = true; }
    if (key_p(p, eadk_key_down)) { sel = (sel + 1) % 6; redraw = true; }
    if (key_p(p, eadk_key_ok) || key_p(p, eadk_key_exe)) {
      LimResult lr;
      memset(&lr, 0, sizeof(lr));
      char s[128], na[16], nb[16], nk[16];

      if (sel == 0) {
        NumField f[3] = { {"a (coeff devant exp)", "-10", -10}, {"k (dans e^{kx})", "-2", -2}, {"b (+ constante)", "0", 0} };
        if (run_form("LIM : a e^{kx} + b", "f(x) = a\\xe^{kx} + b", f, 3, "CALCULER LIMITES")) {
          double a = parse_num(f[0].val, 1), k = parse_num(f[1].val, 1), b = parse_num(f[2].val, 0);
          fmt_num(na, sizeof(na), a); fmt_num(nb, sizeof(nb), b); fmt_num(nk, sizeof(nk), k);
          char ea[28]; fmt_a_ekx(ea, sizeof(ea), a, k, 0);
          snprintf(lr.expr, sizeof(lr.expr), "f(x) = %s%s%s", ea, is_zero(b) ? "" : (b > 0 ? " + " : " "), is_zero(b) ? "" : nb);
          if (k > 0) {
            snprintf(lr.res_m, 20, "%s", nb); snprintf(lr.tag_m, 28, "AH y = %s", nb);
            snprintf(lr.res_p, 20, a >= 0 ? "+\\i" : "-\\i"); snprintf(lr.tag_p, 28, "Produit + Somme");
            add_r(&lr, "Comme k > 0 :", COL_CYAN);
            snprintf(s, sizeof(s), "En -\\i : lim e^{%sx} = 0, donc lim f = %s", nk, nb); add_r(&lr, s, COL_TEXT);
            snprintf(s, sizeof(s), "-> Asymptote horizontale y = %s en -\\i.", nb); add_r(&lr, s, COL_AMBER);
            snprintf(s, sizeof(s), "En +\\i : lim e^{%sx} = +\\i et %s %s 0,", nk, na, a > 0 ? ">" : "<"); add_r(&lr, s, COL_TEXT);
            snprintf(s, sizeof(s), "donc lim f(x) = %s (par produit/somme).", lr.res_p); add_r(&lr, s, COL_GREEN);
          } else {
            snprintf(lr.res_m, 20, a >= 0 ? "+\\i" : "-\\i"); snprintf(lr.tag_m, 28, "k < 0 : PIEGE !");
            snprintf(lr.res_p, 20, "%s", nb); snprintf(lr.tag_p, 28, "AH y = %s", nb);
            add_r(&lr, "Attention k < 0 (sens inverse !):", COL_RED);
            snprintf(s, sizeof(s), "En -\\i : lim e^{%sx} = +\\i et %s %s 0,", nk, na, a > 0 ? ">" : "<"); add_r(&lr, s, COL_TEXT);
            snprintf(s, sizeof(s), "donc lim f(x) = %s.", lr.res_m); add_r(&lr, s, COL_GREEN);
            snprintf(s, sizeof(s), "En +\\i : lim e^{%sx} = 0, donc lim f = %s", nk, nb); add_r(&lr, s, COL_TEXT);
            snprintf(s, sizeof(s), "-> Asymptote horizontale y = %s en +\\i.", nb); add_r(&lr, s, COL_AMBER);
          }
          show_lim_result(&lr);
        }
      } else if (sel == 1) {
        NumField f[4] = { {"a (devant e^{x}/x^{n})", "-3", -3}, {"n (puissance x^{n})", "3", 3}, {"b (devant x)", "0", 0}, {"c (+ constante)", "0", 0} };
        if (run_form("LIM : a(e^{x}/x^{n})+bx+c", "f(x) = a\\x(e^{x}/x^{n}) + bx + c", f, 4, "CALCULER LIMITES")) {
          double a = parse_num(f[0].val, 1), b = parse_num(f[2].val, 0), c = parse_num(f[3].val, 0);
          int n = (int)parse_num(f[1].val, 1); if (n < 1) n = 1;
          fmt_num(na, sizeof(na), a);
          snprintf(lr.expr, sizeof(lr.expr), "f(x) = %s\\x(e^{x}/x^{%d}) + ...", na, n);
          /* En +inf : e^x / x^n -> +inf */
          snprintf(lr.res_p, 20, a > 0 ? "+\\i" : "-\\i");
          snprintf(lr.tag_p, 28, "Croiss. comparee");
          /* En -inf : e^x -> 0, x^n -> +/-inf => e^x/x^n -> 0 */
          if (is_zero(b)) { fmt_num(lr.res_m, 20, c); snprintf(lr.tag_m, 28, "AH y = %s", lr.res_m); }
          else { snprintf(lr.res_m, 20, b > 0 ? "-\\i" : "+\\i"); snprintf(lr.tag_m, 28, "Somme directe"); }
          add_r(&lr, "En +\\i (Croissance comparee) :", COL_CYAN);
          snprintf(s, sizeof(s), "Par croiss. comparee, lim (e^{x}/x^{%d}) = +\\i", n); add_r(&lr, s, COL_TEXT);
          snprintf(s, sizeof(s), "Or %s %s 0, donc lim a(e^{x}/x^{%d}) = %s.", na, a > 0 ? ">" : "<", n, lr.res_p); add_r(&lr, s, COL_GREEN);
          if (!is_zero(b)) {
            add_r(&lr, "L'exponentielle l'emporte sur bx+c !", COL_AMBER);
          }
          add_r(&lr, "En -\\i :", COL_CYAN);
          snprintf(s, sizeof(s), "e^{x}\\r0 et x^{%d}\\r%s donc e^{x}/x^{%d}\\r0.", n, (n % 2 == 0) ? "+\\i" : "-\\i", n); add_r(&lr, s, COL_TEXT);
          snprintf(s, sizeof(s), "Donc en -\\i : lim f(x) = %s.", lr.res_m); add_r(&lr, s, COL_GREEN);
          show_lim_result(&lr);
        }
      } else if (sel == 2) {
        NumField f[4] = { {"a (coeff)", "-1", -1}, {"n (puiss x^{n})", "6", 6}, {"k (dans e^{kx})", "-1", -1}, {"b (+ constante)", "0", 0} };
        if (run_form("LIM : a x^{n} e^{kx} + b", "f(x) = a\\xx^{n}\\xe^{kx} + b", f, 4, "CALCULER LIMITES")) {
          double a = parse_num(f[0].val, 1), k = parse_num(f[2].val, -1), b = parse_num(f[3].val, 0);
          int n = (int)parse_num(f[1].val, 1); if (n < 1) n = 1;
          fmt_num(na, sizeof(na), a); fmt_num(nb, sizeof(nb), b); fmt_num(nk, sizeof(nk), k);
          snprintf(lr.expr, sizeof(lr.expr), "f(x) = %s\\xx^{%d}\\xe^{%sx} + %s", na, n, nk, nb);
          if (k < 0) {
            /* En +inf : FI inf*0 -> reecrire x^n / e^{|k|x} -> 0 */
            snprintf(lr.res_p, 20, "%s", nb); snprintf(lr.tag_p, 28, "Croiss. comp. (AH)");
            /* En -inf : x^n -> +/-inf, e^{kx} -> +inf */
            bool pos_m = (n % 2 == 0) ? (a > 0) : (a < 0);
            snprintf(lr.res_m, 20, pos_m ? "+\\i" : "-\\i"); snprintf(lr.tag_m, 28, "Produit direct");
            add_r(&lr, "En +\\i (Type Ex 55 / 119a) :", COL_CYAN);
            char nmk[16]; fmt_num(nmk, sizeof(nmk), -k);
            snprintf(s, sizeof(s), "On reecrit : x^{%d}e^{%sx} = x^{%d}/e^{%sx}", n, nk, n, is_zero(k + 1) ? "" : nmk);
            add_r(&lr, s, COL_AMBER);
            snprintf(s, sizeof(s), "Par croiss. comparee, lim(x^{%d}/e^{x}) = 0.", n); add_r(&lr, s, COL_TEXT);
            snprintf(s, sizeof(s), "Donc lim f(x) = %s\\x0 + %s = %s.", na, nb, nb); add_r(&lr, s, COL_GREEN);
            add_r(&lr, "En -\\i (pas de FI !) :", COL_CYAN);
            snprintf(s, sizeof(s), "x^{%d}\\r%s et e^{%sx}\\r+\\i \\r lim = %s", n, (n % 2 == 0) ? "+\\i" : "-\\i", nk, lr.res_m);
            add_r(&lr, s, COL_TEXT);
          } else {
            /* k > 0 : En +inf produit direct, en -inf croiss comparee -> 0 */
            snprintf(lr.res_p, 20, a > 0 ? "+\\i" : "-\\i"); snprintf(lr.tag_p, 28, "Produit direct");
            snprintf(lr.res_m, 20, "%s", nb); snprintf(lr.tag_m, 28, "Croiss. comp. (AH)");
            add_r(&lr, "En +\\i (pas de FI !) :", COL_CYAN);
            snprintf(s, sizeof(s), "lim x^{%d} = +\\i et lim e^{%sx} = +\\i", n, nk); add_r(&lr, s, COL_TEXT);
            snprintf(s, sizeof(s), "Avec a = %s, par produit lim = %s.", na, lr.res_p); add_r(&lr, s, COL_GREEN);
            add_r(&lr, "En -\\i (Croissance comparee) :", COL_CYAN);
            snprintf(s, sizeof(s), "lim x^{%d}e^{%sx} = 0 (l'exp l'emporte)", n, nk); add_r(&lr, s, COL_TEXT);
            snprintf(s, sizeof(s), "Donc lim f(x) = %s (AH y = %s).", nb, nb); add_r(&lr, s, COL_AMBER);
          }
          show_lim_result(&lr);
        }
      } else if (sel == 3) {
        NumField f[4] = { {"a (devant e^{kx})", "1", 1}, {"k (dans e^{kx})", "1", 1}, {"b (devant x^{n})", "-1", -1}, {"n (puiss x^{n})", "1", 1} };
        if (run_form("LIM : ae^{kx} + bx^{n}", "f(x) = a\\xe^{kx} + b\\xx^{n}", f, 4, "CALCULER LIMITES")) {
          double a = parse_num(f[0].val, 1), k = parse_num(f[1].val, 1), b = parse_num(f[2].val, -1);
          int n = (int)parse_num(f[3].val, 1); if (n < 1) n = 1;
          snprintf(lr.expr, sizeof(lr.expr), "f(x) = ae^{kx} + bx^{%d}", n);
          for (int side = 0; side < 2; side++) {
            bool pinf = (side == 1);
            char *dest = pinf ? lr.res_p : lr.res_m;
            char *tag  = pinf ? lr.tag_p : lr.tag_m;
            bool exp_inf = (pinf && k > 0) || (!pinf && k < 0);
            bool poly_pos = pinf ? (b > 0) : ((n % 2 == 0) ? (b > 0) : (b < 0));
            if (exp_inf) {
              snprintf(dest, 20, a > 0 ? "+\\i" : "-\\i");
              bool is_fi = (!is_zero(b)) && ((a > 0 && !poly_pos) || (a < 0 && poly_pos));
              snprintf(tag, 28, is_fi ? "FI \\i-\\i -> Croiss." : "Somme directe");
            } else {
              snprintf(dest, 20, poly_pos ? "+\\i" : "-\\i");
              snprintf(tag, 28, "e^{kx}\\r0 + poly");
            }
          }
          add_r(&lr, "Regle d'or (Phrase exacte du prof) :", COL_CYAN);
          add_r(&lr, "\"La fonction exponentielle l'emporte", COL_AMBER);
          snprintf(s, sizeof(s), "sur la fonction puissance x^{%d} en +\\i.\"", n); add_r(&lr, s, COL_AMBER);
          add_r(&lr, "Si FI (\\i - \\i), on peut aussi factoriser :", COL_MUTED);
          snprintf(s, sizeof(s), "f(x) = x^{%d}(a\\x(e^{kx}/x^{%d}) + b)", n, n); add_r(&lr, s, COL_TEXT);
          snprintf(s, sizeof(s), "Resultat : en -\\i -> %s | en +\\i -> %s", lr.res_m, lr.res_p);
          add_r(&lr, s, COL_GREEN);
          show_lim_result(&lr);
        }
      } else if (sel == 4) {
        NumField f[3] = { {"a (dans ax+b)", "-3", -3}, {"b (dans ax+b)", "1", 1}, {"k (dans e^{kx})", "1", 1} };
        if (run_form("LIM : (ax+b)e^{kx}", "f(x) = (ax + b)\\xe^{kx}  (Ex 108a)", f, 3, "CALCULER LIMITES")) {
          double a = parse_num(f[0].val, -3), b = parse_num(f[1].val, 1), k = parse_num(f[2].val, 1);
          char lin[24]; fmt_linear(lin, sizeof(lin), a, b);
          fmt_num(nk, sizeof(nk), k);
          snprintf(lr.expr, sizeof(lr.expr), "f(x) = (%s)\\xe^{%sx}", lin, nk);
          if (k > 0) {
            snprintf(lr.res_m, 20, "0"); snprintf(lr.tag_m, 28, "Croiss. comp. (AH)");
            snprintf(lr.res_p, 20, a >= 0 ? "+\\i" : "-\\i"); snprintf(lr.tag_p, 28, "Produit direct");
            add_r(&lr, "En +\\i (Produit direct) :", COL_CYAN);
            snprintf(s, sizeof(s), "lim (%s) = %s et lim e^{%sx} = +\\i", lin, a > 0 ? "+\\i" : "-\\i", nk); add_r(&lr, s, COL_TEXT);
            snprintf(s, sizeof(s), "Par produit : lim f(x) = %s.", lr.res_p); add_r(&lr, s, COL_GREEN);
            add_r(&lr, "En -\\i (Croissance comparee) :", COL_CYAN);
            add_r(&lr, "lim x\\xe^{kx} = 0 et lim e^{kx} = 0", COL_TEXT);
            add_r(&lr, "Donc lim f(x) = 0 (AH y = 0).", COL_AMBER);
          } else {
            snprintf(lr.res_m, 20, a >= 0 ? "-\\i" : "+\\i"); snprintf(lr.tag_m, 28, "Produit direct");
            snprintf(lr.res_p, 20, "0"); snprintf(lr.tag_p, 28, "Croiss. comp. (AH)");
            add_r(&lr, "En -\\i : produit direct -> ", COL_CYAN);
            snprintf(s, sizeof(s), "lim (%s) = %s, e^{%sx}\\r+\\i \\r %s", lin, a > 0 ? "-\\i" : "+\\i", nk, lr.res_m);
            add_r(&lr, s, COL_GREEN);
            add_r(&lr, "En +\\i : croissance comparee -> 0 (AH y=0)", COL_AMBER);
          }
          show_lim_result(&lr);
        }
      } else {
        NumField f[3] = { {"a (numerateur)", "1", 1}, {"k (dans e^{kx})", "1", 1}, {"b (+ constante den)", "10", 10} };
        if (run_form("LIM : a/(e^{kx}+b)", "h(x) = a / (e^{kx} + b)   (Ex 54)", f, 3, "CALCULER LIMITES")) {
          double a = parse_num(f[0].val, 1), k = parse_num(f[1].val, 1), b = parse_num(f[2].val, 10);
          fmt_num(na, sizeof(na), a); fmt_num(nb, sizeof(nb), b); fmt_num(nk, sizeof(nk), k);
          snprintf(lr.expr, sizeof(lr.expr), "h(x) = %s / (e^{%sx} + %s)", na, nk, nb);
          char q0[16]; fmt_ratio(q0, sizeof(q0), a, b);
          if (k > 0) {
            snprintf(lr.res_m, 20, "%s", q0); snprintf(lr.tag_m, 28, "AH y = %s", q0);
            snprintf(lr.res_p, 20, "0");      snprintf(lr.tag_p, 28, "AH y = 0");
            add_r(&lr, "En -\\i (Ex 54) :", COL_CYAN);
            snprintf(s, sizeof(s), "1) lim e^{%sx} = 0  2) lim (e^{%sx}+%s) = %s", nk, nk, nb, nb); add_r(&lr, s, COL_TEXT);
            snprintf(s, sizeof(s), "3) Par quotient : lim h(x) = %s/%s = %s.", na, nb, q0); add_r(&lr, s, COL_GREEN);
            add_r(&lr, "En +\\i :", COL_CYAN);
            snprintf(s, sizeof(s), "e^{%sx}+%s \\r +\\i donc lim h(x) = 0 (AH y=0).", nk, nb); add_r(&lr, s, COL_AMBER);
          } else {
            snprintf(lr.res_m, 20, "0");      snprintf(lr.tag_m, 28, "AH y = 0");
            snprintf(lr.res_p, 20, "%s", q0); snprintf(lr.tag_p, 28, "AH y = %s", q0);
            snprintf(s, sizeof(s), "k < 0 : en -\\i -> 0 | en +\\i -> %s/%s = %s", na, nb, q0);
            add_r(&lr, s, COL_GREEN);
          }
          show_lim_result(&lr);
        }
      }
      redraw = true;
    }
  }
}

/* ============================================================================
 * 9. MODULE 3 : SIMPLIFICATEUR ALGEBRIQUE (e^A * e^B / e^C)
 * ============================================================================ */

static void run_module_simplify(void) {
  NumField f[7] = {
    { "Num1 : a1 (e^{a1x+b1})", "2", 2 },
    { "Num1 : b1 (constante)",  "0", 0 },
    { "Num1 : puiss p (def 1)", "1", 1 },
    { "Num2 : a2 (e^{a2x+b2})", "3", 3 },
    { "Num2 : b2 (constante)",  "0", 0 },
    { "Den  : a3 (e^{a3x+b3})", "-4", -4 },
    { "Den  : b3 (constante)",  "0", 0 }
  };
  while (!g_quit_app) {
    if (!run_form("SIMPLIFICATEUR EXP", "((e^{a1x+b1})^{p} \\x e^{a2x+b2}) / e^{a3x+b3}", f, 7, "SIMPLIFIER")) return;
    double a1 = parse_num(f[0].val, 0), b1 = parse_num(f[1].val, 0), p1 = parse_num(f[2].val, 1);
    double a2 = parse_num(f[3].val, 0), b2 = parse_num(f[4].val, 0);
    double a3 = parse_num(f[5].val, 0), b3 = parse_num(f[6].val, 0);

    double a1p = a1 * p1, b1p = b1 * p1;
    double an = a1p + a2, bn = b1p + b2;
    double af = an - a3, bf = bn - b3;

    char e1[24], e1p[24], e2[24], e3[24], en[24], ef[24], ps[16];
    fmt_linear(e1, sizeof(e1), a1, b1);
    fmt_linear(e1p, sizeof(e1p), a1p, b1p);
    fmt_linear(e2, sizeof(e2), a2, b2);
    fmt_linear(e3, sizeof(e3), a3, b3);
    fmt_linear(en, sizeof(en), an, bn);
    fmt_linear(ef, sizeof(ef), af, bf);
    fmt_num(ps, sizeof(ps), p1);

    char num_init[96], den_init[48], num_mid[48], res_str[48];
    if (is_zero(p1 - 1.0)) snprintf(num_init, sizeof(num_init), "e^{%s}\\xe^{%s}", e1, e2);
    else snprintf(num_init, sizeof(num_init), "(e^{%s})^{%s}\\xe^{%s}", e1, ps, e2);
    snprintf(den_init, sizeof(den_init), "e^{%s}", e3);
    snprintf(num_mid,  sizeof(num_mid),  "e^{%s}", en);
    if (is_zero(af) && is_zero(bf)) snprintf(res_str, sizeof(res_str), "e^{0} = 1");
    else snprintf(res_str, sizeof(res_str), "e^{%s}", ef);

    bool redraw = true;
    while (!g_quit_app) {
      if (redraw) {
        draw_header("SIMPLIFICATION ETAPES", "PARTIE I");
        clear_body();

        draw_box(8, 30, SCR_W - 16, 58, COL_CARD, COL_BORDER);
        int cx = 14;
        if (is_zero(a3) && is_zero(b3)) {
          cx += draw_math(cx, 52, num_init, COL_TEXT, COL_CARD);
          cx += draw_math(cx, 52, " = ", COL_MUTED, COL_CARD);
          draw_math(cx, 52, res_str, COL_GREEN, COL_CARD);
        } else {
          cx += draw_frac(cx, 59, num_init, den_init, COL_TEXT, COL_CARD);
          cx += draw_math(cx, 52, " = ", COL_MUTED, COL_CARD);
          cx += draw_frac(cx, 59, num_mid, den_init, COL_CYAN, COL_CARD);
          cx += draw_math(cx, 52, " = ", COL_MUTED, COL_CARD);
          draw_math(cx, 52, res_str, COL_GREEN, COL_CARD);
        }

        draw_box(8, 94, SCR_W - 16, 122, COL_CARD, COL_VIOLET);
        int y = 98;
        char s1[128];
        if (!is_zero(p1 - 1.0)) {
          snprintf(s1, sizeof(s1), "Puiss (e^{A})^{n}=e^{nA} : %s\\x(%s) = %s", ps, e1, e1p);
          draw_math(14, y, s1, COL_AMBER, COL_CARD); y += 18;
        }
        draw_math(14, y, "Produit e^{A}\\xe^{B} = e^{A+B} :", COL_CYAN, COL_CARD); y += 16;
        snprintf(s1, sizeof(s1), "   (%s) + (%s) = %s", e1p, e2, en);
        draw_math(14, y, s1, COL_TEXT, COL_CARD); y += 18;
        draw_math(14, y, "Quotient e^{A}/e^{B} = e^{A-B} :", COL_CYAN, COL_CARD); y += 16;
        snprintf(s1, sizeof(s1), "   (%s) - (%s) = %s", en, e3, ef);
        draw_math(14, y, s1, COL_TEXT, COL_CARD); y += 20;
        snprintf(s1, sizeof(s1), "Resultat final : %s", res_str);
        draw_math(14, y, s1, COL_GREEN, COL_CARD);

        draw_footer("[BACK] Nouveau calcul   [HOME] Quitter");
        redraw = false;
      }
      eadk_keyboard_state_t p = poll_keys();
      if (key_p(p, eadk_key_back) || key_p(p, eadk_key_ok)) break;
    }
  }
}

/* ============================================================================
 * 10. MODULE 4 : EQUATIONS & INEQUATIONS (e^{ax+b} [] e^{cx+d})
 * ============================================================================ */

static void run_module_eq(void) {
  static const char *ops[5]     = { "=", "<", ">", "\\l", "\\g" };
  static const char *ops_rev[5] = { "=", ">", "<", "\\g", "\\l" };
  int op = 0;

  NumField f[4] = {
    { "a (gauche e^{ax+b})", "1", 1 },
    { "b (gauche const)",    "0", 0 },
    { "c (droite e^{cx+d})", "0", 0 },
    { "d (droite const)",    "0", 0 }
  };

  while (!g_quit_app) {
    /* Mini selecteur operateur puis formulaire */
    bool chosen = false;
    bool redraw = true;
    while (!g_quit_app && !chosen) {
      if (redraw) {
        draw_header("EQUATIONS & INEQUATIONS", "PARTIE I");
        clear_body();
        draw_math(12, 34, "Choisis le signe de ton equation/inequation :", COL_MUTED, COL_BG);
        draw_box(12, 56, SCR_W - 24, 34, COL_CARD, COL_CYAN);
        char prev[48];
        snprintf(prev, sizeof(prev), "e^{ax+b}  %s  e^{cx+d}", ops[op]);
        int pw = measure_math(prev);
        draw_math((SCR_W - pw) / 2, 66, prev, COL_AMBER, COL_CARD);

        /* 5 boutons signes */
        for (int i = 0; i < 5; i++) {
          int bx = 18 + i * 58;
          bool act = (op == i);
          draw_box(bx, 104, 48, 30, act ? COL_CYAN : COL_CARD, act ? COL_TEXT : COL_BORDER);
          int ow = measure_math(ops[i]);
          draw_math(bx + (48 - ow) / 2, 112, ops[i], act ? COL_BG : COL_TEXT, act ? COL_CYAN : COL_CARD);
        }
        draw_box(12, 148, SCR_W - 24, 58, COL_CARD, COL_BORDER);
        draw_math(18, 154, "Astuces rapides :", COL_CYAN, COL_CARD);
        draw_math(18, 171, "- Pour e^{ax+b} = 1 : mets c=0, d=0 (car 1=e^{0})", COL_TEXT, COL_CARD);
        draw_math(18, 187, "- Pour e^{ax+b} = e : mets c=0, d=1 (car e=e^{1})", COL_TEXT, COL_CARD);
        draw_footer("[</>] Choisir signe   [OK] Saisir a,b,c,d   [BACK]");
        redraw = false;
      }
      eadk_keyboard_state_t p = poll_keys();
      if (key_p(p, eadk_key_back)) return;
      if (key_p(p, eadk_key_left))  { op = (op + 4) % 5; redraw = true; }
      if (key_p(p, eadk_key_right)) { op = (op + 1) % 5; redraw = true; }
      if (key_p(p, eadk_key_ok) || key_p(p, eadk_key_exe)) chosen = true;
    }
    if (g_quit_app) return;

    char prev[48];
    snprintf(prev, sizeof(prev), "Resoudre : e^{ax+b} %s e^{cx+d}", ops[op]);
    if (!run_form("SAISIE EQUATION EXP", prev, f, 4, "RESOUDRE")) continue;

    double a = parse_num(f[0].val, 0), b = parse_num(f[1].val, 0);
    double c = parse_num(f[2].val, 0), d = parse_num(f[3].val, 0);
    double A = a - c;
    double B = d - b;

    char lhs[24], rhs[24], s[64], sol[48], x0s[24];
    fmt_linear(lhs, sizeof(lhs), a, b);
    fmt_linear(rhs, sizeof(rhs), c, d);

    bool rd = true;
    while (!g_quit_app) {
      if (rd) {
        draw_header("RESOLUTION REDIGEE", "EQUIVALENCES");
        clear_body();
        int y = 32;
        snprintf(s, sizeof(s), "e^{%s} %s e^{%s}", lhs, ops[op], rhs);
        draw_box(8, y - 3, SCR_W - 16, 22, COL_CARD, COL_VIOLET);
        draw_math(14, y, s, COL_AMBER, COL_CARD); y += 27;

        draw_math(10, y, "Car exp est strictement croissante sur \\R :", COL_CYAN, COL_BG); y += 17;
        snprintf(s, sizeof(s), "\\o %s %s %s", lhs, ops[op], rhs);
        draw_math(10, y, s, COL_TEXT, COL_BG); y += 17;

        char a_s[20], b_s[20];
        fmt_linear(a_s, sizeof(a_s), A, 0);
        fmt_num(b_s, sizeof(b_s), B);
        snprintf(s, sizeof(s), "\\o %s %s %s", a_s, ops[op], b_s);
        draw_math(10, y, s, COL_TEXT, COL_BG); y += 18;

        if (is_zero(A)) {
          bool ok = false;
          if (op == 0) ok = is_zero(B);
          else if (op == 1) ok = (0 < B);
          else if (op == 2) ok = (0 > B);
          else if (op == 3) ok = (0 <= B);
          else ok = (0 >= B);
          snprintf(sol, sizeof(sol), ok ? "S = \\R (toujours vrai)" : "S = ensemble vide (impossible)");
          draw_math(10, y, sol, ok ? COL_GREEN : COL_RED, COL_BG);
        } else {
          fmt_ratio(x0s, sizeof(x0s), B, A);
          const char *final_op = (A < 0) ? ops_rev[op] : ops[op];
          if (A < 0 && op != 0) {
            draw_math(10, y, "Division par un negatif -> sens inverse !", COL_RED, COL_BG);
            y += 17;
          }
          snprintf(s, sizeof(s), "\\o x %s %s", final_op, x0s);
          draw_math(10, y, s, COL_AMBER, COL_BG); y += 22;

          int final_idx = op;
          if (A < 0) {
            if (op == 1) final_idx = 2; else if (op == 2) final_idx = 1;
            else if (op == 3) final_idx = 4; else if (op == 4) final_idx = 3;
          }
          if (final_idx == 0) snprintf(sol, sizeof(sol), "S = { %s }", x0s);
          else if (final_idx == 1) snprintf(sol, sizeof(sol), "S = ]-\\i ; %s[", x0s);
          else if (final_idx == 2) snprintf(sol, sizeof(sol), "S = ]%s ; +\\i[", x0s);
          else if (final_idx == 3) snprintf(sol, sizeof(sol), "S = ]-\\i ; %s]", x0s);
          else                     snprintf(sol, sizeof(sol), "S = [%s ; +\\i[", x0s);

          draw_box(8, y - 3, SCR_W - 16, 26, COL_GREEN_BG, COL_GREEN);
          draw_math(16, y + 2, sol, COL_GREEN, COL_GREEN_BG);
        }
        draw_footer("[BACK] Autre equation   [HOME] Quitter");
        rd = false;
      }
      eadk_keyboard_state_t p = poll_keys();
      if (key_p(p, eadk_key_back) || key_p(p, eadk_key_ok)) break;
    }
  }
}

/* ============================================================================
 * 11. MODULE 5 : 10 FICHES COURS (PARTIES I A V + COURBE + ANTI-PIEGES)
 * ============================================================================ */

typedef struct {
  const char *title;
  const char *lines[10];
  int n;
  bool draw_exp_fig;
} CourseCard;

static const CourseCard COURSE_CARDS[10] = {
  {
    "1/10 — I. Definition de e^{x} & Courbe",
    {
      "Unique exp de base a dont la tangente",
      "en (0;1) a pour coeff directeur 1.",
      "exp : x \\r e^{x}   avec  e \\p 2,718",
      "e^{0} = 1  |  e^{1} = e  |  \\a x \\e \\R, e^{x} > 0"
    }, 4, true
  },
  {
    "2/10 — I. Proprietes algebriques",
    {
      "Pour tous reels x, y et entier relatif n :",
      "  * e^{x} \\x e^{y} = e^{x+y}",
      "  * (e^{x})^{n} = e^{nx}",
      "  * e^{-x} = 1 / e^{x}",
      "  * e^{x-y} = e^{x} / e^{y}",
      "Exemple du cours :",
      "  (e^{7} \\x e^{-4}) / e^{-5} = e^{3} / e^{-5}",
      "  = e^{3-(-5)} = e^{3+5} = e^{8}",
      "Attention aux parentheses : -(-5) = +5 !"
    }, 9, false
  },
  {
    "3/10 — I. Equations & Inequations",
    {
      "Pour tous reels x et y :",
      "  * e^{x} = e^{y}  \\o  x = y",
      "  * e^{x} < e^{y}  \\o  x < y",
      "  * e^{x} > e^{y}  \\o  x > y",
      "(car exp est strictement croissante sur \\R)",
      "Astuces indispensables :",
      "  * 1 = e^{0}   donc e^{x} > 1 \\o x > 0",
      "  * e = e^{1}   donc e^{x} = e \\o x = 1",
      "  * e^{x} = -3  -> IMPOSSIBLE car e^{x} > 0 !"
    }, 9, false
  },
  {
    "4/10 — II & V. Toutes les Derivees",
    {
      "Fonctions derivables sur \\R :",
      "  * (e^{x})' = e^{x}",
      "  * (e^{kx})' = k\\xe^{kx}   (ex: (e^{-5x})' = -5e^{-5x})",
      "  * (e^{u(x)})' = u'(x)\\xe^{u(x)}",
      "    Ex: (e^{3x-4})' = 3e^{3x-4}",
      "    Ex: (e^{5x2})' = 10x\\xe^{5x2}",
      "  * Produit : (u\\xv)' = u'v + uv'",
      "  * Somme : (a\\xe^{kx} + c)' = a\\xk\\xe^{kx}",
      "PIEGE : l'exposant NE CHANGE JAMAIS !"
    }, 9, false
  },
  {
    "5/10 — Signe de f'(x) = e^{x}+c (Prof)",
    {
      "METHODE 1 : c \\g 0 (c \\e \\R+)",
      "  Ex: f'(x) = e^{x} + 5",
      "  On sait que e^{x} > 0 \\a x \\e \\R,",
      "  donc e^{x} + 5 > 5 > 0 -> f'(x) > 0.",
      "  => f strictement croissante sur \\R.",
      "METHODE 2 : c < 0 (c \\e \\R-)",
      "  Ex: f'(x) = e^{x} - 1",
      "  e^{x}-1 > 0 \\o e^{x} > 1 \\o e^{x} > e^{0} \\o x > 0",
      "  => decr. sur ]-\\i;0], crois. sur [0;+\\i["
    }, 9, false
  },
  {
    "6/10 — Redaction 3 Etapes (Modele Prof)",
    {
      "Exemple : g(x) = e^{-5x} sur \\R",
      "1ere etape : Calcul de la derivee",
      "  On a g'(x) = -5e^{-5x}, \\a x \\e \\R.",
      "2eme etape : Etude du signe de g'",
      "  Puisque -5 < 0 et e^{-5x} > 0 (\\a x \\e \\R),",
      "  alors g'(x) < 0 pour tout x \\e \\R.",
      "3eme etape : Sens de variation de g",
      "  Puisque g'(x) < 0 (\\a x \\e \\R), alors g est",
      "  strictement decroissante sur \\R."
    }, 9, false
  },
  {
    "7/10 — III & V. Limites & Asymptotes",
    {
      "Pour f(x) = e^{x} :",
      "  * lim (x\\r-\\i) e^{x} = 0  -> AH y = 0",
      "  * lim (x\\r+\\i) e^{x} = +\\i",
      "Pour g(x) = e^{kx} :",
      "  Si k > 0 : en -\\i -> 0  |  en +\\i -> +\\i",
      "  Si k < 0 : en -\\i -> +\\i |  en +\\i -> 0",
      "Exemples du cours :",
      "  lim(x\\r-\\i) e^{-8x} = +\\i",
      "  lim(x\\r+\\i) e^{-2x} = 0   (AH y = 0)"
    }, 9, false
  },
  {
    "8/10 — IV. Croissances Comparees",
    {
      "Pour tout entier relatif n (n \\g 1) :",
      "  * lim (x\\r+\\i) e^{x} / x^{n} = +\\i",
      "  * lim (x\\r+\\i) x^{n} / e^{x} = 0",
      "Astuce indispensable (Ex 55 & 119a) :",
      "  x^{n}\\xe^{-x} = x^{n} / e^{x} \\r 0  (en +\\i)",
      "Phrase exacte du cours :",
      "  \"La croissance de l'exponentielle",
      "  l'emporte toujours sur les puissances\"",
      "Pour e^{x}-x en +\\i : exp l'emporte -> +\\i"
    }, 9, false
  },
  {
    "9/10 — Operations Limites & 4 FI",
    {
      "Les 4 Formes Indeterminees (FI) :",
      "  \\i - \\i  |  0 \\x \\i  |  \\i / \\i  |  0 / 0",
      "Regles directes (PAS de FI !) :",
      "  * (+\\i) + (+\\i) = +\\i  |  (-\\i)+(-\\i) = -\\i",
      "  * (+\\i) \\x (+\\i) = +\\i  |  (-3)\\x(+\\i) = -\\i",
      "  * 1 / (+\\i) = 0        |  const \\x 0 = 0",
      "Comment lever une FI avec exp :",
      "  1) Reecrire x^{n}e^{-x} = x^{n}/e^{x} -> 0",
      "  2) Factoriser par e^{x} (ex: e^{x}(e^{x}-2))"
    }, 9, false
  },
  {
    "10/10 — Checklist Anti-Pieges DS",
    {
      "1. (e^{u})' : NE JAMAIS diminuer l'exposant !",
      "   (e^{3x-4})' = 3e^{3x-4}  (et NON e^{2x} !)",
      "2. Signe - devant k :",
      "   (e^{-4x}+3)' = -4e^{-4x} (n'oublie pas -)",
      "3. Limite de e^{-x} en -\\i = +\\i (pas 0 !)",
      "   Car -(-\\i) = +\\i -> e^{+\\i} = +\\i !",
      "4. Toujours preciser : e^{u} > 0 \\a x \\e \\R",
      "5. Si lim = L en \\pm\\i : conclure AH y = L",
      "6. Produit (xe^{x})' : utiliser u'v + uv' !"
    }, 9, false
  }
};

static void draw_mini_exp_curve(void) {
  int gx = 16, gy = 114, gw = 288, gh = 100;
  draw_box(gx, gy, gw, gh, COL_DARK_BTN, COL_BORDER);
  /* Axes : x in [-3, 3], y in [-1, 5] */
  int ox = gx + gw / 2;
  int oy = gy + gh - 18;
  draw_hline(gx + 2, oy, gw - 4, COL_MUTED);
  draw_vline(ox, gy + 2, gh - 4, COL_MUTED);
  /* Asymptote y=0 en -inf */
  draw_dashed_hline(gx + 4, oy - 1, ox - gx - 4, COL_AMBER);
  /* Tangente y = x + 1 (en violet) */
  for (int px = 1; px < gw - 1; px++) {
    double x = -3.0 + 6.0 * (double)px / (double)gw;
    double yt = x + 1.0;
    int pyt = oy - (int)(yt * 16.0);
    if (pyt > gy + 2 && pyt < gy + gh - 2) draw_px(gx + px, pyt, COL_VIOLET);
    double ye = m_exp(x);
    int pye = oy - (int)(ye * 16.0);
    if (pye > gy + 2 && pye < gy + gh - 2) draw_rect(gx + px, pye, 2, 2, COL_CYAN);
  }
  /* Point (0;1) */
  draw_rect(ox - 3, oy - 16 - 3, 7, 7, COL_GREEN);
  draw_math(ox + 8, oy - 22, "(0;1)", COL_GREEN, COL_DARK_BTN);
  draw_math(gx + 10, gy + 6, "C_{exp} (cyan) | Tangente y=x+1", COL_CYAN, COL_DARK_BTN);
  draw_math(gx + 10, oy - 16, "AH y=0", COL_AMBER, COL_DARK_BTN);
}

static void run_module_course(void) {
  int idx = 0;
  bool redraw = true;
  while (!g_quit_app) {
    if (redraw) {
      char badge[24]; snprintf(badge, sizeof(badge), "%d/10", idx + 1);
      draw_header(COURSE_CARDS[idx].title, badge);
      clear_body();
      int y = 32;
      for (int i = 0; i < COURSE_CARDS[idx].n; i++) {
        const char *l = COURSE_CARDS[idx].lines[i];
        eadk_color_t col = COL_TEXT;
        if (strstr(l, "PIEGE") || strstr(l, "IMPOSSIBLE") || strstr(l, "NE JAMAIS")) col = COL_RED;
        else if (strstr(l, "METHODE") || strstr(l, "etape") || strstr(l, "Phrase") || strstr(l, "Exemple")) col = COL_AMBER;
        else if (l[0] == ' ' && l[2] == '*') col = COL_CYAN;
        draw_math(10, y, l, col, COL_BG);
        y += 19;
      }
      if (COURSE_CARDS[idx].draw_exp_fig) draw_mini_exp_curve();
      draw_footer("[</>] Fiche prec./suiv.   [BACK] Menu");
      redraw = false;
    }
    eadk_keyboard_state_t p = poll_keys();
    if (key_p(p, eadk_key_back)) return;
    if (key_p(p, eadk_key_right) || key_p(p, eadk_key_down)) { idx = (idx + 1) % 10; redraw = true; }
    if (key_p(p, eadk_key_left)  || key_p(p, eadk_key_up))   { idx = (idx + 9) % 10; redraw = true; }
  }
}

/* ============================================================================
 * 12. MODULE 6 : 14 EXOS CORRIGES DE LA CLASSE (100% VERIFIES)
 * ============================================================================ */

typedef struct {
  const char *title;
  const char *tag;
  const char *lines[10];
  int n;
} ExoCard;

static const ExoCard EXO_CARDS[14] = {
  {
    "Ex 38 p.272 — Simplifications", "PARTIE I",
    {
      "a) e^{3}\\xe^{x+1} = e^{3+x+1} = e^{x+4}",
      "b) (e^{2x}\\xe^{3x})/e^{-4x} = e^{5x}/e^{-4x}",
      "   = e^{5x-(-4x)} = e^{9x}",
      "c) (e^{-x})^{2}\\xe^{2} = e^{-2x}\\xe^{2} = e^{-2x+2}",
      "Cahier (suite) :",
      "c) e^{-x}\\xe^{x} = e^{-x+x} = e^{0} = 1",
      "d) 1/e^{2x} = e^{-2x}",
      "e) e^{6x}/e^{2x} = e^{6x-2x} = e^{4x}",
      "f) e^{9x}/e^{-2x} = e^{9x-(-2x)} = e^{11x}"
    }, 9
  },
  {
    "Ex 23 & 24 p.271 — Derivees simples", "PARTIE II",
    {
      "Ex 23 :",
      "a) f(x)=e^{x}+3  \\r  f'(x) = e^{x}",
      "   g(x)=e^{x}-x  \\r  g'(x) = e^{x}-1",
      "b) f(x)=5e^{x}-1 \\r  f'(x) = 5e^{x}",
      "   g(x)=2e^{x}+3 \\r  g'(x) = 2e^{x}",
      "Ex 24 :",
      "a) f'(x) = 2e^{x} + 1",
      "b) g'(x) = -3e^{x}",
      "c) h'(x) = 5e^{x} + 2x"
    }, 9
  },
  {
    "Ex 27 p.271 — f(x) = e^{x} + 5x", "METHODE 1",
    {
      "1) Pour tout reel x :",
      "   f'(x) = e^{x} + 5\\x1 = e^{x} + 5.",
      "2) Signe de f'(x) (Methode 1 : c = 5 > 0) :",
      "   On sait que e^{x} > 0 pour tout reel x,",
      "   donc e^{x} + 5 > 5 > 0.",
      "   Par consequent, f'(x) > 0 pour tout x.",
      "3) Variations :",
      "   On en deduit que f est strictement",
      "   croissante sur \\R."
    }, 9
  },
  {
    "Ex 50 & 51 p.272 — Limites simples", "PARTIE III",
    {
      "Ex 50 (en +\\i) :",
      "c) lim (5e^{x}+2) = +\\i",
      "   car 5 > 0 et lim e^{x} = +\\i.",
      "d) lim (1-8e^{x}) = -\\i",
      "   car -8 < 0 et lim e^{x} = +\\i.",
      "Ex 51 (en +\\i) :",
      "1) lim (x^{2}+e^{x}) = +\\i (somme +\\i + +\\i)",
      "2) lim (x^{2}\\xe^{x}) = +\\i (produit +\\i\\x+\\i)",
      "   (aucune forme indeterminee ici !)"
    }, 9
  },
  {
    "Ex 55 p.273 — Croissances comparees", "PARTIE IV",
    {
      "1) Pour tout entier n \\g 1 :",
      "   lim (x\\r+\\i) e^{x}/x^{n} = +\\i",
      "   lim (x\\r+\\i) x^{n}e^{-x} = lim x^{n}/e^{x} = 0",
      "2) Applications :",
      "   * lim (x\\r+\\i) e^{x}/x^{2} = +\\i (n=2)",
      "   * lim (x\\r+\\i) x^{10}e^{-x} = lim x^{10}/e^{x}",
      "     = 0  (par croissance comparee, n=10).",
      "Reflexe : des que tu vois x^{n}e^{-x} en +\\i,",
      "reecris-le toujours en fraction x^{n}/e^{x} !"
    }, 9
  },
  {
    "Ex 59 p.273 — Derivees e^{u} (CORRIGE!)", "PIEGE !",
    {
      "Formule : (e^{u(x)})' = u'(x)\\xe^{u(x)}",
      "PIEGE CAHIER : l'exposant ne change PAS !",
      "a) f(x) = e^{3x-4} : u'=3",
      "   -> f'(x) = 3e^{3x-4}   (et NON e^{2x}!)",
      "b) f(x) = e^{2x+1} : u'=2",
      "   -> f'(x) = 2e^{2x+1}",
      "c) f(x) = e^{5x2} : u'=10x",
      "   -> f'(x) = 10x\\xe^{5x2}",
      "d) f(x) = e^{-3x} : u'=-3 -> f'(x)=-3e^{-3x}"
    }, 9
  },
  {
    "Ex 61 p.273 — Derivees e^{kx} (CORRIGE!)", "PIEGE !",
    {
      "Rappel : (e^{kx})' = k\\xe^{kx} et (const)' = 0",
      "1) f(x) = 5 + e^{2x}",
      "   -> f'(x) = 2e^{2x}",
      "2) g(x) = e^{-4x} + 3",
      "   PIEGE CAHIER : ne pas oublier le - !",
      "   -> g'(x) = -4e^{-4x}   (et NON 4e^{-4x}!)",
      "3) h(x) = e^{8x} + 3x",
      "   -> h'(x) = 8e^{8x} + 3",
      "(Verifiable direct dans Module 1 !)"
    }, 9
  },
  {
    "Ex 62 & 63 p.273 — Produits u\\xv", "TYPE DS",
    {
      "Ex 62 : f(x) = x\\xe^{3x+1}",
      "  u=x, u'=1 ; v=e^{3x+1}, v'=3e^{3x+1}",
      "  f'(x) = 1\\xe^{3x+1} + x\\x3e^{3x+1} = (3x+1)e^{3x+1}",
      "  3x+1=0 en x=-1/3 -> decr puis crois",
      "Ex 63 : g(x) = -x\\xe^{2x+1}",
      "  u=-x, u'=-1 ; v=e^{2x+1}, v'=2e^{2x+1}",
      "  g'(x) = (-1-2x)e^{2x+1} = (-2x-1)e^{2x+1}",
      "  Signe de -2x-1 : nul en x=-1/2",
      "  -> crois ]-\\i;-1/2], decr [-1/2;+\\i["
    }, 9
  },
  {
    "Ex 100 p.275 — Positions relatives", "PARTIE I",
    {
      "f(x) = e^{-1,5x}  et  g(x) = e^{-x}",
      "1) Sur ]-\\i ; 0] : x \\l 0",
      "   On multiplie par -0,5 < 0 :",
      "   -1,5x \\g -x  (sens inverse !)",
      "   exp croissante \\r e^{-1,5x} \\g e^{-x}",
      "   Donc Cf au-dessus de Cg sur ]-\\i ; 0].",
      "2) Sur [0 ; +\\i[ : x \\g 0 \\r -1,5x \\l -x",
      "   \\r e^{-1,5x} \\l e^{-x}",
      "   Donc Cf en dessous de Cg sur [0 ; +\\i[."
    }, 9
  },
  {
    "Ex 101 p.275 — f(x) = e^{x} - x", "METHODE 2",
    {
      "1) f'(x) = e^{x} - 1  (\\a x \\e \\R)",
      "2) Signe (Methode 2 : c = -1 < 0) :",
      "   f'(x) > 0 \\o e^{x}-1 > 0 \\o e^{x} > 1",
      "   \\o e^{x} > e^{0} \\o x > 0.",
      "   f'(x) > 0 sur ]0;+\\i[, \\l 0 sur ]-\\i;0].",
      "3) f decroissante sur ]-\\i;0], crois [0;+\\i[",
      "   Minimum : f(0) = e^{0} - 0 = 1.",
      "4) Limite en +\\i : lim f(x) = +\\i car",
      "   l'exp l'emporte sur x \\r x en +\\i !"
    }, 9
  },
  {
    "Ex 102 p.275 — g(x) = x\\xe^{x} + 1", "PRODUIT",
    {
      "1) Derivee de u(x)\\xv(x) + 1 :",
      "   u(x)=x (u'=1), v(x)=e^{x} (v'=e^{x})",
      "   g'(x) = 1\\xe^{x} + x\\xe^{x} + 0 = e^{x}(1+x).",
      "2) Signe de g'(x) :",
      "   e^{x} > 0 \\a x \\e \\R \\r signe de (1+x).",
      "   1+x > 0 \\o x > -1.",
      "3) Variations :",
      "   g decroissante sur ]-\\i ; -1],",
      "   croissante sur [-1;+\\i[. Min: 1-e^{-1}"
    }, 9
  },
  {
    "Ex 107 & 108 p.276 — Limites", "PIEGE !",
    {
      "Ex 107 (en -\\i) :",
      "a) lim 100e^{x} = 0  (car e^{x}\\r0)",
      "b) lim (7x-e^{x}+5) = -\\i (7x+5\\r-\\i, -e^{x}\\r0)",
      "c) lim 10(e^{x}-1) = -10  (car 10\\x(-1))",
      "d) PIEGE CAHIER ! lim (x\\r-\\i) (-10e^{-x})",
      "   En -\\i, e^{-x} \\r +\\i ! Donc lim = -\\i !",
      "   (C'est en +\\i que -10e^{-x} tend vers 0)",
      "Ex 108 (en +\\i) : a) (-3x+1)e^{x} \\r -\\i",
      "b) (-2x^{2}-e^{x}) \\r -\\i  (somme -\\i - \\i)"
    }, 9
  },
  {
    "Ex 117 a 120 p.276 — Toutes limites", "PARTIE IV",
    {
      "Toutes ces limites sont en +\\i :",
      "117a) e^{x}/x^{100} \\r +\\i (croiss. comparee)",
      "117b) e^{x}/x^{4} + x - 1 \\r +\\i (somme +\\i)",
      "118a) -3(e^{x}/x^{3}) \\r -\\i (-3<0 et +\\i)",
      "118b) (x+1)(e^{x}/x^{2}) \\r +\\i (produit +\\i)",
      "119a) -x^{6}e^{-x} = -(x^{6}/e^{x}) \\r 0",
      "119b) 1/x + 2e^{-3x} \\r 0 + 0 = 0",
      "120a) -10e^{-2x} \\r 0  (car k=-2 < 0)",
      "120b) xe^{-x}+10 = x/e^{x}+10 \\r 0+10 = 10"
    }, 9
  },
  {
    "Ex 122 p.276 — f(x)=e^{2x}-2e^{x}+1", "COMPLET DS",
    {
      "1) e^{x}(e^{x}-2)+1 = e^{2x}-2e^{x}+1 (OK)",
      "2a) En -\\i : e^{2x}\\r0, e^{x}\\r0 \\r lim f = 1",
      "    (Asymptote horizontale y = 1 en -\\i)",
      "2b) En +\\i : via e^{x}(e^{x}-2)+1 :",
      "    e^{x}\\r+\\i et e^{x}-2\\r+\\i \\r lim f = +\\i",
      "3a) f'(x) = 2e^{2x}-2e^{x} = 2e^{x}(e^{x}-1)",
      "    Or 2e^{x} > 0 \\r signe de (e^{x}-1)",
      "    e^{x}-1 > 0 \\o x > 0.",
      "3b) Decrois ]-\\i;0], crois [0;+\\i[, f(0)=0"
    }, 9
  }
};

static void run_module_exos(void) {
  int idx = 0;
  bool redraw = true;
  while (!g_quit_app) {
    if (redraw) {
      char badge[24]; snprintf(badge, sizeof(badge), "%d/14", idx + 1);
      draw_header(EXO_CARDS[idx].title, badge);
      clear_body();
      eadk_color_t tcol = (strcmp(EXO_CARDS[idx].tag, "PIEGE !") == 0) ? COL_RED : COL_CYAN;
      eadk_color_t tbg  = (strcmp(EXO_CARDS[idx].tag, "PIEGE !") == 0) ? COL_RED_BG : COL_CYAN_BG;
      draw_badge(10, 28, EXO_CARDS[idx].tag, tcol, tbg);

      int y = 48;
      for (int i = 0; i < EXO_CARDS[idx].n; i++) {
        const char *l = EXO_CARDS[idx].lines[i];
        eadk_color_t col = COL_TEXT;
        if (strstr(l, "PIEGE")) col = COL_RED;
        else if (strstr(l, "->") || strstr(l, "Reflexe")) col = COL_GREEN;
        else if (l[0] == 'E' && l[1] == 'x') col = COL_AMBER;
        draw_math(10, y, l, col, COL_BG);
        y += 19;
      }
      draw_footer("[</>] Exo prec./suiv. (1-14)   [BACK] Menu");
      redraw = false;
    }
    eadk_keyboard_state_t p = poll_keys();
    if (key_p(p, eadk_key_back)) return;
    if (key_p(p, eadk_key_right) || key_p(p, eadk_key_down)) { idx = (idx + 1) % 14; redraw = true; }
    if (key_p(p, eadk_key_left)  || key_p(p, eadk_key_up))   { idx = (idx + 13) % 14; redraw = true; }
  }
}

/* ============================================================================
 * 13. MODULE 7 : QUIZ INFINI CHRONOMETRE / ENTRAINEMENT DS (eadk_random)
 * ============================================================================ */

typedef struct {
  char question[96];
  char choices[4][56];
  int correct;
  char explain[96];
} QuizQ;

static int rnd_range(int lo, int hi) {
  uint32_t r = eadk_random();
  return lo + (int)(r % (uint32_t)(hi - lo + 1));
}

static void shuffle_quiz(QuizQ *q) {
  for (int i = 3; i > 0; i--) {
    int j = rnd_range(0, i);
    if (i != j) {
      char tmp[56];
      memcpy(tmp, q->choices[i], 56);
      memcpy(q->choices[i], q->choices[j], 56);
      memcpy(q->choices[j], tmp, 56);
      if (q->correct == i) q->correct = j;
      else if (q->correct == j) q->correct = i;
    }
  }
}

static void gen_quiz_question(QuizQ *q) {
  int kind = rnd_range(0, 3);
  q->correct = 0;
  if (kind == 0) {
    /* Simplification (e^a * e^b) / e^c */
    int a = rnd_range(1, 7);
    int b = rnd_range(-5, 5); if (b == 0) b = -2;
    int c = rnd_range(-6, 4); if (c == 0) c = -3;
    int res = a + b - c;
    int w1 = a + b + c;
    int w2 = a * b - c; if (w2 == res || w2 == w1) w2 = res + 2;
    int w3 = a - b - c; if (w3 == res || w3 == w1 || w3 == w2) w3 = res - 3;
    snprintf(q->question, 96, "Simplifier : (e^{%dx}\\xe^{%dx}) / e^{%dx}", a, b, c);
    snprintf(q->choices[0], 56, res == 0 ? "1" : "e^{%dx}", res);
    snprintf(q->choices[1], 56, "e^{%dx}", w1);
    snprintf(q->choices[2], 56, "e^{%dx}", w2);
    snprintf(q->choices[3], 56, "e^{%dx}", w3);
    snprintf(q->explain, 96, "(%d)+(%d)-(%d) = %d  (attention a -(-c)!)", a, b, c, res);
  } else if (kind == 1) {
    /* Derivee de e^{kx+d} ou e^{ax^2} */
    int sub = rnd_range(0, 1);
    if (sub == 0) {
      int k = rnd_range(-7, 7); if (k == 0 || k == 1) k = -4;
      int d = rnd_range(-5, 5); if (d == 0) d = 3;
      snprintf(q->question, 96, "Derivee de f(x) = e^{%dx%+d} ?", k, d);
      snprintf(q->choices[0], 56, "%de^{%dx%+d}", k, k, d);
      snprintf(q->choices[1], 56, "e^{%dx%+d}", k - 1, d);
      snprintf(q->choices[2], 56, "%de^{%dx%+d}", -k, k, d);
      snprintf(q->choices[3], 56, "%de^{%dx}", k, k);
      snprintf(q->explain, 96, "(e^{u})' = u'e^{u} avec u'=%d (exposant intact!)", k);
    } else {
      int a = rnd_range(2, 6);
      snprintf(q->question, 96, "Derivee de f(x) = e^{%dx2} ?", a);
      snprintf(q->choices[0], 56, "%dxe^{%dx2}", 2 * a, a);
      snprintf(q->choices[1], 56, "%de^{%dx2}", a, a);
      snprintf(q->choices[2], 56, "e^{%dx}", 2 * a);
      snprintf(q->choices[3], 56, "%dxe^{%dx}", 2 * a, a);
      snprintf(q->explain, 96, "u(x)=%dx^{2} \\r u'(x)=%dx donc %dxe^{%dx2}", a, 2 * a, 2 * a, a);
    }
  } else if (kind == 2) {
    /* Limite piegeuse */
    int sub = rnd_range(0, 2);
    if (sub == 0) {
      int a = rnd_range(-9, -2);
      int k = rnd_range(-5, -1);
      int pinf = rnd_range(0, 1);
      snprintf(q->question, 96, "lim (x\\r%s) de (%d\\xe^{%dx}) ?", pinf ? "+\\i" : "-\\i", a, k);
      snprintf(q->choices[0], 56, pinf ? "0" : "-\\i");
      snprintf(q->choices[1], 56, pinf ? "-\\i" : "0");
      snprintf(q->choices[2], 56, "+\\i");
      snprintf(q->choices[3], 56, "%d", a);
      snprintf(q->explain, 96, "k=%d < 0 : en -\\i e^{kx}\\r+\\i ; en +\\i \\r0 !", k);
    } else if (sub == 1) {
      int n = rnd_range(3, 12);
      int a = rnd_range(-5, -2);
      snprintf(q->question, 96, "lim (x\\r+\\i) de (%d\\xx^{%d}\\xe^{-x}) ?", a, n);
      snprintf(q->choices[0], 56, "0");
      snprintf(q->choices[1], 56, "-\\i");
      snprintf(q->choices[2], 56, "+\\i");
      snprintf(q->choices[3], 56, "%d", a);
      snprintf(q->explain, 96, "Reecrire %d\\x(x^{%d}/e^{x}) -> 0 par croiss. comp.", a, n);
    } else {
      int n = rnd_range(2, 8);
      int a = rnd_range(-6, -2);
      snprintf(q->question, 96, "lim (x\\r+\\i) de (%d\\xe^{x} / x^{%d}) ?", a, n);
      snprintf(q->choices[0], 56, "-\\i");
      snprintf(q->choices[1], 56, "+\\i");
      snprintf(q->choices[2], 56, "0");
      snprintf(q->choices[3], 56, "%d", a);
      snprintf(q->explain, 96, "e^{x}/x^{%d}\\r+\\i (croiss. comp.) et %d<0 \\r -\\i", n, a);
    }
  } else {
    /* Signe / Variations */
    int c = rnd_range(-1, 6);
    if (c == 0) c = -1;
    if (c > 0) {
      snprintf(q->question, 96, "Sens de variation de f(x) = e^{x} + %dx ?", c);
      snprintf(q->choices[0], 56, "Strict. croissante sur \\R");
      snprintf(q->choices[1], 56, "Decrois ]-\\i;0], crois [0;+\\i[");
      snprintf(q->choices[2], 56, "Strict. decroissante sur \\R");
      snprintf(q->choices[3], 56, "Crois ]-\\i;-%d], decr [-%d;+\\i[", c, c);
      snprintf(q->explain, 96, "Methode 1 : f'(x)=e^{x}+%d > %d > 0 \\a x\\e\\R", c, c);
    } else {
      snprintf(q->question, 96, "Sens de variation de f(x) = e^{x} - x ?");
      snprintf(q->choices[0], 56, "Decr ]-\\i;0], crois [0;+\\i[");
      snprintf(q->choices[1], 56, "Strict. croissante sur \\R");
      snprintf(q->choices[2], 56, "Crois ]-\\i;0], decr [0;+\\i[");
      snprintf(q->choices[3], 56, "Strict. decroissante sur \\R");
      snprintf(q->explain, 96, "Methode 2 : f'(x)=e^{x}-1 > 0 \\o x > 0");
    }
  }
  shuffle_quiz(q);
}

static void run_module_quiz(void) {
  int score = 0, total = 0, streak = 0;
  QuizQ q;
  gen_quiz_question(&q);
  int sel = 0;
  int answered = -1; /* -1 = pas encore repondu */
  bool redraw = true;

  while (!g_quit_app) {
    if (redraw) {
      char badge[24];
      snprintf(badge, sizeof(badge), "%d/%d | S:%d", score, total, streak);
      draw_header("ENTRAINEMENT DS INFINI", badge);
      clear_body();

      draw_box(8, 29, SCR_W - 16, 26, COL_CARD, COL_VIOLET);
      draw_math(14, 35, q.question, COL_AMBER, COL_CARD);

      for (int i = 0; i < 4; i++) {
        int y = 60 + i * 29;
        eadk_color_t bg = (sel == i) ? COL_CARD_HI : COL_CARD;
        eadk_color_t br = (sel == i) ? COL_CYAN : COL_BORDER;
        eadk_color_t fg = COL_TEXT;
        if (answered >= 0) {
          if (i == q.correct) { bg = COL_GREEN_BG; br = COL_GREEN; fg = COL_GREEN; }
          else if (i == answered) { bg = COL_RED_BG; br = COL_RED; fg = COL_RED; }
        }
        draw_box(8, y, SCR_W - 16, 25, bg, br);
        char line[64];
        snprintf(line, sizeof(line), "%c) %s", 'A' + i, q.choices[i]);
        draw_math(16, y + 5, line, fg, bg);
      }

      if (answered >= 0) {
        bool good = (answered == q.correct);
        draw_box(8, 178, SCR_W - 16, 40, good ? COL_GREEN_BG : COL_RED_BG, good ? COL_GREEN : COL_RED);
        draw_math(14, 181, good ? "BIEN JOUE !" : "FAUX ! Explication :", good ? COL_GREEN : COL_RED, good ? COL_GREEN_BG : COL_RED_BG);
        draw_math(14, 198, q.explain, COL_TEXT, good ? COL_GREEN_BG : COL_RED_BG);
        draw_footer("[OK] Question suivante   [BACK] Quitter");
      } else {
        draw_footer("[Haut/Bas] Choisir A-D   [OK] Valider   [BACK]");
      }
      redraw = false;
    }

    eadk_keyboard_state_t p = poll_keys();
    if (key_p(p, eadk_key_back)) return;
    if (answered < 0) {
      if (key_p(p, eadk_key_up))   { sel = (sel + 3) % 4; redraw = true; }
      if (key_p(p, eadk_key_down)) { sel = (sel + 1) % 4; redraw = true; }
      if (key_p(p, eadk_key_ok) || key_p(p, eadk_key_exe)) {
        answered = sel;
        total++;
        if (sel == q.correct) { score++; streak++; } else { streak = 0; }
        redraw = true;
      }
    } else {
      if (key_p(p, eadk_key_ok) || key_p(p, eadk_key_exe) || key_p(p, eadk_key_right)) {
        gen_quiz_question(&q);
        sel = 0;
        answered = -1;
        redraw = true;
      }
    }
  }
}

/* ============================================================================
 * 14. MENU PRINCIPAL (DASHBOARD 7 MODULES + ICONES VECTORIELLES)
 * ============================================================================ */

static void draw_menu_icon(int idx, int x, int y, eadk_color_t col) {
  switch (idx) {
    case 0: /* Courbe + fleche (Etude complete) */
      draw_hline(x, y + 12, 14, COL_MUTED);
      draw_vline(x + 2, y, 14, COL_MUTED);
      draw_line(x + 2, y + 10, x + 7, y + 8, col);
      draw_line(x + 7, y + 8, x + 13, y + 1, col);
      break;
    case 1: /* Infini (Limites) */
      draw_math_sym(x + 1, y + 1, 'i', col);
      break;
    case 2: /* Fraction (Simplificateur) */
      draw_hline(x + 1, y + 7, 12, col);
      draw_rect(x + 5, y + 2, 4, 3, col);
      draw_rect(x + 5, y + 10, 4, 3, col);
      break;
    case 3: /* Equivalence (Equations) */
      draw_math_sym(x + 1, y + 1, 'o', col);
      break;
    case 4: /* Livre (Cours) */
      draw_box(x + 1, y + 1, 12, 12, COL_DARK_BTN, col);
      draw_hline(x + 4, y + 4, 6, col);
      draw_hline(x + 4, y + 8, 6, col);
      break;
    case 5: /* Check (Exos) */
      draw_line(x + 1, y + 7, x + 5, y + 11, col);
      draw_line(x + 5, y + 11, x + 13, y + 2, col);
      break;
    case 6: /* Eclair / Quiz */
      draw_line(x + 8, y + 1, x + 3, y + 7, col);
      draw_hline(x + 3, y + 7, 8, col);
      draw_line(x + 10, y + 7, x + 5, y + 13, col);
      break;
  }
}

int main(int argc, char *argv[]) {
  (void)argc; (void)argv;

  static const char *m_title[7] = {
    "Etude Complete (Derivee/Tab/Courbe)",
    "Limites & Croissances Comparees",
    "Simplificateur Algebrique (e^{A})",
    "Equations & Inequations (e^{A} [] e^{B})",
    "Fiches Cours I a V (10 fiches + Fig)",
    "Exos Corriges de la Classe (14 exos)",
    "Entrainement DS Infini (Quiz Alea)"
  };
  static const eadk_color_t m_accent[7] = {
    COL_CYAN, COL_AMBER, COL_VIOLET, COL_GREEN, COL_CYAN, COL_GREEN, COL_RED
  };

  wait_key_release();
  int sel = 0;
  bool redraw = true;

  while (!g_quit_app) {
    if (redraw) {
      draw_header("EXP MASTER — MATHS CH2", "SPE TLE");
      clear_body();

      for (int i = 0; i < 7; i++) {
        int y = 28 + i * 27;
        bool act = (sel == i);
        eadk_color_t bg = act ? COL_CARD_HI : COL_CARD;
        eadk_color_t br = act ? m_accent[i] : COL_BORDER;
        draw_box(8, y, SCR_W - 16, 24, bg, br);
        if (act) draw_rect(8, y, 4, 24, m_accent[i]);
        draw_menu_icon(i, 16, y + 5, act ? m_accent[i] : COL_MUTED);
        draw_math(36, y + 5, m_title[i], act ? COL_TEXT : COL_MUTED, bg);
      }
      draw_footer("[Haut/Bas] Naviguer   [OK] Lancer   [HOME] Quitter");
      redraw = false;
    }

    eadk_keyboard_state_t p = poll_keys();
    if (key_p(p, eadk_key_up))   { sel = (sel + 6) % 7; redraw = true; }
    if (key_p(p, eadk_key_down)) { sel = (sel + 1) % 7; redraw = true; }
    if (key_p(p, eadk_key_ok) || key_p(p, eadk_key_exe)) {
      if (sel == 0)      run_module_study();
      else if (sel == 1) run_module_limits();
      else if (sel == 2) run_module_simplify();
      else if (sel == 3) run_module_eq();
      else if (sel == 4) run_module_course();
      else if (sel == 5) run_module_exos();
      else if (sel == 6) run_module_quiz();
      redraw = true;
    }
  }
  return 0;
}
