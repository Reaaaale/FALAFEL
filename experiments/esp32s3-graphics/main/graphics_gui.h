#pragma once
#include <stdint.h>

typedef struct {
    uint32_t release_to_render_ms;
    uint32_t render_ms; /* Includes time waiting for earlier partial DMA flushes. */
    uint32_t flush_wait_ms;
    uint32_t frame_steps;
    uint32_t flushes;
} falafel_graphics_turn_stats_t;

/* Optional LVGL-task observer. The final queued DMA transfer may still be active. */
void falafel_graphics_set_turn_observer(void (*observer)(const falafel_graphics_turn_stats_t *));

/* Call once with the LVGL lock held, after the 480x480 display is registered. */
void falafel_graphics_create(void);
