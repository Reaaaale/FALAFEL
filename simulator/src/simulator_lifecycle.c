#include "simulator_lifecycle.h"
#include "lvgl.h"
#include "src/drivers/sdl/lv_sdl_window.h"

void simulator_lvgl_shutdown(void)
{
    /* LVGL 9.4's SDL display DELETE callback calls SDL_Quit first when invoked
     * by lv_deinit(). SDL_Quit already destroys windows/renderers/textures and
     * may unload their graphics backend; the callback then uses stale handles.
     * Release devices while LVGL is live, then stop SDL's event timer/subsystem,
     * and only then deinitialize LVGL's timers, caches and allocator. */
    lv_indev_t *input;
    while ((input = lv_indev_get_next(NULL)) != NULL) lv_indev_delete(input);
    lv_display_t *display;
    while ((display = lv_display_get_next(NULL)) != NULL) lv_display_delete(display);
    lv_sdl_quit();
    lv_deinit();
}
