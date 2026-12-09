#include "menu.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_SIZE 32

#define WINDOW_WIDTH  1280
#define WINDOW_HEIGHT 720

static const SDL_Color COLOR_BACKGROUND = {18, 20, 28, 255};
static const SDL_Color COLOR_PANEL      = {27, 30, 41, 255};
static const SDL_Color COLOR_BORDER     = {90, 100, 125, 255};
static const SDL_Color COLOR_ACTIVE     = {70, 170, 255, 255};
static const SDL_Color COLOR_TEXT       = {230, 232, 240, 255};
static const SDL_Color COLOR_HINT       = {155, 165, 185, 255};
static const SDL_Color COLOR_ERROR      = {255, 120, 110, 255};

/* Dibuja texto */
static void menu_draw_text(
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
            x,
            y,
            surface->w,
            surface->h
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

/* Dibuja un campo de entrada */
static void menu_draw_input(
    Visualization *vis,
    const char *label,
    const char *value,
    int y,
    bool active
)
{
    const int box_x = 440;
    const int box_y = y;
    const int box_width = 400;
    const int box_height = 55;

    menu_draw_text(
        vis,
        label,
        box_x,
        box_y - 30,
        COLOR_TEXT
    );

    SDL_Rect box = {
        box_x,
        box_y,
        box_width,
        box_height
    };

    if (active) {
        SDL_SetRenderDrawColor(
            vis->renderer,
            COLOR_ACTIVE.r,
            COLOR_ACTIVE.g,
            COLOR_ACTIVE.b,
            COLOR_ACTIVE.a
        );
    } else {
        SDL_SetRenderDrawColor(
            vis->renderer,
            COLOR_BORDER.r,
            COLOR_BORDER.g,
            COLOR_BORDER.b,
            COLOR_BORDER.a
        );
    }

    SDL_RenderDrawRect(vis->renderer, &box);

    menu_draw_text(
        vis,
        value,
        box_x + 15,
        box_y + 16,
        COLOR_TEXT
    );
}

/* Agrega un caracter valido al campo seleccionado */
static void menu_append_character(
    char *buffer,
    const char *input
)
{
    size_t length = strlen(buffer);

    for (size_t i = 0; input[i] != '\0'; i++) {

        char c = input[i];

        if (length >= INPUT_SIZE - 1)
            break;

        if (isdigit((unsigned char)c)) {
            buffer[length++] = c;
            buffer[length] = '\0';
        }
        else if (c == '-' && length == 0) {
            buffer[length++] = c;
            buffer[length] = '\0';
        }
        else if (c == '.' && strchr(buffer, '.') == NULL) {
            buffer[length++] = c;
            buffer[length] = '\0';
        }
    }
}

/* Comprueba que una cadena represente un numero finito */
static bool menu_parse_number(
    const char *text,
    double *value
)
{
    if (!text || !value || text[0] == '\0')
        return false;

    char *end;

    double number = strtod(text, &end);

    if (*end != '\0' || !isfinite(number))
        return false;

    *value = number;

    return true;
}

/* Dibuja la pantalla de configuracion */
static void menu_draw(
    Visualization *vis,
    const char *V0_text,
    const char *a_text,
    int active_field,
    const char *message
)
{
    SDL_SetRenderDrawColor(
        vis->renderer,
        COLOR_BACKGROUND.r,
        COLOR_BACKGROUND.g,
        COLOR_BACKGROUND.b,
        COLOR_BACKGROUND.a
    );

    SDL_RenderClear(vis->renderer);

    menu_draw_text(
        vis,
        "Ecuacion de Schrodinger 1D",
        440,
        115,
        COLOR_TEXT
    );

    menu_draw_text(
        vis,
        "Configuracion de la simulacion",
        440,
        165,
        COLOR_HINT
    );

    menu_draw_input(
        vis,
        "V0: altura de la barrera o profundidad del pozo",
        V0_text,
        270,
        active_field == 0
    );

    menu_draw_input(
        vis,
        "a: semiancho del potencial",
        a_text,
        385,
        active_field == 1
    );

    menu_draw_text(
        vis,
        "V0 positivo: barrera | V0 negativo: pozo | V0 = 0: particula libre",
        300,
        485,
        COLOR_HINT
    );

    if (message && message[0] != '\0') {
        menu_draw_text(
            vis,
            message,
            440,
            535,
            COLOR_ERROR
        );
    }

    menu_draw_text(
        vis,
        "TAB: cambiar campo     ENTER: iniciar     ESC: salir",
        365,
        640,
        COLOR_TEXT
    );

    SDL_RenderPresent(vis->renderer);
}

/* Menu principal de configuracion */
bool menu_configure(
    Visualization *vis,
    double *V0,
    double *a
)
{
    if (!vis || !V0 || !a)
        return false;

    char V0_text[INPUT_SIZE];
    char a_text[INPUT_SIZE];

    snprintf(
        V0_text,
        sizeof(V0_text),
        "%.6g",
        isfinite(*V0) ? *V0 : 5.0
    );

    snprintf(
        a_text,
        sizeof(a_text),
        "%.6g",
        isfinite(*a) ? *a : 5.0
    );

    char message[128] = "";

    int active_field = 0;

    bool running = true;
    bool accepted = false;

    SDL_StartTextInput();

    while (running && !accepted) {

        SDL_Event event;

        while (SDL_PollEvent(&event)) {

            if (event.type == SDL_QUIT) {
                running = false;
                break;
            }

            if (event.type == SDL_TEXTINPUT) {

                if (active_field == 0) {
                    menu_append_character(
                        V0_text,
                        event.text.text
                    );
                } else {
                    menu_append_character(
                        a_text,
                        event.text.text
                    );
                }

                message[0] = '\0';
            }

            if (event.type == SDL_KEYDOWN) {

                SDL_Keycode key = event.key.keysym.sym;

                if (key == SDLK_ESCAPE) {
                    running = false;
                }

                else if (key == SDLK_TAB) {
                    active_field = 1 - active_field;
                }

                else if (key == SDLK_BACKSPACE) {

                    char *buffer = active_field == 0
                        ? V0_text
                        : a_text;

                    size_t length = strlen(buffer);

                    if (length > 0)
                        buffer[length - 1] = '\0';

                    message[0] = '\0';
                }

                else if (
                    key == SDLK_RETURN ||
                    key == SDLK_KP_ENTER
                ) {
                    double V0_value;
                    double a_value;

                    bool valid_V0 = menu_parse_number(
                        V0_text,
                        &V0_value
                    );

                    bool valid_a = menu_parse_number(
                        a_text,
                        &a_value
                    );

                    if (!valid_V0) {
                        snprintf(
                            message,
                            sizeof(message),
                            "Error: V0 debe ser un numero finito."
                        );
                    }
                    else if (!valid_a || a_value <= 0.0 || a_value >= 10.0) {
                        snprintf(
                            message,
                            sizeof(message),
                            "Error: a debe ser mayor que 0 y menor que 10."
                        );
                    }
                    else {
                        *V0 = V0_value;
                        *a = a_value;
                        accepted = true;
                        running = false;
                    }
                }
            }
        }

        if (running && !accepted) {
            menu_draw(
                vis,
                V0_text,
                a_text,
                active_field,
                message
            );

            SDL_Delay(16);
        }
    }

    SDL_StopTextInput();

    return accepted;
}
