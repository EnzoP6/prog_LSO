#include <stdio.h>
#include <time.h>
#include <pthread.h>
#include "log.h"
#include "game.h"

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

void log_event(const char *message){

    pthread_mutex_lock(&log_mutex);

    int min;
    static int minuti;

    FILE *f = fopen("/logs/match.log", "a");
    if(!f){
        perror("fopen log_event\n");
        pthread_mutex_unlock(&log_mutex);
        return;
    }
    
    //strftime(buffer, sizeof(buffer), "%H:%M:%S", t);
    pthread_mutex_lock(&game_mutex);
    min=90-match.time;
    pthread_mutex_unlock(&game_mutex);

    if((min == minuti && min!=90 && min!=0) || min == 45){
        fprintf(f, "\t%s\n", message);
    }else  if(match.time > 0 && match.time!=90){
        if(min<10)
            fprintf(f, " [%d]\t%s\n", min, message);
        else
            fprintf(f, "[%d]\t%s\n", min, message);
    }else{
        fprintf(f, "%s\n", message);
    }
    fflush(f);
    fclose(f);

    minuti=min;
    pthread_mutex_unlock(&log_mutex);
}