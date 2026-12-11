#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "falafel_sudoku.h"
#define FALAFEL_UI_STATE_BYTES 512u
#define FALAFEL_UI_LEGACY_BYTES 64u

typedef struct {
    uint8_t brightness;
    falafel_sudoku_session_t sudoku;
    uint8_t legacy_v1[64]; /* Retained old 4x4 record, never reinterpreted as 6x6. */
} falafel_preferences_t;
void falafel_preferences_defaults(falafel_preferences_t *state);
void falafel_preferences_encode(const falafel_preferences_t *state, uint8_t out[FALAFEL_UI_STATE_BYTES]);
bool falafel_preferences_decode(falafel_preferences_t *state, const uint8_t *in, size_t length);
void falafel_preferences_init(void);
void falafel_preferences_poll(uint32_t now_ms);
void falafel_preferences_brightness(uint8_t value);
falafel_sudoku_session_t *falafel_preferences_sudoku(void);
void falafel_preferences_sudoku_changed(void);
const char *falafel_preferences_status(void);
bool falafel_preferences_dirty(void);
void falafel_preferences_export(uint8_t out[FALAFEL_UI_STATE_BYTES]);
