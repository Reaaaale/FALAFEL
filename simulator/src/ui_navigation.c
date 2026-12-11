#include "ui_smoke.h"
#include "falafel_gui_internal.h"
#include "falafel_preferences.h"
#include "falafel_ui_backend.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SDL_Keycode test_key = SDLK_F2;
static unsigned sudoku_cell;
static uint64_t sudoku_errors,sudoku_paused_time;
static uint32_t sudoku_old_id;
static unsigned message_opens, personality_changes;
static void personality_changed(falafel_personality_t value, void *data)
{
    (void)value; (void)data; ++personality_changes;
}
static bool callback_state_error;
static void messages_opened(void *data)
{
    (void)data;
    if (!falafel_gui_is_messages_active() || falafel_gui.unread_count) callback_state_error = true;
    ++message_opens;
}

static lv_obj_t *button_named(lv_obj_t *root, const char *text)
{
    if(lv_obj_has_flag(root,LV_OBJ_FLAG_HIDDEN))return NULL;
    for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
        lv_obj_t *child = lv_obj_get_child(root, (int32_t)i);
        if (lv_obj_check_type(child, &lv_label_class) &&
            strcmp(lv_label_get_text(child), text) == 0) return root;
        lv_obj_t *found = button_named(child, text);
        if (found) return found;
    }
    return NULL;
}

static void pointer(SDL_Window *window, Uint32 type, int32_t x, int32_t y)
{
    SDL_Event event = {0};
    event.type = type;
    if (type == SDL_MOUSEMOTION) {
        event.motion.windowID = SDL_GetWindowID(window);
        event.motion.x = x; event.motion.y = y;
        event.motion.state = SDL_BUTTON_LMASK;
    } else {
        event.button.windowID = SDL_GetWindowID(window);
        event.button.button = SDL_BUTTON_LEFT;
        event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
        event.button.x = x; event.button.y = y;
    }
    SDL_PushEvent(&event);
}

static bool click(SDL_Window *window, lv_obj_t *root, const char *text, bool down)
{
    lv_obj_update_layout(root);
    lv_obj_t *button = button_named(root, text);
    if (!button) return false;
    lv_area_t bounds;
    lv_obj_get_coords(button, &bounds);
    pointer(window, down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP,
            (bounds.x1 + bounds.x2) / 2, (bounds.y1 + bounds.y2) / 2);
    return true;
}

static void key(SDL_Window *window, Uint32 type, bool repeat, bool foreign)
{
    SDL_Event event = {0};
    event.type = type;
    event.key.windowID = SDL_GetWindowID(window) + (foreign ? 1 : 0);
    event.key.keysym.sym = test_key;
    event.key.repeat = repeat;
    event.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
    SDL_PushEvent(&event);
}

static void wheel(SDL_Window *window)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEWHEEL;
    event.wheel.windowID = SDL_GetWindowID(window);
    event.wheel.timestamp = SDL_GetTicks();
    event.wheel.preciseX = -2.0f;
    event.wheel.x = -2;
    SDL_PushEvent(&event);
}

/* Check every navigation hit target, not just its center, against the circle. */
static bool targets_inside_circle(lv_obj_t *root, int32_t size)
{
    if (lv_obj_has_flag(root, LV_OBJ_FLAG_HIDDEN)) return true;
    if (lv_obj_check_type(root, &lv_button_class)) {
        lv_area_t a;
        lv_obj_get_coords(root, &a);
        for (int i = 0; i < 4; ++i) {
            int32_t dx = 2 * (i & 1 ? a.x1 : a.x2) - size;
            int32_t dy = 2 * (i & 2 ? a.y1 : a.y2) - size;
            if (dx * dx + dy * dy > size * size) return false;
        }
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i)
        if (!targets_inside_circle(lv_obj_get_child(root, (int32_t)i), size)) return false;
    return true;
}

static bool snapshot(const char *name, int32_t size)
{
    const char *directory = getenv("FALAFEL_SCREENSHOTS");
    if (!directory) return true;
    lv_draw_buf_t *buffer = lv_snapshot_take(lv_screen_active(), LV_COLOR_FORMAT_ARGB8888);
    if (!buffer) return false;
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormatFrom(buffer->data,
        (int)buffer->header.w, (int)buffer->header.h, 32, (int)buffer->header.stride,
        SDL_PIXELFORMAT_ARGB8888);
    char path[1024];
    snprintf(path, sizeof(path), "%s/navigation_%s_%d.bmp", directory, name, (int)size);
    bool okay = surface && SDL_SaveBMP(surface, path) == 0;
    if (surface) SDL_FreeSurface(surface);
    lv_draw_buf_destroy(buffer);
    return okay;
}

