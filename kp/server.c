#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>

#define SERVER_FIFO "/tmp/bulls_cows_server"
#define MAX_GAMES 20
#define MAX_PLAYERS 8

typedef struct {
    int pid;
} Player;

typedef struct {
    char name[32];
    int capacity;
    int count;
    int started;
    int finished;
    char secret[5];
    Player players[MAX_PLAYERS];
} Game;

Game games[MAX_GAMES];

void send_message(int pid, const char *message) {
    char path[64];
    sprintf(path, "/tmp/bc_client_%d", pid);

    int fd = open(path, O_WRONLY | O_NONBLOCK);
    if (fd == -1) return;

    write(fd, message, strlen(message));
    close(fd);
}

int find_game(const char *name) {
    for (int i = 0; i < MAX_GAMES; i++) {
        if (games[i].count > 0 &&
            strcmp(games[i].name, name) == 0)
            return i;
    }
    return -1;
}

int find_player(int pid) {
    for (int i = 0; i < MAX_GAMES; i++) {
        for (int j = 0; j < games[i].count; j++) {
            if (games[i].players[j].pid == pid)
                return i;
        }
    }
    return -1;
}

void generate_number(char *number) {
    int used[10] = {0};

    for (int i = 0; i < 4; i++) {
        int digit;

        do {
            digit = rand() % 10;
        } while (used[digit]);

        used[digit] = 1;
        number[i] = '0' + digit;
    }

    number[4] = '\0';
}

void add_player(int game, int pid) {
    games[game].players[games[game].count].pid = pid;
    games[game].count++;

    if (games[game].count == games[game].capacity) {
        games[game].started = 1;
        generate_number(games[game].secret);
    }
}

void handle_request(char *request) {
    char command[16];
    char name[32];
    char answer[16];
    int pid, capacity;

    if (sscanf(request, "%15s %d", command, &pid) != 2)
        return;

    char response[256];

    if (strcmp(command, "CREATE") == 0) {
        if (sscanf(request, "%*s %d %31s %d",
                   &pid, name, &capacity) != 3) {
            send_message(pid, "Wrong request\n");
            return;
        }

        if (capacity < 1 || capacity > MAX_PLAYERS) {
            send_message(pid, "Wrong number of players\n");
            return;
        }

        if (find_game(name) != -1) {
            send_message(pid, "Game already exists\n");
            return;
        }

        int i;
        for (i = 0; i < MAX_GAMES; i++)
            if (games[i].count == 0)
                break;

        if (i == MAX_GAMES) {
            send_message(pid, "No free game slots\n");
            return;
        }

        strcpy(games[i].name, name);
        games[i].capacity = capacity;
        games[i].count = 0;
        games[i].started = 0;
        games[i].finished = 0;

        add_player(i, pid);

        send_message(pid, "Game created\n");
    }

    else if (strcmp(command, "JOIN") == 0) {
        if (sscanf(request, "%*s %d %31s",
                   &pid, name) != 2)
            return;

        int i = find_game(name);

        if (i == -1) {
            send_message(pid, "Game not found\n");
            return;
        }

        if (games[i].started || games[i].count >= games[i].capacity) {
            send_message(pid, "Game is full or already started\n");
            return;
        }

        if (find_player(pid) != -1) {
            send_message(pid, "You are already in a game\n");
            return;
        }

        add_player(i, pid);
        send_message(pid, "Joined game\n");
    }

    else if (strcmp(command, "FIND") == 0) {
        int i;

        if (find_player(pid) != -1) {
            send_message(pid, "You are already in a game\n");
            return;
        }

        for (i = 0; i < MAX_GAMES; i++) {
            if (games[i].count > 0 &&
                !games[i].started &&
                games[i].count < games[i].capacity)
                break;
        }

        if (i == MAX_GAMES) {
            send_message(pid, "No available games\n");
            return;
        }

        add_player(i, pid);
        send_message(pid, "Found and joined a game\n");
    }

    else if (strcmp(command, "STATUS") == 0) {
        int i = find_player(pid);

        if (i == -1) {
            send_message(pid, "You are not in a game\n");
            return;
        }

        if (games[i].finished) {
            send_message(pid, "Game is finished\n");
        } else if (games[i].started) {
            send_message(pid, "Game started. Enter a number\n");
        } else {
            sprintf(response, "Waiting for players: %d/%d\n",
                    games[i].count, games[i].capacity);
            send_message(pid, response);
        }
    }

    else if (strcmp(command, "GUESS") == 0) {
        if (sscanf(request, "%*s %d %4s",
                   &pid, answer) != 2)
            return;

        int i = find_player(pid);

        if (i == -1) {
            send_message(pid, "You are not in a game\n");
            return;
        }

        if (!games[i].started) {
            send_message(pid, "Game has not started yet\n");
            return;
        }

        if (games[i].finished) {
            send_message(pid, "Game is finished\n");
            return;
        }

        int bulls = 0, cows = 0;

        for (int a = 0; a < 4; a++) {
            for (int b = 0; b < 4; b++) {
                if (answer[a] == games[i].secret[b]) {
                    if (a == b) bulls++;
                    else cows++;
                }
            }
        }

        if (bulls == 4) {
            games[i].finished = 1;
            send_message(pid, "You guessed the number! You win!\n");
        } else {
            sprintf(response, "Bulls: %d, cows: %d\n",
                    bulls, cows);
            send_message(pid, response);
        }
    }

    else if (strcmp(command, "LEAVE") == 0) {
        int i = find_player(pid);

        if (i == -1) {
            send_message(pid, "You are not in a game\n");
            return;
        }

        int j;
        for (j = 0; j < games[i].count; j++) {
            if (games[i].players[j].pid == pid)
                break;
        }

        for (; j < games[i].count - 1; j++)
            games[i].players[j] = games[i].players[j + 1];

        games[i].count--;

        if (games[i].count == 0)
            memset(&games[i], 0, sizeof(Game));

        send_message(pid, "You left the game\n");
    }
}

int main(void) {
    srand((unsigned int)time(NULL));
    memset(games, 0, sizeof(games));

    unlink(SERVER_FIFO);
    mkfifo(SERVER_FIFO, 0666);

    int fd = open(SERVER_FIFO, O_RDWR);

    if (fd == -1) {
        perror("Cannot open server FIFO");
        return 1;
    }

    printf("Server started\n");

    char buffer[1024];
    char request[256];
    int length = 0;

    while (1) {
        int n = read(fd, buffer, sizeof(buffer));

        if (n <= 0)
            continue;

        for (int i = 0; i < n; i++) {
            if (buffer[i] == '\n') {
                request[length] = '\0';
                handle_request(request);
                length = 0;
            } else if (length < 255) {
                request[length++] = buffer[i];
            }
        }
    }

    close(fd);
    return 0;
}
