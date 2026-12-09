#include "falafel_gui_internal.h"
#include "graphics_gui.h"
#include "graphics_layout.h"
#include <assert.h>
#include "src/misc/cache/instance/lv_image_cache.h"

#if !LV_USE_LZ4 || !LV_BIN_DECODER_RAM_LOAD || LV_COLOR_DEPTH != 16
#error "Native S3 sprites require RGB565, LZ4 and RAM bin decoding; use the documented fresh s3-graphics-large config"
#endif
#if !LV_FONT_MONTSERRAT_22 || !LV_FONT_MONTSERRAT_24
#error "Large S3 layout needs Montserrat 22/24; use the documented fresh s3-graphics-large config"
#endif

/* Link only Home/theme: no message cache, keyboard, controller or transport. */
falafel_gui_state_t falafel_gui = { .personality = FALAFEL_PERSONALITY_TAXI };
static falafel_graphics_turn_stats_t stats;
static void (*turn_observer)(const falafel_graphics_turn_stats_t *);
static bool tracking;
static uint32_t started_at, render_started_at, wait_started_at;
static uint8_t last_frame;
extern const lv_area_t falafel_asset_bounds;

void falafel_graphics_set_turn_observer(void (*observer)(const falafel_graphics_turn_stats_t *))
{
    turn_observer = observer;
}

static void pointer_released(lv_event_t *event)
{
    (void)event;
    /* Registered after the shared swipe handler: start only for an accepted turn. */
    if (tracking || !falafel_gui.personality_animating) return;
    stats = (falafel_graphics_turn_stats_t){0};
    tracking = true;
    started_at = lv_tick_get();
    last_frame = falafel_gui.rotation_frame;
}

static void image_drawn(lv_event_t *event)
{
    (void)event;
    if (!tracking || last_frame == falafel_gui.rotation_frame) return;
    last_frame = falafel_gui.rotation_frame;
    ++stats.frame_steps;
}

static void attach_observer(lv_obj_t *object)
{
    lv_obj_add_event_cb(object, pointer_released, LV_EVENT_RELEASED, NULL);
    if (lv_obj_check_type(object, &lv_image_class)) {
        /* Native assets are already resampled for the larger device stage;
         * avoid runtime scaling and replace shared Home fit only on S3. */
        lv_obj_t *stage = lv_obj_get_parent(object);
        lv_obj_set_size(stage, FALAFEL_GRAPHICS_STAGE_SIZE, FALAFEL_GRAPHICS_STAGE_SIZE);
        lv_obj_align(stage, LV_ALIGN_CENTER, 0, FALAFEL_GRAPHICS_STAGE_Y);
        lv_image_set_scale(object, 256);
        lv_obj_align(object, LV_ALIGN_TOP_LEFT, falafel_asset_bounds.x1, falafel_asset_bounds.y1);
        lv_obj_add_event_cb(object, image_drawn, LV_EVENT_DRAW_POST, NULL);
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); ++i)
        attach_observer(lv_obj_get_child(object, (int32_t)i));
}

static void enlarge_controls(lv_obj_t *home)
{
    unsigned markers = 0, buttons = 0, titles = 0;
    for (uint32_t i = 0; i < lv_obj_get_child_count(home); ++i) {
        lv_obj_t *child = lv_obj_get_child(home, (int32_t)i);
        if (lv_obj_check_type(child, &lv_button_class)) {
            ++buttons;
            lv_obj_set_size(child, FALAFEL_GRAPHICS_ENVELOPE_WIDTH, FALAFEL_GRAPHICS_ENVELOPE_HEIGHT);
            lv_obj_align(child, LV_ALIGN_TOP_MID, 0, FALAFEL_GRAPHICS_ENVELOPE_TOP);
            lv_obj_t *icon = lv_obj_get_child(child, 0);
            lv_obj_set_style_text_font(icon, &lv_font_montserrat_22, 0);
            lv_obj_center(icon);
        }
        else if (lv_obj_check_type(child, &lv_label_class)) {
            ++titles;
            lv_obj_set_style_text_font(child, &lv_font_montserrat_24, 0);
            lv_obj_align(child, LV_ALIGN_TOP_MID, 0, FALAFEL_GRAPHICS_LABEL_TOP);
        }
        else if (lv_obj_get_child_count(child) == 0) {
            lv_obj_set_size(child, FALAFEL_GRAPHICS_DOT_SIZE, FALAFEL_GRAPHICS_DOT_SIZE);
            lv_obj_align(child, LV_ALIGN_TOP_MID,
                ((int32_t)markers - 1) * FALAFEL_GRAPHICS_DOT_SPACING, FALAFEL_GRAPHICS_DOT_TOP);
            ++markers;
        }
    }
    /* This adapter intentionally targets the existing shared Home structure. */
    assert(buttons == 1 && titles == 1 && markers == FALAFEL_PERSONALITY_COUNT);
}

static void display_event(lv_event_t *event)
{
    if (!tracking) return;
    switch (lv_event_get_code(event)) {
    case LV_EVENT_RENDER_START: render_started_at = lv_tick_get(); break;
    case LV_EVENT_RENDER_READY: stats.render_ms += lv_tick_elaps(render_started_at); break;
    case LV_EVENT_FLUSH_WAIT_START: wait_started_at = lv_tick_get(); break;
    case LV_EVENT_FLUSH_WAIT_FINISH: stats.flush_wait_ms += lv_tick_elaps(wait_started_at); break;
    case LV_EVENT_FLUSH_START: ++stats.flushes; break;
    case LV_EVENT_REFR_READY:
        if (falafel_gui.personality_animating) break;
        stats.release_to_render_ms = lv_tick_elaps(started_at);
        tracking = false;
        if (turn_observer) turn_observer(&stats);
        break;
    default: break;
    }
}

bool falafel_gui_is_home_active(void)
{
    return falafel_gui.home != NULL;
}

void falafel_gui_open_messages(void)
{
    /* Preserve Home artwork; the envelope is inert in the graphics demo. */
}

void falafel_graphics_create(void)
{
    /* Budget one larger native frame across all partial draws; no outfit cache. */
    lv_image_cache_resize(FALAFEL_GRAPHICS_IMAGE_CACHE_BYTES, true);
    lv_obj_t *screen = lv_screen_active();
    falafel_gui.screen = screen;
    falafel_theme_apply_screen(screen);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *content = lv_obj_create(screen);
    falafel_gui.content = content;
    lv_obj_remove_style_all(content);
    lv_obj_set_size(content, 480, 480);
    lv_obj_center(content);
    /* All artwork lies inside the circle; outer pixels share the same flat
     * background. Avoid expensive ARGB offscreen layers for circular masking. */
    lv_obj_set_style_clip_corner(content, false, 0);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);
    falafel_gui.home = falafel_home_create(content);
    enlarge_controls(falafel_gui.home);
    attach_observer(falafel_gui.home);
    lv_display_add_event_cb(lv_display_get_default(), display_event, LV_EVENT_ALL, NULL);
}
