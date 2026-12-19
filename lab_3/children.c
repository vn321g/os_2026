#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#define SHM_SIZE 8192

typedef struct {
    bool done;
    int error;
    uint32_t length;
    char data[SHM_SIZE - 32];
} SharedData;

int main(int argc, char** argv) {
    if (argc < 4) {
        fprintf(stderr,
                "usage: %s <shm_name> <sem_request> <sem_response>\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    const char* shm_name = argv[1];
    const char* sem_request_name = argv[2];
    const char* sem_response_name = argv[3];

    int shm_fd = shm_open(shm_name, O_RDWR, 0600);

    if (shm_fd == -1) {
        const char msg[] = "error: failed to open SHM\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return EXIT_FAILURE;
    }

    SharedData* shm = mmap(NULL, sizeof(SharedData),
                           PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);

    if (shm == MAP_FAILED) {
        const char msg[] = "error: failed to map SHM\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        close(shm_fd);
        return EXIT_FAILURE;
    }

    sem_t* sem_request = sem_open(sem_request_name, 0);
    sem_t* sem_response = sem_open(sem_response_name, 0);

    if (sem_request == SEM_FAILED || sem_response == SEM_FAILED) {
        const char msg[] = "error: failed to open semaphore\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        munmap(shm, sizeof(SharedData));
        close(shm_fd);
        return EXIT_FAILURE;
    }

    while (true) {
        sem_wait(sem_request);

        if (shm->done) {
            sem_post(sem_response);
            break;
        }

        uint32_t len = shm->length;

        if (len >= sizeof(shm->data)) {
            shm->error = 1;
            strcpy(shm->data, "error: input line is too long");
            sem_post(sem_response);
            break;
        }

        char local_buf[SHM_SIZE];
        memcpy(local_buf, shm->data, len);
        local_buf[len] = '\0';

        char* p = local_buf;
        char* end;

        long first = strtol(p, &end, 10);

        if (p == end) {
            shm->error = 1;
            strcpy(shm->data, "error: invalid input");
            sem_post(sem_response);
            break;
        }

        int result = (int)first;
        int count = 0;

        p = end;

        while (*p != '\0') {
            while (*p == ' ' || *p == '\t' ||
                   *p == '\n' || *p == '\r') {
                p++;
            }

            if (*p == '\0') {
                break;
            }

            long value = strtol(p, &end, 10);

            if (p == end) {
                shm->error = 1;
                strcpy(shm->data, "error: invalid input");
                break;
            }

            if (value == 0) {
                shm->error = 1;
                strcpy(shm->data, "error: division by zero");
                break;
            }

            if (*end != '\0' && *end != ' ' &&
                *end != '\t' && *end != '\n' && *end != '\r') {
                shm->error = 1;
                strcpy(shm->data, "error: invalid input");
                break;
            }

            result /= (int)value;
            count++;
            p = end;
        }

        if (count == 0 && !shm->error) {
            shm->error = 1;
            strcpy(shm->data, "error: not enough numbers");
        }

        if (!shm->error) {
            snprintf(shm->data, sizeof(shm->data), "%d", result);
        }

        sem_post(sem_response);

        if (shm->error) {
            break;
        }
    }

    munmap(shm, sizeof(SharedData));
    close(shm_fd);

    sem_close(sem_request);
    sem_close(sem_response);

    return shm->error ? EXIT_FAILURE : EXIT_SUCCESS;
}