/* Presentation-only fixtures: never injected in the normal application. */
static bool message_presentation(void)
{
    const uint8_t sent[16]={1},received[16]={2},last[16]={3};
    falafel_gui_message_update(sent,true,"Sto arrivando",1,false);
    falafel_gui_message_update(received,false,"Messaggio ricevuto sul dispositivo.",0,true);
    falafel_gui_message_update(last,true,"Un messaggio piu lungo per controllare la lettura e lo scorrimento della conversazione.",0,false);
    lv_obj_update_layout(falafel_gui.messages);
    lv_obj_t *list=lv_obj_get_child(falafel_gui.messages,1);
    lv_obj_t *out=lv_obj_get_child(lv_obj_get_child(list,1),0);
    lv_obj_t *in=lv_obj_get_child(lv_obj_get_child(list,2),0);
    if(lv_obj_get_width(out)>=lv_obj_get_width(lv_obj_get_parent(out)) ||
       lv_obj_get_x(out)<=lv_obj_get_x(in) || (!button_named(falafel_gui.messages,"Da leggere") &&
       !button_named(falafel_gui.messages,"Letto su questo dispositivo")))return false;
    lv_obj_scroll_to_y(list,0,LV_ANIM_OFF);
    falafel_gui_message_update(sent,true,"Sto arrivando",2,false);
    lv_obj_update_layout(list);
    if(lv_obj_get_scroll_y(list)!=0 || falafel_gui_message_count()!=3 || falafel_gui_message_unread_count()!=0)return false;
    if(!button_named(falafel_gui.messages,"Accettato dal destinatario"))return false;
    return true;
}

