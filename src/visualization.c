#include "visualization.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define WINDOW_WIDTH  1280
#define WINDOW_HEIGHT 720

/* Colores */
static const SDL_Color COLOR_BACKGROUND = {18, 20, 28, 255};
static const SDL_Color COLOR_PANEL      = {27, 30, 41, 255};
static const SDL_Color COLOR_GRID       = {55, 60, 75, 255};
static const SDL_Color COLOR_AXIS       = {150, 155, 170, 255};
static const SDL_Color COLOR_TEXT       = {230, 232, 240, 255};

static const SDL_Color COLOR_REAL       = {70, 170, 255, 255};
static const SDL_Color COLOR_IMAG       = {100, 225, 150, 255};
static const SDL_Color COLOR_DENSITY    = {190, 130, 255, 255};
static const SDL_Color COLOR_POTENTIAL  = {255, 170, 70, 255};

/* Dibuja texto */
static void draw_text(
    Visualization *vis,
    const char *text,
    int x,
    int y,
    SDL_Color color
)
{
    SDL_Surface *surface = TTF_RenderUTF8_Blended(
        vis->font,
        text,
        color
    );

    if (!surface)
        return;

    SDL_Texture *texture = SDL_CreateTextureFromSurface(
        vis->renderer,
        surface
    );

    if (texture) {
        SDL_Rect destination = {
            x, y, surface->w, surface->h
        };

        SDL_RenderCopy(
            vis->renderer,
            texture,
            NULL,
            &destination
        );

        SDL_DestroyTexture(texture);
    }

    SDL_FreeSurface(surface);
}

/* Dibuja una leyenda */
static void draw_legend_item(
    Visualization *vis,
    int x,
    int y,
    SDL_Color color,
    const char *label
)
{
    SDL_SetRenderDrawColor(
        vis->renderer,
        color.r,
        color.g,
        color.b,
        color.a
    );

    SDL_RenderDrawLine(
        vis->renderer,
        x,
        y + 8,
        x + 25,
        y + 8
    );

    draw_text(
        vis,
        label,
        x + 33,
        y,
        COLOR_TEXT
    );
}

/* Configura el color de dibujo */
static void set_draw_color(
    Visualization *vis,
    SDL_Color color
)
{
    SDL_SetRenderDrawColor(
        vis->renderer,
        color.r,
        color.g,
        color.b,
        color.a
    );
}

/* Convierte un índice de la cuadrícula en una coordenada horizontal */
static int grid_to_pixel(
    size_t j,
    size_t n,
    int x,
    int width
)
{
    return x + (int)(
        (double)j / (double)(n - 1) * width
    );
}

/* Dibuja el fondo y la cuadrícula */
static void draw_graph_background(
    Visualization *vis,
    int x,
    int y,
    int width,
    int height
)
{
    SDL_Rect panel = {x, y, width, height};

    set_draw_color(vis, COLOR_PANEL);
    SDL_RenderFillRect(vis->renderer, &panel);

    set_draw_color(vis, COLOR_GRID);

    /* Líneas horizontales */
    for (int i = 0; i <= 4; i++) {
        int gy = y + i * height / 4;

        SDL_RenderDrawLine(
            vis->renderer,
            x,
            gy,
            x + width,
            gy
        );
    }

    /* Líneas verticales */
    for (int i = 0; i <= 8; i++) {
        int gx = x + i * width / 8;

        SDL_RenderDrawLine(
            vis->renderer,
            gx,
            y,
            gx,
            y + height
        );
    }

    /* Marco */
    set_draw_color(vis, COLOR_AXIS);

    SDL_Rect border = {x, y, width, height};

    SDL_RenderDrawRect(vis->renderer, &border);
}

/* Dibuja el eje horizontal y sus etiquetas */
static void draw_x_axis(
    Visualization *vis,
    int x,
    int y,
    int width
)
{
    char label[32];

    const int ticks = 4;

    for (int i = 0; i <= ticks; i++) {

        double value =
            -SIM_XMAX +
            (2.0 * SIM_XMAX * i / ticks);

        int px = x + i * width / ticks;

        snprintf(label, sizeof(label), "%.0f", value);

        SDL_SetRenderDrawColor(
            vis->renderer,
            COLOR_AXIS.r,
            COLOR_AXIS.g,
            COLOR_AXIS.b,
            COLOR_AXIS.a
        );

        SDL_RenderDrawLine(
            vis->renderer,
            px,
            y,
            px,
            y + 5
        );

        draw_text(
            vis,
            label,
            px - 10,
            y + 8,
            COLOR_TEXT
        );
    }

    draw_text(
        vis,
        "x",
        x + width / 2,
        y + 28,
        COLOR_TEXT
    );
}

