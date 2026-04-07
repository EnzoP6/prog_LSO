#ifndef GAME_H
#define GAME_H

#include <pthread.h>

#define MAX_PLAYERS 10
#define TEAM_SIZE 5

typedef struct {
    int id;         // id logico da stampare
    int slot;       // posizione interna nel team: 0..4
    int socket;     
    int team;       // 0 = A, 1 = B
    int captain;    
    int injured;    
} Player;

typedef struct {
    Player players[TEAM_SIZE];
    int player_count;
    int captain_socket;
    int player_injured;
} Team;

typedef struct {
    Team teamA;
    Team teamB;
    int scoreA;
    int scoreB;
    int ball_owner;
    int time;
    int start;
} Match;

typedef struct {
    int foul;
    int injury;
    int miss_shot;
    int dribbling;
    int miss_dribbling;
} Report;

extern int minuti;
extern Match match;
extern Report report;
extern pthread_mutex_t game_mutex;

Player add_captain(int socket, int team);
Player add_player_to_team(int socket, int team);
void init_match();
void print_team();
void mess_client(int sock, const char *msg);
void goal_update(Player p, int team_score);
void simulate_event(Player p);
void shoot(Player p);
void dribbling(Player p);
void injury(Player p);
void foul(Player p);
void break_stamp();

#endif