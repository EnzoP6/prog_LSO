#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <string.h>
#include "game.h"
#include "log.h"

#define PORT 5000

void *player_thread(void *arg){
    Player p = *(Player *)arg;
    free(arg);
    int n;
    int gioca;
    int pausa;
    int injured_now = 0;
    char msg[64];
    int goalA, goalB, team;

    while(!match.start){
        sleep(1);
    }
    mess_client(p.socket, "\n\tINIZIA LA PARTITA\n\nTIME\tPERSONAL EVENT\n");

    sleep(1);
    while(1){
        gioca = 0;
        pthread_mutex_lock(&game_mutex);

        if(match.time <= 0){
            goalA = match.scoreA;
            goalB = match.scoreB;
            team = p.team;
            sprintf(msg, "TeamA %d - %d TeamB\n", goalA, goalB);
            pthread_mutex_unlock(&game_mutex);
            mess_client(p.socket, "\n\tFINE PARTITA\n");
            mess_client(p.socket, msg);
            break;
        }
        if(match.time == 45){
            match.ball_owner = -1;
            pthread_mutex_unlock(&game_mutex);
            sleep(1);
            continue;
        }
        if(p.team == 0)
            injured_now = match.teamA.players[p.slot].injured;
        else
            injured_now = match.teamB.players[p.slot].injured;

        if(match.ball_owner == p.socket){
            gioca = 1;
            pthread_mutex_unlock(&game_mutex);
        }else if(match.ball_owner == -1 && injured_now != 1){
            match.ball_owner = p.socket;
            pthread_mutex_unlock(&game_mutex);
            
            mess_client(p.socket, "Hai recuperato il pallone\n");
            if(p.team == 0){
                sprintf(msg, "TeamA player %d took the ball", p.id);
                log_event(msg);
            }else{
                sprintf(msg, "TeamB player %d took the ball", p.id);
                log_event(msg);
            }
        }else{
            pthread_mutex_unlock(&game_mutex);
        }

        if(gioca){
            simulate_event(p);
        }

        sleep(rand()%2 + 1);
    }

    if(goalA==goalB){
        mess_client(p.socket, "La tua squadra ha PAREGGIATO\n");
    }else if(goalA > goalB && team == 0){
        mess_client(p.socket, "La tua squadra ha VINTO!!!\n");
    }else if(goalA < goalB && team == 1){
        mess_client(p.socket, "La tua squadra ha VINTO!!!\n");
    }else if(goalA < goalB && team == 0){
        mess_client(p.socket, "La tua squadra ha PERSO!!!\n");
    }else if(goalA > goalB && team == 1){
        mess_client(p.socket, "La tua squadra ha PERSO!!!\n");
    }

    if (close(p.socket) < 0)
        perror("close player_thread");
    
    pthread_exit(NULL);
}