/* Dibuja las etiquetas del eje vertical de la funcion de onda */
static void draw_wave_y_axis(
    Visualization *vis,
    int x,
    int y,
    int height
)
{
    char label[32];

    const double max_amplitude = 0.8;

    for (int i = 0; i <= 4; i++) {

        double value =
            max_amplitude -
            2.0 * max_amplitude * i / 4.0;

        int py = y + i * height / 4;

        snprintf(label, sizeof(label), "%.1f", value);

        draw_text(
            vis,
            label,
            x - 42,
            py - 8,
            COLOR_TEXT
        );
    }

    draw_text(
        vis,
        "Psi",
        x - 48,
        y - 25,
        COLOR_TEXT
    );
}

/* Dibuja las etiquetas del eje vertical de densidad */
static void draw_density_y_axis(
    Visualization *vis,
    int x,
    int y,
    int height,
    double max_density
)
{
    char label[32];

    for (int i = 0; i <= 4; i++) {

        double value =
            max_density * (4 - i) / 4.0;

        int py = y + i * height / 4;

        snprintf(label, sizeof(label), "%.3f", value);

        draw_text(
            vis,
            label,
            x - 55,
            py - 8,
            COLOR_TEXT
        );
    }

    draw_text(
        vis,
        "|Psi|^2",
        x - 55,
        y - 25,
        COLOR_TEXT
    );
}

/*
 * Dibuja la escala independiente del potencial.
 *
 * El valor cero se ubica en el centro de la grafica.
 * El maximo positivo y negativo se representan a una
 * distancia fija del centro.
 */
static void draw_potential_y_axis(
    Visualization *vis,
    int x,
    int y,
    int height,
    double max_potential,
    double potential_value
)
{
    char label[32];

    if (max_potential < 1e-12)
        max_potential = 0.0;

    const double offset = 0.28 * height;

    int center = y + height / 2;
    int upper = center - (int)offset;
    int lower = center + (int)offset;

    /* Etiqueta del potencial */
    draw_text(
        vis,
        "V",
        x + 8,
        y - 25,
        COLOR_POTENTIAL
    );

    /* Valor cero */
    draw_text(
        vis,
        "0",
        x + 8,
        center - 8,
        COLOR_POTENTIAL
    );

    if (potential_value > 0.0) {

        snprintf(
            label,
            sizeof(label),
            "+%.2f",
            max_potential
        );

        draw_text(
            vis,
            label,
            x + 8,
            upper - 8,
            COLOR_POTENTIAL
        );

    } else if (potential_value < 0.0) {

        snprintf(
            label,
            sizeof(label),
            "-%.2f",
            max_potential
        );

        draw_text(
            vis,
            label,
            x + 8,
            lower - 8,
            COLOR_POTENTIAL
        );
    }
}

/* Calcula el valor absoluto maximo del potencial */
static double get_max_potential(const Simulation *sim)
{
    double maximum = 0.0;

    for (size_t j = 0; j < sim->n; j++) {

        double value = fabs(sim->potential[j]);

        if (value > maximum)
            maximum = value;
    }

    return maximum;
}

/* Dibuja Re(Psi) o Im(Psi) */
static void draw_wave_curve(
    Visualization *vis,
    const Simulation *sim,
    int x,
    int y,
    int width,
    int height,
    bool imaginary
)
{
    const double max_amplitude = 0.8;

    for (size_t j = 0; j < sim->n; j++) {

        double value = imaginary
            ? cimag(sim->psi[j])
            : creal(sim->psi[j]);

        int px = grid_to_pixel(
            j, sim->n, x, width
        );

        int py = y + height / 2 - (int)(
            value / max_amplitude * height * 0.5
        );

        vis->points[j].x = px;
        vis->points[j].y = py;
    }

    SDL_Color color = imaginary
        ? COLOR_IMAG
        : COLOR_REAL;

    set_draw_color(vis, color);

    SDL_RenderDrawLines(
        vis->renderer,
        vis->points,
        (int)sim->n
    );
}

/* Calcula el maximo de la densidad de probabilidad */
static double get_max_density(const Simulation *sim)
{
    double maximum = 0.0;

    for (size_t j = 0; j < sim->n; j++) {

        double density = pow(cabs(sim->psi[j]), 2);

        if (density > maximum)
            maximum = density;
    }

    return maximum;
}

/* Establece una escala fija para la densidad */
void visualization_set_density_scale(
    Visualization *vis,
    const Simulation *sim
)
{
    if (!vis || !sim || !sim->psi)
        return;

    vis->density_scale = get_max_density(sim) * 1.10;
}

