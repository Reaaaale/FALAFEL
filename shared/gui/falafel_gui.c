#include "falafel_preferences.h"
#include <string.h>
#include "falafel_gui_internal.h"

falafel_gui_state_t falafel_gui = { .personality = FALAFEL_PERSONALITY_TAXI, .battery_percent = 100 };

static void notification_timeout(lv_timer_t *timer)
{
    lv_obj_add_flag(falafel_gui.notification, LV_OBJ_FLAG_HIDDEN); lv_timer_pause(timer);
}

void falafel_gui_create(void)
{
    falafel_preferences_init();
    falafel_gui.screen = lv_screen_active(); falafel_theme_apply_screen(falafel_gui.screen);
    lv_obj_clear_flag(falafel_gui.screen, LV_OBJ_FLAG_SCROLLABLE);
    falafel_gui.content = lv_obj_create(falafel_gui.screen);
    int32_t width = lv_display_get_horizontal_resolution(lv_display_get_default());
    int32_t height = lv_display_get_vertical_resolution(lv_display_get_default());
    int32_t diameter = width < height ? width : height;
    lv_obj_set_size(falafel_gui.content, diameter, diameter);
    lv_obj_align(falafel_gui.content, LV_ALIGN_CENTER, 0, 0); lv_obj_set_style_bg_opa(falafel_gui.content, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(falafel_gui.content, 0, 0); lv_obj_set_style_pad_all(falafel_gui.content, 0, 0);
    lv_obj_clear_flag(falafel_gui.content, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(falafel_gui.content, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_clip_corner(falafel_gui.content, true, 0);
    falafel_gui.home = falafel_home_create(falafel_gui.content);
    falafel_gui.messages = falafel_messages_create(falafel_gui.content);
    falafel_gui.composer = falafel_composer_create(falafel_gui.content);
    falafel_gui.menu = falafel_menu_create(falafel_gui.content);
    falafel_gui.games = falafel_games_create(falafel_gui.content);
    falafel_gui.sudoku = falafel_sudoku_view_create(falafel_gui.content);
    falafel_gui.settings = falafel_settings_create(falafel_gui.content);
    falafel_gui.prepare_composer = falafel_composer_reset;
    falafel_gui.messages_parent = FALAFEL_PAGE_HOME;
    falafel_gui.page = FALAFEL_PAGE_COUNT;
    /* Connection state remains available to callbacks, without rectangular chrome. */
    falafel_gui.status_bar = NULL;
    falafel_gui.notification = lv_obj_create(falafel_gui.content); lv_obj_set_size(falafel_gui.notification, LV_PCT(64), LV_PCT(15));
    lv_obj_align(falafel_gui.notification, LV_ALIGN_TOP_MID, 0, 0); lv_obj_set_y(falafel_gui.notification, LV_PCT(15));
    lv_obj_set_style_bg_color(falafel_gui.notification, lv_color_hex(FALAFEL_COLOR_NIGHT), 0);
    lv_obj_set_style_border_color(falafel_gui.notification, lv_color_hex(FALAFEL_COLOR_YELLOW), 0);
    lv_obj_set_style_border_width(falafel_gui.notification, 2, 0); lv_obj_set_style_radius(falafel_gui.notification, 8, 0);
    lv_obj_clear_flag(falafel_gui.notification, LV_OBJ_FLAG_SCROLLABLE);
    falafel_gui.notification_label = falafel_theme_create_label(falafel_gui.notification, "", &lv_font_montserrat_14, FALAFEL_COLOR_WHITE);
    lv_obj_set_width(falafel_gui.notification_label, LV_PCT(100));
    lv_label_set_long_mode(falafel_gui.notification_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(falafel_gui.notification_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_all(falafel_gui.notification, 6, 0);
    lv_obj_center(falafel_gui.notification_label); lv_obj_add_flag(falafel_gui.notification, LV_OBJ_FLAG_HIDDEN);
    falafel_gui.notification_timer = lv_timer_create(notification_timeout, 2500, NULL);
    lv_timer_pause(falafel_gui.notification_timer); falafel_gui_show_home();
}

void falafel_gui_set_wifi_connected(bool connected) { falafel_gui.wifi_connected = connected; if (falafel_gui.status_bar) falafel_status_bar_refresh(); }
void falafel_gui_set_peer_connected(bool connected) { falafel_gui.peer_connected = connected; if (falafel_gui.status_bar) falafel_status_bar_refresh(); }
void falafel_gui_set_battery_percent(uint8_t percent) { falafel_gui.battery_percent = percent > 100 ? 100 : percent; if (falafel_gui.status_bar) falafel_status_bar_refresh(); }
void falafel_gui_set_unread_count(uint16_t count) { falafel_gui.unread_count = count; if (falafel_gui.home) falafel_home_refresh(); }
void falafel_gui_show_notification(const char *text)
{
    if (!falafel_gui.notification || !text) return;
    lv_label_set_text(falafel_gui.notification_label, text); lv_obj_clear_flag(falafel_gui.notification, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(falafel_gui.notification); lv_timer_reset(falafel_gui.notification_timer); lv_timer_resume(falafel_gui.notification_timer);
}
void falafel_gui_add_received_message(const char *text) { falafel_messages_add(text, false); }
void falafel_gui_add_sent_message(const char *text) { falafel_messages_add(text, true); }