void *referee_thread(void *arg){
    int a = 0, b = 0;
    int time;
    int goalA, goalB;
    int foul, injury, miss_shot, dribbling, miss_dribbling;
    char msg[64];

    while(a != 5 || b != 5){
        pthread_mutex_lock(&game_mutex);
        a = match.teamA.player_count;
        b = match.teamB.player_count;
        pthread_mutex_unlock(&game_mutex);
        sleep(1);
    }

    print_team();
    pthread_mutex_lock(&game_mutex);
    match.start = 1;
    pthread_mutex_unlock(&game_mutex);
    sleep(1);
    log_event("\n\t\tMATCH STARTED\nTIME\tEVENT");

    while(match.time){
        pthread_mutex_lock(&game_mutex);
        match.time--;
        time = match.time;
        goalA = match.scoreA;
        goalB = match.scoreB;
        pthread_mutex_unlock(&game_mutex);

        sleep(1);

        if(time == 45){
            log_event("\tEND OF FIRST HALF\n\n\t\tSTART OF SECOND HALF");
            break_stamp();
            sleep(1);
        }
        if(time <= 0){
            log_event("\t\tMATCH FINISHED");
            sprintf(msg, "\nFINAL SCORE: TeamA %d - %d TeamB\n", goalA, goalB);
            log_event(msg);
            printf("FINAL SCORE: TeamA %d - %d TeamB\n", goalA, goalB);
            fflush(stdout);

            if(goalA > goalB){
                log_event("TeamA WIN!!!\n");
                printf("TeamA WIN!!!\n");
            } else if(goalA < goalB){
                log_event("TeamB WIN!!!\n");
                printf("TeamB WIN!!!\n");
            } else {
                log_event("DRAW\n");
                printf("DRAW\n");
            }
            fflush(stdout);
        }
    }

    pthread_mutex_lock(&game_mutex);
    injury = report.injury;
    miss_shot = report.miss_shot;
    dribbling = report.dribbling;
    miss_dribbling = report.miss_dribbling;
    foul = report.foul;
    pthread_mutex_unlock(&game_mutex);

    log_event("FINAL STATS:");
    sprintf(msg, "Total injury: %d\nTotal missed shot: %d", injury, miss_shot);
    log_event(msg);
    sprintf(msg, "Total foul: %d", foul);
    log_event(msg);
    sprintf(msg, "Dribbling attempts:%d\n- successfull: %d\n- failed: %d", dribbling+miss_dribbling, dribbling, miss_dribbling);
    log_event(msg);

    pthread_exit(NULL);
}

int read_client_type(int sock, char *buf, size_t size){
    int n;
    
    n = recv(sock, buf, size - 1, 0);
    if(n <= 0){
        perror("recv client type");
        return -1;
    }

    buf[n] = '\0';
    return 0;
}

int ask_captain(int captain_socket, int player_socket, int team){
    char msg[64];
    char answer[64];
    int n;

    mess_client(player_socket, "\nIn attesa della risposta del capitano...\n");
    sprintf(msg, "REQUEST %d TEAM %c\n", player_socket, team == 0 ? 'A' : 'B');
    mess_client(captain_socket, msg);

    n = recv(captain_socket, answer, sizeof(answer) - 1, 0);
    if(n <= 0){
        perror("recv from captain");
        return 0;
    }
    answer[n] = '\0';

    if(strncmp(answer, "ACCEPT", 6) == 0 ||
       strncmp(answer, "accept", 6) == 0 ||
       strncmp(answer, "Accept", 6) == 0 ||
       strncmp(answer, "ACC", 3) == 0 ||
       strncmp(answer, "Acc", 3) == 0 ||
       strncmp(answer, "acc", 3) == 0 ||
       strncmp(answer, "y", 1) == 0)
        return 1;

    return 0;
}

int start_player(int sock, int team, int is_captain, int client_socket[], pthread_t players[], int *player_id){
    Player *pp;

    if(*player_id >= MAX_PLAYERS){
        if(close(sock) < 0)
            perror("close start_player");
        return -1;
    }

    client_socket[*player_id] = sock;

    pp = malloc(sizeof(Player));
    if(pp == NULL){
        perror("malloc");
        if(close(sock) < 0)
            perror("close malloc start_player");
        return -1;
    }

    if(is_captain){
        *pp = add_captain(sock, team);
        
        if(team == 0)
            mess_client(sock, "\nYou are now CAPTAIN of Team A\n\n");
        else
            mess_client(sock, "\nYou are now CAPTAIN of Team B\n\n");
    }else{
        *pp = add_player_to_team(sock, team);
        
        if(team == 0)
            mess_client(sock, "\nYou are now PLAYER of Team A\n\n");
        else
            mess_client(sock, "\nYou are now PLAYER of Team B\n\n");
    }

    if(pthread_create(&players[*player_id], NULL, player_thread, pp) != 0){
        perror("pthread_create");
        free(pp);
        if(close(sock) < 0)
            perror("close start_player create thread");
        return -1;
    }

    (*player_id)++;
    return 0;
}

