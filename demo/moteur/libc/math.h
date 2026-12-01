/* Fonctions mathématiques utilisées par le projet, traduites en
 * instructions WebAssembly. Utilisé seulement par la démonstration. */
#ifndef DEMO_MATH_H
#define DEMO_MATH_H
#define isfinite(x) __builtin_isfinite(x)
static inline double fabs(double x) { return __builtin_fabs(x); }
static inline double ceil(double x) { return __builtin_ceil(x); }
static inline double floor(double x) { return __builtin_floor(x); }
static inline double sqrt(double x) { return __builtin_sqrt(x); }
double fmin(double a, double b);
double fmax(double a, double b);
#endif
