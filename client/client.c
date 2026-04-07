#include <stdio.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#define PORT 5000

int main() {
    int n;
    int sock;
    struct sockaddr_in server_addr;
    struct hostent *host;
    char buffer[128];
    char answer[128];
    char choice[64];
    char command[64];

    printf("\n\t\tTHE GAME\n\n");
    printf("Benvenuto, cosa vuoi fare?\n");
    printf("1. CAPTAIN A\n");
    printf("2. CAPTAIN B\n");
    printf("3. JOIN A\n");
    printf("4. JOIN B\n");
    printf("Scelta: ");

    if (fgets(choice, sizeof(choice), stdin) == NULL) {
        printf("Errore lettura input\n");
        return 1;
    }

    choice[strcspn(choice, "\n")] = '\0';

    if (strcmp(choice, "1") == 0 ||
        strcmp(choice, "CAPTAIN A") == 0 ||
        strcmp(choice, "Captain a") == 0 ||
        strcmp(choice, "captain a") == 0 ||
        strcmp(choice, "cap a") == 0 ||
        strcmp(choice, "CAP A") == 0 ||
        strcmp(choice, "cap A") == 0) {
        strcpy(command, "CAPTAIN A");
    } else if (strcmp(choice, "2") == 0 ||
                strcmp(choice, "CAPTAIN B") == 0 ||
                strcmp(choice, "Captain b") == 0 ||
                strcmp(choice, "captain b") == 0 ||
                strcmp(choice, "cap b") == 0 ||
                strcmp(choice, "CAP B") == 0 ||
                strcmp(choice, "cap B") == 0){
                strcpy(command, "CAPTAIN B");
    } else if (strcmp(choice, "3") == 0 ||
                strcmp(choice, "JOIN A") == 0 ||
                strcmp(choice, "join a") == 0 ||
                strcmp(choice, "team a") == 0 ||
                strcmp(choice, "j a") == 0 ||
                strcmp(choice, "A") == 0 ||
                strcmp(choice, "a") == 0){
        strcpy(command, "JOIN A");
    } else if (strcmp(choice, "4") == 0 ||
                strcmp(choice, "JOIN B") == 0 ||
                strcmp(choice, "join b") == 0 ||
                strcmp(choice, "team b") == 0 ||
                strcmp(choice, "j b") == 0 ||
                strcmp(choice, "B") == 0 ||
                strcmp(choice, "b") == 0) {
        strcpy(command, "JOIN B");
    } else {
        printf("Scelta non valida\n");
        return 1;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket client");
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    host = gethostbyname("server");
    if (host == NULL) {
        perror("host client");
        close(sock);
        return 1;
    }

    memcpy(&server_addr.sin_addr, host->h_addr_list[0], host->h_length);

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect client");
        close(sock);
        return 1;
    }

    if (send(sock, command, strlen(command), 0) < 0) {
        perror("send client");
        close(sock);
        return 1;
    }

    while (1) {
        n = recv(sock, buffer, sizeof(buffer) - 1, 0);

        if (n == 0) {
            printf("Server closed connection\n");
            break;
        } else if (n < 0) {
            perror("recv client");
            break;
        }

        buffer[n] = '\0';

        if (strncmp(buffer, "REQUEST", 7) == 0) {
            printf("Richiesta ricevuta: %s", buffer);
            printf("Accettare? (ACCEPT/REJECT): ");

            if (fgets(answer, sizeof(answer), stdin) == NULL) {
                strcpy(answer, "REJECT\n");
            }

            if (send(sock, answer, strlen(answer), 0) < 0) {
                perror("send client");
            }
        } else {
            printf("%s", buffer);
        }
    }

    close(sock);
    return 0;
}