#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

#define SERVER_FIFO "/tmp/bulls_cows_server"

int main(void) {
    int pid = getpid();

    char client_fifo[64];
    sprintf(client_fifo, "/tmp/bc_client_%d", pid);

    mkfifo(client_fifo, 0666);

    int read_fd = open(client_fifo, O_RDWR);
    int write_fd = open(SERVER_FIFO, O_WRONLY);

    if (read_fd == -1 || write_fd == -1) {
        printf("Cannot connect to server\n");
        return 1;
    }

    char request[256];
    char response[256];
    int choice;

    while (1) {
        printf("\n1. Create game\n");
        printf("2. Join game\n");
        printf("3. Find game\n");
        printf("4. Check game status\n");
        printf("5. Guess number\n");
        printf("6. Leave game\n");
        printf("0. Exit\n");
        printf("Choose: ");

        if (scanf("%d", &choice) != 1)
            break;

        if (choice == 0)
            break;

        if (choice == 1) {
            char name[32];
            int players;

            printf("Game name: ");
            scanf("%31s", name);

            printf("Number of players: ");
            scanf("%d", &players);

            sprintf(request, "CREATE %d %s %d\n",
                    pid, name, players);
        }

        else if (choice == 2) {
            char name[32];

            printf("Game name: ");
            scanf("%31s", name);

            sprintf(request, "JOIN %d %s\n", pid, name);
        }

        else if (choice == 3) {
            sprintf(request, "FIND %d\n", pid);
        }

        else if (choice == 4) {
            sprintf(request, "STATUS %d\n", pid);
        }

        else if (choice == 5) {
            char guess[16];

            printf("Enter four different digits: ");
            scanf("%15s", guess);

            sprintf(request, "GUESS %d %s\n", pid, guess);
        }

        else if (choice == 6) {
            sprintf(request, "LEAVE %d\n", pid);
        }

        else {
            printf("Wrong choice\n");
            continue;
        }

        write(write_fd, request, strlen(request));

        int n = read(read_fd, response, sizeof(response) - 1);

        if (n > 0) {
            response[n] = '\0';
            printf("\nServer: %s", response);
        }
    }

    close(read_fd);
    close(write_fd);

    unlink(client_fifo);

    return 0;
}
