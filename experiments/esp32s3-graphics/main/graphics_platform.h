#pragma once
#include <stdbool.h>
bool falafel_graphics_platform_init(void);
/* Called by app_main, never by LVGL or an ISR. */
void falafel_graphics_platform_poll(void);
