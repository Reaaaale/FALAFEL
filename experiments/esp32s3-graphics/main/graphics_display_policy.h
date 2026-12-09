#pragma once

#include "lvgl.h"
#include <stdbool.h>

enum {
    FALAFEL_DISPLAY_WIDTH = 480,
    FALAFEL_DISPLAY_HEIGHT = 480,
    FALAFEL_DISPLAY_BUFFER_ROWS = 50,
    FALAFEL_DISPLAY_BUFFER_COUNT = 2,
    FALAFEL_DISPLAY_BUFFER_BYTES = FALAFEL_DISPLAY_WIDTH * FALAFEL_DISPLAY_BUFFER_ROWS * 2,
};

/* CO5300 partial updates use even starts and odd inclusive ends. */
void falafel_graphics_round_area(lv_area_t *area);

/* Check actual adapter-owned buffers before starting the LVGL task. The supplied
 * predicate validates the memory class at both ends of each buffer. */
bool falafel_graphics_draw_buffers_valid(lv_display_t *display,
                                         bool (*allowed_memory)(const void *));
