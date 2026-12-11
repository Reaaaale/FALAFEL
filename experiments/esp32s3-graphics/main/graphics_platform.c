#include "graphics_platform.h"
#include "falafel_ui_backend.h"
#include "falafel_gui.h"
#include "falafel_preferences.h"
#include "falafel_ui_storage_slot.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <time.h>
#include "esp_err.h"
#include "bsp/display.h"
#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_lv_adapter.h"
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

/* Waveshare schematic: Key3 -> GPIO18, R18 10K pull-up, pressed = GND.
 * GPIO0/CHIP_PU and PMU PWRON are deliberately not repurposed. */
#define SETTINGS_GPIO GPIO_NUM_18
static atomic_int requested_brightness, applied_brightness, last_error;
static bool button_available, raw_pressed, stable_pressed, armed;
static bool storage_ready, have_loaded;
static nvs_handle_t preferences_nvs;
static uint8_t loaded[FALAFEL_UI_STATE_BYTES];
static falafel_ui_storage_slot_t storage_slot;
static atomic_int storage_error;
static atomic_uint day_cache;
static int pending_navigation;
static bool load_state(void *context, uint8_t bytes[FALAFEL_UI_STATE_BYTES])
{
    (void)context; if (!have_loaded) return false;
    memcpy(bytes, loaded, FALAFEL_UI_STATE_BYTES); return true;
}
static bool save_state(void *context, const uint8_t bytes[FALAFEL_UI_STATE_BYTES], uint32_t revision)
{ (void)context; return falafel_ui_slot_submit(&storage_slot, bytes, revision); }
static bool save_result(void *context, uint32_t *revision, bool *success)
{ (void)context; return falafel_ui_slot_result(&storage_slot, revision, success); }
static uint64_t monotonic_ms(void *context)
{ (void)context; return (uint64_t)esp_timer_get_time()/1000u; }
static bool local_day(void *context, uint32_t *day)
{ (void)context; *day = atomic_load(&day_cache); return *day != 0; }
static void update_day(void)
{
    time_t now = time(NULL); struct tm local;
    uint32_t day = 0;
    if (now != (time_t)-1 && localtime_r(&now, &local) && local.tm_year >= 124 && local.tm_year <= 8099)
        day = (uint32_t)(local.tm_year + 1900) * 10000u + (uint32_t)(local.tm_mon + 1) * 100u + (uint32_t)local.tm_mday;
    atomic_store(&day_cache, day);
}
static int64_t raw_since, pressed_since;
static void read_status(void *context, falafel_ui_status_t *s)
{
    (void)context;
    s->wifi = s->relay = FALAFEL_UI_DISABLED;
    snprintf(s->name, sizeof(s->name), "Falafel ESP32-S3");
    snprintf(s->version, sizeof(s->version), "%s / GUI 2.0-dev", esp_app_get_description()->version);
    snprintf(s->system, sizeof(s->system), "ESP32-S3 / AMOLED 480x480\nRAM interna libera: %u B\nPSRAM libera: %u B",
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    snprintf(s->components, sizeof(s->components), "LVGL e display avviati\nTouch registrato\nKey3: %s\nRadio e messaggi non attivi", button_available ? "GPIO18" : "non disponibile");
    int error = atomic_load(&last_error);
    if (error) snprintf(s->error, sizeof(s->error), "Display: %s", esp_err_to_name(error));
    int persistence_error = atomic_load(&storage_error);
    if (persistence_error) snprintf(s->error, sizeof(s->error), "Preferenze: %s", esp_err_to_name(persistence_error));
    s->brightness_persistent = storage_ready;
    s->brightness_available = s->brightness_writable = true;
    s->brightness = (uint8_t)atomic_load(&applied_brightness);
}
static bool set_brightness(void *context, uint8_t value)
{
    (void)context;
    atomic_store(&requested_brightness, value);
    return true;
}
bool falafel_graphics_platform_init(void)
{
    falafel_ui_slot_init(&storage_slot);
    atomic_init(&storage_error, 0); atomic_init(&day_cache, 0);
    update_day(); pending_navigation = 0; have_loaded = false;
    esp_err_t storage_result = nvs_flash_init_partition("ui_nvs");
    if (storage_result == ESP_OK) storage_result = nvs_open_from_partition("ui_nvs", "falafel_ui", NVS_READWRITE, &preferences_nvs);
    storage_ready = storage_result == ESP_OK;
    atomic_store(&storage_error, storage_result);
    falafel_preferences_t preferences; falafel_preferences_defaults(&preferences);
    if (storage_ready) {
        size_t length = sizeof(loaded);
        storage_result = nvs_get_blob(preferences_nvs, "state", loaded, &length);
        if (storage_result == ESP_OK) {
            have_loaded = falafel_preferences_decode(&preferences, loaded, length);
            if (have_loaded) falafel_preferences_encode(&preferences, loaded);
            if (!have_loaded) atomic_store(&storage_error, ESP_ERR_INVALID_CRC);
        } else if (storage_result != ESP_ERR_NVS_NOT_FOUND) atomic_store(&storage_error, storage_result);
    }
    /* Load at startup before creating LVGL pages. Never erase NVS on failure. */
    atomic_init(&requested_brightness, preferences.brightness);
    atomic_init(&applied_brightness, bsp_display_brightness_get());
    atomic_init(&last_error, 0);
    gpio_config_t config = {.pin_bit_mask = 1ULL << SETTINGS_GPIO,
        .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE, .intr_type = GPIO_INTR_DISABLE};
    button_available = gpio_config(&config) == ESP_OK;
    raw_pressed = stable_pressed = button_available && !gpio_get_level(SETTINGS_GPIO);
    armed = !stable_pressed;
    raw_since = esp_timer_get_time();
    falafel_ui_backend_t backend = {.read_status = read_status, .set_brightness = set_brightness,
        .local_day = local_day, .monotonic_ms = monotonic_ms, .load_preferences = load_state};
    if (storage_ready) { backend.save_preferences = save_state; backend.preferences_result = save_result; }
    falafel_ui_set_backend(&backend);
    return button_available;
}
void falafel_graphics_platform_poll(void)
{
    int value = atomic_exchange(&requested_brightness, -1);
    if (value >= 0) {
        /* Panel command shares the LVGL/display lock. Polling task owns the wait. */
        if (esp_lv_adapter_lock(100) == ESP_OK) {
            esp_err_t error = bsp_display_brightness_set(value);
            if (error == ESP_OK) atomic_store(&applied_brightness, bsp_display_brightness_get());
            atomic_store(&last_error, error);
            esp_lv_adapter_unlock();
        } else atomic_compare_exchange_strong(&requested_brightness, &(int){-1}, value);
    }
    uint8_t bytes[FALAFEL_UI_STATE_BYTES]; uint32_t revision;
    if (storage_ready && falafel_ui_slot_take(&storage_slot, bytes, &revision)) {
        esp_err_t result = nvs_set_blob(preferences_nvs, "state", bytes, sizeof(bytes));
        if (result == ESP_OK) result = nvs_commit(preferences_nvs);
        atomic_store(&storage_error, result);
        falafel_ui_slot_finish(&storage_slot, revision, result == ESP_OK);
    }
    update_day();
    if (pending_navigation && esp_lv_adapter_lock(100) == ESP_OK) {
        if (pending_navigation == 2) falafel_gui_open_menu(); else falafel_gui_open_settings();
        pending_navigation = 0; esp_lv_adapter_unlock();
    }
    if (!button_available) return;
    int64_t now = esp_timer_get_time();
    bool pressed = !gpio_get_level(SETTINGS_GPIO);
    if (pressed != raw_pressed) { raw_pressed = pressed; raw_since = now; }
    if (raw_pressed == stable_pressed || now - raw_since < 30000) return;
    stable_pressed = raw_pressed;
    if (stable_pressed) { pressed_since = now; return; }
    if (!armed) { armed = true; return; } /* Ignore a key held through boot. */
    pending_navigation = now - pressed_since >= 700000 ? 2 : 1;
}
