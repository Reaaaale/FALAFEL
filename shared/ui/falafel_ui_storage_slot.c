#include "falafel_ui_storage_slot.h"
#include <string.h>
void falafel_ui_slot_init(falafel_ui_storage_slot_t *s)
{
    atomic_init(&s->state,0);atomic_init(&s->done,0);atomic_init(&s->success,false);
}
bool falafel_ui_slot_submit(falafel_ui_storage_slot_t *s,const uint8_t bytes[FALAFEL_UI_STATE_BYTES],uint32_t revision)
{
    unsigned expected=0;
    if(!revision || !atomic_compare_exchange_strong(&s->state,&expected,1)) return false;
    memcpy(s->bytes,bytes,FALAFEL_UI_STATE_BYTES);s->revision=revision;atomic_store(&s->state,2);return true;
}
bool falafel_ui_slot_take(falafel_ui_storage_slot_t *s,uint8_t bytes[FALAFEL_UI_STATE_BYTES],uint32_t *revision)
{
    unsigned expected=2;
    if(!atomic_compare_exchange_strong(&s->state,&expected,3)) return false;
    memcpy(bytes,s->bytes,FALAFEL_UI_STATE_BYTES);*revision=s->revision;return true;
}
void falafel_ui_slot_finish(falafel_ui_storage_slot_t *s,uint32_t revision,bool success)
{
    atomic_store(&s->success,success);atomic_store(&s->done,revision);atomic_store(&s->state,0);
}
bool falafel_ui_slot_result(falafel_ui_storage_slot_t *s,uint32_t *revision,bool *success)
{
    *revision=atomic_load(&s->done);*success=atomic_load(&s->success);return *revision!=0;
}
