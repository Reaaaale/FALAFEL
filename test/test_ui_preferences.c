#include "falafel_preferences.h"
#include "falafel_ui_backend.h"
#include "falafel_ui_storage_slot.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static falafel_ui_storage_slot_t slot;
static uint8_t persisted[FALAFEL_UI_STATE_BYTES];
static bool have_persisted;
static bool load(void *p,uint8_t out[FALAFEL_UI_STATE_BYTES])
{(void)p;if(!have_persisted)return false;memcpy(out,persisted,sizeof(persisted));return true;}
static bool save(void *p,const uint8_t in[FALAFEL_UI_STATE_BYTES],uint32_t ticket)
{(void)p;return falafel_ui_slot_submit(&slot,in,ticket);}
static bool result(void *p,uint32_t *ticket,bool *success)
{(void)p;return falafel_ui_slot_result(&slot,ticket,success);}
static uint32_t take(bool success)
{
    uint8_t data[FALAFEL_UI_STATE_BYTES];uint32_t ticket;
    assert(falafel_ui_slot_take(&slot,data,&ticket));assert(!falafel_ui_slot_submit(&slot,data,ticket+1));
    if(success){memcpy(persisted,data,sizeof(data));have_persisted=true;}
    falafel_ui_slot_finish(&slot,ticket,success);return ticket;
}
static void win(falafel_sudoku_session_t *s)
{
    if(s->game.state==FALAFEL_SUDOKU_PAUSED)falafel_sudoku_begin(s,10000);
    for(unsigned i=0;i<36;++i)if(!s->game.clues[i])falafel_sudoku_set(s,i,s->game.solution[i],11000+i*100);
    assert(s->game.state==FALAFEL_SUDOKU_WON);
}
int main(void)
{
    falafel_preferences_t a,b;falafel_preferences_defaults(&a);
    uint8_t data[FALAFEL_UI_STATE_BYTES];falafel_preferences_encode(&a,data);
    assert(falafel_preferences_decode(&b,data,sizeof(data))&&b.brightness==60);
    for(unsigned i=0;i<sizeof(data);++i){data[i]^=1;assert(!falafel_preferences_decode(&b,data,sizeof(data)));data[i]^=1;}
    assert(!falafel_preferences_decode(&b,data,sizeof(data)-1));
    falafel_sudoku_new(&a.sudoku,20261210,0);falafel_sudoku_begin(&a.sudoku,1000);falafel_sudoku_tick(&a.sudoku.game,6000);
    falafel_preferences_encode(&a,data);assert(falafel_preferences_decode(&b,data,sizeof(data)));
    assert(b.sudoku.game.state==FALAFEL_SUDOKU_PAUSED&&b.sudoku.game.elapsed_ms==5000&&b.sudoku.stats.started==1);
    win(&b.sudoku);falafel_sudoku_stats_t statistics=b.sudoku.stats;
    falafel_preferences_encode(&b,data);assert(falafel_preferences_decode(&a,data,sizeof(data)));
    for(unsigned i=0;i<100;++i)falafel_sudoku_record_win(&a.sudoku.stats,&a.sudoku.game);
    assert(!memcmp(&a.sudoku.stats,&statistics,sizeof(statistics))&&a.sudoku.game.victory_recorded);
    a.sudoku.game.cells[0]=7;falafel_preferences_encode(&a,data);assert(!falafel_preferences_decode(&b,data,sizeof(data)));
    falafel_ui_slot_init(&slot);falafel_ui_backend_t backend={.load_preferences=load,.save_preferences=save,.preferences_result=result};
    falafel_ui_set_backend(&backend);falafel_preferences_init();
    falafel_sudoku_session_t *s=falafel_preferences_sudoku();falafel_sudoku_new(s,0,0);falafel_preferences_sudoku_changed();
    falafel_preferences_poll(499);uint32_t ticket;assert(!falafel_ui_slot_take(&slot,data,&ticket));
    falafel_preferences_poll(1000);falafel_preferences_brightness(80);
    uint32_t first=take(true);falafel_preferences_poll(2000);uint32_t failed=take(false);assert(failed>first);
    falafel_preferences_poll(3000);assert(strstr(falafel_preferences_status(),"non riuscito"));
    uint32_t retried=take(true);assert(retried>failed);falafel_preferences_poll(4000);assert(!falafel_preferences_dirty());
    falafel_preferences_init();falafel_preferences_export(data);assert(falafel_preferences_decode(&a,data,sizeof(data))&&a.brightness==80);
    falafel_ui_set_backend(NULL);falafel_preferences_init();assert(strstr(falafel_preferences_status(),"non disponibile"));
    puts("PASS: FUI2 integrity, paused restart, records, victory exactly once, in-flight edits, failed retry tickets and bounded storage");return 0;
}
