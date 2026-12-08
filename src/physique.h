#ifndef PHYSIQUE_H
#define PHYSIQUE_H

#include <stdbool.h>

typedef struct {
  bool has_U, has_I, has_S, has_P, has_k;
  double U, I, S, P, k;
  double phi_rad, phi_deg;
  bool has_phi;
  const char *src_U;
  const char *src_I;
  const char *src_S;
  const char *src_P;
  const char *src_k;
  bool error;
  const char *err_msg;
} power_state_t;

typedef struct {
  double Umax_mV;
  double Umax_V;
  double Ueff_mV;
  double Ueff_V;
  bool has_probe;
  double Imax_A;
  double Ieff_A;
  double T_ms;
  double T_s;
  double f_Hz;
  double omega;
  double t1_ms;
  double phi_rad;
  bool error;
  const char *err_msg;
} oscillo_result_t;

// Pure calculation functions (easily testable)
void phys_solve_power(power_state_t *st);
void phys_solve_oscillo(double div_v, double scale_mv, double div_t, double scale_ms,
                        double div_t1, double probe_mv_per_a, oscillo_result_t *res);

// Interactive screens
void screen_power_solver(void);
void screen_oscillo_solver(void);
void screen_max_eff_converter(void);
void screen_group_elec_solver(void);

#endif
