#define _POSIX_C_SOURCE 200809L
#include "ui_platform.h"
#include "falafel_ui_backend.h"
#include "falafel_preferences.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
int main(int argc,char **argv)
{
    assert(argc==3);simulator_ui_platform_init(41,argv[2]);falafel_preferences_init();
    falafel_sudoku_session_t *s=falafel_preferences_sudoku();
    if(!strcmp(argv[1],"read")) {
        assert(s->has_game&&s->game.state==FALAFEL_SUDOKU_PAUSED&&s->game.errors==1&&s->stats.started==1);
    } else if(!strcmp(argv[1],"readwin")) {
        assert(s->game.state==FALAFEL_SUDOKU_WON&&s->stats.completed==1&&s->game.victory_recorded);
        assert(s->stats.best_ms==s->game.elapsed_ms&&s->stats.last_win_errors==s->game.errors);
        falafel_sudoku_stats_t before=s->stats;
        for(unsigned i=0;i<100;++i)falafel_sudoku_record_win(&s->stats,&s->game);
        assert(!memcmp(&before,&s->stats,sizeof(before)));
    } else if(!strcmp(argv[1],"empty"))assert(!s->has_game);
    else if(!strcmp(argv[1],"legacy")) {
        uint8_t data[FALAFEL_UI_STATE_BYTES];falafel_preferences_export(data);falafel_preferences_t parsed;
        assert(falafel_preferences_decode(&parsed,data,sizeof(data))&&parsed.brightness==75&&!s->has_game);
        assert(!memcmp(parsed.legacy_v1,"FUI1",4));
        falafel_preferences_brightness(80);
    } else {
        falafel_sudoku_new(s,20261210,0);unsigned cell=0;while(s->game.clues[cell])++cell;
        falafel_sudoku_set(s,cell,(uint8_t)(s->game.solution[cell]%6+1),1000);
        if(!strcmp(argv[1],"win"))for(unsigned i=0;i<36;++i)if(!s->game.clues[i])
            falafel_sudoku_set(s,i,s->game.solution[i],2000+i*100);
        falafel_preferences_sudoku_changed();falafel_preferences_brightness(75);
        if(strcmp(argv[1],"close")) {
            for(unsigned i=0;i<100&&falafel_preferences_dirty();++i) {
                falafel_preferences_poll(1000+i*20);struct timespec delay={0,20000000};nanosleep(&delay,NULL);
            }
            if(!strcmp(argv[1],"fail")) {
                assert(falafel_preferences_dirty());falafel_ui_status_t status;falafel_ui_read_status(&status);assert(status.error[0]);
            } else assert(!falafel_preferences_dirty());
        }
    }
    simulator_ui_platform_shutdown();return 0;
}
