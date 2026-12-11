#include "falafel_sudoku.h"
#include "falafel_sudoku_layout.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned editable(const falafel_sudoku_t *g)
{unsigned i=0;while(g->clues[i])++i;return i;}
static void finish(falafel_sudoku_session_t *s,uint64_t time)
{
    for(unsigned i=0;i<36;++i)if(!s->game.clues[i])
        falafel_sudoku_set(s,i,s->game.solution[i],time+i*100);
    assert(s->game.state==FALAFEL_SUDOKU_WON);
}
static void puzzles(void)
{
    for(uint32_t id=0;id<512;++id) {
        uint8_t clues[36],solution[36],again[36],same[36];
        assert(falafel_sudoku_puzzle(id,clues,solution));
        assert(falafel_sudoku_puzzle(id,again,same));
        assert(!memcmp(clues,again,36)&&!memcmp(solution,same,36));
        unsigned givens=0;
        for(unsigned i=0;i<36;++i) {
            assert(solution[i]>=1&&solution[i]<=6&&!falafel_sudoku_conflict(solution,i));
            if(clues[i]){++givens;assert(clues[i]==solution[i]);}
        }
        assert(givens>=8&&givens<=13);
        assert(falafel_sudoku_solutions(clues)==1);
        assert(falafel_sudoku_singles_remaining(clues)>=8);
    }
    uint8_t empty[36]={0};assert(falafel_sudoku_solutions(empty)==2);
    empty[0]=empty[1]=1;assert(!falafel_sudoku_solutions(empty));
    empty[1]=7;assert(!falafel_sudoku_solutions(empty));
    falafel_sudoku_session_t s;falafel_sudoku_session_init(&s);
    unsigned seen=0;
    for(unsigned i=0;i<64;++i) {
        uint8_t previous_clues[36];memcpy(previous_clues,s.game.clues,36);
        uint32_t previous=s.game.puzzle_id;falafel_sudoku_new(&s,20261210,0);
        assert(memcmp(previous_clues,s.game.clues,36));
        assert(s.game.puzzle_id!=previous);unsigned bit=1u<<(s.game.puzzle_id%16);
        if(i%16==0)seen=0;
        assert(!(seen&bit));seen|=bit;
        assert(s.game.state==FALAFEL_SUDOKU_NOT_STARTED&&s.stats.started==0);
        assert(falafel_sudoku_session_valid(&s));
    }
}
static void unlimited_errors(void)
{
    falafel_sudoku_session_t s;falafel_sudoku_session_init(&s);falafel_sudoku_new(&s,20261210,0);
    unsigned cell=editable(&s.game),initial=falafel_sudoku_correct(&s.game);
    uint8_t wrong=(uint8_t)(s.game.solution[cell]%6+1);
    for(unsigned i=0;i<1024;++i) {
        assert(falafel_sudoku_set(&s,cell,wrong,1000+i*10));
        assert(s.game.errors==i+1&&s.stats.total_errors==i+1);
        assert(!falafel_sudoku_set(&s,cell,wrong,1000+i*10));
        assert(s.game.errors==i+1&&falafel_sudoku_correct(&s.game)==initial);
        assert(falafel_sudoku_set(&s,cell,s.game.solution[cell],1000+i*10));
        assert(falafel_sudoku_correct(&s.game)==initial+1);
        assert(!falafel_sudoku_set(&s,cell,s.game.solution[cell],1000+i*10));
        assert(falafel_sudoku_set(&s,cell,0,1000+i*10));
        assert(falafel_sudoku_correct(&s.game)==initial);
        if(i==2||i==9||i==99)assert(s.game.state==FALAFEL_SUDOKU_PLAYING);
    }
    assert(s.stats.started==1);
    for(unsigned i=0;i<36;++i)if(s.game.clues[i])assert(!falafel_sudoku_set(&s,i,0,12000));
    assert(falafel_sudoku_set(&s,cell,wrong,12000));
    for(unsigned i=0;i<36;++i)if(!s.game.clues[i]&&i!=cell)
        assert(falafel_sudoku_set(&s,i,s.game.solution[i],12001));
    assert(!falafel_sudoku_complete(&s.game)&&s.stats.completed==0);
    assert(falafel_sudoku_set(&s,cell,s.game.solution[cell],15000));
    assert(falafel_sudoku_complete(&s.game)&&s.stats.completed==1&&s.game.errors==1025);
    assert(s.game.victory_recorded&&s.game.new_record);
    falafel_sudoku_stats_t before=s.stats;
    for(unsigned i=0;i<100;++i) {
        assert(!falafel_sudoku_set(&s,cell,0,20000+i));
        falafel_sudoku_record_win(&s.stats,&s.game);
    }
    assert(!memcmp(&before,&s.stats,sizeof(before)));
    assert(falafel_sudoku_session_valid(&s));
    falafel_sudoku_new(&s,0,30000);assert(s.stats.streak==1);
    falafel_sudoku_begin(&s,30000);falafel_sudoku_new(&s,0,30001);assert(s.stats.streak==0);
}
static void timing(void)
{
    falafel_sudoku_session_t s;falafel_sudoku_session_init(&s);falafel_sudoku_new(&s,0,0);
    falafel_sudoku_tick(&s.game,99999);assert(!s.game.elapsed_ms);
    assert(falafel_sudoku_begin(&s,100000));falafel_sudoku_tick(&s.game,105000);
    assert(s.game.elapsed_ms==5000);assert(!falafel_sudoku_begin(&s,106000));
    falafel_sudoku_pause(&s.game,107000);assert(s.game.elapsed_ms==7000);
    falafel_sudoku_tick(&s.game,1000000);assert(s.game.elapsed_ms==7000);
    assert(!falafel_sudoku_set(&s,editable(&s.game),1,1000000));
    assert(falafel_sudoku_begin(&s,1000000));falafel_sudoku_tick(&s.game,1003000);
    assert(s.game.elapsed_ms==10000&&s.stats.started==1);
    finish(&s,1004000);uint64_t elapsed=s.game.elapsed_ms;
    falafel_sudoku_tick(&s.game,2000000);assert(s.game.elapsed_ms==elapsed);
    char text[32];falafel_sudoku_format_time(65000,text);assert(!strcmp(text,"01:05"));
    falafel_sudoku_format_time(3661000,text);assert(!strcmp(text,"01:01:01"));
    assert(falafel_sudoku_valid_day(20240229)&&!falafel_sudoku_valid_day(20250229));
    assert(!falafel_sudoku_valid_day(21000229));
}
static void layout(void)
{
    const int sizes[]={320,466,480};
    for(unsigned d=0;d<3;++d)for(unsigned i=0;i<36;++i) {
        int size=sizes[d];falafel_sudoku_rect_t board=falafel_sudoku_board_rect(size);int edge=board.w;
        if(size==480)assert(edge==336 && edge/6==56);
        for(unsigned corner=0;corner<4;++corner) {
            int x=2*(board.x+((corner&1)?edge-1:0))-(size-1);
            int y=2*(board.y+((corner&2)?edge-1:0))-(size-1);
            assert(x*x+y*y<=size*size);
        }
        falafel_sudoku_rect_t cell={board.x+(int)(i%6)*edge/6,board.y+(int)(i/6)*edge/6,edge/6,edge/6};
        falafel_sudoku_rect_t popup=falafel_sudoku_popup_rect(size,cell);
        assert(popup.y>=size*15/100);
        assert(falafel_sudoku_rect_inside(size,popup));
        if(size==480)assert((popup.h-18)/3>=44&&(popup.w-18)/3>=44);
    }
}
int main(void)
{
    puzzles();unlimited_errors();timing();layout();
    puts("PASS: 512 hard/unique puzzles, nonrepeating selection, unlimited errors, exact counters, fixed clues, win idempotence, timer pause and 108 circular popup positions");
    return 0;
}
