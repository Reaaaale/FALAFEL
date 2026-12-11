#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include "src/draw/lv_image_decoder_private.h"
#include "src/core/lv_global.h"
#include "falafel_gui_internal.h"
#include "graphics_gui.h"
#include "graphics_layout.h"
#include "graphics_display_policy.h"
#include "falafel_sudoku.h"
#include "falafel_ui_backend.h"
#include "falafel_preferences.h"

static lv_indev_t *pointer;
static lv_indev_data_t sample;
static unsigned callbacks, drawn;
static const void *previous;
static const void *observed[32];
_Alignas(4) static uint8_t pixels[FALAFEL_DISPLAY_BUFFER_BYTES];
_Alignas(4) static uint8_t pixels_second[FALAFEL_DISPLAY_BUFFER_BYTES];
static uint16_t framebuffer[480 * 480];
static unsigned decoder_opens;
static unsigned layer_opens, flush_count;
static size_t flushed_bytes;
static lv_image_decoder_open_f_t original_open;
static unsigned completed_traces;
static uint32_t emulated_flush_ms;
static lv_obj_t *character;
extern const uint32_t falafel_asset_hashes[FALAFEL_PERSONALITY_COUNT][FALAFEL_ROTATION_FRAME_COUNT];
extern const lv_area_t falafel_asset_bounds;

static void verify_assets(void)
{
    for (unsigned outfit = 0; outfit < FALAFEL_PERSONALITY_COUNT; ++outfit) {
        for (unsigned frame = 0; frame < 24; ++frame) {
            const lv_image_dsc_t *asset = &falafel_asset_rotation[outfit][frame];
            lv_image_decoder_dsc_t decoded;
            lv_image_decoder_args_t args = {.no_cache = true};
            assert(asset->header.w == lv_area_get_width(&falafel_asset_bounds));
            assert(asset->header.h == lv_area_get_height(&falafel_asset_bounds));
            assert(asset->header.cf == LV_COLOR_FORMAT_RGB565);
            assert(lv_image_decoder_open(&decoded, asset, &args) == LV_RESULT_OK);
            assert(decoded.decoded && decoded.decoded->header.stride == asset->header.w * 2);
            uint16_t background = ((FALAFEL_COLOR_SAGE >> 8) & 0xf800) |
                ((FALAFEL_COLOR_SAGE >> 5) & 0x07e0) | ((FALAFEL_COLOR_SAGE >> 3) & 0x001f);
            assert((decoded.decoded->data[0] | (decoded.decoded->data[1] << 8)) == background);
            uint32_t hash = 2166136261u;
            for (unsigned i = 0; i < asset->header.w * asset->header.h * 2u; ++i)
                hash = (hash ^ decoded.decoded->data[i]) * 16777619u;
            assert(hash == falafel_asset_hashes[outfit][frame]);
            lv_image_decoder_close(&decoded);
        }
    }
}

static void traced(const falafel_graphics_turn_stats_t *stats)
{
    assert(!falafel_gui_is_personality_animating());
    assert(stats->frame_steps == 24);
    /* Host ticks are simulated; this checks instrumentation, not S3 throughput. */
    assert(stats->release_to_render_ms >= 280);
    if (emulated_flush_ms) assert(stats->release_to_render_ms >= 1000);
    else assert(stats->release_to_render_ms < 1000);
    assert(stats->flushes > 0);
    printf("Trace: release_to_render_ms=%u frame_steps=%u emulated_flush_ms=%u\n",
        stats->release_to_render_ms, stats->frame_steps, emulated_flush_ms);
    ++completed_traces;
}

static lv_result_t count_decoder_open(lv_image_decoder_t *decoder, lv_image_decoder_dsc_t *dsc)
{
    /* BIN also opens temporary clipping layers; count compressed sprites only. */
    if (dsc->header.flags & LV_IMAGE_FLAGS_COMPRESSED) ++decoder_opens;
    if (dsc->header.flags & LV_IMAGE_FLAGS_ALLOCATED) ++layer_opens;
    return original_open(decoder, dsc);
}

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *data)
{
    size_t width = (size_t)(area->x2 - area->x1 + 1);
    ++flush_count;
    flushed_bytes += width * (size_t)(area->y2 - area->y1 + 1) * 2;
    for (int32_t y = area->y1; y <= area->y2; ++y)
        memcpy(&framebuffer[y * 480 + area->x1],
            data + (y - area->y1) * width * 2, width * 2);
    lv_tick_inc(emulated_flush_ms);
    lv_display_flush_ready(display);
}

