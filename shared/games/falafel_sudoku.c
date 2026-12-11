#include "falafel_sudoku.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

bool falafel_sudoku_valid_day(uint32_t day)
{
    unsigned year=day/10000, month=day/100%100, date=day%100;
    static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(year<1970 || year>9999 || month<1 || month>12 || !date) return false;
    bool leap=year%4==0 && (year%100!=0 || year%400==0);
    return date<=days[month-1]+(month==2 && leap);
}
void falafel_sudoku_session_init(falafel_sudoku_session_t *session)
{
    memset(session,0,sizeof(*session));
    session->next_sequence=1;
}
void falafel_sudoku_tick(falafel_sudoku_t *game,uint64_t now_ms)
{
    if(game->state!=FALAFEL_SUDOKU_PLAYING) return;
    if(now_ms>=game->anchor_ms) {
        uint64_t delta=now_ms-game->anchor_ms;
        game->elapsed_ms=delta>UINT64_MAX-game->elapsed_ms?UINT64_MAX:game->elapsed_ms+delta;
    }
    game->anchor_ms=now_ms;
}
void falafel_sudoku_pause(falafel_sudoku_t *game,uint64_t now_ms)
{
    if(game->state==FALAFEL_SUDOKU_PLAYING) {
        falafel_sudoku_tick(game,now_ms);
        game->state=FALAFEL_SUDOKU_PAUSED;
    }
}
void falafel_sudoku_new(falafel_sudoku_session_t *session,uint32_t day,uint64_t now_ms)
{
    if(session->has_game && (session->game.state==FALAFEL_SUDOKU_PLAYING ||
            session->game.state==FALAFEL_SUDOKU_PAUSED)) session->stats.streak=0;
    uint32_t sequence=session->next_sequence;
    if(!sequence || sequence>0x0fffffffu) sequence=1;
    session->next_sequence=sequence+1;
    /* Visit all 16 base layouts before revisiting one. ID stores all symmetry
     * information; local date changes never replace a game in progress. */
    uint32_t id=(sequence<<4) | (session->recent_count?(session->recent[0]+1)%FALAFEL_SUDOKU_CATALOG_COUNT:(sequence+(day?day:0))%FALAFEL_SUDOKU_CATALOG_COUNT);
    memset(&session->game,0,sizeof(session->game));
    session->game.puzzle_id=id;
    session->game.day=falafel_sudoku_valid_day(day)?day:0;
    session->game.anchor_ms=now_ms;
    falafel_sudoku_puzzle(id,session->game.clues,session->game.solution);
    memcpy(session->game.cells,session->game.clues,36);
    session->has_game=true;
    if(session->recent_count<16) ++session->recent_count;
    memmove(session->recent+1,session->recent,(session->recent_count-1)*sizeof(uint32_t));
    session->recent[0]=id;
}
bool falafel_sudoku_begin(falafel_sudoku_session_t *session,uint64_t now_ms)
{
    if(!session->has_game || session->game.state==FALAFEL_SUDOKU_WON) return false;
    if(session->game.state==FALAFEL_SUDOKU_PLAYING) return false;
    if(session->game.state==FALAFEL_SUDOKU_NOT_STARTED) falafel_sudoku_record_start(&session->stats);
    session->game.state=FALAFEL_SUDOKU_PLAYING;
    session->game.anchor_ms=now_ms;
    return true;
}
unsigned falafel_sudoku_correct(const falafel_sudoku_t *game)
{
    unsigned count=0;
    for(unsigned i=0;i<36;++i) if(game->cells[i] && game->cells[i]==game->solution[i]) ++count;
    return count;
}
bool falafel_sudoku_complete(const falafel_sudoku_t *game)
{ return falafel_sudoku_correct(game)==36; }
bool falafel_sudoku_set(falafel_sudoku_session_t *session,unsigned cell,uint8_t value,uint64_t now_ms)
{
    falafel_sudoku_t *game=&session->game;
    if(!session->has_game || cell>=36 || value>6 || game->clues[cell] ||
        game->state==FALAFEL_SUDOKU_WON || game->state==FALAFEL_SUDOKU_PAUSED || game->cells[cell]==value) return false;
    if(game->state==FALAFEL_SUDOKU_NOT_STARTED) falafel_sudoku_begin(session,now_ms);
    falafel_sudoku_tick(game,now_ms);
    game->cells[cell]=value;
    if(value && value!=game->solution[cell]) {
        if(game->errors!=UINT64_MAX) ++game->errors;
        falafel_sudoku_record_error(&session->stats);
    }
    if(falafel_sudoku_complete(game)) {
        game->state=FALAFEL_SUDOKU_WON;
        falafel_sudoku_record_win(&session->stats,game);
    }
    return true;
}
bool falafel_sudoku_session_valid(const falafel_sudoku_session_t *s)
{
    if(s->recent_count>16 || !s->next_sequence || s->next_sequence>0x10000000u ||
        s->stats.completed>s->stats.started || s->stats.streak>s->stats.completed) return false;
    if(!s->stats.completed && (s->stats.best_ms || s->stats.last_win_ms || s->stats.last_win_errors))return false;
    if(s->stats.completed && (s->stats.best_ms>s->stats.last_win_ms || s->stats.last_win_errors>s->stats.total_errors))return false;
    if(!s->has_game) return s->stats.started==0 && s->stats.completed==0;
    if(!s->recent_count || s->recent[0]!=s->game.puzzle_id || ! (s->game.puzzle_id>>4) ||
        s->next_sequence!=(s->game.puzzle_id>>4)+1)return false;
    for(unsigned i=0;i<s->recent_count;++i)for(unsigned j=0;j<i;++j)if(s->recent[i]==s->recent[j])return false;
    const falafel_sudoku_t *g=&s->game;
    uint8_t clues[36],solution[36];
    if(g->state>FALAFEL_SUDOKU_PAUSED || (g->day && !falafel_sudoku_valid_day(g->day)) ||
        !falafel_sudoku_puzzle(g->puzzle_id,clues,solution) ||
        memcmp(clues,g->clues,36) || memcmp(solution,g->solution,36) || g->errors>s->stats.total_errors) return false;
    for(unsigned i=0;i<36;++i)
        if(g->cells[i]>6 || (clues[i] && g->cells[i]!=clues[i])) return false;
    if(g->state==FALAFEL_SUDOKU_NOT_STARTED &&
        (g->errors || g->elapsed_ms || memcmp(g->cells,g->clues,36))) return false;
    if(g->state==FALAFEL_SUDOKU_WON) {
        if(!g->victory_recorded || !falafel_sudoku_complete(g) || !s->stats.completed ||
            s->stats.last_win_ms!=g->elapsed_ms || s->stats.last_win_errors!=g->errors) return false;
    } else if(g->victory_recorded || g->new_record || falafel_sudoku_complete(g)) return false;
    if(g->state!=FALAFEL_SUDOKU_NOT_STARTED && !s->stats.started) return false;
    return true;
}
void falafel_sudoku_format_time(uint64_t ms,char text[32])
{
    uint64_t seconds=ms/1000;
    if(seconds>=3600) snprintf(text,32,"%02" PRIu64 ":%02u:%02u",seconds/3600,
        (unsigned)(seconds/60%60),(unsigned)(seconds%60));
    else snprintf(text,32,"%02u:%02u",(unsigned)(seconds/60),(unsigned)(seconds%60));
}
