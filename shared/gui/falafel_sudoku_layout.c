#include "falafel_sudoku_layout.h"
#include <limits.h>
#include <stdint.h>
bool falafel_sudoku_rect_inside(int diameter,falafel_sudoku_rect_t a)
{
    if(a.w<=0 || a.h<=0 || a.x<0 || a.y<0 || a.x+a.w>diameter || a.y+a.h>diameter)return false;
    for(unsigned corner=0;corner<4;++corner) {
        int64_t x=2*(a.x+((corner&1)?a.w-1:0))-(diameter-1);
        int64_t y=2*(a.y+((corner&2)?a.h-1:0))-(diameter-1);
        if(x*x+y*y>(int64_t)(diameter-8)*(diameter-8))return false;
    }
    return true;
}
falafel_sudoku_rect_t falafel_sudoku_board_rect(int diameter)
{
    int edge=diameter*70/100;
    return (falafel_sudoku_rect_t){(diameter-edge)/2,(diameter-edge)/2,edge,edge};
}
falafel_sudoku_rect_t falafel_sudoku_popup_rect(int diameter,falafel_sudoku_rect_t cell)
{
    int w=diameter*39/100,h=diameter*34/100;
    int cx=cell.x+cell.w/2,cy=cell.y+cell.h/2;
    falafel_sudoku_rect_t candidates[]={
        {cell.x+cell.w+4,cy-h/2,w,h},{cell.x-w-4,cy-h/2,w,h},
        {cx-w/2,cell.y+cell.h+4,w,h},{cx-w/2,cell.y-h-4,w,h},
        {(diameter-w)/2,(diameter-h)/2,w,h}};
    falafel_sudoku_rect_t best=candidates[4];int64_t distance=INT64_MAX;
    for(unsigned i=0;i<5;++i) {
        if(candidates[i].y < diameter*15/100 || !falafel_sudoku_rect_inside(diameter,candidates[i]))continue;
        int64_t dx=candidates[i].x+w/2-cx,dy=candidates[i].y+h/2-cy;
        if(dx*dx+dy*dy<distance){distance=dx*dx+dy*dy;best=candidates[i];}
    }
    return best;
}
