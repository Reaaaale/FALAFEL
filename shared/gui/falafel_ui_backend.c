#include "falafel_ui_backend.h"
#include <string.h>
static falafel_ui_backend_t backend;
void falafel_ui_set_backend(const falafel_ui_backend_t *value)
{
    backend = value ? *value : (falafel_ui_backend_t){0};
}
void falafel_ui_read_status(falafel_ui_status_t *status)
{
    memset(status, 0, sizeof(*status));
    if (backend.read_status) backend.read_status(backend.context, status);
}
bool falafel_ui_set_brightness(uint8_t percent)
{
    return percent >= 10 && percent <= 100 && backend.set_brightness &&
        backend.set_brightness(backend.context, percent);
}

bool falafel_ui_local_day(uint32_t *day)
{
    return day && backend.local_day && backend.local_day(backend.context, day);
}

bool falafel_ui_load_preferences(uint8_t bytes[FALAFEL_UI_STATE_BYTES])
{ return backend.load_preferences && backend.load_preferences(backend.context,bytes); }
bool falafel_ui_save_preferences(const uint8_t bytes[FALAFEL_UI_STATE_BYTES], uint32_t revision)
{ return backend.save_preferences && backend.save_preferences(backend.context,bytes,revision); }
bool falafel_ui_preferences_result(uint32_t *revision, bool *success)
{ return backend.preferences_result && backend.preferences_result(backend.context,revision,success); }
bool falafel_ui_preferences_supported(void)
{ return backend.save_preferences && backend.preferences_result; }

uint64_t falafel_ui_time_ms(void)
{ return backend.monotonic_ms ? backend.monotonic_ms(backend.context) : 0; }
