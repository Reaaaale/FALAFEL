#pragma once
#include "falafel_preferences.h"
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
/* One producer (GUI), one storage consumer. Fixed versioned record; no GUI mutex/spin. */
typedef struct {
    atomic_uint state, done;
    atomic_bool success;
    uint32_t revision;
    uint8_t bytes[FALAFEL_UI_STATE_BYTES];
} falafel_ui_storage_slot_t;
void falafel_ui_slot_init(falafel_ui_storage_slot_t *slot);
bool falafel_ui_slot_submit(falafel_ui_storage_slot_t *slot, const uint8_t bytes[FALAFEL_UI_STATE_BYTES], uint32_t revision);
bool falafel_ui_slot_take(falafel_ui_storage_slot_t *slot, uint8_t bytes[FALAFEL_UI_STATE_BYTES], uint32_t *revision);
void falafel_ui_slot_finish(falafel_ui_storage_slot_t *slot, uint32_t revision, bool success);
bool falafel_ui_slot_result(falafel_ui_storage_slot_t *slot, uint32_t *revision, bool *success);
