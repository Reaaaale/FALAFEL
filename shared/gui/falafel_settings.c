#include "falafel_gui_internal.h"
#include "falafel_ui_backend.h"
#include "falafel_preferences.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *choices[5], *body, *heading, *row_keys[5], *row_values[5], *slider, *brightness_label, *network_config;
static lv_timer_t *refresh_timer;
static int section = -1;
static const char *titles[] = {"Wi-Fi", "Relay", "Display", "Dispositivo", "Diagnostica"};
static const char *available(const char *text) { return text[0] ? text : "Non disponibile"; }
static const char *connection(falafel_ui_connection_t state)
{
    switch (state) {
    case FALAFEL_UI_ONLINE: return "Connesso";
    case FALAFEL_UI_OFFLINE: return "Disconnesso";
    case FALAFEL_UI_DISABLED: return "Non attivo in questa versione";
    default: return "Non disponibile";
    }
}
static void set_text(lv_obj_t *label,const char *text)
{ if(strcmp(lv_label_get_text(label),text))lv_label_set_text(label,text); }
static void detail(unsigned row,const char *key,const char *value)
{
    lv_obj_clear_flag(lv_obj_get_parent(row_keys[row]),LV_OBJ_FLAG_HIDDEN);
    set_text(row_keys[row],key);set_text(row_values[row],value);
}
static void refresh(lv_timer_t *timer)
{
    (void)timer;
    if (falafel_gui.page != FALAFEL_PAGE_SETTINGS || section < 0) return;
    falafel_ui_status_t s;falafel_ui_read_status(&s);
    for(unsigned i=0;i<5;++i)lv_obj_add_flag(lv_obj_get_parent(row_keys[i]),LV_OBJ_FLAG_HIDDEN);
    switch (section) {
    case 0:
        detail(0,"Stato",connection(s.wifi));
        if(s.ssid[0])detail(1,"Rete",s.ssid);
        if(s.ip[0])detail(2,"Indirizzo IP",s.ip);
        detail(3,"Configurazione","Non ancora disponibile");break;
    case 1:
        detail(0,"Stato",connection(s.relay));
        detail(1,"Diagnostica",available(s.relay_info));
        detail(2,"Riconnessione manuale","Non ancora disponibile");break;
    case 2:
        detail(0,"Luminosita",s.brightness_available?"Regola con il cursore":"Non disponibile su questa piattaforma");
        detail(1,"Salvataggio",s.brightness_persistent?falafel_preferences_status():"Non disponibile");
        if (s.brightness_available) {
            lv_obj_clear_flag(slider, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(brightness_label, LV_OBJ_FLAG_HIDDEN);
            char percent[16];snprintf(percent,sizeof(percent),"%u%%",(unsigned)s.brightness);
            set_text(brightness_label,percent);
            if (!lv_obj_has_state(slider, LV_STATE_PRESSED)) lv_slider_set_value(slider, s.brightness, LV_ANIM_OFF);
        } else {
            lv_obj_add_flag(slider, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(brightness_label, LV_OBJ_FLAG_HIDDEN);
        }
        if (s.brightness_writable) lv_obj_remove_state(slider, LV_STATE_DISABLED);
        else lv_obj_add_state(slider, LV_STATE_DISABLED);
        break;
    case 3:
        detail(0,"Nome",available(s.name));detail(1,"Versione",available(s.version));
        detail(2,"Identificativo",available(s.device_id));break;
    default:
        detail(0,"Componenti",available(s.components));detail(1,"Sistema",available(s.system));
        detail(2,"Archivio locale",falafel_preferences_status());detail(3,"Errore recente",available(s.error));break;
    }
}
static void brightness_changed(lv_event_t *event)
{
    uint8_t value = (uint8_t)lv_slider_get_value(lv_event_get_target(event));
    if (!falafel_ui_set_brightness(value)) lv_label_set_text(brightness_label, "Non disponibile");
    else {
        falafel_preferences_brightness(value);
        lv_label_set_text_fmt(brightness_label, "%u%% richiesto", (unsigned)value);
    }
}
static void choose(lv_event_t *event)
{
    section = (int)(uintptr_t)lv_event_get_user_data(event);
    set_text(heading,titles[section]);
    for (unsigned i = 0; i < 5; ++i) lv_obj_add_flag(choices[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(body, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_height(body, LV_PCT(section == 2 ? 29 : section == 0 ? 36 : 52));
    if (section == 0) lv_obj_clear_flag(network_config, LV_OBJ_FLAG_HIDDEN);
    if (section == 2) {
        lv_obj_clear_flag(slider, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(brightness_label, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_scroll_to_y(body, 0, LV_ANIM_OFF);
    refresh(NULL);
}
void falafel_settings_open(void)
{
    section = -1;
    set_text(heading,"Impostazioni");
    for (unsigned i = 0; i < 5; ++i) lv_obj_clear_flag(choices[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(body, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(slider, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(brightness_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(network_config, LV_OBJ_FLAG_HIDDEN);
}
bool falafel_settings_back(void)
{
    if (section < 0) return false;
    falafel_settings_open();
    return true;
}
static void deleted(lv_event_t *event)
{
    (void)event;
    lv_timer_delete(refresh_timer);
    refresh_timer = NULL;
}
lv_obj_t *falafel_settings_create(lv_obj_t *parent)
{
    lv_obj_t *root = falafel_page_create(parent, "Impostazioni");
    heading=lv_obj_get_child(root,0);
    for (unsigned i = 0; i < 5; ++i) {
        choices[i] = falafel_page_button(root, titles[i], 64, 24 + 11 * (int)i);
        lv_obj_set_height(choices[i], LV_PCT(10));
        lv_obj_set_ext_click_area(choices[i], 1);
        lv_obj_add_event_cb(choices[i], choose, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
    }
    lv_obj_t *scroll = lv_obj_create(root);
    lv_obj_remove_style_all(scroll);
    lv_obj_set_size(scroll, LV_PCT(64), LV_PCT(43));
    lv_obj_align(scroll, LV_ALIGN_TOP_MID, 0, 0); lv_obj_set_y(scroll, LV_PCT(26));
    lv_obj_set_scroll_dir(scroll, LV_DIR_VER);
    body=scroll;
    lv_obj_set_width(scroll,LV_PCT(70));lv_obj_set_y(scroll,LV_PCT(24));
    lv_obj_set_flex_flow(scroll,LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(scroll,12,0);
    for(unsigned i=0;i<5;++i) {
        lv_obj_t *row=lv_obj_create(scroll);lv_obj_remove_style_all(row);
        lv_obj_set_width(row,LV_PCT(100));lv_obj_set_height(row,LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(row,LV_FLEX_FLOW_COLUMN);lv_obj_set_style_pad_row(row,3,0);
        lv_obj_clear_flag(row,LV_OBJ_FLAG_SCROLLABLE);
        row_keys[i]=falafel_theme_create_label(row,"",&lv_font_montserrat_14,FALAFEL_COLOR_CREAM);
        lv_obj_set_style_text_opa(row_keys[i],LV_OPA_70,0);
        row_values[i]=falafel_theme_create_label(row,"",lv_obj_get_width(parent)>=400?&lv_font_montserrat_18:&lv_font_montserrat_16,FALAFEL_COLOR_CREAM);
        lv_obj_set_width(row_values[i],LV_PCT(100));lv_label_set_long_mode(row_values[i],LV_LABEL_LONG_WRAP);
    }
    slider = lv_slider_create(root);
    lv_obj_set_size(slider, LV_PCT(55), 24);
    lv_obj_align(slider, LV_ALIGN_TOP_MID, 0, 0); lv_obj_set_y(slider, LV_PCT(60));
    lv_slider_set_range(slider, 10, 100);
    lv_obj_set_ext_click_area(slider, 10);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_bg_color(slider, lv_color_hex(FALAFEL_COLOR_SURFACE), LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider, lv_color_hex(FALAFEL_COLOR_ACCENT), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, lv_color_hex(FALAFEL_COLOR_CREAM), LV_PART_KNOB);
    lv_obj_add_event_cb(slider, brightness_changed, LV_EVENT_RELEASED, NULL);
    brightness_label = falafel_theme_create_label(root, "Non disponibile", &lv_font_montserrat_16, FALAFEL_COLOR_CREAM);
    lv_obj_align(brightness_label, LV_ALIGN_TOP_MID, 0, 0); lv_obj_set_y(brightness_label, LV_PCT(70));
    network_config = falafel_page_button(root, "Configura rete", 58, 66);
    lv_obj_set_height(network_config, LV_PCT(9));
    lv_obj_add_state(network_config, LV_STATE_DISABLED);
    lv_obj_set_style_bg_opa(network_config, LV_OPA_50, LV_STATE_DISABLED);
    falafel_page_back(root, LV_SYMBOL_LEFT " Indietro");
    refresh_timer = lv_timer_create(refresh, 1000, NULL);
    lv_obj_add_event_cb(root, deleted, LV_EVENT_DELETE, NULL);
    falafel_settings_open();
    return root;
}
