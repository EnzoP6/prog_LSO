#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"
#include "log.h"
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int minuti;
Match match;
Report report;
pthread_mutex_t game_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t event_mutex = PTHREAD_MUTEX_INITIALIZER;

Player add_captain(int socket, int team){
    Player p;
    char msg[64];
    Team *t;

    pthread_mutex_lock(&game_mutex);
    t = (team == 0) ? &match.teamA : &match.teamB;

    p.socket = socket;
    p.injured = 0;
    p.team = team;
    p.captain = 1;
    p.slot = 0;
    p.id = (team == 0) ? 0 : 5;

    t->players[0] = p;
    t->player_count = 1;
    t->captain_socket = socket;

    sprintf(msg, "Captain team %c joined", team == 0 ? 'A' : 'B');
    pthread_mutex_unlock(&game_mutex);

    log_event(msg);
    
    return p;
}

Player add_player_to_team(int socket, int team){
    Player p;
    char msg[64];
    Team *t;

    pthread_mutex_lock(&game_mutex);
    t = (team == 0) ? &match.teamA : &match.teamB;

    p.socket = socket;
    p.injured = 0;
    p.team = team;
    p.captain = 0;
    p.slot = t->player_count;
    p.id = (team == 0) ? p.slot : p.slot + 5;
    
    t->players[t->player_count] = p;
    t->player_count++;

    sprintf(msg, "Player %d joined team %c", p.id, team == 0 ? 'A' : 'B');
    pthread_mutex_unlock(&game_mutex);

    log_event(msg);

    return p;
}

void init_match(){
    pthread_mutex_lock(&game_mutex);
    match.teamA.player_count = 0;
    match.teamB.player_count = 0;

    match.teamA.player_injured = 0;
    match.teamB.player_injured = 0;
    
    match.teamA.captain_socket = -1;
    match.teamB.captain_socket = -1;

    match.scoreA = 0;
    match.scoreB = 0;
    match.ball_owner=-1;
    match.time=90;
    match.start=0;
    
    minuti=0;

    report.injury=0;
    report.miss_shot=0;
    report.dribbling=0;
    report.miss_dribbling=0;
    pthread_mutex_unlock(&game_mutex);
    
    srand(time(NULL));
}

void print_team(){
    char rows[5][64];

    pthread_mutex_lock(&game_mutex);
    for(int i = 0; i < 5; i++){
        if(i == 0)
            sprintf(rows[i], "Player %d C\tPlayer %d C", match.teamA.players[i].id, match.teamB.players[i].id);
        else
            sprintf(rows[i], "Player %d\tPlayer %d", match.teamA.players[i].id, match.teamB.players[i].id);
    }
    pthread_mutex_unlock(&game_mutex);

    log_event("\nTeam A\t\tTeam B");
    for(int i = 0; i < 5; i++){
        log_event(rows[i]);
    }
}

void mess_client(int sock, const char *msg){
    int n;
    int min;
    int time_now;
    char mess[128];

    pthread_mutex_lock(&game_mutex);
    time_now = match.time;
    pthread_mutex_unlock(&game_mutex);
    
    min=90-time_now;
    if(min == 45){
        sprintf(mess, "\t\t%s", msg);
    }else if(time_now > 0 && time_now != 90){
        if(min<10)
            sprintf(mess, " [%d]\t%s", min, msg);
        else
            sprintf(mess, "[%d]\t%s", min, msg);
    }else
        sprintf(mess, "%s", msg);
    
    n = send(sock, mess, strlen(mess), 0);
    if (n < 0)
        perror("send");
}

