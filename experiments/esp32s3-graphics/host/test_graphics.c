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
extern const uint32_t falafel_asset_hashes[3][24];
extern const lv_area_t falafel_asset_bounds;

static void verify_assets(void)
{
    for (unsigned outfit = 0; outfit < 3; ++outfit) {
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
    assert(character && envelope && title && markers == 3);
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
    /* Common crop contains every pose/outfit, so these gaps hold for all 72. */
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
    printf("All 72 native frames match converter hashes through LVGL C LZ4 decoder\n");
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
    assert(!falafel_gui.messages && !falafel_gui.composer && !falafel_gui.menu);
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
    assert(!falafel_gui_next_personality());
    turn(false, FALAFEL_PERSONALITY_COOK);
    turn(false, FALAFEL_PERSONALITY_TAXI);
    /* A blocked link must be reported honestly rather than looking sub-second
     * because the animation has a 280ms nominal schedule. Preserve all frames. */
    emulated_flush_ms = 20;
    turn(true, FALAFEL_PERSONALITY_COOK);
    emulated_flush_ms = 0;
    turn(false, FALAFEL_PERSONALITY_TAXI);
    falafel_gui_open_messages();
    assert(falafel_gui_is_home_active() && !falafel_gui.messages);
    lv_display_delete(display);
    lv_deinit();
    puts("PASS: RGB565 partial rendering, pointer swipes, 24 drawn frames, rear outfit swap, busy/bounds, Home-only adapter");
    printf("Render test CPU time: %.3f seconds\n", (double)(clock() - started) / CLOCKS_PER_SEC);
    return 0;
}
