#pragma once

#include "lvgl.h"

typedef enum {
    SKY_CLEAR     = 0,
    SKY_FEW       = 1,
    SKY_SCATTERED = 2,
    SKY_PARTLY    = 3,
    SKY_MOSTLY    = 4,
    SKY_OVERCAST  = 5,
    SKY_OBSCURED  = 6,
    SKY_MISSING   = 7,
} sky_cover_t;

void sky_cover_init(void);

void sky_cover_update_from_lux(double lux);

void sky_cover_draw(sky_cover_t cover);
