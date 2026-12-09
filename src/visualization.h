#ifndef VISUALIZATION_H
#define VISUALIZATION_H

#include "simulation.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <stdbool.h>

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    TTF_Font *font;

    SDL_Point *points;

    double density_scale;

    bool running;
    bool paused;

    bool restart_requested;
    bool menu_requested;
} Visualization;

/* Inicializa SDL2 y crea la ventana */
bool visualization_init(Visualization *vis);

/* Procesa los eventos de teclado y ventana */
void visualization_handle_events(Visualization *vis);

/* Dibuja el estado actual de la simulacion */
void visualization_draw(
    Visualization *vis,
    const Simulation *sim
);

/* Libera los recursos de SDL2 */
void visualization_destroy(Visualization *vis);

/* Establece la escala de densidad a partir del estado inicial */
void visualization_set_density_scale(
    Visualization *vis,
    const Simulation *sim
);

#endif