void goal_update(Player p, int team_score){

    int goalA, goalB;
    char msg[64];
    char mess[64];

    pthread_mutex_lock(&game_mutex);
    goalA = match.scoreA;
    goalB = match.scoreB;
    pthread_mutex_unlock(&game_mutex);

    sprintf(msg, "TeamA %d - %d TeamB", goalA, goalB);
    log_event(msg);

    if(team_score == 0){
        for(int i=0; i<5; i++){
            if(p.slot != i){
                sprintf(mess, "La tua squadra ha segnato\n\t%s\n", msg);
                mess_client(match.teamA.players[i].socket, mess);
            }else{
                sprintf(mess, "Hai segnato\n\t%s\n", msg);
                mess_client(match.teamA.players[i].socket, mess);
            }
            sprintf(mess, "La squadra avversaria ha segnato\n\t%s\n", msg);
            mess_client(match.teamB.players[i].socket, mess);
        }
    }else{
        for(int i=0; i<5; i++){
            if(p.slot != i){
                sprintf(mess, "La tua squadra ha segnato\n\t%s\n", msg);
                mess_client(match.teamB.players[i].socket, mess);
            }else{
                sprintf(mess, "Hai segnato\n\t%s\n", msg);
                mess_client(match.teamB.players[i].socket, mess);
            }
            sprintf(mess, "La squadra avversaria ha segnato\n\t%s\n", msg);
            mess_client(match.teamA.players[i].socket, mess);
        }
    }
}

void simulate_event(Player p){
    int event = rand() % 10;
    
    if(match.time>0){
        if(event <= 4){
            dribbling(p);
        } else if(event <= 8){
            shoot(p);
        } else {
            injury(p);
        }
    }
}

void shoot(Player p){

    int goal = rand() % 5;
    char msg[64];

    if(goal < 3){

        pthread_mutex_lock(&game_mutex);
        if(p.team == 0){
            match.scoreA++;
            pthread_mutex_unlock(&game_mutex);
            
            sprintf(msg, "Player %d, shot success\n\tTeamA GOAL!!!", p.id);
            log_event(msg);
            goal_update(p, 0);
        } else {
            match.scoreB++;
            pthread_mutex_unlock(&game_mutex);
            
            sprintf(msg, "Player %d, shot success\n\tTeamB GOAL!!!", p.id);
            log_event(msg);
            goal_update(p, 1);
        }
    } else {
        mess_client(p.socket, "Tiro sbagliato\n");
        sprintf(msg, "Player %d, shot missed", p.id);
        log_event(msg);

        pthread_mutex_lock(&game_mutex);
        report.miss_shot++;
        pthread_mutex_unlock(&game_mutex);
    }
    pthread_mutex_lock(&game_mutex);
    match.ball_owner = -1;
    pthread_mutex_unlock(&game_mutex);
}

void dribbling(Player p){
    
    int success = rand()%5;
    char msg[64];

    if(success < 3){
        mess_client(p.socket, "Dribbling riuscito\n");
        sprintf(msg, "Player %d, dribbling success", p.id);
        log_event(msg);

        pthread_mutex_lock(&game_mutex);
        report.dribbling++;
        pthread_mutex_unlock(&game_mutex);
    }else{
        mess_client(p.socket, "Dribbling fallito, hai perso palla\n");
        sprintf(msg, "Player %d, dribbling failed", p.id);
        log_event(msg);
        
        pthread_mutex_lock(&game_mutex);
        match.ball_owner=-1;
        report.miss_dribbling++;
        pthread_mutex_unlock(&game_mutex);
    }
}

