#include "physique.h"
#include "ui.h"

static const double PI_VAL = 3.14159265358979323846;
static const double SQRT2  = 1.4142135623730950488;

static double my_fabs(double x) {
  return (x < 0.0) ? -x : x;
}

// Pure C Newton sqrt (zero libm dependency)
static double my_sqrt(double x) {
  if (x <= 0.0) return 0.0;
  double g = (x > 1.0) ? x * 0.5 : 1.0;
  for (int i = 0; i < 18; i++) {
    g = 0.5 * (g + x / g);
  }
  return g;
}

// Pure C acos on [0, 1] via Abramowitz & Stegun 4.4.45 (max error < 0.004 deg!)
static double my_acos01(double x) {
  if (x <= 0.0) return PI_VAL * 0.5;
  if (x >= 1.0) return 0.0;
  double p = (((-0.0187293 * x + 0.0742610) * x - 0.2121144) * x + 1.5707288);
  return my_sqrt(1.0 - x) * p;
}

static void zero_bytes(void *ptr, size_t n) {
  unsigned char *p = (unsigned char *)ptr;
  for (size_t i = 0; i < n; i++) p[i] = 0;
}

void phys_solve_power(power_state_t *st) {
  st->error = false;
  st->err_msg = "";
  st->has_phi = false;
  st->src_U = st->has_U ? "donne" : "";
  st->src_I = st->has_I ? "donne" : "";
  st->src_S = st->has_S ? "donne" : "";
  st->src_P = st->has_P ? "donne" : "";
  st->src_k = st->has_k ? "donne" : "";

  if ((st->has_U && st->U <= 0.0) || (st->has_I && st->I <= 0.0) ||
      (st->has_S && st->S <= 0.0) || (st->has_P && st->P < 0.0) ||
      (st->has_k && (st->k <= 0.0 || st->k > 1.0001))) {
    st->error = true;
    st->err_msg = "Valeurs invalides (k entre 0 et 1)";
    return;
  }

  for (int iter = 0; iter < 5; iter++) {
    if (!st->has_S && st->has_U && st->has_I) {
      st->S = st->U * st->I;
      st->has_S = true;
      st->src_S = "U x I";
    }
    if (!st->has_S && st->has_P && st->has_k && st->k > 0.0) {
      st->S = st->P / st->k;
      st->has_S = true;
      st->src_S = "P / k";
    }
    if (!st->has_P && st->has_k && st->has_S) {
      st->P = st->k * st->S;
      st->has_P = true;
      st->src_P = "k x S";
    }
    if (!st->has_k && st->has_P && st->has_S && st->S > 0.0) {
      st->k = st->P / st->S;
      st->has_k = true;
      st->src_k = "P / S";
    }
    if (!st->has_U && st->has_S && st->has_I && st->I > 0.0) {
      st->U = st->S / st->I;
      st->has_U = true;
      st->src_U = "S / I";
    }
    if (!st->has_I && st->has_S && st->has_U && st->U > 0.0) {
      st->I = st->S / st->U;
      st->has_I = true;
      st->src_I = "S / U";
    }
  }

  if (st->has_k) {
    if (st->k > 1.0001 || st->k < 0.0) {
      st->error = true;
      st->err_msg = "Impossible: P > S (k > 1) !";
      return;
    }
    double kc = (st->k > 1.0) ? 1.0 : st->k;
    st->phi_rad = my_acos01(kc);
    st->phi_deg = st->phi_rad * 180.0 / PI_VAL;
    st->has_phi = true;
  }

  int solved_count = (st->has_U ? 1 : 0) + (st->has_I ? 1 : 0) +
                     (st->has_S ? 1 : 0) + (st->has_P ? 1 : 0) + (st->has_k ? 1 : 0);
  if (solved_count < 2) {
    st->error = true;
    st->err_msg = "Entrer au moins 2 valeurs !";
  }
}

