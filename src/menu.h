#ifndef MENU_H
#define MENU_H

#include "visualization.h"

#include <stdbool.h>

/* Muestra el menu y obtiene los parametros de la simulacion */
bool menu_configure(
    Visualization *vis,
    double *V0,
    double *a
);

#endif
