#include "falafel_gui_internal.h"
#include "falafel_sudoku.h"
#include "falafel_sudoku_layout.h"
#include "falafel_ui_backend.h"
#include "falafel_preferences.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#if !LV_FONT_MONTSERRAT_28
#error "Large Sudoku digits require Montserrat 28; enable it in the LVGL font configuration"
#endif

static lv_obj_t *cells[36],*cell_labels[36],*status,*games_summary,*games_action;
static lv_obj_t *popup_overlay,*popup,*win_panel,*win_text,*win_time,*confirm_panel;
static lv_timer_t *game_timer;
static int selected=-1,diameter;
static bool suspended, confirm_resume;
static uint64_t checkpoint_ms,last_sample_ms;
static falafel_sudoku_session_t *session(void) {return falafel_preferences_sudoku();}
static uint64_t now(void)
{
    uint64_t time=falafel_ui_time_ms();
    return time?time:lv_tick_get(); /* Host test adapters may use LVGL ticks. */
}
static void label_text(lv_obj_t *label,const char *text)
{ if(strcmp(lv_label_get_text(label),text))lv_label_set_text(label,text); }
static void close_popup(void)
{ if(popup_overlay)lv_obj_add_flag(popup_overlay,LV_OBJ_FLAG_HIDDEN); }
static void summary(void)
{
    char text[256],best[32],time[32];falafel_sudoku_stats_t *stats=&session()->stats;
    falafel_sudoku_format_time(stats->best_ms,best);
    falafel_sudoku_format_time(session()->game.elapsed_ms,time);
    bool active=session()->has_game && (session()->game.state==FALAFEL_SUDOKU_PLAYING || session()->game.state==FALAFEL_SUDOKU_PAUSED);
    label_text(lv_obj_get_child(games_action,0),active?"Riprendi Sudoku":
        session()->has_game && session()->game.state==FALAFEL_SUDOKU_WON?"Rivedi risultato":"Gioca a Sudoku");
    if(active) snprintf(text,sizeof(text),"6 x 6 / Difficile\n%u/36 corrette / %s\nCompletate: %" PRIu64 "\nRecord: %s",
        falafel_sudoku_correct(&session()->game),time,stats->completed,stats->completed?best:"--:--");
    else snprintf(text,sizeof(text),"6 x 6 / Difficile\nCompletate: %" PRIu64 "\nRecord: %s",stats->completed,stats->completed?best:"--:--");
    label_text(games_summary,text);
}
void falafel_games_refresh(void) { if(games_summary)summary(); }
static void refresh_status(void)
{
    falafel_sudoku_t *game=&session()->game;char text[160],time[32];
    falafel_sudoku_format_time(game->elapsed_ms,time);
    snprintf(text,sizeof(text),"%s  %u/36  Errori:%" PRIu64,time,falafel_sudoku_correct(game),game->errors);
    label_text(status,text);
}
static void refresh(void)
{
    falafel_sudoku_t *game=&session()->game;
    for(unsigned i=0;i<36;++i) {
        char digit[2]={game->cells[i]?(char)('0'+game->cells[i]):'\0','\0'};
        label_text(cell_labels[i],digit);
        bool wrong=game->cells[i] && game->cells[i]!=game->solution[i];
        bool is_selected=(int)i==selected;
        bool peer=selected>=0 && ((int)i/6==selected/6 || (int)i%6==selected%6 ||
            ((int)i/12==selected/12 && (int)i%6/3==selected%6/3));
        bool equal=selected>=0 && game->cells[selected] && game->cells[i]==game->cells[selected];
        uint32_t bg=is_selected?FALAFEL_COLOR_CREAM:equal?FALAFEL_COLOR_MUTED:
            peer?FALAFEL_COLOR_PEER:game->clues[i]?FALAFEL_COLOR_MUTED:FALAFEL_COLOR_SURFACE;
        lv_obj_set_style_bg_color(cells[i],lv_color_hex(bg),0);
        lv_obj_set_style_text_color(cell_labels[i],lv_color_hex(is_selected?FALAFEL_COLOR_INK:FALAFEL_COLOR_CREAM),0);
        lv_obj_set_style_border_width(cells[i],wrong || is_selected?3:1,0);
        lv_obj_set_style_border_color(cells[i],lv_color_hex(wrong || is_selected?FALAFEL_COLOR_ACCENT:FALAFEL_COLOR_SAGE),0);
    }
    refresh_status();summary();
    if(game->state==FALAFEL_SUDOKU_WON) {
        char text[256],time[32],best[32];
        falafel_sudoku_format_time(game->elapsed_ms,time);
        falafel_sudoku_format_time(session()->stats.best_ms,best);
        label_text(win_time,time);
        snprintf(text,sizeof(text),"Errori: %" PRIu64 "\nRecord: %s%s",game->errors,best,
            game->new_record?"\nNuovo record personale!":"");
        label_text(win_text,text);close_popup();
        lv_obj_clear_flag(win_panel,LV_OBJ_FLAG_HIDDEN);
    } else lv_obj_add_flag(win_panel,LV_OBJ_FLAG_HIDDEN);
}
void falafel_sudoku_view_open(void)
{
    if(!session()->has_game) {
        uint32_t day=0;falafel_ui_local_day(&day);
        falafel_sudoku_new(session(),day,now());falafel_preferences_sudoku_changed();
    } else if(!suspended && session()->game.state==FALAFEL_SUDOKU_PAUSED) {
        falafel_sudoku_begin(session(),now());falafel_preferences_sudoku_changed();
    }
    selected=-1;close_popup();checkpoint_ms=session()->game.elapsed_ms;last_sample_ms=now();refresh();
}
void falafel_sudoku_view_leave(void)
{
    close_popup();
    if(confirm_panel)lv_obj_add_flag(confirm_panel,LV_OBJ_FLAG_HIDDEN);
    if(session()->has_game && session()->game.state==FALAFEL_SUDOKU_PLAYING) {
        uint64_t time=now();
        falafel_sudoku_pause(&session()->game,last_sample_ms && time>last_sample_ms+2000?last_sample_ms:time);
        falafel_preferences_sudoku_changed();
    }
    if(games_summary)summary();
}
void falafel_gui_set_suspended(bool value)
{
    if(suspended==value)return;
    suspended=value;
    if(value)falafel_sudoku_view_leave();
    else if(falafel_gui.page==FALAFEL_PAGE_SUDOKU)falafel_sudoku_view_open();
}
static void tick(lv_timer_t *timer)
{
    (void)timer;
    if(falafel_gui.page==FALAFEL_PAGE_SUDOKU && !suspended && session()->has_game) {
        uint64_t time=now();
        if(session()->game.state==FALAFEL_SUDOKU_PLAYING && last_sample_ms && time>last_sample_ms+2000) {
            /* An unobserved OS/debugger suspension must not count as play. */
            falafel_sudoku_pause(&session()->game,last_sample_ms);
            falafel_sudoku_begin(session(),time);falafel_preferences_sudoku_changed();
        }
        falafel_sudoku_tick(&session()->game,time);last_sample_ms=time;refresh_status();
        if(session()->game.state==FALAFEL_SUDOKU_PLAYING && session()->game.elapsed_ms-checkpoint_ms>=5000) {
            checkpoint_ms=session()->game.elapsed_ms;falafel_preferences_sudoku_changed();
        }
    }
    falafel_preferences_poll(lv_tick_get());
}
static void close_clicked(lv_event_t *event)
{ (void)event;close_popup(); }
static void dismiss(lv_event_t *event)
{
    if(lv_event_get_target(event)==popup_overlay)close_popup();
}
static void select_cell(lv_event_t *event)
{
    unsigned cell=(unsigned)(uintptr_t)lv_event_get_user_data(event);
    falafel_sudoku_t *game=&session()->game;
    if(suspended || game->state==FALAFEL_SUDOKU_WON)return;
    if(game->clues[cell]) { selected=(int)cell;close_popup();refresh();return; }
    if(falafel_sudoku_begin(session(),now()))falafel_preferences_sudoku_changed();
    selected=(int)cell;refresh();
    lv_obj_update_layout(falafel_gui.sudoku);
    lv_area_t a,root;lv_obj_get_coords(cells[cell],&a);lv_obj_get_coords(falafel_gui.sudoku,&root);
    falafel_sudoku_rect_t box={a.x1-root.x1,a.y1-root.y1,a.x2-a.x1+1,a.y2-a.y1+1};
    falafel_sudoku_rect_t place=falafel_sudoku_popup_rect(diameter,box);
    lv_obj_set_pos(popup,place.x,place.y);lv_obj_set_size(popup,place.w,place.h);
    lv_obj_clear_flag(popup_overlay,LV_OBJ_FLAG_HIDDEN);lv_obj_move_foreground(popup_overlay);
}
static void enter_number(lv_event_t *event)
{
    if(selected>=0 && !suspended && falafel_sudoku_set(session(),(unsigned)selected,
        (uint8_t)(uintptr_t)lv_event_get_user_data(event),now()))falafel_preferences_sudoku_changed();
    close_popup();refresh();
}
static void start_new(lv_event_t *event)
{
    (void)event;uint32_t day=0;falafel_ui_local_day(&day);
    falafel_sudoku_new(session(),day,now());falafel_preferences_sudoku_changed();
    lv_obj_add_flag(confirm_panel,LV_OBJ_FLAG_HIDDEN);
    selected=-1;checkpoint_ms=0;last_sample_ms=now();close_popup();refresh();
}
static void cancel_new(lv_event_t *event)
{
    (void)event;lv_obj_add_flag(confirm_panel,LV_OBJ_FLAG_HIDDEN);
    if(confirm_resume && !suspended) {
        falafel_sudoku_begin(session(),now());last_sample_ms=now();
        falafel_preferences_sudoku_changed();
    }
}
static void new_game(lv_event_t *event)
{
    (void)event;
    if(session()->has_game && (session()->game.state==FALAFEL_SUDOKU_PLAYING || session()->game.state==FALAFEL_SUDOKU_PAUSED)) {
        confirm_resume=session()->game.state==FALAFEL_SUDOKU_PLAYING;
        if(confirm_resume) { falafel_sudoku_pause(&session()->game,now());falafel_preferences_sudoku_changed(); }
        close_popup();refresh_status();lv_obj_clear_flag(confirm_panel,LV_OBJ_FLAG_HIDDEN);
    } else start_new(NULL);
}
static void back(lv_event_t *event)
{ (void)event;falafel_gui_navigate(FALAFEL_PAGE_GAMES); }
static void open_sudoku(lv_event_t *event)
{ (void)event;falafel_gui_navigate(FALAFEL_PAGE_SUDOKU); }
lv_obj_t *falafel_games_create(lv_obj_t *parent)
{
    lv_obj_t *root=falafel_page_create(parent,"Giochi");
    lv_obj_t *button=falafel_page_button(root,"Gioca a Sudoku",64,29);
    games_action=button;falafel_theme_style_primary(button);
    lv_obj_add_event_cb(button,open_sudoku,LV_EVENT_CLICKED,NULL);
    games_summary=falafel_theme_create_label(root,"",&lv_font_montserrat_16,FALAFEL_COLOR_CREAM);
    lv_obj_set_width(games_summary,LV_PCT(64));lv_label_set_long_mode(games_summary,LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(games_summary,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_align(games_summary,LV_ALIGN_TOP_MID,0,0);lv_obj_set_y(games_summary,LV_PCT(45));summary();
    falafel_page_back(root,LV_SYMBOL_LEFT " Menu");return root;
}
static void deleted(lv_event_t *event)
{ (void)event;lv_timer_delete(game_timer);game_timer=NULL;popup_overlay=NULL; }
static lv_obj_t *button(lv_obj_t *parent,const char *text,int x,int y,int w,int h,lv_event_cb_t callback,uintptr_t data)
{
    lv_obj_t *b=lv_button_create(parent);falafel_theme_style_button(b,FALAFEL_COLOR_SURFACE);
    lv_obj_set_style_pad_all(b,0,0);lv_obj_set_pos(b,x,y);lv_obj_set_size(b,w,h);
    lv_obj_t *label=falafel_theme_create_label(b,text,&lv_font_montserrat_16,FALAFEL_COLOR_CREAM);
    lv_obj_center(label);lv_obj_add_event_cb(b,callback,LV_EVENT_CLICKED,(void *)data);return b;
}
lv_obj_t *falafel_sudoku_view_create(lv_obj_t *parent)
{
    suspended=false;selected=-1;lv_obj_update_layout(parent);diameter=lv_obj_get_width(parent);
    lv_obj_t *root=falafel_page_create(parent,"Sudoku");
    lv_obj_t *title=lv_obj_get_child(root,0);
    lv_obj_set_y(title,LV_PCT(diameter<400?2:4));
    lv_obj_set_style_text_font(title,diameter<400?&lv_font_montserrat_16:&lv_font_montserrat_22,0);
    status=falafel_theme_create_label(root,"00:00  0/36  Errori:0",&lv_font_montserrat_16,FALAFEL_COLOR_CREAM);
    lv_obj_set_width(status,LV_PCT(54));lv_obj_set_style_text_align(status,LV_TEXT_ALIGN_CENTER,0);
    if(diameter<400)lv_obj_set_style_text_font(status,&lv_font_montserrat_14,0);
    lv_label_set_long_mode(status,LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_align(status,LV_ALIGN_TOP_MID,0,0);lv_obj_set_y(status,LV_PCT(diameter<400?9:10));
    falafel_sudoku_rect_t grid=falafel_sudoku_board_rect(diameter);
    int edge=grid.w,top=grid.y,left=grid.x;
    lv_obj_t *board=lv_obj_create(root);lv_obj_remove_style_all(board);
    lv_obj_set_pos(board,left,top);lv_obj_set_size(board,edge,edge);lv_obj_clear_flag(board,LV_OBJ_FLAG_SCROLLABLE);
    for(unsigned i=0;i<36;++i) {
        int r=(int)i/6,c=(int)i%6;
        cells[i]=button(board,"",c*edge/6,r*edge/6,(c+1)*edge/6-c*edge/6,(r+1)*edge/6-r*edge/6,select_cell,i);
        lv_obj_set_style_radius(cells[i],3,0);cell_labels[i]=lv_obj_get_child(cells[i],0);
        lv_obj_set_style_text_font(cell_labels[i],diameter>=400?&lv_font_montserrat_28:&lv_font_montserrat_22,0);
    }
    for(unsigned separator=0;separator<3;++separator) {
        bool vertical=separator==0;int position=vertical?edge/2:(int)separator*edge/3;
        lv_obj_t *line=lv_obj_create(board);lv_obj_remove_style_all(line);lv_obj_clear_flag(line,LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(line,lv_color_hex(FALAFEL_COLOR_CREAM),0);lv_obj_set_style_bg_opa(line,LV_OPA_COVER,0);
        lv_obj_set_size(line,vertical?2:edge,vertical?edge:2);lv_obj_set_pos(line,vertical?position-1:0,vertical?0:position-1);
    }
    lv_obj_t *back_button=button(root,"Indietro",diameter*29/100,diameter*86/100,diameter*20/100,diameter*9/100,back,0);
    lv_obj_t *new_button=button(root,"Nuova",diameter*51/100,diameter*86/100,diameter*20/100,diameter*9/100,new_game,0);
    lv_obj_set_ext_click_area(back_button,1);lv_obj_set_ext_click_area(new_button,1);
    if(diameter<400) {
        lv_obj_set_style_text_font(lv_obj_get_child(back_button,0),&lv_font_montserrat_14,0);
        lv_obj_set_style_text_font(lv_obj_get_child(new_button,0),&lv_font_montserrat_14,0);
    }
    win_panel=falafel_page_create(root,"Complimenti!");
    lv_obj_set_style_bg_color(win_panel,lv_color_hex(FALAFEL_COLOR_SAGE),0);lv_obj_set_style_bg_opa(win_panel,LV_OPA_COVER,0);
    lv_obj_set_style_text_font(lv_obj_get_child(win_panel,0),diameter>=400?&lv_font_montserrat_28:&lv_font_montserrat_22,0);
    win_time=falafel_theme_create_label(win_panel,"",&lv_font_montserrat_28,FALAFEL_COLOR_CREAM);
    lv_obj_align(win_time,LV_ALIGN_TOP_MID,0,diameter*27/100);
    lv_obj_t *win_body=lv_obj_create(win_panel);lv_obj_remove_style_all(win_body);
    lv_obj_set_size(win_body,LV_PCT(70),LV_PCT(22));lv_obj_set_scroll_dir(win_body,LV_DIR_VER);
    lv_obj_align(win_body,LV_ALIGN_TOP_MID,0,diameter*38/100);
    win_text=falafel_theme_create_label(win_body,"",diameter>=400?&lv_font_montserrat_18:&lv_font_montserrat_16,FALAFEL_COLOR_CREAM);
    lv_obj_set_width(win_text,LV_PCT(100));lv_label_set_long_mode(win_text,LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(win_text,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_t *again=falafel_page_button(win_panel,"Nuova partita",58,62);falafel_theme_style_primary(again);lv_obj_add_event_cb(again,new_game,LV_EVENT_CLICKED,NULL);
    lv_obj_t *games=falafel_page_button(win_panel,"Torna ai giochi",58,78);lv_obj_add_event_cb(games,back,LV_EVENT_CLICKED,NULL);
    lv_obj_add_flag(win_panel,LV_OBJ_FLAG_HIDDEN);
    confirm_panel=falafel_page_create(root,"Nuova partita?");
    lv_obj_set_style_bg_color(confirm_panel,lv_color_hex(FALAFEL_COLOR_SAGE),0);
    lv_obj_set_style_bg_opa(confirm_panel,LV_OPA_COVER,0);
    lv_obj_t *warning=falafel_theme_create_label(confirm_panel,"Il Sudoku in corso verra sostituito.\nLe statistiche restano salvate.",
        diameter>=400?&lv_font_montserrat_18:&lv_font_montserrat_16,FALAFEL_COLOR_CREAM);
    lv_obj_set_width(warning,LV_PCT(66));lv_label_set_long_mode(warning,LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(warning,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_align(warning,LV_ALIGN_TOP_MID,0,diameter*30/100);
    lv_obj_t *keep=falafel_page_button(confirm_panel,"Continua partita",64,57);
    falafel_theme_style_primary(keep);lv_obj_add_event_cb(keep,cancel_new,LV_EVENT_CLICKED,NULL);
    lv_obj_t *replace=falafel_page_button(confirm_panel,"Inizia nuova",58,73);
    lv_obj_add_event_cb(replace,start_new,LV_EVENT_CLICKED,NULL);
    lv_obj_add_flag(confirm_panel,LV_OBJ_FLAG_HIDDEN);
    popup_overlay=lv_obj_create(root);lv_obj_remove_style_all(popup_overlay);
    lv_obj_set_size(popup_overlay,LV_PCT(100),LV_PCT(100));lv_obj_add_flag(popup_overlay,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(popup_overlay,LV_OBJ_FLAG_SCROLLABLE);lv_obj_add_event_cb(popup_overlay,dismiss,LV_EVENT_CLICKED,NULL);
    popup=lv_obj_create(popup_overlay);lv_obj_remove_style_all(popup);
    lv_obj_set_style_bg_color(popup,lv_color_hex(FALAFEL_COLOR_SURFACE),0);lv_obj_set_style_bg_opa(popup,LV_OPA_COVER,0);
    lv_obj_set_style_border_width(popup,2,0);lv_obj_set_style_border_color(popup,lv_color_hex(FALAFEL_COLOR_CREAM),0);
    lv_obj_set_style_radius(popup,12,0);lv_obj_clear_flag(popup,LV_OBJ_FLAG_SCROLLABLE);
    int pw=diameter*39/100,ph=diameter*34/100,pad=6,gap=3;
    lv_obj_set_size(popup,pw,ph);
    int kw=(pw-2*pad-2*gap)/3,kh=(ph-2*pad-2*gap)/3;
    for(unsigned i=0;i<6;++i) {
        char digit[2]={(char)('1'+i),0};
        lv_obj_t *key=button(popup,digit,pad+(int)(i%3)*(kw+gap),pad+(int)(i/3)*(kh+gap),kw,kh,enter_number,i+1);
        lv_obj_set_style_text_font(lv_obj_get_child(key,0),diameter>=400?&lv_font_montserrat_22:&lv_font_montserrat_18,0);
        lv_obj_set_style_bg_color(key,lv_color_hex(FALAFEL_COLOR_SAGE),0);
    }
    button(popup,"Canc",pad,pad+2*(kh+gap),kw*2+gap,kh,enter_number,0);
    button(popup,LV_SYMBOL_CLOSE,pad+2*(kw+gap),pad+2*(kh+gap),kw,kh,close_clicked,0);
    close_popup();game_timer=lv_timer_create(tick,250,NULL);
    lv_obj_add_event_cb(root,deleted,LV_EVENT_DELETE,NULL);return root;
}