void phys_solve_oscillo(double div_v, double scale_mv, double div_t, double scale_ms,
                        double div_t1, double probe_mv_per_a, oscillo_result_t *res) {
  zero_bytes(res, sizeof(*res));
  if (div_v <= 0.0 || scale_mv <= 0.0 || div_t <= 0.0 || scale_ms <= 0.0) {
    res->error = true;
    res->err_msg = "Remplir div et echelles (> 0)";
    return;
  }
  res->Umax_mV = div_v * scale_mv;
  res->Umax_V = res->Umax_mV / 1000.0;
  res->Ueff_mV = res->Umax_mV / SQRT2;
  res->Ueff_V = res->Umax_V / SQRT2;

  if (probe_mv_per_a > 0.0) {
    res->has_probe = true;
    res->Imax_A = res->Umax_mV / probe_mv_per_a;
    res->Ieff_A = res->Ueff_mV / probe_mv_per_a;
  }

  res->T_ms = div_t * scale_ms;
  res->T_s = res->T_ms / 1000.0;
  res->f_Hz = 1.0 / res->T_s;
  res->omega = 2.0 * PI_VAL * res->f_Hz;

  res->t1_ms = div_t1 * scale_ms;
  res->phi_rad = -2.0 * PI_VAL * (div_t1 / div_t);
}

static void draw_kv_row(uint16_t y, const char *label, const char *val, const char *note, eadk_color_t val_col) {
  ui_draw_box(8, y, 304, 22, COL_CARD, COL_BORDER);
  ui_draw_text(label, 14, (uint16_t)(y + 4), false, COL_MUTED, COL_CARD);
  ui_draw_text(val, 82, (uint16_t)(y + 4), false, val_col, COL_CARD);
  if (note && note[0] != '\0') {
    ui_draw_text(note, 232, (uint16_t)(y + 4), false, COL_MUTED, COL_CARD);
  }
}

