#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_psram.h"
#include "esp_lv_adapter.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "graphics_gui.h"
#include "graphics_display.h"
#include "graphics_platform.h"

static const char *TAG = "falafel_graphics";

static void turn_finished(const falafel_graphics_turn_stats_t *stats)
{
    ESP_LOGI(TAG, "ROTATION release_to_render_ms=%lu frame_steps=%lu render_ms=%lu flush_wait_ms=%lu flushes=%lu under_1s=%s",
        (unsigned long)stats->release_to_render_ms, (unsigned long)stats->frame_steps,
        (unsigned long)stats->render_ms, (unsigned long)stats->flush_wait_ms,
        (unsigned long)stats->flushes, stats->release_to_render_ms < 1000 ? "yes" : "no");
}

void app_main(void)
{
    if (!esp_psram_is_initialized() || esp_psram_get_size() < 8 * 1024 * 1024) {
        ESP_LOGE(TAG, "This board profile requires 8 MiB PSRAM");
        return;
    }
    /* Use the vendor pinout, CO5300 commands and CST9220-compatible touch
     * driver. Do not initialize radio, audio or message storage. UI-only NVS is separate. */
    lv_display_t *display = falafel_graphics_display_start(FALAFEL_GRAPHICS_INTERNAL_DRAW_BUFFERS);
    if (!display) {
        ESP_LOGE(TAG, "Display/touch initialization failed");
        return;
    }
    falafel_graphics_platform_init();
    /* BSP 2.0.1's bool lock wrapper converts ESP_OK (0) to false. Use the
     * adapter's error-code API directly, with an infinite task-level wait. */
    ESP_ERROR_CHECK(esp_lv_adapter_lock(-1));
    falafel_graphics_set_turn_observer(turn_finished);
    falafel_graphics_create();

    esp_lv_adapter_unlock();
    ESP_LOGI(TAG, "Home ready: %s RGB565/LZ4, 428px stage, 24px labels, 24 frames/turn",
        FALAFEL_GRAPHICS_INTERNAL_DRAW_BUFFERS ? "sram-v5" : "psram-control-v5");
    unsigned polls = 0;
    for (;;) {
        falafel_graphics_platform_poll();
        if (++polls >= 500) {
            polls = 0;
        ESP_LOGI(TAG, "free internal=%u PSRAM=%u largest PSRAM=%u minimum total=%u internal_min=%u internal_largest=%u",
            (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
            (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
            (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM),
            (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT),
            (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
            (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
