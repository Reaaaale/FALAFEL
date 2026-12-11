#include "falafel_preferences.h"
#include "falafel_ui_backend.h"
static falafel_preferences_t state;
static uint32_t revision,saved,pending_ticket,pending_revision,ticket,last_edit,clock_ms,last_attempt;
static bool failed,supported;
void falafel_preferences_init(void)
{
    falafel_preferences_defaults(&state);
    uint8_t data[FALAFEL_UI_STATE_BYTES];
    if(falafel_ui_load_preferences(data))falafel_preferences_decode(&state,data,sizeof(data));
    revision=saved=pending_ticket=pending_revision=ticket=last_edit=clock_ms=last_attempt=0;
    failed=false;supported=falafel_ui_preferences_supported();
}
static void changed(void)
{ if(++revision==0)++revision;last_edit=clock_ms; }
void falafel_preferences_poll(uint32_t now_ms)
{
    clock_ms=now_ms;uint32_t done=0;bool success=false;
    if(pending_ticket && falafel_ui_preferences_result(&done,&success) && done==pending_ticket) {
        if(success)saved=pending_revision;
        failed=!success;pending_ticket=0;
    }
    if(!supported || pending_ticket || revision==saved || now_ms-last_edit<500 || now_ms-last_attempt<1000)return;
    uint8_t data[FALAFEL_UI_STATE_BYTES];falafel_preferences_encode(&state,data);
    last_attempt=now_ms;if(++ticket==0)++ticket;
    if(falafel_ui_save_preferences(data,ticket)){pending_ticket=ticket;pending_revision=revision;}
}
void falafel_preferences_brightness(uint8_t value)
{ if(value>=10 && value<=100 && state.brightness!=value){state.brightness=value;changed();} }
falafel_sudoku_session_t *falafel_preferences_sudoku(void) {return &state.sudoku;}
void falafel_preferences_sudoku_changed(void) {changed();}
const char *falafel_preferences_status(void)
{
    if(!supported)return "Salvataggio non disponibile";
    if(failed)return "Salvataggio non riuscito; nuovo tentativo";
    return revision==saved?(revision?"Progressi salvati":"Nessuna modifica in attesa"):"Salvataggio in corso";
}
bool falafel_preferences_dirty(void) {return revision!=saved;}
void falafel_preferences_export(uint8_t out[FALAFEL_UI_STATE_BYTES]) {falafel_preferences_encode(&state,out);}
