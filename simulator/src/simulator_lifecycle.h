#pragma once

/* GUI thread only, after the worker has joined and SDL watches/filters have
 * been removed. Owns teardown of all simulator LVGL input devices/displays. */
void simulator_lvgl_shutdown(void);