static void capture(void)
{
    const char *prefix = getenv("FALAFEL_GRAPHICS_CAPTURE");
    if (!prefix) return;
    char name[512];
    snprintf(name, sizeof(name), "%s-%u.ppm", prefix, (unsigned)falafel_gui.personality);
    FILE *file = fopen(name, "wb");
    assert(file);
    fprintf(file, "P6\n480 480\n255\n");
    for (unsigned i = 0; i < 480 * 480; ++i) {
        unsigned value = framebuffer[i];
        unsigned red = value >> 11, green = (value >> 5) & 63, blue = value & 31;
        uint8_t rgb[] = {(uint8_t)((red << 3) | (red >> 2)),
            (uint8_t)((green << 2) | (green >> 4)), (uint8_t)((blue << 3) | (blue >> 2))};
        assert(fwrite(rgb, 1, 3, file) == 3);
    }
    assert(fclose(file) == 0);
}

static void read_touch(lv_indev_t *device, lv_indev_data_t *data)
{
    (void)device;
    *data = sample;
}

static void round_invalidated_area(lv_event_t *event)
{
    falafel_graphics_round_area(lv_event_get_param(event));
}

static void changed(falafel_personality_t personality, void *data)
{
    (void)data;
    assert(!falafel_gui_is_personality_animating());
    assert(falafel_gui.personality == personality);
    ++callbacks;
}

static void record_draw(lv_event_t *event)
{
    const void *source = lv_image_get_src(lv_event_get_target(event));
    if (source == previous) return;
    assert(drawn < 32);
    observed[drawn++] = source;
    previous = source;
}

static void watch_images(lv_obj_t *object)
{
    if (lv_obj_check_type(object, &lv_image_class)) {
        character = object;
        assert(lv_image_get_scale_x(object) == 256 && lv_image_get_scale_y(object) == 256);
        assert(lv_obj_get_x(object) == falafel_asset_bounds.x1);
        assert(lv_obj_get_y(object) == falafel_asset_bounds.y1);
        assert(lv_obj_get_width(lv_obj_get_parent(object)) == FALAFEL_GRAPHICS_STAGE_SIZE);
        lv_obj_add_event_cb(object, record_draw, LV_EVENT_DRAW_POST, NULL);
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); ++i)
        watch_images(lv_obj_get_child(object, (int32_t)i));
}

static void inside_circle(lv_obj_t *object)
{
    lv_area_t box;
    lv_obj_get_coords(object, &box);
    for (unsigned i = 0; i < 4; ++i) {
        int32_t x = 2 * ((i & 1) ? box.x2 : box.x1) - 479;
        int32_t y = 2 * ((i & 2) ? box.y2 : box.y1) - 479;
        assert(x * x + y * y <= 480 * 480);
    }
}

static void verify_layout(void)
{
    lv_obj_t *envelope = NULL, *title = NULL;
    unsigned markers = 0;
    for (uint32_t i = 0; i < lv_obj_get_child_count(falafel_gui.home); ++i) {
        lv_obj_t *child = lv_obj_get_child(falafel_gui.home, (int32_t)i);
        if (lv_obj_check_type(child, &lv_button_class)) envelope = child;
        else if (lv_obj_check_type(child, &lv_label_class)) title = child;
        else if (lv_obj_get_child_count(child) == 0) {
            assert(lv_obj_get_width(child) == 7 && lv_obj_get_height(child) == 7);
            inside_circle(child);
            ++markers;
        }
    }
    assert(character && envelope && title && markers == 0);
    assert(lv_obj_get_width(envelope) == 56 && lv_obj_get_height(envelope) == 48);
    assert(lv_obj_get_style_text_font(title, 0) == &lv_font_montserrat_24);
    assert(lv_obj_get_style_text_font(lv_obj_get_child(envelope, 0), 0) == &lv_font_montserrat_22);
    inside_circle(character);
    inside_circle(envelope);
    inside_circle(title);
    lv_area_t art, button, text;
    lv_obj_get_coords(character, &art);
    lv_obj_get_coords(envelope, &button);
    lv_obj_get_coords(title, &text);
    /* Common crop contains every pose/outfit, so these gaps hold for all 120. */
    assert(art.y1 - button.y2 >= 8);
    assert(text.y1 - art.y2 >= 16);
}

