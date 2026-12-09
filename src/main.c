#include "simulation.h"
#include "visualization.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define STEPS_PER_FRAME 20

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Uso: %s V0 a\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *end_V0;
    char *end_a;

    double V0 = strtod(argv[1], &end_V0);
    double a = strtod(argv[2], &end_a);

    if (*end_V0 != '\0' || *end_a != '\0' ||
        !isfinite(V0) || !isfinite(a)) {

        fprintf(stderr, "Error: parametros numericos no validos.\n");
        return EXIT_FAILURE;
    }

    Simulation sim = {0};

    if (!simulation_init(&sim, V0, a)) {
        fprintf(stderr, "Error al inicializar la simulacion.\n");
        return EXIT_FAILURE;
    }

    Visualization vis = {0};

    if (!visualization_init(&vis)) {
        simulation_destroy(&sim);
        fftw_cleanup();
        return EXIT_FAILURE;
    }

    const size_t total_steps =
        (size_t)(SIM_TOTAL_TIME / SIM_DT);

    printf("Simulacion iniciada\n");
    printf("V0: %.4f\n", V0);
    printf("a:  %.4f\n", a);
    printf("Probabilidad inicial: %.12f\n",
           simulation_norm(&sim));

    while (vis.running) {

        visualization_handle_events(&vis);

        if (!vis.running)
            break;

        if (!vis.paused && sim.step < total_steps) {

            for (int i = 0; i < STEPS_PER_FRAME; i++) {

                if (sim.step >= total_steps)
                    break;

                simulation_step(&sim);
            }
        }

        visualization_draw(&vis, &sim);

        SDL_Delay(16);
    }

    printf("\nSimulacion finalizada.\n");
    printf("Tiempo alcanzado: %.3f\n", sim.time);
    printf("Probabilidad final: %.12f\n",
           simulation_norm(&sim));

    visualization_destroy(&vis);
    simulation_destroy(&sim);

    fftw_cleanup();

    return EXIT_SUCCESS;
}