int join_request(int sock, int preferred_team, int client_socket[], pthread_t players[], int *player_id){
    Team *wanted;
    Team *other;
    int other_team;

    if(preferred_team == 0){
        wanted = &match.teamA;
        other = &match.teamB;
        other_team = 1;
    } else {
        wanted = &match.teamB;
        other = &match.teamA;
        other_team = 0;
    }

    if(wanted->captain_socket == -1){
        return start_player(sock, preferred_team, 1, client_socket, players, player_id);
    }

    if(wanted->player_count < 5){
        if(ask_captain(wanted->captain_socket, sock, preferred_team)){
            return start_player(sock, preferred_team, 0, client_socket, players, player_id);
        }else{
            if(preferred_team == 0)
                mess_client(sock, "REJECTED by Team A\n");
            else
                mess_client(sock, "REJECTED by Team B\n");
            
            close(sock);
            return -1;
        }
    }

    if(other->captain_socket == -1){
        return start_player(sock, other_team, 1, client_socket, players, player_id);
    }

    if(other->player_count < 5){
        mess_client(sock, "TEAM selezionato già pieno\n");
        if(ask_captain(other->captain_socket, sock, other_team)){
            return start_player(sock, other_team, 0, client_socket, players, player_id);
        }
    }

    mess_client(sock, "No team available or request rejected\n");
    close(sock);
    return -1;
}

int main(){
    int server_fd;
    int client_socket[MAX_PLAYERS];
    int sock;
    int player_id = 0;
    char first_msg[64];

    pthread_t players[MAX_PLAYERS];
    pthread_t referee;

    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    init_match();

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_fd < 0){
        perror("socket");
        exit(1);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if(bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0){
        perror("bind failed");
        if (close(server_fd) < 0)
            perror("close bind main");
        exit(1);
    }

    if(listen(server_fd, 10) < 0){
        perror("listen");
        if(close(server_fd) < 0)
            perror("clise listen main");
        exit(1);
    }

    if(pthread_create(&referee, NULL, referee_thread, NULL) != 0){
        perror("pthread_create referee");
        if(close(server_fd) < 0)
            perror("close create referee");
        exit(1);
    }

    while(player_id < MAX_PLAYERS){
        sock = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);

        if(sock < 0){
            perror("accept");
            continue;
        }

        if(read_client_type(sock, first_msg, sizeof(first_msg)) < 0){
            if(close(sock) < 0)
                perror("close while main");
            continue;
        }

        if(strncmp(first_msg, "CAPTAIN A", 9) == 0 ){
            if(match.teamA.captain_socket == -1)
                start_player(sock, 0, 1, client_socket, players, &player_id);
            else if(match.teamB.captain_socket == -1){
                mess_client(sock, "CAPTAIN A già esistente\n");
                start_player(sock, 1, 1, client_socket, players, &player_id);
            }else{
                mess_client(sock, "CAPITANI già presenti\n");
                join_request(sock, 0, client_socket, players, &player_id);
            }
            
        }else if(strncmp(first_msg, "CAPTAIN B", 9) == 0 ){
            if(match.teamB.captain_socket == -1)
                start_player(sock, 1, 1, client_socket, players, &player_id);
            else if(match.teamA.captain_socket == -1){
                mess_client(sock, "CAPTAIN B già esistente\n");
                start_player(sock, 0, 1, client_socket, players, &player_id);
            }else{
                mess_client(sock, "CAPITANI già presenti\n");
                join_request(sock, 1, client_socket, players, &player_id);
            }

        } else if(strncmp(first_msg, "JOIN A", 6) == 0){
            join_request(sock, 0, client_socket, players, &player_id);

        } else if(strncmp(first_msg, "JOIN B", 6) == 0){
            join_request(sock, 1, client_socket, players, &player_id);

        } else {
            mess_client(sock, "Invalid request\n");
            if(close(sock) < 0)
                perror("close while main");
        }
    }

    for(int i = 0; i < player_id; i++){
        pthread_join(players[i], NULL);
    }

    pthread_join(referee, NULL);
    if (close(server_fd) < 0)
        perror("close server main");
    return 0;
}