static void advance(unsigned ticks)
{
    for (unsigned i = 0; i < ticks; ++i) {
        lv_tick_inc(5);
        lv_timer_handler();
    }
}

static void touch(int x, int y, bool pressed)
{
    sample.point = (lv_point_t){x, y};
    sample.state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    lv_indev_read(pointer);
}

static void swipe(bool left)
{
    touch(left ? 380 : 100, 240, true);
    touch(left ? 100 : 380, 240, false);
}

static void turn(bool left, falafel_personality_t destination)
{
    falafel_personality_t source = falafel_gui.personality;
    unsigned before = callbacks;
    unsigned traces_before = completed_traces;
    unsigned opens_before = decoder_opens;
    unsigned layers_before = layer_opens, flushes_before = flush_count;
    size_t bytes_before = flushed_bytes;
    uint8_t pose = falafel_gui.rotation_frame;
    previous = &falafel_asset_rotation[source][pose];
    drawn = 0;
    swipe(left);
    assert(falafel_gui_is_personality_animating());
    assert(falafel_gui.personality == source);
    swipe(!left); /* Busy gesture must not queue another turn. */
    for (unsigned i = 0; falafel_gui_is_personality_animating() && i < 1000; ++i)
        advance(1);
    lv_refr_now(NULL);
    assert(!falafel_gui_is_personality_animating());
    assert(falafel_gui.personality == destination);
    assert(falafel_gui.rotation_frame == pose);
    assert(callbacks == before + 1);
    assert(drawn == 24);
    printf("Turn: %u decoder opens for %u displayed frames\n", decoder_opens - opens_before, drawn);
    printf("Turn: %u temporary layer opens, %u flushes, %zu transferred bytes\n",
        layer_opens - layers_before, flush_count - flushes_before, flushed_bytes - bytes_before);
    assert(decoder_opens - opens_before == 24);
    assert(layer_opens == layers_before);
    assert(completed_traces == traces_before + 1);
    assert(flushed_bytes - bytes_before < 5 * 1024 * 1024);
    assert(lv_cache_get_size(LV_GLOBAL_DEFAULT()->img_cache, NULL) ==
        (size_t)lv_area_get_width(&falafel_asset_bounds) * lv_area_get_height(&falafel_asset_bounds) * 2);
    assert(lv_cache_get_max_size(LV_GLOBAL_DEFAULT()->img_cache, NULL) == FALAFEL_GRAPHICS_IMAGE_CACHE_BYTES);
    verify_layout();
    bool rear_seen = false;
    for (unsigned i = 1; i <= 24; ++i) {
        unsigned index = (pose + (left ? 24 - i : i)) % 24;
        if (index == 12) rear_seen = true;
        assert(observed[i - 1] == &falafel_asset_rotation[rear_seen ? destination : source][index]);
    }
    advance(20);
    assert(callbacks == before + 1 && !falafel_gui_is_personality_animating());
    capture();
}

