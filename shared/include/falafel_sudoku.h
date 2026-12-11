#pragma once
#include <stdbool.h>
#include <stdint.h>

#define FALAFEL_SUDOKU_SIDE 6u
#define FALAFEL_SUDOKU_CELLS 36u
#define FALAFEL_SUDOKU_CATALOG_COUNT 16u
#define FALAFEL_SUDOKU_RECENT_COUNT 16u

typedef enum {
    FALAFEL_SUDOKU_NOT_STARTED,
    FALAFEL_SUDOKU_PLAYING,
    FALAFEL_SUDOKU_WON,
    FALAFEL_SUDOKU_PAUSED
} falafel_sudoku_state_t;

typedef struct {
    uint32_t puzzle_id, day;
    uint8_t clues[36], solution[36], cells[36];
    falafel_sudoku_state_t state;
    uint64_t errors, elapsed_ms, anchor_ms;
    bool victory_recorded, new_record;
} falafel_sudoku_t;

typedef struct {
    uint64_t started, completed, best_ms, last_win_ms, last_win_errors;
    uint64_t total_errors, streak;
} falafel_sudoku_stats_t;

typedef struct {
    falafel_sudoku_t game;
    falafel_sudoku_stats_t stats;
    uint32_t next_sequence, recent[16];
    uint8_t recent_count;
    bool has_game;
} falafel_sudoku_session_t;

/* Fixed verified catalog + constraint-preserving symmetries; no GUI search. */
bool falafel_sudoku_puzzle(uint32_t id, uint8_t clues[36], uint8_t solution[36]);
unsigned falafel_sudoku_solutions(const uint8_t cells[36]);
unsigned falafel_sudoku_singles_remaining(const uint8_t cells[36]);
bool falafel_sudoku_conflict(const uint8_t cells[36], unsigned cell);
bool falafel_sudoku_valid_day(uint32_t day);

void falafel_sudoku_session_init(falafel_sudoku_session_t *session);
void falafel_sudoku_new(falafel_sudoku_session_t *session, uint32_t day, uint64_t now_ms);
bool falafel_sudoku_begin(falafel_sudoku_session_t *session, uint64_t now_ms);
void falafel_sudoku_tick(falafel_sudoku_t *game, uint64_t now_ms);
void falafel_sudoku_pause(falafel_sudoku_t *game, uint64_t now_ms);
bool falafel_sudoku_set(falafel_sudoku_session_t *session, unsigned cell, uint8_t value, uint64_t now_ms);
unsigned falafel_sudoku_correct(const falafel_sudoku_t *game);
bool falafel_sudoku_complete(const falafel_sudoku_t *game);
bool falafel_sudoku_session_valid(const falafel_sudoku_session_t *session);
void falafel_sudoku_format_time(uint64_t ms, char text[32]);

/* Statistics effects are isolated and idempotent on a completed game. */
void falafel_sudoku_record_start(falafel_sudoku_stats_t *stats);
void falafel_sudoku_record_error(falafel_sudoku_stats_t *stats);
void falafel_sudoku_record_win(falafel_sudoku_stats_t *stats, falafel_sudoku_t *game);