void screen_power_solver(void) {
  ui_field_t fields[5] = {
    {"U (eff)", "V", "", false},
    {"I (eff)", "A", "", false},
    {"S (app)", "VA", "", false},
    {"P (act)", "W", "", false},
    {"k (cos phi)", "", "", false}
  };

  for (;;) {
    bool go = ui_run_form("Puissances U I S P k",
                          "Vide=inconnu | 1kW=1000W | 1mA=0.001A",
                          fields, 5, "CALCULER");
    if (!go || g_should_exit) return;

    power_state_t st;
    zero_bytes(&st, sizeof(st));
    st.has_U = ui_parse_double(fields[0].buf, &st.U);
    st.has_I = ui_parse_double(fields[1].buf, &st.I);
    st.has_S = ui_parse_double(fields[2].buf, &st.S);
    st.has_P = ui_parse_double(fields[3].buf, &st.P);
    st.has_k = ui_parse_double(fields[4].buf, &st.k);

    phys_solve_power(&st);

    ui_clear(COL_BG);
    ui_draw_header("Resultats Puissances", "CH 4");

    if (st.error) {
      ui_draw_box(16, 80, 288, 56, COL_ERR_BG, COL_ERR);
      ui_draw_text("Erreur de calcul :", 26, 90, true, COL_ERR, COL_ERR_BG);
      ui_draw_text(st.err_msg, 26, 114, false, COL_TEXT, COL_ERR_BG);
      ui_draw_footer("OK ou BACK : modifier les valeurs");
      ui_key_event_t ev = ui_wait_key(NULL);
      if (ev == UI_KEY_HOME) return;
      continue;
    }

    char v1[24], v2[24], line[64];
    uint16_t y = 34;

    if (st.has_U) {
      ui_fmt_num(v1, sizeof(v1), st.U, 2);
      ui_str_reset(line, sizeof(line));
      ui_str_cat(line, sizeof(line), v1);
      ui_str_cat(line, sizeof(line), " V");
      draw_kv_row(y, "Tension U", line, st.src_U, COL_TEXT);
      y += 25;
    }
    if (st.has_I) {
      ui_fmt_num(v1, sizeof(v1), st.I, 4);
      ui_str_reset(line, sizeof(line));
      ui_str_cat(line, sizeof(line), v1);
      ui_str_cat(line, sizeof(line), " A");
      draw_kv_row(y, "Courant I", line, st.src_I, COL_TEXT);
      y += 25;
    }
    if (st.has_S) {
      ui_fmt_num(v1, sizeof(v1), st.S, 2);
      ui_str_reset(line, sizeof(line));
      ui_str_cat(line, sizeof(line), v1);
      ui_str_cat(line, sizeof(line), " VA");
      if (st.S >= 1000.0) {
        ui_fmt_num(v2, sizeof(v2), st.S / 1000.0, 2);
        ui_str_cat(line, sizeof(line), " (");
        ui_str_cat(line, sizeof(line), v2);
        ui_str_cat(line, sizeof(line), "k)");
      }
      draw_kv_row(y, "App. S", line, st.src_S, COL_HEADER);
      y += 25;
    }
    if (st.has_P) {
      ui_fmt_num(v1, sizeof(v1), st.P, 2);
      ui_str_reset(line, sizeof(line));
      ui_str_cat(line, sizeof(line), v1);
      ui_str_cat(line, sizeof(line), " W");
      if (st.P >= 1000.0) {
        ui_fmt_num(v2, sizeof(v2), st.P / 1000.0, 2);
        ui_str_cat(line, sizeof(line), " (");
        ui_str_cat(line, sizeof(line), v2);
        ui_str_cat(line, sizeof(line), "k)");
      }
      draw_kv_row(y, "Active P", line, st.src_P, COL_HEADER);
      y += 25;
    }
    if (st.has_k) {
      ui_fmt_num(v1, sizeof(v1), st.k, 3);
      ui_fmt_num(v2, sizeof(v2), st.phi_deg, 1);
      ui_str_reset(line, sizeof(line));
      ui_str_cat(line, sizeof(line), v1);
      ui_str_cat(line, sizeof(line), " (phi=");
      ui_str_cat(line, sizeof(line), v2);
      ui_str_cat(line, sizeof(line), " d)");
      draw_kv_row(y, "Facteur k", line, st.src_k, COL_TEXT);
      y += 26;

      bool ok_edf = (st.k >= 0.93);
      eadk_color_t bg = ok_edf ? COL_OK_BG : COL_ERR_BG;
      eadk_color_t fg = ok_edf ? COL_OK : COL_ERR;
      ui_draw_box(8, y, 304, 24, bg, fg);
      if (ok_edf) {
        ui_draw_text("Norme EDF (>= 0.93) : CONFORME", 16, (uint16_t)(y + 5), false, fg, bg);
      } else {
        ui_draw_text("Norme EDF (< 0.93) : NON CONFORME", 16, (uint16_t)(y + 5), false, fg, bg);
      }
    }

    ui_draw_footer("OK:nouveau | BACK:modifier | HOME:quit");
    for (;;) {
      ui_key_event_t ev = ui_wait_key(NULL);
      if (ev == UI_KEY_HOME) return;
      if (ev == UI_KEY_BACK) break;
      if (ev == UI_KEY_OK) {
        for (int i = 0; i < 5; i++) fields[i].buf[0] = '\0';
        break;
      }
    }
  }
}

