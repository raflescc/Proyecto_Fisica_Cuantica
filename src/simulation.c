#include "simulation.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846

/* Potencial rectangular */
static double rectangular_potential(double x, double V0, double a)
{
    if (x >= -a && x <= a)
        return V0;

    return 0.0;
}

/* Construccion de las cuadrículas espacial y de momentos */
static bool initialize_grid(
    Simulation *sim,
    double V0,
    double a
)
{
    sim->n = SIM_N;
    sim->dx = 2.0 * SIM_XMAX / sim->n;
    sim->dk = 2.0 * PI / (sim->n * sim->dx);

    sim->x = malloc(sim->n * sizeof(double));
    sim->k = malloc(sim->n * sizeof(double));
    sim->potential = malloc(sim->n * sizeof(double));

    if (!sim->x || !sim->k || !sim->potential)
        return false;

    for (size_t j = 0; j < sim->n; j++) {

        sim->x[j] = -SIM_XMAX + j * sim->dx;

        /* Frecuencias positivas y negativas */
        if (j < sim->n / 2)
            sim->k[j] = j * sim->dk;
        else
            sim->k[j] = ((double)j - sim->n) * sim->dk;

        sim->potential[j] =
            rectangular_potential(sim->x[j], V0, a);
    }

    return true;
}

/* Inicializacion y normalizacion de la funcion de onda */
static void initialize_wavefunction(Simulation *sim)
{
    double norm = 0.0;

    for (size_t j = 0; j < sim->n; j++) {

        double displacement = sim->x[j] - SIM_X0;

        double envelope = exp(
            -(displacement * displacement) /
            (4.0 * SIM_SIGMA * SIM_SIGMA)
        );

        double complex phase = cexp(
            I * SIM_K0 * displacement
        );

        sim->psi[j] = envelope * phase;

        norm += pow(cabs(sim->psi[j]), 2);
    }

    norm *= sim->dx;

    double normalization = 1.0 / sqrt(norm);

    for (size_t j = 0; j < sim->n; j++)
        sim->psi[j] *= normalization;
}

/* Construccion de los operadores de evolucion */
static void initialize_operators(Simulation *sim)
{
    for (size_t j = 0; j < sim->n; j++) {

        double V = sim->potential[j];
        double k = sim->k[j];

        /*
         * Unidades naturales:
         * hbar = 1
         * m = 1
         *
         * Operador potencial:
         * exp(-i V dt / 2)
         *
         * Operador cinetico:
         * exp(-i k^2 dt / 2)
         */

        sim->potential_operator[j] =
            cexp(-I * V * sim->dt / 2.0);

        sim->kinetic_operator[j] =
            cexp(-I * k * k * sim->dt / 2.0);
    }
}

/* Transformada de Fourier unitaria */
static void apply_fft(Simulation *sim, bool inverse)
{
    if (inverse)
        fftw_execute(sim->backward);
    else
        fftw_execute(sim->forward);

    double scale = 1.0 / sqrt((double)sim->n);

    for (size_t j = 0; j < sim->n; j++)
        sim->psi[j] = sim->work[j] * scale;
}

/* Inicializacion general */
bool simulation_init(
    Simulation *sim,
    double V0,
    double a
)
{
    if (!sim || !isfinite(V0) || !isfinite(a) ||
        a <= 0.0 || a >= 10.0)
        return false;

    memset(sim, 0, sizeof(*sim));

    sim->dt = SIM_DT;
    sim->time = 0.0;
    sim->step = 0;

    if (!initialize_grid(sim, V0, a))
        goto error;

    sim->psi = fftw_malloc(
        sim->n * sizeof(fftw_complex)
    );

    sim->work = fftw_malloc(
        sim->n * sizeof(fftw_complex)
    );

    sim->potential_operator = fftw_malloc(
        sim->n * sizeof(fftw_complex)
    );

    sim->kinetic_operator = fftw_malloc(
        sim->n * sizeof(fftw_complex)
    );

    if (!sim->psi || !sim->work ||
        !sim->potential_operator ||
        !sim->kinetic_operator)
        goto error;

    sim->forward = fftw_plan_dft_1d(
        (int)sim->n,
        (fftw_complex *)sim->psi,
        (fftw_complex *)sim->work,
        FFTW_FORWARD,
        FFTW_ESTIMATE
    );

    sim->backward = fftw_plan_dft_1d(
        (int)sim->n,
        (fftw_complex *)sim->psi,
        (fftw_complex *)sim->work,
        FFTW_BACKWARD,
        FFTW_ESTIMATE
    );

    if (!sim->forward || !sim->backward)
        goto error;

    initialize_operators(sim);
    initialize_wavefunction(sim);

    return true;

error:
    simulation_destroy(sim);
    return false;
}

/* Un paso del metodo del operador dividido */
void simulation_step(Simulation *sim)
{
    if (!sim || !sim->psi)
        return;

    /* 1. Medio paso del operador potencial */
    for (size_t j = 0; j < sim->n; j++)
        sim->psi[j] *= sim->potential_operator[j];

    /* 2. Transformada de Fourier */
    apply_fft(sim, false);

    /* 3. Paso completo del operador cinetico */
    for (size_t j = 0; j < sim->n; j++)
        sim->psi[j] *= sim->kinetic_operator[j];

    /* 4. Transformada inversa */
    apply_fft(sim, true);

    /* 5. Segundo medio paso del operador potencial */
    for (size_t j = 0; j < sim->n; j++)
        sim->psi[j] *= sim->potential_operator[j];

    sim->step++;
    sim->time += sim->dt;
}

/* Probabilidad total: integral de |psi|^2 */
double simulation_norm(const Simulation *sim)
{
    if (!sim || !sim->psi)
        return 0.0;

    double norm = 0.0;

    for (size_t j = 0; j < sim->n; j++)
        norm += pow(cabs(sim->psi[j]), 2);

    return norm * sim->dx;
}

/* Liberacion de recursos */
void simulation_destroy(Simulation *sim)
{
    if (!sim)
        return;

    if (sim->forward)
        fftw_destroy_plan(sim->forward);

    if (sim->backward)
        fftw_destroy_plan(sim->backward);

    free(sim->x);
    free(sim->k);
    free(sim->potential);

    fftw_free(sim->psi);
    fftw_free(sim->work);
    fftw_free(sim->potential_operator);
    fftw_free(sim->kinetic_operator);

    memset(sim, 0, sizeof(*sim));
}
