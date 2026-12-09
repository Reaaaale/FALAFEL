#include "graphics_display_policy.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

_Alignas(4) static uint8_t first[FALAFEL_DISPLAY_BUFFER_BYTES];
_Alignas(4) static uint8_t second[FALAFEL_DISPLAY_BUFFER_BYTES];
static unsigned checks;
static bool reject_second;

static bool model_allowed_memory(const void *pointer)
{
    ++checks;
    uintptr_t address = (uintptr_t)pointer;
    bool in_first = address >= (uintptr_t)first && address < (uintptr_t)first + sizeof(first);
    bool in_second = address >= (uintptr_t)second && address < (uintptr_t)second + sizeof(second);
    return in_first || (in_second && !reject_second);
}

int main(void)
{
    /* Exercise every single-pixel location, including the 479px boundaries.
     * The real LVGL invalidation path clips requests to the panel first. */
    for (int32_t y = 0; y < 480; ++y) {
        for (int32_t x = 0; x < 480; ++x) {
            lv_area_t area = {x, y, x, y};
            falafel_graphics_round_area(&area);
            assert(area.x1 <= x && area.y1 <= y && area.x2 >= x && area.y2 >= y);
            assert(area.x1 >= 0 && area.y1 >= 0 && area.x2 < 480 && area.y2 < 480);
            assert(!(area.x1 & 1) && !(area.y1 & 1) && (area.x2 & 1) && (area.y2 & 1));
        }
    }
    lv_area_t full = {0, 0, 479, 479};
    falafel_graphics_round_area(&full);
    assert(full.x1 == 0 && full.y1 == 0 && full.x2 == 479 && full.y2 == 479);

    lv_init();
    assert(!falafel_graphics_draw_buffers_valid(NULL, model_allowed_memory));
    lv_display_t *display = lv_display_create(480, 480);
    assert(display);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, first, second, sizeof(first), LV_DISPLAY_RENDER_MODE_PARTIAL);
    assert(falafel_graphics_draw_buffers_valid(display, model_allowed_memory));
    assert(checks == 4); /* Verify beginning AND end of both real draw buffers. */
    assert(!falafel_graphics_draw_buffers_valid(display, NULL));

    reject_second = true; /* Simulate a PSRAM fallback for only the second buffer. */
    assert(!falafel_graphics_draw_buffers_valid(display, model_allowed_memory));
    reject_second = false;
    lv_display_set_buffers(display, first, NULL, sizeof(first), LV_DISPLAY_RENDER_MODE_PARTIAL);
    assert(!falafel_graphics_draw_buffers_valid(display, model_allowed_memory));
    lv_display_set_buffers(display, first, first, sizeof(first), LV_DISPLAY_RENDER_MODE_PARTIAL);
    assert(!falafel_graphics_draw_buffers_valid(display, model_allowed_memory));
    lv_display_set_buffers(display, first, second, sizeof(first) - 960, LV_DISPLAY_RENDER_MODE_PARTIAL);
    assert(!falafel_graphics_draw_buffers_valid(display, model_allowed_memory));
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB888);
    lv_display_set_buffers(display, first, second, sizeof(first), LV_DISPLAY_RENDER_MODE_PARTIAL);
    assert(!falafel_graphics_draw_buffers_valid(display, model_allowed_memory));
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, first, second, sizeof(first), LV_DISPLAY_RENDER_MODE_PARTIAL);
    assert(falafel_graphics_draw_buffers_valid(display, model_allowed_memory));
    lv_display_delete(display);
    lv_deinit();
    puts("PASS: both-buffer geometry/memory admission, single/alias/short/color rejection and panel rounding");
    return 0;
}
