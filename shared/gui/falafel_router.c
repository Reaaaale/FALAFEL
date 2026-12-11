#include "falafel_gui_internal.h"
#include <string.h>

static lv_obj_t *page_object(falafel_gui_page_t page)
{
    switch (page) {
    case FALAFEL_PAGE_HOME: return falafel_gui.home;
    case FALAFEL_PAGE_MENU: return falafel_gui.menu;
    case FALAFEL_PAGE_MESSAGES: return falafel_gui.messages;
    case FALAFEL_PAGE_GAMES: return falafel_gui.games;
    case FALAFEL_PAGE_SUDOKU: return falafel_gui.sudoku;
    case FALAFEL_PAGE_SETTINGS: return falafel_gui.settings;
    case FALAFEL_PAGE_COMPOSER: return falafel_gui.composer;
    default: return NULL;
    }
}

falafel_gui_page_t falafel_gui_current_page(void) { return falafel_gui.page; }

void falafel_gui_navigate(falafel_gui_page_t page)
{
    lv_obj_t *visible = page_object(page);
    if (!visible || page == falafel_gui.page) return;
    if (falafel_gui.page == FALAFEL_PAGE_SUDOKU) falafel_sudoku_view_leave();
    if (page == FALAFEL_PAGE_SUDOKU) falafel_sudoku_view_open();
    if (page == FALAFEL_PAGE_GAMES) falafel_games_refresh();
    if (page == FALAFEL_PAGE_SETTINGS) {
        falafel_gui.settings_parent = falafel_gui.page;
        falafel_settings_open();
    }
    if (page == FALAFEL_PAGE_MESSAGES) {
        if (falafel_gui.page == FALAFEL_PAGE_HOME || falafel_gui.page == FALAFEL_PAGE_MENU)
            falafel_gui.messages_parent = falafel_gui.page;
        falafel_gui.unread_count = 0;
        falafel_home_refresh();
    }
    if (page == FALAFEL_PAGE_COMPOSER && falafel_gui.prepare_composer) falafel_gui.prepare_composer();
    for (int i = 0; i < FALAFEL_PAGE_COUNT; ++i)
        if (page_object((falafel_gui_page_t)i))
            lv_obj_add_flag(page_object((falafel_gui_page_t)i), LV_OBJ_FLAG_HIDDEN);
    falafel_gui.page = page;
    lv_obj_clear_flag(visible, LV_OBJ_FLAG_HIDDEN);
    if (page == FALAFEL_PAGE_MESSAGES && falafel_gui.callbacks.on_messages_opened)
        falafel_gui.callbacks.on_messages_opened(falafel_gui.callbacks.user_data);
}

void falafel_gui_go_back(void)
{
    switch (falafel_gui.page) {
    case FALAFEL_PAGE_SUDOKU: falafel_gui_navigate(FALAFEL_PAGE_GAMES); break;
    case FALAFEL_PAGE_MENU: falafel_gui_navigate(FALAFEL_PAGE_HOME); break;
    case FALAFEL_PAGE_MESSAGES: falafel_gui_navigate(falafel_gui.messages_parent); break;
    case FALAFEL_PAGE_SETTINGS:
        if (falafel_settings_back()) break;
        falafel_gui_navigate(falafel_gui.settings_parent); break;
    case FALAFEL_PAGE_GAMES: falafel_gui_navigate(FALAFEL_PAGE_MENU); break;
    case FALAFEL_PAGE_COMPOSER: falafel_gui_navigate(FALAFEL_PAGE_MESSAGES); break;
    default: break;
    }
}

void falafel_gui_show_home(void) { falafel_gui_navigate(FALAFEL_PAGE_HOME); }
void falafel_gui_open_menu(void) { falafel_gui_navigate(FALAFEL_PAGE_MENU); }
void falafel_gui_menu_button_pressed(void) { falafel_gui_open_menu(); }
void falafel_gui_show_messages(void) { falafel_gui_navigate(FALAFEL_PAGE_MESSAGES); }
bool falafel_gui_is_messages_active(void)
{
    return falafel_gui.messages && !lv_obj_has_flag(falafel_gui.messages, LV_OBJ_FLAG_HIDDEN);
}
void falafel_gui_open_messages(void)
{
    falafel_gui_show_messages();
}
void falafel_gui_show_composer(void) { falafel_gui_navigate(FALAFEL_PAGE_COMPOSER); }
bool falafel_gui_is_home_active(void)
{
    return falafel_gui.home != NULL && !lv_obj_has_flag(falafel_gui.home, LV_OBJ_FLAG_HIDDEN);
}
void falafel_gui_set_callbacks(const falafel_gui_callbacks_t *callbacks)
{
    if (callbacks == NULL) memset(&falafel_gui.callbacks, 0, sizeof(falafel_gui.callbacks));
    else falafel_gui.callbacks = *callbacks;
}

void falafel_gui_open_settings(void) { falafel_gui_navigate(FALAFEL_PAGE_SETTINGS); }
