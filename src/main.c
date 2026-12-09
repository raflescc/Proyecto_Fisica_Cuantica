#include "simulation.h"
#include "visualization.h"
#include "menu.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define STEPS_PER_FRAME 20

int main(void)
{
    Visualization vis = {0};

    /* Inicializar la interfaz */
    if (!visualization_init(&vis)) {
        fprintf(stderr, "Error al inicializar la interfaz.\n");
        return EXIT_FAILURE;
    }

    /* Valores iniciales del menu */
    double V0 = 5.0;
    double a = 5.0;

    int exit_status = EXIT_SUCCESS;

    /*
     * Bucle principal:
     * permite configurar y ejecutar varias simulaciones.
     */
    while (vis.running) {

        /* Obtener los parametros desde el menu */
        if (!menu_configure(&vis, &V0, &a))
            break;

        /* Crear una nueva simulacion */
        Simulation sim = {0};

        if (!simulation_init(&sim, V0, a)) {
            fprintf(
                stderr,
                "Error al inicializar la simulacion.\n"
            );

            simulation_destroy(&sim);

            exit_status = EXIT_FAILURE;
            break;
        }
        
        visualization_set_density_scale(&vis, &sim);

        const size_t total_steps =
            (size_t)(SIM_TOTAL_TIME / SIM_DT);

        printf("\nSimulacion iniciada\n");
        printf("V0: %.4f\n", V0);
        printf("a:  %.4f\n", a);

        double initial_norm = simulation_norm(&sim);
        size_t last_norm_report = 0;

        printf(
            "Probabilidad inicial: %.12f\n",
            initial_norm
        );

        vis.paused = false;
        vis.restart_requested = false;
        vis.menu_requested = false;

        bool return_to_menu = false;

        /* Bucle de ejecucion de la simulacion */
        while (vis.running && !return_to_menu) {

            visualization_handle_events(&vis);

            if (!vis.running)
                break;

            /* Regresar al menu */
            if (vis.menu_requested) {
                return_to_menu = true;
                break;
            }

            /* Reiniciar la simulacion */
            if (vis.restart_requested) {

                printf("\nReiniciando simulacion...\n");

                simulation_destroy(&sim);
                sim = (Simulation){0};

                if (!simulation_init(&sim, V0, a)) {
                    fprintf(
                        stderr,
                        "Error al reiniciar la simulacion.\n"
                    );

                    simulation_destroy(&sim);

                    exit_status = EXIT_FAILURE;
                    vis.running = false;
                    break;
                }
                
                visualization_set_density_scale(&vis, &sim);
                
                /* Restablecer la comprobacion de probabilidad */
                initial_norm = simulation_norm(&sim);
                last_norm_report = 0;

                vis.paused = false;
                vis.restart_requested = false;

                printf(
                    "Probabilidad inicial: %.12f\n",
                    simulation_norm(&sim)
                );

                continue;
            }

            /* Avanzar la simulacion */
            if (!vis.paused && sim.step < total_steps) {

                for (int i = 0; i < STEPS_PER_FRAME; i++) {

                    if (sim.step >= total_steps)
                        break;

                    simulation_step(&sim);
                }
            }
            
            /* Comprobacion periodica de la probabilidad */
            if (
                sim.step - last_norm_report >= 1000 ||
                (sim.step == total_steps && last_norm_report != total_steps)
            ) {
                double current_norm = simulation_norm(&sim);

                printf(
                    "t = %.3f | P(t) = %.12f | Error = %.3e\n",
                    sim.time,
                    current_norm,
                    fabs(current_norm - initial_norm)
                );

                fflush(stdout);

                last_norm_report = sim.step;
            }

            /* Actualizar las graficas */
            visualization_draw(&vis, &sim);

            SDL_Delay(16);
        }

        /* Mostrar el estado de la ejecucion */
        if (sim.step >= total_steps) {
            printf("\nSimulacion finalizada.\n");
        }
        else {
            printf("\nSimulacion interrumpida.\n");
        }

        printf(
            "Tiempo alcanzado: %.3f\n",
            sim.time
        );

        printf(
            "Probabilidad final: %.12f\n",
            simulation_norm(&sim)
        );

        /* Liberar los recursos de la simulacion */
        simulation_destroy(&sim);

        /*
         * Si se solicito regresar al menu,
         * el bucle exterior volvera a mostrarlo.
         */
    }

    /* Liberar los recursos de SDL2 */
    visualization_destroy(&vis);

    fftw_cleanup();

    return exit_status;
}
