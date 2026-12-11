#define _POSIX_C_SOURCE 200809L
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif
#include "ui_platform.h"
#include "falafel_ui_backend.h"
#include "falafel_preferences.h"
#include "falafel_ui_storage_slot.h"
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static falafel_ui_status_t snapshot;
static falafel_ui_storage_slot_t slot;
static uint8_t loaded[FALAFEL_UI_STATE_BYTES];
static bool have_loaded, worker_started;
static char state_path[768];
static pthread_t worker;
static atomic_bool stopping;
static atomic_int storage_error;
static atomic_uint day_cache;
static void update_day(void)
{
    time_t now=time(NULL); struct tm local;
    uint32_t day=0;
    if (now!=(time_t)-1 && localtime_r(&now,&local)) {
        unsigned y=(unsigned)(local.tm_year+1900);
        if(y>=2024 && y<=9999) day=y*10000+(unsigned)(local.tm_mon+1)*100+(unsigned)local.tm_mday;
    }
    atomic_store(&day_cache,day);
}
static uint64_t monotonic_ms(void *context)
{
    (void)context;struct timespec now;
    if(clock_gettime(CLOCK_MONOTONIC,&now))return 0;
    return (uint64_t)now.tv_sec*1000u+(uint64_t)now.tv_nsec/1000000u;
}
static bool local_day(void *context,uint32_t *day)
{
    (void)context;*day=atomic_load(&day_cache);return *day!=0;
}
static bool write_state(const uint8_t bytes[FALAFEL_UI_STATE_BYTES])
{
    char temporary[800];snprintf(temporary,sizeof(temporary),"%s.tmp.%ld",state_path,(long)getpid());
    int fd=open(temporary,O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW,0600);
    if(fd<0) return false;
    size_t written=0;bool okay=true;
    while(written<FALAFEL_UI_STATE_BYTES) {
        ssize_t n=write(fd,bytes+written,FALAFEL_UI_STATE_BYTES-written);
        if(n<0 && errno==EINTR) continue;
        if(n<=0) {okay=false;break;} written+=(size_t)n;
    }
    if(okay && fsync(fd)) okay=false;
    int error=errno;
    if(close(fd)) {okay=false;error=errno;}
    if(okay && rename(temporary,state_path)) {okay=false;error=errno;}
    if(okay) {
        char parent[768];snprintf(parent,sizeof(parent),"%s",state_path);
        char *slash=strrchr(parent,'/');
        if(slash) {if(slash==parent) slash[1]='\0';else *slash='\0';} else strcpy(parent,".");
        int directory=open(parent,O_RDONLY);
        if(directory<0 || fsync(directory)) {okay=false;error=errno;}
        if(directory>=0) close(directory);
    }
    if(!okay) unlink(temporary);
    errno=error;return okay;
}
static void *storage_worker(void *unused)
{
    (void)unused;
    for(;;) {
        uint8_t bytes[FALAFEL_UI_STATE_BYTES];uint32_t revision;
        update_day();
        if(falafel_ui_slot_take(&slot,bytes,&revision)) {
            bool okay=write_state(bytes);
            atomic_store(&storage_error,okay?0:(errno?errno:EIO));
            falafel_ui_slot_finish(&slot,revision,okay);
        } else if(atomic_load(&stopping)) break;
        struct timespec delay={.tv_sec=0,.tv_nsec=20000000};nanosleep(&delay,NULL);
    }
    return NULL;
}
static bool load_state(void *context,uint8_t bytes[FALAFEL_UI_STATE_BYTES])
{(void)context;if(!have_loaded)return false;memcpy(bytes,loaded,FALAFEL_UI_STATE_BYTES);return true;}
static bool save_state(void *context,const uint8_t bytes[FALAFEL_UI_STATE_BYTES],uint32_t revision)
{(void)context;return falafel_ui_slot_submit(&slot,bytes,revision);}
static bool save_result(void *context,uint32_t *revision,bool *success)
{(void)context;return falafel_ui_slot_result(&slot,revision,success);}
static void read_status(void *context,falafel_ui_status_t *out)
{
    (void)context;*out=snapshot;
    int error=atomic_load(&storage_error);
    if(error)snprintf(out->error,sizeof(out->error),"Preferenze locali: %s",strerror(error));
}
void simulator_ui_platform_init(uint32_t device,const char *path)
{
    memset(&snapshot,0,sizeof(snapshot));have_loaded=false;worker_started=false;
    atomic_init(&storage_error,0);atomic_init(&stopping,false);atomic_init(&day_cache,0);
    falafel_ui_slot_init(&slot);update_day();
    snprintf(snapshot.name,sizeof(snapshot.name),"Falafel macOS");
    snprintf(snapshot.version,sizeof(snapshot.version),"GUI 2.0-dev / LVGL 9.4.0");
    snprintf(snapshot.device_id,sizeof(snapshot.device_id),"%lu",(unsigned long)device);
    snprintf(snapshot.system,sizeof(snapshot.system),"Simulatore desktop SDL2\nData locale dall'orologio host.");
    snprintf(snapshot.components,sizeof(snapshot.components),"GUI LVGL attiva\nWi-Fi e luminosita hardware non esposti.");
    falafel_ui_backend_t backend={.read_status=read_status,.local_day=local_day,.monotonic_ms=monotonic_ms};
    if(path && strlen(path)<sizeof(state_path)) {
        snprintf(state_path,sizeof(state_path),"%s",path);
        if(!strncmp(path,".local/",7) && mkdir(".local",0700) && errno!=EEXIST) atomic_store(&storage_error,errno);
        int fd=open(path,O_RDONLY|O_NOFOLLOW);
        if(fd>=0) {
            uint8_t raw[FALAFEL_UI_STATE_BYTES+1]; size_t count=0;
            while(count<sizeof(raw)) {
                ssize_t n=read(fd,raw+count,sizeof(raw)-count);
                if(n<0 && errno==EINTR)continue;
                if(n<=0)break;
                count+=(size_t)n;
            }
            falafel_preferences_t parsed;
            have_loaded=falafel_preferences_decode(&parsed,raw,count);
            if(have_loaded)falafel_preferences_encode(&parsed,loaded);
            else atomic_store(&storage_error,EINVAL);
            close(fd);
        } else if(errno!=ENOENT)atomic_store(&storage_error,errno);
        int result=pthread_create(&worker,NULL,storage_worker,NULL);
        worker_started=result==0;
        if(worker_started) {
            backend.load_preferences=load_state;backend.save_preferences=save_state;backend.preferences_result=save_result;
        } else atomic_store(&storage_error,result);
    } else if(path)atomic_store(&storage_error,ENAMETOOLONG);
    falafel_ui_set_backend(&backend);
}
void simulator_ui_platform_shutdown(void)
{
    if(!worker_started)return;
    atomic_store(&stopping,true);pthread_join(worker,NULL);worker_started=false;
    /* The rendering loop has ended: flush the latest revision on clean exit,
     * including edits made inside the debounce window. */
    if(falafel_preferences_dirty()) {
        uint8_t bytes[FALAFEL_UI_STATE_BYTES];falafel_preferences_export(bytes);
        if(!write_state(bytes))fprintf(stderr,"[UI] State flush failed: %s\n",strerror(errno));
    }
    falafel_ui_set_backend(NULL);
}
void simulator_ui_connection(bool connected)
{
    snapshot.relay=connected?FALAFEL_UI_ONLINE:FALAFEL_UI_OFFLINE;
    snprintf(snapshot.relay_info,sizeof(snapshot.relay_info),"Stato dal controller di messaggistica.");
}
void simulator_ui_error(unsigned code)
{snprintf(snapshot.error,sizeof(snapshot.error),"Controller messaggi: codice %u",code);}