void screen_oscillo_solver(void) {
  ui_field_t fields[6] = {
    {"Div vert (Umax)", "div", "", false},
    {"Echelle V", "mV/d", "", false},
    {"Div horiz (T)", "div", "", false},
    {"Echelle temps", "ms/d", "", false},
    {"Decalage t1", "div", "0", true},
    {"Sonde (0=non)", "mV/A", "0", false}
  };

  for (;;) {
    bool go = ui_run_form("Oscilloscope & Sonde",
                          "5V/div=5000 mV/d | Ex9 sonde=100 mV/A",
                          fields, 6, "ANALYSER SIGNAL");
    if (!go || g_should_exit) return;

    double dv = 0, smv = 0, dt = 0, sms = 0, dt1 = 0, probe = 0;
    ui_parse_double(fields[0].buf, &dv);
    ui_parse_double(fields[1].buf, &smv);
    ui_parse_double(fields[2].buf, &dt);
    ui_parse_double(fields[3].buf, &sms);
    ui_parse_double(fields[4].buf, &dt1);
    ui_parse_double(fields[5].buf, &probe);

    oscillo_result_t res;
    phys_solve_oscillo(dv, smv, dt, sms, dt1, probe, &res);

    if (res.error) {
      ui_clear(COL_BG);
      ui_draw_header("Oscilloscope", "ERREUR");
      ui_draw_box(16, 80, 288, 56, COL_ERR_BG, COL_ERR);
      ui_draw_text("Saisie incomplete :", 26, 90, true, COL_ERR, COL_ERR_BG);
      ui_draw_text(res.err_msg, 26, 114, false, COL_TEXT, COL_ERR_BG);
      ui_draw_footer("OK ou BACK : revenir a la saisie");
      ui_key_event_t ev = ui_wait_key(NULL);
      if (ev == UI_KEY_HOME) return;
      continue;
    }

    int page = 0;
    for (;;) {
      ui_clear(COL_BG);
      ui_draw_header("Resultats Oscillo", (page == 0) ? "P.1/2" : "P.2/2");

      char a[24], b[24], line[64];
      uint16_t y = 34;

      if (page == 0) {
        ui_fmt_num(a, sizeof(a), res.Umax_mV, 1);
        ui_fmt_num(b, sizeof(b), res.Umax_V, 3);
        ui_str_reset(line, sizeof(line));
        ui_str_cat(line, sizeof(line), a);
        ui_str_cat(line, sizeof(line), " mV (");
        ui_str_cat(line, sizeof(line), b);
        ui_str_cat(line, sizeof(line), " V)");
        draw_kv_row(y, "Umax", line, "div x Ech", COL_HEADER);
        y += 25;

        ui_fmt_num(a, sizeof(a), res.Ueff_mV, 1);
        ui_fmt_num(b, sizeof(b), res.Ueff_V, 3);
        ui_str_reset(line, sizeof(line));
        ui_str_cat(line, sizeof(line), a);
        ui_str_cat(line, sizeof(line), " mV (");
        ui_str_cat(line, sizeof(line), b);
        ui_str_cat(line, sizeof(line), " V)");
        draw_kv_row(y, "U eff", line, "Umax/V2", COL_HEADER);
        y += 25;

        ui_fmt_num(a, sizeof(a), res.T_ms, 3);
        ui_fmt_sci(b, sizeof(b), res.T_s);
        ui_str_reset(line, sizeof(line));
        ui_str_cat(line, sizeof(line), a);
        ui_str_cat(line, sizeof(line), " ms (");
        ui_str_cat(line, sizeof(line), b);
        ui_str_cat(line, sizeof(line), "s)");
        draw_kv_row(y, "Periode T", line, "div x ms", COL_TEXT);
        y += 25;

        ui_fmt_num(a, sizeof(a), res.f_Hz, 2);
        ui_str_reset(line, sizeof(line));
        ui_str_cat(line, sizeof(line), a);
        ui_str_cat(line, sizeof(line), " Hz");
        draw_kv_row(y, "Freq f", line, "1 / T(s)", COL_OK);
        y += 25;

        ui_fmt_num(a, sizeof(a), res.omega, 1);
        ui_str_reset(line, sizeof(line));
        ui_str_cat(line, sizeof(line), a);
        ui_str_cat(line, sizeof(line), " rad/s");
        draw_kv_row(y, "Puls. w", line, "2*pi*f", COL_TEXT);
        y += 25;

        if (res.has_probe) {
          ui_fmt_num(a, sizeof(a), res.Imax_A, 3);
          ui_fmt_num(b, sizeof(b), res.Ieff_A, 3);
          ui_str_reset(line, sizeof(line));
          ui_str_cat(line, sizeof(line), "Imax=");
          ui_str_cat(line, sizeof(line), a);
          ui_str_cat(line, sizeof(line), "A | I=");
          ui_str_cat(line, sizeof(line), b);
          ui_str_cat(line, sizeof(line), "A");
          ui_draw_box(8, y, 304, 24, COL_OK_BG, COL_OK);
          ui_draw_text("Sonde:", 14, (uint16_t)(y + 5), false, COL_OK, COL_OK_BG);
          ui_draw_text(line, 66, (uint16_t)(y + 5), false, COL_TEXT, COL_OK_BG);
        } else {
          ui_fmt_num(a, sizeof(a), res.phi_rad, 3);
          ui_str_reset(line, sizeof(line));
          ui_str_cat(line, sizeof(line), a);
          ui_str_cat(line, sizeof(line), " rad");
          draw_kv_row(y, "Phase phi", line, "-2pi*t1/T", COL_TEXT);
        }
      } else {
        ui_fmt_num(a, sizeof(a), res.t1_ms, 3);
        ui_str_reset(line, sizeof(line));
        ui_str_cat(line, sizeof(line), a);
        ui_str_cat(line, sizeof(line), " ms");
        draw_kv_row(y, "Instant t1", line, "div x ms", COL_TEXT);
        y += 26;

        ui_fmt_num(a, sizeof(a), res.phi_rad, 3);
        ui_str_reset(line, sizeof(line));
        ui_str_cat(line, sizeof(line), a);
        ui_str_cat(line, sizeof(line), " rad");
        draw_kv_row(y, "Phase phi", line, "-2pi*t1/T", COL_HEADER);
        y += 30;

        ui_draw_box(8, y, 304, 52, COL_CARD, COL_HEADER);
        ui_draw_text("u(t) = Umax * sin(w * t + phi) :", 14, (uint16_t)(y + 6), false, COL_HEADER, COL_CARD);

        char su[20], sw[20], sp[20];
        ui_fmt_num(su, sizeof(su), res.Umax_V, 3);
        ui_fmt_num(sw, sizeof(sw), res.omega, 1);
        ui_fmt_num(sp, sizeof(sp), my_fabs(res.phi_rad), 2);
        ui_str_reset(line, sizeof(line));
        ui_str_cat(line, sizeof(line), "u(t) = ");
        ui_str_cat(line, sizeof(line), su);
        ui_str_cat(line, sizeof(line), "*sin(");
        ui_str_cat(line, sizeof(line), sw);
        ui_str_cat(line, sizeof(line), "*t");
        if (my_fabs(res.phi_rad) >= 0.005) {
          ui_str_cat(line, sizeof(line), (res.phi_rad >= 0.0) ? " + " : " - ");
          ui_str_cat(line, sizeof(line), sp);
        }
        ui_str_cat_char(line, sizeof(line), ')');
        ui_draw_text(line, 14, (uint16_t)(y + 28), false, COL_TEXT, COL_CARD);
        y += 60;

        if (res.has_probe) {
          ui_draw_box(8, y, 304, 38, COL_OK_BG, COL_OK);
          ui_fmt_num(a, sizeof(a), res.Imax_A, 3);
          ui_fmt_num(b, sizeof(b), res.Ieff_A, 3);
          ui_draw_text("Sonde courant (I = U / sensibilite):", 14, (uint16_t)(y + 4), false, COL_OK, COL_OK_BG);
          ui_str_reset(line, sizeof(line));
          ui_str_cat(line, sizeof(line), "Imax = ");
          ui_str_cat(line, sizeof(line), a);
          ui_str_cat(line, sizeof(line), " A  |  I eff = ");
          ui_str_cat(line, sizeof(line), b);
          ui_str_cat(line, sizeof(line), " A");
          ui_draw_text(line, 14, (uint16_t)(y + 20), false, COL_TEXT, COL_OK_BG);
        }
      }

      ui_draw_footer("G/D:page 1-2 | BACK:modifier | HOME:quit");
      ui_key_event_t ev = ui_wait_key(NULL);
      if (ev == UI_KEY_HOME) return;
      if (ev == UI_KEY_BACK) break;
      if (ev == UI_KEY_LEFT || ev == UI_KEY_RIGHT || ev == UI_KEY_OK) {
        page = 1 - page;
      }
    }
  }
}

