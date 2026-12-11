#include "falafel_gui_internal.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *message_list;
static lv_obj_t *empty_label;
typedef struct { uint8_t id[16]; bool sent, read; lv_obj_t *row,*message,*label,*status; } message_view;
static message_view views[1024];
static unsigned view_count;

bool falafel_gui_send_preset(void)
{
    if (!falafel_gui.callbacks.on_send_message ||
        !falafel_gui.callbacks.on_send_message("Sto arrivando", falafel_gui.callbacks.user_data)) {
        falafel_gui_show_notification("Invio non disponibile");
        return false;
    }
    return true;
}
static void preset_clicked(lv_event_t *event) { (void)event; falafel_gui_send_preset(); }

lv_obj_t *falafel_messages_create(lv_obj_t *parent)
{
    view_count=0;
    lv_obj_t *root = falafel_page_create(parent, "Messaggi");

    message_list = lv_obj_create(root);
    lv_obj_set_size(message_list, LV_PCT(74), LV_PCT(48));
    lv_obj_align(message_list, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_y(message_list, LV_PCT(22));
    lv_obj_set_style_bg_color(message_list, lv_color_hex(FALAFEL_COLOR_SAGE), 0);
    lv_obj_set_style_border_color(message_list, lv_color_hex(FALAFEL_COLOR_SAGE), 0);
    lv_obj_set_style_border_width(message_list, 2, 0);
    lv_obj_set_style_radius(message_list, 8, 0);
    lv_obj_set_style_pad_all(message_list, 3, 0);
    lv_obj_set_style_pad_row(message_list, 8, 0);
    lv_obj_set_flex_flow(message_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(message_list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(message_list, LV_SCROLLBAR_MODE_ACTIVE);
    lv_obj_set_style_bg_color(message_list, lv_color_hex(FALAFEL_COLOR_HORN_BLUE), LV_PART_SCROLLBAR);

    empty_label = falafel_theme_create_label(message_list, "Nessun messaggio disponibile",
        &lv_font_montserrat_16, FALAFEL_COLOR_CREAM);
    lv_obj_set_width(empty_label,LV_PCT(100));lv_label_set_long_mode(empty_label,LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(empty_label,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_t *preset = falafel_page_button(root, "Invia: Sto arrivando", 68, 72);
    lv_obj_set_height(preset,LV_PCT(9));falafel_theme_style_primary(preset);
    lv_obj_set_style_text_font(lv_obj_get_child(preset,0),&lv_font_montserrat_16,0);
    lv_obj_add_event_cb(preset, preset_clicked, LV_EVENT_CLICKED, NULL);
    falafel_page_back(root, LV_SYMBOL_LEFT " Indietro");
    return root;
}

static void add_row(const char *text, bool sent, message_view *view)
{
    if (message_list == NULL || text == NULL || text[0] == '\0') return;
    bool follow=lv_obj_get_scroll_bottom(message_list)<=12;
    lv_obj_add_flag(empty_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *row = lv_obj_create(message_list);
    lv_obj_set_width(row, LV_PCT(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_pad_all(row, 0, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *message = lv_obj_create(row);
    lv_obj_set_width(message, LV_PCT(86));
    lv_obj_set_height(message, LV_SIZE_CONTENT);
    lv_obj_align(message, sent ? LV_ALIGN_TOP_RIGHT : LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(message, lv_color_hex(
        sent ? FALAFEL_COLOR_PEER : FALAFEL_COLOR_SURFACE), 0);
    lv_obj_set_style_border_color(message, lv_color_hex(FALAFEL_COLOR_SAGE), 0);
    lv_obj_set_style_border_width(message, 2, 0);
    lv_obj_set_style_radius(message, 6, 0);
    lv_obj_set_style_pad_all(message, 8, 0);
    lv_obj_clear_flag(message, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_flex_flow(message,LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(message,5,0);
    lv_obj_t *label = falafel_theme_create_label(message, text, lv_obj_get_width(falafel_gui.content)>=400?&lv_font_montserrat_18:&lv_font_montserrat_16,
                                                  FALAFEL_COLOR_CREAM);
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_height(label, LV_SIZE_CONTENT);
    lv_obj_t *status=falafel_theme_create_label(message,"",&lv_font_montserrat_12,FALAFEL_COLOR_CREAM);
    lv_obj_set_style_text_opa(status,LV_OPA_80,0);
    lv_obj_set_width(status,LV_PCT(100));lv_label_set_long_mode(status,LV_LABEL_LONG_WRAP);
    lv_obj_add_flag(status,LV_OBJ_FLAG_HIDDEN);
    lv_obj_update_layout(message);
    lv_obj_set_height(row,lv_obj_get_height(message));
    if(view) { view->row=row; view->message=message; view->label=label;view->status=status; }
    if(follow)lv_obj_scroll_to_view(row, LV_ANIM_OFF);
}

void falafel_messages_add(const char *text, bool sent) { add_row(text,sent,NULL); }
void falafel_gui_message_update(const uint8_t id[16], bool sent, const char *text, uint8_t delivery, bool read)
{
    message_view *view=NULL;
    for(unsigned i=0;i<view_count;++i) if(views[i].sent==sent && !memcmp(views[i].id,id,16)) { view=&views[i]; break; }
    if(!view) {
        if(view_count==1024) return;
        view=&views[view_count++]; memset(view,0,sizeof(*view)); memcpy(view->id,id,16); view->sent=sent;
        add_row(text,sent,view);
    }
    view->read=read;
    const char *status=sent?(delivery==2?"Accettato dal destinatario":delivery==1?"In invio":"In attesa"):
        read?"Letto su questo dispositivo":"Da leggere";
    bool follow=lv_obj_get_scroll_bottom(message_list)<=12;
    if(strcmp(lv_label_get_text(view->label),text))lv_label_set_text(view->label,text);
    if(strcmp(lv_label_get_text(view->status),status))lv_label_set_text(view->status,status);
    lv_obj_clear_flag(view->status,LV_OBJ_FLAG_HIDDEN);
    lv_obj_update_layout(view->message);
    lv_obj_set_height(view->row,lv_obj_get_height(view->message));
    if(follow) {
        lv_obj_update_layout(message_list);
        lv_obj_scroll_to_y(message_list,lv_obj_get_scroll_y(message_list)+lv_obj_get_scroll_bottom(message_list),LV_ANIM_OFF);
    }
}
unsigned falafel_gui_message_count(void) { return view_count; }
unsigned falafel_gui_message_cache_bytes(void) { return (unsigned)sizeof(views); }
unsigned falafel_gui_message_unread_count(void)
{
    unsigned count=0; for(unsigned i=0;i<view_count;++i) if(!views[i].sent && !views[i].read) ++count;
    return count;
}