void injury(Player p){
    
    int p_foul=1;
    int fine=0;
    int team, time;
    int player;
    char msg[64];
    
    mess_client(p.socket, "Hai subito fallo\n\tTi sei infortunato\n");
    
    pthread_mutex_lock(&game_mutex);
    report.injury++;

    if(p.team == 0){
        match.teamA.players[p.slot].injured = 1;
        match.teamA.player_injured++;

        if(match.teamA.player_injured == 5){
            match.time = 0;
            fine = 1;
        }
    }else{
        match.teamB.players[p.slot].injured = 1;
        match.teamB.player_injured++;

        if(match.teamB.player_injured == 5){
            match.time = 0;
            fine = 1;
        }
    }
    pthread_mutex_unlock(&game_mutex);

    if(p.team == 0)
        sprintf(msg, "Player %d teamA injured", p.id);
    else
        sprintf(msg, "Player %d teamB injured", p.id);

    log_event(msg);

    if(fine){
        if(p.team == 0)
            log_event("TeamA no player available");
        else
            log_event("TeamB no player available");
    }

    mess_client(p.socket, "Hai perso palla\n");
    
    pthread_mutex_lock(&game_mutex);
    match.ball_owner = -1;
    if(!fine){
        while(p_foul){
            player = rand()%5;
            if(p.team==0 && match.teamB.players[player].injured==0){
                team=1;
                p_foul=0;
            }else if(p.team==1 && match.teamA.players[player].injured==0){
                team=0;
                p_foul=0;
            }
        }
    }
    time = match.time;
    pthread_mutex_unlock(&game_mutex);
    
    if(!fine && time != 0){
        if(team){
            foul(match.teamB.players[player]);
        }else{
            foul(match.teamA.players[player]);
        }
        sleep(rand()%5 + 2);
        mess_client(p.socket, "Ti sei ripreso\n");
    
        pthread_mutex_lock(&game_mutex);
        if(p.team==0 && match.time != 0){
            match.teamA.players[p.slot].injured = 0;
            match.teamA.player_injured--;
            pthread_mutex_unlock(&game_mutex);
            
            sprintf(msg, "Player %d teamA recovered", p.id);
            log_event(msg);
        }else if(p.team==1 && match.time != 0){
            match.teamB.players[p.slot].injured = 0;
            match.teamB.player_injured--;
            pthread_mutex_unlock(&game_mutex);

            sprintf(msg, "Player %d teamB recovered", p.id);
            log_event(msg);
        }else{
            pthread_mutex_unlock(&game_mutex);
        } 
    }
}

void foul(Player p){
    int fine=0;
    int time;
    char msg[64];
    
    mess_client(p.socket, "Hai commesso fallo, sarai penalizzato\n");

    pthread_mutex_lock(&game_mutex);
    report.foul++;
    if(p.team == 0){
        match.teamA.players[p.slot].injured = 1;
        match.teamA.player_injured++;

        if(match.teamA.player_injured == 5){
            match.time = 0;
            fine = 1;
        }
    }else{
        match.teamB.players[p.slot].injured = 1;
        match.teamB.player_injured++;

        if(match.teamB.player_injured == 5){
            match.time = 0;
            fine = 1;
        }
    }
    time = match.time;
    pthread_mutex_unlock(&game_mutex);

    if(p.team == 0){
        sprintf(msg, "Player %d teamA committed a foul, penalized", p.id);
        log_event(msg);
        if(fine){
            log_event("TeamA no player available");
        }
    }else{
        sprintf(msg, "Player %d teamB committed a foul, penalized", p.id);
        log_event(msg);
        if(fine){
            log_event("TeamB no player available");
        }
    }

    if(!fine && time != 0){
        sleep(rand()%5 + 2);
        mess_client(p.socket, "Penalità scontata, puoi tornare a giocare\n");
    
        pthread_mutex_lock(&game_mutex);
        if(match.time != 0){
            if(p.team){
                match.teamB.players[p.slot].injured = 0;
                match.teamB.player_injured--;
                sprintf(msg, "Player %d teamB now available", p.id);
            }else{
                match.teamA.players[p.slot].injured = 0;
                match.teamA.player_injured--;
                sprintf(msg, "Player %d teamA now available", p.id);
            }
            pthread_mutex_unlock(&game_mutex);
            
            log_event(msg);
        }else
            pthread_mutex_unlock(&game_mutex);
    }
}

void break_stamp(){
    char msg[64];

    for(int i=0;i<5;i++){
        sprintf(msg, "FINE PRIMO TEMPO\n\n\t\tINIZIO SECONDO TEMPO\n");
        
        mess_client(match.teamA.players[i].socket, msg);
        mess_client(match.teamB.players[i].socket, msg);
    }
}