int ui_navigation_step(lv_display_t *display, SDL_Window *window)
{
    static unsigned phase;
    static uint32_t last;
    static uint8_t pose;
    static int32_t menu_y;
    static uint32_t rotation_started;
    uint32_t now = SDL_GetTicks();
    if (now - last < 60) return 0; /* Distinct SDL/LVGL input polling cycles. */
    last = now;
    int32_t size = lv_display_get_horizontal_resolution(display);
    lv_obj_update_layout(falafel_gui.content);
    if (!targets_inside_circle(falafel_gui.content, size)) goto failure;
    lv_obj_t *root = NULL;
    const char *target = NULL;
    switch (phase) {
    case 0: {
        falafel_gui_callbacks_t callbacks = {.on_messages_opened = messages_opened,
            .on_personality_changed = personality_changed};
        falafel_gui_set_callbacks(&callbacks);
        falafel_gui_set_personality_remote(FALAFEL_PERSONALITY_COOK);
        falafel_gui_set_unread_count(5);
        pose = falafel_gui.rotation_frame;
        lv_obj_t *badge=lv_obj_get_child(lv_obj_get_child(falafel_gui.home,1),1);
        if(lv_obj_has_flag(badge,LV_OBJ_FLAG_HIDDEN) || strcmp(lv_label_get_text(badge),"5"))goto failure;
        falafel_gui_set_unread_count(120);
        if(strcmp(lv_label_get_text(badge),"99+"))goto failure;
        falafel_gui_set_unread_count(5);
        if (lv_obj_get_child_count(falafel_gui.home) != 3 || !snapshot("home", size)) goto failure;
        break;
    }
    case 1:
        if (button_named(falafel_gui.home, "Menu")) goto failure;
        key(window, SDL_KEYDOWN, false, false);
        break;
    case 2:
        key(window, SDL_KEYDOWN, true, false);
        key(window, SDL_KEYDOWN, false, false); /* Held duplicate. */
        break;
    case 3:
        if (falafel_gui.page != FALAFEL_PAGE_MENU || falafel_gui.unread_count != 5 || message_opens)
            goto failure;
        if (!snapshot("menu", size)) goto failure;
        wheel(window);
        break;
    case 4:
        key(window, SDL_KEYUP, false, false);
        if (falafel_gui_next_personality() || falafel_gui_previous_personality()) goto failure;
        break;
    case 5: case 6: root = falafel_gui.menu; target = "Messaggi"; break;
    case 7:
        if (!falafel_gui_is_messages_active() || message_opens != 1 || falafel_gui.unread_count)
            goto failure;
        if(!lv_obj_has_flag(lv_obj_get_child(lv_obj_get_child(falafel_gui.home,1),1),LV_OBJ_FLAG_HIDDEN) ||
           !message_presentation())goto failure;
        if (!snapshot("messages", size)) goto failure;
        break;
    case 8: case 9: root = falafel_gui.messages; target = LV_SYMBOL_LEFT " Indietro"; break;
    case 10:
        if (falafel_gui.page != FALAFEL_PAGE_MENU) goto failure;
        break;
    case 11: case 12: root = falafel_gui.menu; target = "Giochi"; break;
    case 13:
        if (falafel_gui.page != FALAFEL_PAGE_GAMES || !snapshot("games", size)) goto failure;
        wheel(window);
        pointer(window, SDL_MOUSEBUTTONDOWN, size * 3 / 4, size / 2);
        break;
    case 14: pointer(window, SDL_MOUSEMOTION, size / 4, size / 2); break;
    case 15: pointer(window, SDL_MOUSEBUTTONUP, size / 4, size / 2); break;
    case 16:
        if (falafel_gui.page != FALAFEL_PAGE_GAMES) goto failure;
        break;
    case 17: case 18: root = falafel_gui.games; target = LV_SYMBOL_LEFT " Menu"; break;
    case 19:
        if (falafel_gui.page != FALAFEL_PAGE_MENU) goto failure;
        break;
    case 20: case 21: root = falafel_gui.menu; target = "Impostazioni"; break;
    case 22:
        if (falafel_gui.page != FALAFEL_PAGE_SETTINGS || !snapshot("settings", size)) goto failure;
        wheel(window);
        break;
    case 23: case 24: root = falafel_gui.settings; target = LV_SYMBOL_LEFT " Indietro"; break;
    case 25:
        if (falafel_gui.page != FALAFEL_PAGE_MENU) goto failure;
        break;
    case 26: case 27: root = falafel_gui.menu; target = LV_SYMBOL_LEFT " Home"; break;
    case 28:
        if (!falafel_gui_is_home_active() || falafel_gui.personality != FALAFEL_PERSONALITY_COOK ||
            falafel_gui.personality_animating || falafel_gui.rotation_frame != pose) goto failure;
        break;
    case 29: case 30: root = falafel_gui.home; target = LV_SYMBOL_ENVELOPE; break;
    case 31:
        if (!falafel_gui_is_messages_active() || message_opens != 2) goto failure;
        break;
    case 32: case 33: root = falafel_gui.messages; target = LV_SYMBOL_LEFT " Indietro"; break;
    case 34:
        if (!falafel_gui_is_home_active()) goto failure;
        /* Repeated route visits keep exactly the same eagerly-created pages. */
        for (int i = 0; i < 100; ++i) {
            falafel_gui_open_menu();
            falafel_gui_navigate(FALAFEL_PAGE_GAMES); falafel_gui_go_back();
            falafel_gui_navigate(FALAFEL_PAGE_SETTINGS); falafel_gui_go_back();
            falafel_gui_go_back();
        }
        if (!falafel_gui_is_home_active() || message_opens != 2 || falafel_gui.personality_animating)
            goto failure;
        break;
    case 35: {
        /* The former touch Menu position is now just Home background. */
        menu_y = size * 93 / 100;
        pointer(window, SDL_MOUSEBUTTONDOWN, size / 2 + 28, menu_y);
        break;
    }
    case 36: pointer(window, SDL_MOUSEMOTION, size / 2 - 28, menu_y); break;
    case 37:
        pointer(window, SDL_MOUSEBUTTONUP, size / 2 - 28, menu_y);
        rotation_started = now;
        break;
    case 38:
        if (!falafel_gui_is_home_active()) goto failure; /* Home background swipe stays on Home. */
        if (falafel_gui.personality_animating) {
            if (now - rotation_started > 4000) goto failure;
            return 0;
        }
        if (callback_state_error || personality_changes != 1 || falafel_gui.personality != FALAFEL_PERSONALITY_REMINDER ||
            falafel_gui.rotation_frame != pose || message_opens != 2) goto failure;
        break;
    case 39:
        falafel_gui_navigate(FALAFEL_PAGE_SETTINGS);
        key(window, SDL_KEYDOWN, false, true); /* Other window ignored. */
        break;
    case 40:
        if (falafel_gui.page != FALAFEL_PAGE_SETTINGS) goto failure;
        key(window, SDL_KEYDOWN, true, false); /* Repeat without press ignored. */
        break;
    case 41:
        if (falafel_gui.page != FALAFEL_PAGE_SETTINGS) goto failure;
        key(window, SDL_KEYDOWN, false, false);
        break;
    case 42:
        if (falafel_gui.page != FALAFEL_PAGE_MENU) goto failure;
        falafel_gui_go_back();
        key(window, SDL_KEYDOWN, false, false); /* Still held: no second press. */
        break;
    case 43: {
        if (!falafel_gui_is_home_active()) goto failure;
        SDL_Event event = {0}; event.type = SDL_WINDOWEVENT;
        event.window.windowID = SDL_GetWindowID(window);
        event.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
        SDL_PushEvent(&event); /* Release lost when window loses focus. */
        key(window, SDL_KEYDOWN, true, false);
        break;
    }
    case 44:
        if (!falafel_gui_is_home_active()) goto failure;
        if (!falafel_gui_previous_personality()) goto failure;
        key(window, SDL_KEYDOWN, false, false); /* Works during rotation. */
        break;
    case 45:
        if (falafel_gui.page != FALAFEL_PAGE_MENU) goto failure;
        key(window, SDL_KEYUP, false, false);
        rotation_started = now;
        break;
    case 46:
        if (falafel_gui.personality_animating) {
            if (now - rotation_started > 4000) goto failure;
            return 0;
        }
        if (falafel_gui.page != FALAFEL_PAGE_MENU || message_opens != 2 ||
            personality_changes != 2 || falafel_gui.rotation_frame != pose ||
            falafel_gui.personality != FALAFEL_PERSONALITY_COOK) goto failure;
        printf("[NAV] PASS %dpx: SDL F2 physical-button simulation, held/repeat/window/focus guards, "
               "menu during rotation, three entries/back paths, hidden-Home gestures, "
               "unread/callback semantics, pose continuity, 100 navigation cycles\n", (int)size);
        break;
    case 47:
        falafel_gui_navigate(FALAFEL_PAGE_HOME);
        test_key = SDLK_s;
        key(window, SDL_KEYDOWN, false, false);
        break;
    case 48:
        if (falafel_gui.page != FALAFEL_PAGE_SETTINGS) goto failure;
        key(window, SDL_KEYDOWN, true, false);
        falafel_gui_go_back();
        break;
    case 49:
        if (!falafel_gui_is_home_active()) goto failure;
        key(window, SDL_KEYDOWN, false, false); /* Held S cannot reopen. */
        break;
    case 50:
        if (!falafel_gui_is_home_active()) goto failure;
        key(window, SDL_KEYUP, false, false);
        break;
    case 51:
        key(window, SDL_KEYDOWN, false, true);
        break;
    case 52:
        if (!falafel_gui_is_home_active()) goto failure;
        key(window, SDL_KEYDOWN, false, false);
        break;
    case 53:
        if (falafel_gui.page != FALAFEL_PAGE_SETTINGS) goto failure;
        key(window, SDL_KEYUP, false, false);
        break;
    case 54: case 55: root = falafel_gui.settings; target = "Wi-Fi"; break;
    case 56:
        if (!snapshot("wifi", size)) goto failure;
        falafel_gui_go_back();
        break;
    case 57: case 58: root = falafel_gui.settings; target = "Relay"; break;
    case 59:
        if (!snapshot("relay", size)) goto failure;
        falafel_gui_go_back();
        break;
    case 60: case 61: root = falafel_gui.settings; target = "Display"; break;
    case 62:
        if (!snapshot("display", size)) goto failure;
        falafel_gui_go_back();
        break;
    case 63: case 64: root = falafel_gui.settings; target = "Dispositivo"; break;
    case 65:
        if (!snapshot("device", size)) goto failure;
        falafel_gui_go_back();
        break;
    case 66: case 67: root = falafel_gui.settings; target = "Diagnostica"; break;
    case 68:
        if (!snapshot("diagnostics", size)) goto failure;
        falafel_gui_go_back(); falafel_gui_go_back();
        if (!falafel_gui_is_home_active()) goto failure;
        puts("[SETTINGS] PASS: S edge/repeat/window guards, five detail sections and previous-page Back");
        falafel_gui_set_suspended(false);
        falafel_gui_open_menu(); falafel_gui_navigate(FALAFEL_PAGE_GAMES);
        break;
    case 69: case 70: root = falafel_gui.games; target = "Gioca a Sudoku"; break;
    case 71:
        if (falafel_gui.page != FALAFEL_PAGE_SUDOKU || !snapshot("sudoku", size)) goto failure;
        falafel_gui_open_settings(); falafel_gui_go_back();
        if (falafel_gui.page != FALAFEL_PAGE_SUDOKU) goto failure;
        break;
    case 72: case 73: root = falafel_gui.sudoku; target = "Indietro"; break;
    case 74:
        if (falafel_gui.page != FALAFEL_PAGE_GAMES) goto failure;
        falafel_gui_navigate(FALAFEL_PAGE_SUDOKU);
        sudoku_cell=0;while(falafel_preferences_sudoku()->game.clues[sudoku_cell])++sudoku_cell;
        break;
    case 75: case 76: {
        lv_obj_t *cell=lv_obj_get_child(lv_obj_get_child(falafel_gui.sudoku,2),(int32_t)sudoku_cell);
        lv_area_t box;lv_obj_get_coords(cell,&box);
        pointer(window,phase==75?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP,(box.x1+box.x2)/2,(box.y1+box.y2)/2);
        break;
    }
    case 77:
        if(lv_obj_has_flag(lv_obj_get_child(falafel_gui.sudoku,-1),LV_OBJ_FLAG_HIDDEN)||!snapshot("sudoku_popup",size))goto failure;
        sudoku_errors=falafel_preferences_sudoku()->game.errors;
        break;
    case 78: case 79: root=lv_obj_get_child(falafel_gui.sudoku,-1);target="6";break;
    case 80: {
        falafel_sudoku_t *game=&falafel_preferences_sudoku()->game;
        if(game->cells[sudoku_cell]!=6 || game->errors!=sudoku_errors+(game->solution[sudoku_cell]!=6) ||
            !lv_obj_has_flag(lv_obj_get_child(falafel_gui.sudoku,-1),LV_OBJ_FLAG_HIDDEN))goto failure;
        sudoku_errors=game->errors;
        break;
    }
    case 81: case 82: {
        lv_obj_t *cell=lv_obj_get_child(lv_obj_get_child(falafel_gui.sudoku,2),(int32_t)sudoku_cell);
        lv_area_t box;lv_obj_get_coords(cell,&box);
        pointer(window,phase==81?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP,(box.x1+box.x2)/2,(box.y1+box.y2)/2);
        break;
    }
    case 83: case 84: pointer(window,phase==83?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP,size/2,size*95/100);break;
    case 85:
        if(!lv_obj_has_flag(lv_obj_get_child(falafel_gui.sudoku,-1),LV_OBJ_FLAG_HIDDEN)||
            falafel_preferences_sudoku()->game.errors!=sudoku_errors)goto failure;
        {SDL_Event event={0};event.type=SDL_APP_WILLENTERBACKGROUND;SDL_PushEvent(&event);}
        break;
    case 86:
        if(falafel_preferences_sudoku()->game.state!=FALAFEL_SUDOKU_PAUSED)goto failure;
        sudoku_paused_time=falafel_preferences_sudoku()->game.elapsed_ms;
        break;
    case 87:
        if(falafel_preferences_sudoku()->game.elapsed_ms!=sudoku_paused_time)goto failure;
        {SDL_Event event={0};event.type=SDL_APP_DIDENTERFOREGROUND;SDL_PushEvent(&event);}
        break;
    case 88:
        if(falafel_preferences_sudoku()->game.state!=FALAFEL_SUDOKU_PLAYING)goto failure;
        break;
    case 89: {
        falafel_sudoku_session_t *session=falafel_preferences_sudoku();
        uint64_t time=falafel_ui_time_ms();if(!time)time=lv_tick_get();
        falafel_sudoku_set(session,sudoku_cell,0,time);
        for(unsigned i=0;i<36;++i)if(!session->game.clues[i]&&i!=sudoku_cell)
            falafel_sudoku_set(session,i,session->game.solution[i],time);
        falafel_preferences_sudoku_changed();
        break;
    }
    case 90: case 91: {
        lv_obj_t *cell=lv_obj_get_child(lv_obj_get_child(falafel_gui.sudoku,2),(int32_t)sudoku_cell);
        lv_area_t box;lv_obj_get_coords(cell,&box);
        pointer(window,phase==90?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP,(box.x1+box.x2)/2,(box.y1+box.y2)/2);
        break;
    }
    case 92: case 93: {
        static char number[2];number[0]=(char)('0'+falafel_preferences_sudoku()->game.solution[sudoku_cell]);number[1]=0;
        root=lv_obj_get_child(falafel_gui.sudoku,-1);target=number;break;
    }
    case 94:
        if(falafel_preferences_sudoku()->game.state!=FALAFEL_SUDOKU_WON||falafel_preferences_sudoku()->stats.completed!=1||
            !snapshot("sudoku_won",size))goto failure;
        sudoku_old_id=falafel_preferences_sudoku()->game.puzzle_id;
        break;
    case 95:
        if(falafel_preferences_sudoku()->stats.completed!=1)goto failure;
        break;
    case 96: case 97: root=falafel_gui.sudoku;target="Nuova partita";break;
    case 98:
        if(falafel_preferences_sudoku()->game.puzzle_id==sudoku_old_id ||
            falafel_preferences_sudoku()->game.state!=FALAFEL_SUDOKU_NOT_STARTED) {
            fprintf(stderr,"[GAME] New id=%u old=%u state=%u\n",falafel_preferences_sudoku()->game.puzzle_id,
                sudoku_old_id,(unsigned)falafel_preferences_sudoku()->game.state);goto failure;
        }
        break;
    case 99: case 100: {
        sudoku_cell=0;while(falafel_preferences_sudoku()->game.clues[sudoku_cell])++sudoku_cell;
        lv_obj_t *cell=lv_obj_get_child(lv_obj_get_child(falafel_gui.sudoku,2),(int32_t)sudoku_cell);
        lv_area_t box;lv_obj_get_coords(cell,&box);
        pointer(window,phase==99?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP,(box.x1+box.x2)/2,(box.y1+box.y2)/2);
        break;
    }
    case 101: case 102: pointer(window,phase==101?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP,size/2,size*95/100);break;
    case 103: case 104: root=falafel_gui.sudoku;target="Nuova";break;
    case 105:
        if(falafel_preferences_sudoku()->game.state!=FALAFEL_SUDOKU_PAUSED || !snapshot("sudoku_confirm",size))goto failure;
        sudoku_old_id=falafel_preferences_sudoku()->game.puzzle_id;
        sudoku_paused_time=falafel_preferences_sudoku()->game.elapsed_ms;
        break;
    case 106:
        if(falafel_preferences_sudoku()->game.elapsed_ms!=sudoku_paused_time)goto failure;
        break;
    case 107: case 108: root=falafel_gui.sudoku;target="Continua partita";break;
    case 109:
        if(falafel_preferences_sudoku()->game.state!=FALAFEL_SUDOKU_PLAYING ||
            falafel_preferences_sudoku()->game.puzzle_id!=sudoku_old_id)goto failure;
        break;
    case 110: case 111: root=falafel_gui.sudoku;target="Nuova";break;
    case 112: case 113: root=falafel_gui.sudoku;target="Inizia nuova";break;
    case 114:
        if(falafel_preferences_sudoku()->game.state!=FALAFEL_SUDOKU_NOT_STARTED ||
           falafel_preferences_sudoku()->game.puzzle_id==sudoku_old_id ||
           falafel_preferences_sudoku()->stats.started!=2 || falafel_preferences_sudoku()->stats.completed!=1)goto failure;
        puts("[GAME] PASS: popup/dismiss, pause/resume, victory once, confirmation cancel/resume/replace");
        return 1;
    }
    if (root && !click(window, root, target, phase == 1 || phase == 5 || phase == 8 ||
        phase == 11 || phase == 17 || phase == 20 || phase == 23 || phase == 26 ||
        phase == 29 || phase == 32 || phase == 54 || phase == 57 || phase == 60 || phase == 63 || phase == 66 || phase == 69 || phase == 72 || phase == 78 || phase == 92 || phase == 96 || phase == 103 || phase == 107 || phase == 110 || phase == 112)) goto failure;
    ++phase;
    return 0;
failure:
    fprintf(stderr, "[NAV] FAIL phase %u, page %d, size %d\n", phase, falafel_gui.page, (int)size);
    return -1;
}