/* Dibuja |Psi|^2 */
static void draw_density_curve(
    Visualization *vis,
    const Simulation *sim,
    int x,
    int y,
    int width,
    int height,
    double max_density
)
{
    if (max_density < 1e-12)
        return;

    for (size_t j = 0; j < sim->n; j++) {

        double density = pow(cabs(sim->psi[j]), 2);

        int px = grid_to_pixel(
            j, sim->n, x, width
        );

        int py = y + height - (int)(
            density / max_density * height
        );

        vis->points[j].x = px;
        vis->points[j].y = py;
    }

    set_draw_color(vis, COLOR_DENSITY);

    SDL_RenderDrawLines(
        vis->renderer,
        vis->points,
        (int)sim->n
    );
}

/*
 * Dibuja el potencial como una funcion escalonada.
 * Su escala es independiente de las otras curvas.
 */
static void draw_potential_curve(
    Visualization *vis,
    const Simulation *sim,
    int x,
    int y,
    int width,
    int height,
    double max_potential
)
{
    if (max_potential < 1e-12)
        return;

    const double scale = 0.28 * height;
    const int center = y + height / 2;

    set_draw_color(vis, COLOR_POTENTIAL);

    for (size_t j = 0; j < sim->n - 1; j++) {

        double current = sim->potential[j];
        double next = sim->potential[j + 1];

        int x1 = grid_to_pixel(
            j, sim->n, x, width
        );

        int x2 = grid_to_pixel(
            j + 1, sim->n, x, width
        );

        int y1 = center - (int)(
            current / max_potential * scale
        );

        int y2 = center - (int)(
            next / max_potential * scale
        );

        /* Tramo horizontal */
        SDL_RenderDrawLine(
            vis->renderer,
            x1,
            y1,
            x2,
            y1
        );

        /* Tramo vertical en los cambios del potencial */
        if (fabs(current - next) > 1e-12) {
            SDL_RenderDrawLine(
                vis->renderer,
                x2,
                y1,
                x2,
                y2
            );
        }
    }
}

/* Inicializacion de SDL2 */
bool visualization_init(Visualization *vis)
{
    if (!vis)
        return false;

    *vis = (Visualization){0};

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(
            stderr,
            "Error al inicializar SDL: %s\n",
            SDL_GetError()
        );
        return false;
    }

    if (TTF_Init() != 0) {
        fprintf(
            stderr,
            "Error al inicializar SDL_ttf: %s\n",
            TTF_GetError()
        );

        SDL_Quit();
        return false;
    }

    vis->window = SDL_CreateWindow(
        "Ecuacion de Schrodinger 1D",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN
    );

    if (!vis->window)
        goto error;

    vis->renderer = SDL_CreateRenderer(
        vis->window,
        -1,
        SDL_RENDERER_ACCELERATED |
        SDL_RENDERER_PRESENTVSYNC
    );

    if (!vis->renderer) {
        vis->renderer = SDL_CreateRenderer(
            vis->window,
            -1,
            SDL_RENDERER_SOFTWARE
        );
    }

    if (!vis->renderer)
        goto error;

    vis->font = TTF_OpenFont(
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        15
    );

    if (!vis->font) {
        fprintf(
            stderr,
            "Error al cargar la fuente: %s\n",
            TTF_GetError()
        );
        goto error;
    }

    vis->points = malloc(
        SIM_N * sizeof(SDL_Point)
    );

    if (!vis->points)
        goto error;

    vis->running = true;
    vis->paused = false;

    return true;

error:
    visualization_destroy(vis);
    return false;
}

/* Procesamiento de eventos */
void visualization_handle_events(Visualization *vis)
{
    if (!vis)
        return;

    SDL_Event event;

    while (SDL_PollEvent(&event)) {

        if (event.type == SDL_QUIT) {
            vis->running = false;
            break;
        }

        if (event.type == SDL_KEYDOWN && !event.key.repeat) {

            SDL_Keycode key = event.key.keysym.sym;

            if (key == SDLK_ESCAPE) {
                vis->running = false;
                break;
            }

            else if (key == SDLK_SPACE) {
                vis->paused = !vis->paused;
            }

            else if (key == SDLK_r) {
                vis->restart_requested = true;
                break;
            }

            else if (key == SDLK_m) {
                vis->menu_requested = true;
                break;
            }
        }
    }
}