static lv_obj_t *named(lv_obj_t *root, const char *text)
{
    if (lv_obj_has_flag(root, LV_OBJ_FLAG_HIDDEN)) return NULL;
    if (lv_obj_check_type(root, &lv_label_class) && !strcmp(lv_label_get_text(root), text))
        return lv_obj_get_parent(root);
    for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
        lv_obj_t *found = named(lv_obj_get_child(root, (int32_t)i), text);
        if (found) return found;
    }
    return NULL;
}
static void tap(lv_obj_t *object)
{
    assert(object);lv_obj_update_layout(falafel_gui.content);
    lv_area_t box;lv_obj_get_coords(object,&box);
    int x=(box.x1+box.x2)/2,y=(box.y1+box.y2)/2;
    touch(x,y,true);advance(5);touch(x,y,false);advance(5);
}
static lv_obj_t *popup_overlay(void) {return lv_obj_get_child(falafel_gui.sudoku,-1);}
static bool popup_visible(void) {return !lv_obj_has_flag(popup_overlay(),LV_OBJ_FLAG_HIDDEN);}
static void key_value(unsigned value)
{
    assert(popup_visible());char text[2]={(char)('0'+value),0};
    tap(named(popup_overlay(),value?text:"Canc"));assert(!popup_visible());
}
static void outside_popup(void)
{
    lv_obj_t *popup=lv_obj_get_child(popup_overlay(),0);lv_area_t box;lv_obj_get_coords(popup,&box);
    const int points[4][2]={{240,10},{240,470},{10,240},{470,240}};
    for(unsigned i=0;i<4;++i) {
        int x=points[i][0],y=points[i][1];
        if(x>=box.x1&&x<=box.x2&&y>=box.y1&&y<=box.y2)continue;
        touch(x,y,true);advance(5);touch(x,y,false);advance(5);assert(!popup_visible());return;
    }
    assert(false);
}
static void verify_game_ui(void)
{
    falafel_gui_open_menu();tap(named(falafel_gui.menu,"Giochi"));tap(named(falafel_gui.games,"Gioca a Sudoku"));
    falafel_sudoku_session_t *session=falafel_preferences_sudoku();
    assert(falafel_gui.page==FALAFEL_PAGE_SUDOKU&&session->game.state==FALAFEL_SUDOKU_NOT_STARTED);
    lv_obj_t *board=lv_obj_get_child(falafel_gui.sudoku,2);
    assert(lv_obj_get_child_count(board)==39);
    unsigned given=0;while(!session->game.clues[given])++given;
    tap(lv_obj_get_child(board,(int32_t)given));
    assert(session->game.state==FALAFEL_SUDOKU_NOT_STARTED && session->stats.started==0 && !popup_visible());
    unsigned editable=0;while(session->game.clues[editable])++editable;
    for(unsigned i=0;i<36;++i) {
        lv_obj_t *cell=lv_obj_get_child(board,(int32_t)i);tap(cell);
        if(session->game.clues[i]) {
            assert(!popup_visible());
            assert(lv_color_eq(lv_obj_get_style_bg_color(cell,0),lv_color_hex(FALAFEL_COLOR_CREAM)));
            continue;
        }
        assert(popup_visible());inside_circle(lv_obj_get_child(popup_overlay(),0));
        uint64_t errors=session->game.errors;outside_popup();assert(session->game.errors==errors);
    }
    assert(session->stats.started==1);
    lv_obj_t *cell=lv_obj_get_child(board,(int32_t)editable);
    uint8_t wrong=(uint8_t)(session->game.solution[editable]%6+1);
    for(unsigned i=0;i<100;++i) {
        uint64_t before=session->game.errors;
        tap(cell);key_value(wrong);assert(session->game.errors==before+1);
        tap(cell);key_value(wrong);assert(session->game.errors==before+1);
        tap(cell);key_value(0);assert(session->game.cells[editable]==0);
        assert(session->game.state==FALAFEL_SUDOKU_PLAYING);
    }
    tap(cell);tap(named(popup_overlay(),LV_SYMBOL_CLOSE));assert(!popup_visible());
    for(unsigned i=0;i<36;++i)if(!session->game.clues[i]) {
        tap(lv_obj_get_child(board,(int32_t)i));key_value(session->game.solution[i]);
    }
    assert(session->game.state==FALAFEL_SUDOKU_WON&&session->stats.completed==1);
    assert(named(falafel_gui.sudoku,"Complimenti!")&&named(falafel_gui.sudoku,"Torna ai giochi"));
    uint64_t completed=session->stats.completed,time=session->game.elapsed_ms;
    advance(1000);assert(session->stats.completed==completed&&session->game.elapsed_ms==time);
    assert(!falafel_sudoku_set(session,editable,0,999999));
    uint32_t previous_id=session->game.puzzle_id;tap(named(falafel_gui.sudoku,"Nuova partita"));
    assert(session->game.puzzle_id!=previous_id&&session->game.state==FALAFEL_SUDOKU_NOT_STARTED);
    editable=0;while(session->game.clues[editable])++editable;
    cell=lv_obj_get_child(board,(int32_t)editable);tap(cell);key_value(session->game.solution[editable]);
    uint8_t value=session->game.cells[editable];tap(named(falafel_gui.sudoku,"Indietro"));
    assert(session->game.state==FALAFEL_SUDOKU_PAUSED);time=session->game.elapsed_ms;
    advance(1000);assert(session->game.elapsed_ms==time);
    tap(named(falafel_gui.games,"Riprendi Sudoku"));assert(session->game.state==FALAFEL_SUDOKU_PLAYING&&session->game.cells[editable]==value);
    uint32_t kept_id=session->game.puzzle_id;
    uint64_t started=session->stats.started,errors=session->game.errors;
    tap(named(falafel_gui.sudoku,"Nuova"));
    assert(session->game.state==FALAFEL_SUDOKU_PAUSED && !popup_visible());
    assert(named(falafel_gui.sudoku,"Nuova partita?"));
    time=session->game.elapsed_ms;advance(1000);assert(session->game.elapsed_ms==time);
    tap(named(falafel_gui.sudoku,"Continua partita"));
    assert(session->game.state==FALAFEL_SUDOKU_PLAYING && session->game.puzzle_id==kept_id);
    assert(session->stats.started==started && session->game.errors==errors && session->game.cells[editable]==value);
    tap(named(falafel_gui.sudoku,"Nuova"));tap(named(falafel_gui.sudoku,"Inizia nuova"));
    assert(session->game.puzzle_id!=kept_id && session->game.state==FALAFEL_SUDOKU_NOT_STARTED);
    assert(session->stats.started==started);
    tap(lv_obj_get_child(board,0));
    if(popup_visible())outside_popup();
    if(session->game.state==FALAFEL_SUDOKU_NOT_STARTED) {
        unsigned e=0;while(session->game.clues[e])++e;tap(lv_obj_get_child(board,(int32_t)e));outside_popup();
    }
    falafel_gui_set_suspended(true);time=session->game.elapsed_ms;advance(1000);
    assert(session->game.state==FALAFEL_SUDOKU_PAUSED&&session->game.elapsed_ms==time);
    falafel_gui_set_suspended(false);assert(session->game.state==FALAFEL_SUDOKU_PLAYING);
    falafel_gui_open_settings();assert(session->game.state==FALAFEL_SUDOKU_PAUSED);
    falafel_gui_go_back();assert(falafel_gui.page==FALAFEL_PAGE_SUDOKU&&session->game.state==FALAFEL_SUDOKU_PLAYING);
    puts("PASS: 6x6 touch popup, outside/close dismissal, 100 errors without loss, immutable clues, victory once, New, navigation and suspension");
}
/* Explicit test backend; never linked into an application. */
static uint8_t test_record[FALAFEL_UI_STATE_BYTES],test_brightness=60;
static uint32_t test_saved_ticket,test_day=20261210;
static uint64_t test_clock=100000;
static uint64_t test_time(void *p) {(void)p;return test_clock;}
static bool test_load(void *p,uint8_t bytes[FALAFEL_UI_STATE_BYTES])
{(void)p;memcpy(bytes,test_record,sizeof(test_record));return true;}
static bool test_save(void *p,const uint8_t bytes[FALAFEL_UI_STATE_BYTES],uint32_t ticket)
{(void)p;memcpy(test_record,bytes,sizeof(test_record));test_saved_ticket=ticket;return true;}
static bool test_saved(void *p,uint32_t *ticket,bool *success)
{(void)p;*ticket=test_saved_ticket;*success=true;return *ticket!=0;}
static bool test_date(void *p,uint32_t *day) {(void)p;*day=test_day;return true;}
static bool test_bright(void *p,uint8_t value) {(void)p;test_brightness=value;return true;}
static void test_status(void *p,falafel_ui_status_t *status)
{
    (void)p;status->brightness_available=status->brightness_writable=status->brightness_persistent=true;
    status->brightness=test_brightness;
}
static void verify_daily_and_settings(void)
{
    falafel_sudoku_view_leave();falafel_preferences_export(test_record);
    falafel_ui_backend_t backend={.read_status=test_status,.set_brightness=test_bright,.local_day=test_date,.monotonic_ms=test_time,
        .load_preferences=test_load,.save_preferences=test_save,.preferences_result=test_saved};
    falafel_ui_set_backend(&backend);falafel_preferences_init();
    uint32_t id=falafel_preferences_sudoku()->game.puzzle_id;test_day=20261211;falafel_sudoku_view_open();
    assert(falafel_preferences_sudoku()->game.puzzle_id==id);
    uint64_t elapsed=falafel_preferences_sudoku()->game.elapsed_ms;
    test_clock+=500;advance(60);assert(falafel_preferences_sudoku()->game.elapsed_ms==elapsed+500);
    test_clock+=300000;advance(60);assert(falafel_preferences_sudoku()->game.elapsed_ms==elapsed+500);
    falafel_gui_open_settings();tap(named(falafel_gui.settings,"Display"));
    lv_obj_t *slider=NULL;
    for(uint32_t i=0;i<lv_obj_get_child_count(falafel_gui.settings);++i) {
        lv_obj_t *child=lv_obj_get_child(falafel_gui.settings,(int32_t)i);
        if(lv_obj_check_type(child,&lv_slider_class))slider=child;
    }
    assert(slider&&!lv_obj_has_flag(slider,LV_OBJ_FLAG_HIDDEN));
    lv_obj_update_layout(falafel_gui.settings);lv_area_t box;lv_obj_get_coords(slider,&box);
    int x=box.x1+(box.x2-box.x1)*3/4,y=(box.y1+box.y2)/2;
    touch(x,y,true);advance(5);touch(x,y,false);advance(5);assert(test_brightness>=70&&test_brightness<=85);
    falafel_preferences_poll(lv_tick_get()+6000);falafel_preferences_poll(lv_tick_get()+8000);
    falafel_preferences_t stored;assert(falafel_preferences_decode(&stored,test_record,sizeof(test_record)));
    assert(stored.brightness==test_brightness);
    falafel_gui_go_back();falafel_gui_go_back();assert(falafel_gui.page==FALAFEL_PAGE_SUDOKU);
    falafel_ui_set_backend(NULL);
    puts("PASS: midnight retains current puzzle, shared Settings return and brightness persistence");
}

