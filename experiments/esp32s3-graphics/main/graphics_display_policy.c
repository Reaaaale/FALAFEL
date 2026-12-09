#include "graphics_display_policy.h"
#include <stdint.h>
/* LVGL 9.4 has no public getter for both allocated buffers. Audit the pinned
 * structure read-only; ownership and all allocations stay with the adapter. */
#include "src/display/lv_display_private.h"

void falafel_graphics_round_area(lv_area_t *area)
{
    area->x1 &= ~1;
    area->y1 &= ~1;
    area->x2 |= 1;
    area->y2 |= 1;
}

bool falafel_graphics_draw_buffers_valid(lv_display_t *display,
                                         bool (*allowed_memory)(const void *))
{
    if (!display || !allowed_memory || display->buf_3 ||
        display->render_mode != LV_DISPLAY_RENDER_MODE_PARTIAL ||
        lv_display_get_horizontal_resolution(display) != FALAFEL_DISPLAY_WIDTH ||
        lv_display_get_vertical_resolution(display) != FALAFEL_DISPLAY_HEIGHT ||
        lv_display_get_color_format(display) != LV_COLOR_FORMAT_RGB565)
        return false;
    const lv_draw_buf_t *buffers[] = {display->buf_1, display->buf_2};
    for (unsigned i = 0; i < FALAFEL_DISPLAY_BUFFER_COUNT; ++i) {
        const lv_draw_buf_t *buffer = buffers[i];
        if (!buffer || !buffer->data ||
            buffer->data_size != FALAFEL_DISPLAY_BUFFER_BYTES ||
            buffer->header.w != FALAFEL_DISPLAY_WIDTH ||
            buffer->header.h != FALAFEL_DISPLAY_BUFFER_ROWS ||
            buffer->header.stride != FALAFEL_DISPLAY_WIDTH * 2 ||
            buffer->header.cf != LV_COLOR_FORMAT_RGB565 ||
            ((uintptr_t)buffer->data & 3) != 0 ||
            !allowed_memory(buffer->data) ||
            !allowed_memory(buffer->data + buffer->data_size - 1))
            return false;
    }
    uintptr_t first = (uintptr_t)buffers[0]->data;
    uintptr_t second = (uintptr_t)buffers[1]->data;
    return first < second ? second - first >= FALAFEL_DISPLAY_BUFFER_BYTES :
                            first - second >= FALAFEL_DISPLAY_BUFFER_BYTES;
}
