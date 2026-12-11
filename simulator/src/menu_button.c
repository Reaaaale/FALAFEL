#include "menu_button.h"
#include <stdatomic.h>
#include "SDL2/SDL.h"
#include "falafel_gui.h"

static uint32_t target_window;
static atomic_bool held, pending, settings_held, settings_pending;
static atomic_int focus_pending;

/* SDL watches can run outside the GUI thread. Only latch input here. */
static int SDLCALL watch_button(void *user, SDL_Event *event)
{
    (void)user;
    if (event->type == SDL_APP_WILLENTERBACKGROUND) atomic_store(&focus_pending,1);
    if (event->type == SDL_APP_DIDENTERFOREGROUND) atomic_store(&focus_pending,0);
    if (event->type == SDL_WINDOWEVENT && event->window.windowID == target_window) {
        if(event->window.event == SDL_WINDOWEVENT_FOCUS_LOST || event->window.event == SDL_WINDOWEVENT_MINIMIZED)
            atomic_store(&focus_pending,1);
        if(event->window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
            atomic_store(&focus_pending,0);
    }
    if (event->type == SDL_WINDOWEVENT && event->window.windowID == target_window &&
        event->window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
        atomic_store(&held, false);
        atomic_store(&pending, false);
        atomic_store(&settings_held, false);
        atomic_store(&settings_pending, false);
    }
    if ((event->type == SDL_KEYDOWN || event->type == SDL_KEYUP) &&
        event->key.windowID == target_window && event->key.keysym.sym == SDLK_F2) {
        if (event->type == SDL_KEYUP) atomic_store(&held, false);
        else if (!event->key.repeat && !atomic_exchange(&held, true))
            atomic_store(&pending, true);
    }
    if ((event->type == SDL_KEYDOWN || event->type == SDL_KEYUP) &&
        event->key.windowID == target_window && event->key.keysym.sym == SDLK_s &&
        !(event->key.keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI))) {
        if (event->type == SDL_KEYUP) atomic_store(&settings_held, false);
        else if (!event->key.repeat && !atomic_exchange(&settings_held, true))
            atomic_store(&settings_pending, true);
    }
    return 1; /* LVGL retains ownership of the SDL event queue. */
}

void menu_button_init(uint32_t window_id)
{
    target_window = window_id;
    atomic_init(&focus_pending,-1);
    atomic_init(&held, false);
    atomic_init(&pending, false);
    atomic_init(&settings_held, false);
    atomic_init(&settings_pending, false);
    SDL_AddEventWatch(watch_button, NULL);
}

void menu_button_process(void)
{
    int focus=atomic_exchange(&focus_pending,-1);
    if(focus>=0)falafel_gui_set_suspended(focus!=0);
    if (atomic_exchange(&settings_pending, false)) falafel_gui_open_settings();
    if (atomic_exchange(&pending, false)) falafel_gui_menu_button_pressed();
}

void menu_button_deinit(void)
{
    SDL_DelEventWatch(watch_button, NULL);
}
