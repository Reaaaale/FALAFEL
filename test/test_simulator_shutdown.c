#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include "SDL2/SDL.h"
#include "lvgl.h"
#include "src/drivers/sdl/lv_sdl_mouse.h"
#include "src/drivers/sdl/lv_sdl_window.h"
#include "simulator_lifecycle.h"

static unsigned inputs_deleted, displays_deleted, objects_deleted;
static bool invalid_order;

static void input_deleted(lv_event_t *event)
{
    (void)event;
    ++inputs_deleted;
    if (!SDL_WasInit(SDL_INIT_VIDEO) || displays_deleted) invalid_order = true;
}

static void display_deleted(lv_event_t *event)
{
    (void)event;
    ++displays_deleted;
    /* Registered AFTER the real driver's release callback: SDL must still be
     * alive after that callback releases its texture, renderer and window.
     * lv_deinit() alone in LVGL 9.4 quits SDL inside the first callback instead.
     * Observe the public subsystem state; never dereference a destroyed window. */
    if (!SDL_WasInit(SDL_INIT_VIDEO) || lv_indev_get_next(NULL)) invalid_order = true;
}

static void object_deleted(lv_event_t *event)
{
    (void)event;
    ++objects_deleted;
    if (!SDL_WasInit(SDL_INIT_VIDEO)) invalid_order = true;
}

int main(void)
{
    /* Two windows catch premature global SDL_Quit; a second initialization
     * catches a stale SDL event timer/driver initialization flag. */
    for (unsigned cycle = 0; cycle < 2; ++cycle) {
        int allocations_before = SDL_GetNumAllocations();
        inputs_deleted = displays_deleted = objects_deleted = 0;
        invalid_order = false;
        lv_init();
        for (unsigned i = 0; i < 2; ++i) {
            lv_display_t *display = lv_sdl_window_create(64, 64);
            assert(display);
            SDL_Window *window = lv_sdl_window_get_window(display);
            assert(window);
            SDL_Renderer *renderer = SDL_GetRenderer(window);
            SDL_RendererInfo info;
            assert(renderer && SDL_GetRendererInfo(renderer, &info) == 0);
            printf("SDL lifecycle cycle=%u video=%s renderer=%s allocations=%d\n",
                cycle, SDL_GetCurrentVideoDriver(), info.name, SDL_GetNumAllocations());
            lv_display_add_event_cb(display, display_deleted, LV_EVENT_DELETE, NULL);
            lv_indev_t *input = lv_sdl_mouse_create();
            assert(input);
            lv_indev_set_display(input, display);
            lv_indev_add_event_cb(input, input_deleted, LV_EVENT_DELETE, NULL);
            lv_obj_t *object = lv_obj_create(lv_display_get_screen_active(display));
            lv_obj_add_event_cb(object, object_deleted, LV_EVENT_DELETE, NULL);
            /* Exercise texture upload, command submission and RenderPresent,
             * not just window creation/deletion. LSan also observes backend
             * allocations outside SDL's own allocation counter. */
            lv_refr_now(display);
        }
        simulator_lvgl_shutdown();
        if (invalid_order || inputs_deleted != 2 || displays_deleted != 2 ||
            objects_deleted != 2 || SDL_WasInit(SDL_INIT_VIDEO) || lv_is_initialized() ||
            SDL_GetNumAllocations() != allocations_before) {
            fprintf(stderr, "FAIL shutdown cycle=%u inputs=%u displays=%u objects=%u invalid_order=%u\n",
                cycle, inputs_deleted, displays_deleted, objects_deleted, invalid_order);
            return 1;
        }
        printf("SDL lifecycle released allocations=%d baseline=%d\n",
            SDL_GetNumAllocations(), allocations_before);
    }
    puts("PASS: input/display/object release before SDL quit; LVGL/SDL reinitialization");
    return 0;
}
