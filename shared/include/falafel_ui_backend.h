#pragma once
#include "falafel_preferences.h"
#include <stdbool.h>
#include <stdint.h>

/* Snapshot copied on the GUI thread. Unavailable fields stay empty/unknown.
 * Backend callbacks must never wait for disk, radio, flash or another task. */
typedef enum { FALAFEL_UI_UNKNOWN, FALAFEL_UI_OFFLINE, FALAFEL_UI_ONLINE,
               FALAFEL_UI_DISABLED } falafel_ui_connection_t;
typedef struct {
    falafel_ui_connection_t wifi, relay;
    char ssid[33], ip[48], relay_info[96];
    char name[48], version[48], device_id[40], system[160], components[160], error[96];
    bool brightness_available, brightness_writable, brightness_persistent;
    uint8_t brightness;
} falafel_ui_status_t;
typedef struct {
    void (*read_status)(void *context, falafel_ui_status_t *status);
    bool (*set_brightness)(void *context, uint8_t percent);
    uint64_t (*monotonic_ms)(void *context);
    bool (*local_day)(void *context, uint32_t *day);
    bool (*load_preferences)(void *context, uint8_t bytes[FALAFEL_UI_STATE_BYTES]);
    bool (*save_preferences)(void *context, const uint8_t bytes[FALAFEL_UI_STATE_BYTES], uint32_t revision);
    bool (*preferences_result)(void *context, uint32_t *revision, bool *success);
    void *context;
} falafel_ui_backend_t;
void falafel_ui_set_backend(const falafel_ui_backend_t *backend);
void falafel_ui_read_status(falafel_ui_status_t *status);
bool falafel_ui_set_brightness(uint8_t percent);

/* False when no trustworthy local date is exposed. */
bool falafel_ui_local_day(uint32_t *day);

bool falafel_ui_load_preferences(uint8_t bytes[FALAFEL_UI_STATE_BYTES]);
bool falafel_ui_save_preferences(const uint8_t bytes[FALAFEL_UI_STATE_BYTES], uint32_t revision);
bool falafel_ui_preferences_result(uint32_t *revision, bool *success);
bool falafel_ui_preferences_supported(void);

uint64_t falafel_ui_time_ms(void);