int main(void)
{
    clock_t started = clock();
    lv_init();
    for (lv_image_decoder_t *decoder = lv_image_decoder_get_next(NULL); decoder;
         decoder = lv_image_decoder_get_next(decoder)) {
        if (decoder->name && strcmp(decoder->name, "BIN") == 0) {
            original_open = decoder->open_cb;
            lv_image_decoder_set_open_cb(decoder, count_decoder_open);
            break;
        }
    }
    assert(original_open);
    verify_assets();
    printf("All 120 native frames match converter hashes through LVGL C LZ4 decoder\n");
    lv_display_t *display = lv_display_create(480, 480);
    assert(display);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, pixels, pixels_second, sizeof(pixels), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush);
    lv_display_add_event_cb(display, round_invalidated_area, LV_EVENT_INVALIDATE_AREA, NULL);
    pointer = lv_indev_create();
    lv_indev_set_type(pointer, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(pointer, read_touch);
    falafel_gui.callbacks.on_personality_changed = changed;
    falafel_graphics_set_turn_observer(traced);
    falafel_graphics_create();
    assert(!lv_obj_get_style_clip_corner(falafel_gui.content, 0));
    assert(falafel_gui_is_home_active());
    assert(falafel_gui.messages && falafel_gui.menu && falafel_gui.settings && !falafel_gui.composer);
    lv_obj_update_layout(lv_screen_active());
    watch_images(lv_screen_active());
    advance(20);
    verify_layout();
    capture();
    assert(!falafel_gui_previous_personality());
    touch(240, 150, true);
    touch(240, 330, false);
    assert(!falafel_gui_is_personality_animating());
    turn(true, FALAFEL_PERSONALITY_COOK);
    turn(true, FALAFEL_PERSONALITY_REMINDER);
    turn(true, FALAFEL_PERSONALITY_HAIRDRESSER);
    turn(true, FALAFEL_PERSONALITY_TOBACCONIST);
    assert(!falafel_gui_next_personality());
    turn(false, FALAFEL_PERSONALITY_HAIRDRESSER);
    turn(false, FALAFEL_PERSONALITY_REMINDER);
    turn(false, FALAFEL_PERSONALITY_COOK);
    turn(false, FALAFEL_PERSONALITY_TAXI);
    /* A blocked link must be reported honestly rather than looking sub-second
     * because the animation has a 280ms nominal schedule. Preserve all frames. */
    emulated_flush_ms = 20;
    turn(true, FALAFEL_PERSONALITY_COOK);
    emulated_flush_ms = 0;
    turn(false, FALAFEL_PERSONALITY_TAXI);
    falafel_gui_open_messages();
    assert(falafel_gui_is_messages_active());
    falafel_gui_go_back();
    assert(falafel_gui_is_home_active());
    falafel_gui_open_settings();
    assert(falafel_gui_current_page() == FALAFEL_PAGE_SETTINGS);
    falafel_gui_go_back();
    assert(falafel_gui_is_home_active());
    verify_game_ui();
    verify_daily_and_settings();
    lv_display_delete(display);
    lv_deinit();
    puts("PASS: RGB565 partial rendering, pointer swipes, 24 drawn frames, rear outfit swap, busy/bounds, shared UI adapter");
    printf("Render test CPU time: %.3f seconds\n", (double)(clock() - started) / CLOCKS_PER_SEC);
    return 0;
}