/* Dibuja ambas graficas */
void visualization_draw(
    Visualization *vis,
    const Simulation *sim
)
{
    if (!vis || !sim || !sim->psi)
        return;

    char information[128];

    const size_t total_steps =
        (size_t)(SIM_TOTAL_TIME / SIM_DT);

    const char *status;

    if (sim->step >= total_steps) {
        status = "FINALIZADA";
    }
    else if (vis->paused) {
        status = "PAUSADO";
    }
    else {
        status = "EJECUTANDO";
    }

    snprintf(
        information,
        sizeof(information),
        "Tiempo: %.3f | Paso: %zu | %s",
        sim->time,
        sim->step,
        status
    );

    SDL_SetWindowTitle(
        vis->window,
        information
    );

    set_draw_color(vis, COLOR_BACKGROUND);
    SDL_RenderClear(vis->renderer);

    draw_text(
        vis,
        "Evolucion temporal de la funcion de onda",
        40,
        18,
        COLOR_TEXT
    );

    /*
     * Primera grafica:
     * Funcion de onda y potencial.
     */
    const int graph_x = 110;
    const int graph_width = 1030;

    const int top_y = 125;
    const int top_height = 190;

    draw_text(
        vis,
        "Funcion de onda: Re(Psi) e Im(Psi)",
        graph_x,
        78,
        COLOR_TEXT
    );

    draw_legend_item(
        vis, 610, 78, COLOR_REAL, "Parte real"
    );

    draw_legend_item(
        vis, 770, 78, COLOR_IMAG, "Parte imaginaria"
    );

    draw_legend_item(
        vis, 970, 78, COLOR_POTENTIAL, "Potencial"
    );

    draw_graph_background(
        vis,
        graph_x,
        top_y,
        graph_width,
        top_height
    );

    draw_wave_y_axis(
        vis,
        graph_x,
        top_y,
        top_height
    );

    draw_potential_y_axis(
        vis,
        graph_x + graph_width,
        top_y,
        top_height,
        get_max_potential(sim),
        sim->potential[sim->n / 2]
    );

    draw_wave_curve(
        vis,
        sim,
        graph_x,
        top_y,
        graph_width,
        top_height,
        false
    );

    draw_wave_curve(
        vis,
        sim,
        graph_x,
        top_y,
        graph_width,
        top_height,
        true
    );

    draw_potential_curve(
        vis,
        sim,
        graph_x,
        top_y,
        graph_width,
        top_height,
        get_max_potential(sim)
    );

    draw_x_axis(
        vis,
        graph_x,
        top_y + top_height,
        graph_width
    );

    /*
     * Segunda grafica:
     * Densidad de probabilidad y potencial.
     */
    const int bottom_y = 455;
    const int bottom_height = 160;

    double max_density = vis->density_scale;

    if (max_density <= 0.0)
        max_density = get_max_density(sim) * 1.10;

    draw_text(
        vis,
        "Densidad de probabilidad: |Psi(x,t)|^2",
        graph_x,
        408,
        COLOR_TEXT
    );

    draw_legend_item(
        vis, 820, 408, COLOR_DENSITY, "Densidad"
    );

    draw_legend_item(
        vis, 1000, 408, COLOR_POTENTIAL, "Potencial"
    );

    draw_graph_background(
        vis,
        graph_x,
        bottom_y,
        graph_width,
        bottom_height
    );

    draw_density_y_axis(
        vis,
        graph_x,
        bottom_y,
        bottom_height,
        max_density
    );

    draw_potential_y_axis(
        vis,
        graph_x + graph_width,
        bottom_y,
        bottom_height,
        get_max_potential(sim),
        sim->potential[sim->n / 2]
    );

    draw_density_curve(
        vis,
        sim,
        graph_x,
        bottom_y,
        graph_width,
        bottom_height,
        max_density
    );

    draw_potential_curve(
        vis,
        sim,
        graph_x,
        bottom_y,
        graph_width,
        bottom_height,
        get_max_potential(sim)
    );

    draw_x_axis(
        vis,
        graph_x,
        bottom_y + bottom_height,
        graph_width
    );

    /* Controles */
    draw_text(
        vis,
        "ESPACIO: pausar/reanudar     R: reiniciar     M: menu     ESC: salir",
        450,
        690,
        COLOR_TEXT
    );

    SDL_RenderPresent(vis->renderer);
}

/* Liberacion de recursos */
void visualization_destroy(Visualization *vis)
{
    if (!vis)
        return;

    free(vis->points);
    vis->points = NULL;

    if (vis->font) {
        TTF_CloseFont(vis->font);
        vis->font = NULL;
    }

    if (vis->renderer) {
        SDL_DestroyRenderer(vis->renderer);
        vis->renderer = NULL;
    }

    if (vis->window) {
        SDL_DestroyWindow(vis->window);
        vis->window = NULL;
    }

    TTF_Quit();
    SDL_Quit();
}
