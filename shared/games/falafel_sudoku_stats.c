#include "falafel_sudoku.h"
static void increment(uint64_t *value) { if (*value != UINT64_MAX) ++*value; }
void falafel_sudoku_record_start(falafel_sudoku_stats_t *stats) { increment(&stats->started); }
void falafel_sudoku_record_error(falafel_sudoku_stats_t *stats) { increment(&stats->total_errors); }
void falafel_sudoku_record_win(falafel_sudoku_stats_t *stats, falafel_sudoku_t *game)
{
    if (game->state != FALAFEL_SUDOKU_WON || game->victory_recorded) return;
    game->new_record = !stats->completed || game->elapsed_ms < stats->best_ms;
    if (game->new_record) stats->best_ms = game->elapsed_ms;
    increment(&stats->completed); increment(&stats->streak);
    stats->last_win_ms = game->elapsed_ms;
    stats->last_win_errors = game->errors;
    game->victory_recorded = true;
}
