#ifndef SIMULATION_H
#define SIMULATION_H

#include <complex.h>
#include <fftw3.h>
#include <stdbool.h>
#include <stddef.h>

/* Configuracion numerica */
#define SIM_N 2048
#define SIM_XMAX 24.0
#define SIM_DT 0.001
#define SIM_TOTAL_TIME 8.0

/* Condicion inicial */
#define SIM_SIGMA 1.0
#define SIM_X0 (-12.0)
#define SIM_K0 2.5

typedef struct {
    size_t n;

    double dx;
    double dk;
    double dt;
    double time;

    double *x;
    double *k;
    double *potential;

    double complex *psi;
    double complex *potential_operator;
    double complex *kinetic_operator;
    double complex *work;

    fftw_plan forward;
    fftw_plan backward;

    size_t step;
} Simulation;

/* Inicializa la simulacion con V0 y a */
bool simulation_init(Simulation *sim, double V0, double a);

/* Ejecuta un paso temporal */
void simulation_step(Simulation *sim);

/* Calcula la probabilidad total */
double simulation_norm(const Simulation *sim);

/* Libera los recursos utilizados */
void simulation_destroy(Simulation *sim);

#endif
