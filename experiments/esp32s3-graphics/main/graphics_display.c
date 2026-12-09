#include "graphics_display.h"
#include "graphics_display_policy.h"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "bsp/touch.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_memory_utils.h"
#include "esp_lv_adapter.h"

static const char *TAG = "falafel_display";

static bool internal_dma_memory(const void *pointer)
{
    return esp_ptr_internal(pointer) && esp_ptr_byte_accessible(pointer) &&
           esp_ptr_dma_capable(pointer) && !esp_ptr_external_ram(pointer);
}

static bool external_memory(const void *pointer)
{
    return esp_ptr_external_ram(pointer) && esp_ptr_byte_accessible(pointer);
}

static void round_area(lv_area_t *area, void *user_data)
{
    (void)user_data;
    falafel_graphics_round_area(area);
}

lv_display_t *falafel_graphics_display_start(bool internal_buffers)
{
    /* Match BSP 2.0.1 defaults, changing only profile.use_psram. The high-level
     * bsp_display_start() hardcodes that field, so register via public APIs. */
    bsp_display_cfg_t board = {
        .lv_adapter_cfg = ESP_LV_ADAPTER_DEFAULT_CONFIG(),
        .rotation = ESP_LV_ADAPTER_ROTATE_0,
        .tear_avoid_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_NONE,
        .touch_flags = {.swap_xy = 1, .mirror_x = 0, .mirror_y = 1},
    };
    esp_err_t error = esp_lv_adapter_init(&board.lv_adapter_cfg);
    if (error != ESP_OK) return NULL;
    esp_lcd_panel_handle_t panel = NULL;
    esp_lcd_panel_io_handle_t panel_io = NULL;
    const bsp_display_config_t panel_config = {
        .max_transfer_sz = FALAFEL_DISPLAY_WIDTH * FALAFEL_DISPLAY_HEIGHT * 2,
    };
    error = bsp_display_new(&panel_config, &panel, &panel_io);
    if (error != ESP_OK) goto failed;
    const esp_lv_adapter_display_config_t display_config = {
        .panel = panel,
        .panel_io = panel_io,
        .profile = {
            .interface = ESP_LV_ADAPTER_PANEL_IF_OTHER,
            .rotation = ESP_LV_ADAPTER_ROTATE_0,
            .hor_res = FALAFEL_DISPLAY_WIDTH,
            .ver_res = FALAFEL_DISPLAY_HEIGHT,
            .buffer_height = FALAFEL_DISPLAY_BUFFER_ROWS,
            .use_psram = !internal_buffers,
            .enable_ppa_accel = false,
            .require_double_buffer = true,
        },
        .tear_avoid_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_NONE,
    };
    lv_display_t *display = esp_lv_adapter_register_display(&display_config);
    if (!display) { error = ESP_ERR_NO_MEM; goto failed; }
    error = esp_lv_adapter_set_area_rounder_cb(display, round_area, NULL);
    if (error != ESP_OK) goto failed;
    if (!falafel_graphics_draw_buffers_valid(display,
            internal_buffers ? internal_dma_memory : external_memory)) {
        error = ESP_ERR_INVALID_STATE;
        ESP_LOGE(TAG, "Draw buffers do not match requested geometry/memory class; no fallback");
        goto failed;
    }
    esp_lcd_touch_handle_t touch = NULL;
    error = bsp_touch_new(&board, &touch);
    if (error != ESP_OK) goto failed;
    const esp_lv_adapter_touch_config_t touch_config = ESP_LV_ADAPTER_TOUCH_DEFAULT_CONFIG(display, touch);
    if (!esp_lv_adapter_register_touch(&touch_config)) { error = ESP_FAIL; goto failed; }
    error = bsp_display_brightness_init();
    if (error != ESP_OK) goto failed;
    ESP_LOGI(TAG, "DRAW_BUFFERS verified=%s count=%u rows=%u bytes_each=%u internal_free=%u internal_largest=%u",
        internal_buffers ? "internal_dma" : "psram_control",
        (unsigned)FALAFEL_DISPLAY_BUFFER_COUNT, (unsigned)FALAFEL_DISPLAY_BUFFER_ROWS,
        (unsigned)FALAFEL_DISPLAY_BUFFER_BYTES,
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
        (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    error = esp_lv_adapter_start();
    if (error != ESP_OK) goto failed;
    return display;

failed:
    ESP_LOGE(TAG, "Startup stopped: %s; reset before retrying", esp_err_to_name(error));
    /* The adapter frees its registered touch/display objects and draw buffers.
     * BSP peripheral handles stay allocated in this terminal startup failure;
     * do not retry against BSP static state until a hardware reset. */
    esp_lv_adapter_deinit();
    return NULL;
}
