#include "simulation.h"
#include "visualization.h"
#include "menu.h"

#include <stdio.h>
#include <stdlib.h>

#define STEPS_PER_FRAME 20

int main(void)
{
    Visualization vis = {0};

    /* Inicializar la interfaz */
    if (!visualization_init(&vis)) {
        fprintf(stderr, "Error al inicializar la interfaz.\n");
        return EXIT_FAILURE;
    }

    /* Obtener los parametros desde el menu */
    double V0;
    double a;

    if (!menu_configure(&vis, &V0, &a)) {
        visualization_destroy(&vis);
        return EXIT_SUCCESS;
    }

    /* Inicializar la simulacion */
    Simulation sim = {0};

    if (!simulation_init(&sim, V0, a)) {
        fprintf(stderr, "Error al inicializar la simulacion.\n");

        visualization_destroy(&vis);
        fftw_cleanup();

        return EXIT_FAILURE;
    }

    const size_t total_steps =
        (size_t)(SIM_TOTAL_TIME / SIM_DT);

    printf("Simulacion iniciada\n");
    printf("V0: %.4f\n", V0);
    printf("a:  %.4f\n", a);

    printf(
        "Probabilidad inicial: %.12f\n",
        simulation_norm(&sim)
    );

    /* Bucle principal */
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

    printf(
        "Probabilidad final: %.12f\n",
        simulation_norm(&sim)
    );

    /* Liberar recursos */
    simulation_destroy(&sim);
    visualization_destroy(&vis);

    fftw_cleanup();

    return EXIT_SUCCESS;
}
