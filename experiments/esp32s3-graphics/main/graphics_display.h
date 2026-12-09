#pragma once

#include "lvgl.h"
#include <stdbool.h>

/* Once per boot. On failure, stop startup and reset before another attempt.
 * Vendor BSP APIs still own the CO5300 commands, pinout and touch orientation. */
lv_display_t *falafel_graphics_display_start(bool internal_buffers);
