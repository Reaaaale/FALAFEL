#include "falafel_preferences.h"
#include <string.h>
static void put32(uint8_t *p,uint32_t v)
{ p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v; }
static uint32_t get32(const uint8_t *p)
{ return (uint32_t)p[0]<<24 | (uint32_t)p[1]<<16 | (uint32_t)p[2]<<8 | p[3]; }
static void put64(uint8_t *p,uint64_t v) {put32(p,(uint32_t)(v>>32));put32(p+4,(uint32_t)v);}
static uint64_t get64(const uint8_t *p) {return (uint64_t)get32(p)<<32 | get32(p+4);}
static uint32_t crc32(const uint8_t *p,size_t length)
{
    uint32_t crc=0xffffffffu;
    for(size_t i=0;i<length;++i) {
        crc^=p[i];for(unsigned bit=0;bit<8;++bit)crc=(crc>>1)^(0xedb88320u & (0u-(crc&1u)));
    }
    return ~crc;
}
void falafel_preferences_defaults(falafel_preferences_t *state)
{
    memset(state,0,sizeof(*state));state->brightness=60;
    falafel_sudoku_session_init(&state->sudoku);
}
void falafel_preferences_encode(const falafel_preferences_t *state,uint8_t out[FALAFEL_UI_STATE_BYTES])
{
    memset(out,0,FALAFEL_UI_STATE_BYTES);memcpy(out,"FUI2",4);out[4]=state->brightness;
    const falafel_sudoku_session_t *s=&state->sudoku;const falafel_sudoku_t *g=&s->game;
    out[5]=(uint8_t)s->has_game;
    out[6]=(uint8_t)(g->state==FALAFEL_SUDOKU_PLAYING?FALAFEL_SUDOKU_PAUSED:g->state);
    out[7]=(uint8_t)((g->victory_recorded?1:0)|(g->new_record?2:0));
    put32(out+8,g->puzzle_id);put32(out+12,g->day);put32(out+16,s->next_sequence);out[20]=s->recent_count;
    memcpy(out+24,g->cells,36);put64(out+60,g->errors);put64(out+68,g->elapsed_ms);
    const uint64_t statistics[]={s->stats.started,s->stats.completed,s->stats.best_ms,s->stats.last_win_ms,
        s->stats.last_win_errors,s->stats.total_errors,s->stats.streak};
    for(unsigned i=0;i<7;++i)put64(out+76+i*8,statistics[i]);
    for(unsigned i=0;i<16;++i)put32(out+132+i*4,s->recent[i]);
    memcpy(out+196,state->legacy_v1,64);
    put32(out+508,crc32(out,508));
}
bool falafel_preferences_decode(falafel_preferences_t *state,const uint8_t *in,size_t length)
{
    if(!state || !in)return false;
    falafel_preferences_t next;falafel_preferences_defaults(&next);
    if(length==64) {
        if(memcmp(in,"FUI1",4) || get32(in+60)!=crc32(in,60) || in[4]<10 || in[4]>100 || (in[5]&~3u))return false;
        for(unsigned i=42;i<60;++i)if(in[i])return false;
        for(unsigned i=10;i<42;++i)if(in[i]>4)return false;
        next.brightness=in[4];memcpy(next.legacy_v1,in,64);*state=next;return true;
    }
    if(length!=FALAFEL_UI_STATE_BYTES || memcmp(in,"FUI2",4) || get32(in+508)!=crc32(in,508) ||
        in[4]<10 || in[4]>100 || in[5]>1 || in[6]>FALAFEL_SUDOKU_PAUSED || (in[7]&~3u))return false;
    for(unsigned i=21;i<24;++i)if(in[i])return false;
    for(unsigned i=260;i<508;++i)if(in[i])return false;
    next.brightness=in[4];falafel_sudoku_session_t *s=&next.sudoku;falafel_sudoku_t *g=&s->game;
    s->has_game=in[5]!=0;g->state=(falafel_sudoku_state_t)in[6];g->victory_recorded=(in[7]&1u)!=0;g->new_record=(in[7]&2u)!=0;
    g->puzzle_id=get32(in+8);g->day=get32(in+12);s->next_sequence=get32(in+16);s->recent_count=in[20];
    memcpy(g->cells,in+24,36);g->errors=get64(in+60);g->elapsed_ms=get64(in+68);
    uint64_t *statistics[]={&s->stats.started,&s->stats.completed,&s->stats.best_ms,&s->stats.last_win_ms,
        &s->stats.last_win_errors,&s->stats.total_errors,&s->stats.streak};
    for(unsigned i=0;i<7;++i)*statistics[i]=get64(in+76+i*8);
    for(unsigned i=0;i<16;++i)s->recent[i]=get32(in+132+i*4);
    if(s->has_game)falafel_sudoku_puzzle(g->puzzle_id,g->clues,g->solution);
    if(!falafel_sudoku_session_valid(s))return false;
    if(g->state==FALAFEL_SUDOKU_PLAYING)g->state=FALAFEL_SUDOKU_PAUSED;
    memcpy(next.legacy_v1,in+196,64);*state=next;return true;
}
