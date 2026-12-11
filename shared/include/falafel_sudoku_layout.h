#pragma once
#include <stdbool.h>
typedef struct {int x,y,w,h;} falafel_sudoku_rect_t;
bool falafel_sudoku_rect_inside(int diameter,falafel_sudoku_rect_t rect);
falafel_sudoku_rect_t falafel_sudoku_popup_rect(int diameter,falafel_sudoku_rect_t cell);

/* Near-maximal centered square inside the round display. */
falafel_sudoku_rect_t falafel_sudoku_board_rect(int diameter);