void screen_max_eff_converter(void) {
  bool max_to_eff = true;
  char buf[16] = "";

  for (;;) {
    ui_clear(COL_BG);
    ui_draw_header("Max <-> Efficace", "V2=1.414");

    ui_draw_box(8, 36, 148, 26, max_to_eff ? COL_HEADER : COL_CARD, COL_HEADER);
    ui_draw_text("Max -> Eff (/V2)", 22, 42, false, max_to_eff ? COL_WHITE : COL_HEADER,
                 max_to_eff ? COL_HEADER : COL_CARD);

    ui_draw_box(164, 36, 148, 26, !max_to_eff ? COL_HEADER : COL_CARD, COL_HEADER);
    ui_draw_text("Eff -> Max (xV2)", 178, 42, false, !max_to_eff ? COL_WHITE : COL_HEADER,
                 !max_to_eff ? COL_HEADER : COL_CARD);

    ui_draw_box(8, 72, 304, 34, COL_SELECT_BG, COL_SELECT_BD);
    ui_draw_text(max_to_eff ? "Valeur Max (Umax/Imax):" : "Valeur Eff (U ou I)  :",
                 14, 82, false, COL_TEXT, COL_SELECT_BG);
    char disp[24];
    ui_str_reset(disp, sizeof(disp));
    ui_str_cat(disp, sizeof(disp), buf);
    ui_str_cat_char(disp, sizeof(disp), '_');
    ui_draw_text(disp, 186, 80, true, COL_SELECT_BD, COL_SELECT_BG);

    double val = 0.0;
    if (ui_parse_double(buf, &val) && val >= 0.0) {
      double res = max_to_eff ? (val / SQRT2) : (val * SQRT2);
      char sres[24], smilli[24];
      ui_fmt_num(sres, sizeof(sres), res, 3);
      ui_fmt_num(smilli, sizeof(smilli), res / 1000.0, 5);

      ui_draw_box(8, 118, 304, 88, COL_CARD, COL_OK);
      ui_draw_text(max_to_eff ? "Valeur efficace (= Max / sqrt(2)) :" : "Valeur maximale (= Eff * sqrt(2)) :",
                   16, 126, false, COL_MUTED, COL_CARD);

      char big[40];
      ui_str_reset(big, sizeof(big));
      ui_str_cat(big, sizeof(big), "= ");
      ui_str_cat(big, sizeof(big), sres);
      ui_draw_text(big, 16, 146, true, COL_OK, COL_CARD);

      char sub[64];
      ui_str_reset(sub, sizeof(sub));
      ui_str_cat(sub, sizeof(sub), "Si mA/mV -> ");
      ui_str_cat(sub, sizeof(sub), smilli);
      ui_str_cat(sub, sizeof(sub), " A ou V");
      ui_draw_text(sub, 16, 174, false, COL_TEXT, COL_CARD);
      ui_draw_text("Ex prise: 230 V eff <-> 325.3 V max", 16, 190, false, COL_MUTED, COL_CARD);
    } else {
      ui_draw_box(8, 118, 304, 88, COL_CARD_ALT, COL_BORDER);
      ui_draw_text("Tape un nombre pour convertir direct !", 20, 142, false, COL_MUTED, COL_CARD_ALT);
      ui_draw_text("Ex17: 325V->230V | 60mA->42.4mA", 16, 166, false, COL_MUTED, COL_CARD_ALT);
    }

    ui_draw_footer("G/D:mode | 0-9 . | DEL:eff | BACK:menu");

    char ch = '\0';
    ui_key_event_t ev = ui_wait_key(&ch);
    if (ev == UI_KEY_HOME || ev == UI_KEY_BACK) return;
    if (ev == UI_KEY_LEFT || ev == UI_KEY_RIGHT || ev == UI_KEY_OK) {
      max_to_eff = !max_to_eff;
    } else if (ev == UI_KEY_DEL) {
      size_t len = 0;
      while (buf[len] != '\0') len++;
      if (len > 0) buf[len - 1] = '\0';
    } else if (ev == UI_KEY_CLEAR) {
      buf[0] = '\0';
    } else if (ev == UI_KEY_CHAR) {
      size_t len = 0;
      bool has_dot = false;
      while (buf[len] != '\0') {
        if (buf[len] == '.') has_dot = true;
        len++;
      }
      if (len < 10) {
        if (ch == '.' && !has_dot) {
          if (len == 0) buf[len++] = '0';
          buf[len++] = '.';
          buf[len] = '\0';
        } else if (ch >= '0' && ch <= '9') {
          buf[len++] = ch;
          buf[len] = '\0';
        }
      }
    }
  }
}

void screen_group_elec_solver(void) {
  ui_field_t fields[5] = {
    {"Nb appareils (N)", "", "1", false},
    {"Puiss 1 app (P1)", "W", "", false},
    {"Autre puiss (P2)", "W", "0", false},
    {"Facteur k global", "", "0.91", false},
    {"Tension U (opt.)", "V", "230", false}
  };

  for (;;) {
    bool go = ui_run_form("Groupe Electrogene",
                          "Ex 17: Ptot = N*P1 + P2 puis S = Ptot/k",
                          fields, 5, "DIMENSIONNER");
    if (!go || g_should_exit) return;

    double n = 0, p1 = 0, p2 = 0, k = 0, u = 0;
    ui_parse_double(fields[0].buf, &n);
    ui_parse_double(fields[1].buf, &p1);
    ui_parse_double(fields[2].buf, &p2);
    ui_parse_double(fields[3].buf, &k);
    bool has_u = ui_parse_double(fields[4].buf, &u) && u > 0.0;

    ui_clear(COL_BG);
    ui_draw_header("Dimensionnement", "EX 17");

    if (k <= 0.0 || k > 1.0001 || (n * p1 + p2) <= 0.0) {
      ui_draw_box(16, 80, 288, 56, COL_ERR_BG, COL_ERR);
      ui_draw_text("Valeurs invalides :", 26, 90, true, COL_ERR, COL_ERR_BG);
      ui_draw_text("Verifier Ptot > 0 et 0 < k <= 1", 26, 114, false, COL_TEXT, COL_ERR_BG);
      ui_draw_footer("OK ou BACK : modifier");
      ui_key_event_t ev = ui_wait_key(NULL);
      if (ev == UI_KEY_HOME) return;
      continue;
    }

    double ptot = n * p1 + p2;
    double s_min = ptot / k;
    double i_tot = has_u ? (s_min / u) : 0.0;

    char a[24], b[24], line[64];
    uint16_t y = 38;

    ui_fmt_num(a, sizeof(a), ptot, 2);
    ui_str_reset(line, sizeof(line));
    ui_str_cat(line, sizeof(line), a);
    ui_str_cat(line, sizeof(line), " W");
    draw_kv_row(y, "P totale", line, "N*P1+P2", COL_TEXT);
    y += 28;

    ui_fmt_num(a, sizeof(a), s_min, 2);
    ui_fmt_num(b, sizeof(b), s_min / 1000.0, 2);
    ui_str_reset(line, sizeof(line));
    ui_str_cat(line, sizeof(line), a);
    ui_str_cat(line, sizeof(line), " VA (");
    ui_str_cat(line, sizeof(line), b);
    ui_str_cat(line, sizeof(line), "k)");
    draw_kv_row(y, "S min", line, "Ptot / k", COL_HEADER);
    y += 28;

    if (has_u) {
      ui_fmt_num(a, sizeof(a), i_tot, 2);
      ui_str_reset(line, sizeof(line));
      ui_str_cat(line, sizeof(line), a);
      ui_str_cat(line, sizeof(line), " A");
      draw_kv_row(y, "Courant I", line, "S / U", COL_TEXT);
      y += 30;
    }

    ui_draw_box(8, y, 304, 46, COL_OK_BG, COL_OK);
    ui_draw_text("Choix du groupe electrogene :", 14, (uint16_t)(y + 6), false, COL_OK, COL_OK_BG);
    ui_fmt_num(a, sizeof(a), s_min, 1);
    ui_str_reset(line, sizeof(line));
    ui_str_cat(line, sizeof(line), "Prendre S_groupe >= ");
    ui_str_cat(line, sizeof(line), a);
    ui_str_cat(line, sizeof(line), " VA");
    ui_draw_text(line, 14, (uint16_t)(y + 24), false, COL_TEXT, COL_OK_BG);

    ui_draw_footer("BACK:modifier | HOME:quitter");
    ui_key_event_t ev = ui_wait_key(NULL);
    if (ev == UI_KEY_HOME) return;
  }
}
