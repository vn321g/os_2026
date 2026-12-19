#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/wait.h>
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

int main() {
    char filename[256];
    char shm_name[64], sem_request_name[64], sem_response_name[64];

    printf("Enter file name: ");
    fflush(stdout);

    if (fgets(filename, sizeof(filename), stdin) == NULL) {
        return EXIT_FAILURE;
    }

    filename[strcspn(filename, "\n")] = '\0';

    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        printf("error: failed to open file\n");
        return EXIT_FAILURE;
    }

    snprintf(shm_name, sizeof(shm_name), "/shm_%d", getpid());
    snprintf(sem_request_name, sizeof(sem_request_name),
             "/sem_request_%d", getpid());
    snprintf(sem_response_name, sizeof(sem_response_name),
             "/sem_response_%d", getpid());

    int shm_fd = shm_open(shm_name, O_CREAT | O_RDWR, 0600);
    if (shm_fd == -1) {
        printf("error: failed to create SHM\n");
        fclose(file);
        return EXIT_FAILURE;
    }

    if (ftruncate(shm_fd, sizeof(SharedData)) == -1) {
        printf("error: failed to resize SHM\n");
        fclose(file);
        close(shm_fd);
        shm_unlink(shm_name);
        return EXIT_FAILURE;
    }

    SharedData* shm = mmap(NULL, sizeof(SharedData),
                           PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);

    if (shm == MAP_FAILED) {
        printf("error: failed to map SHM\n");
        fclose(file);
        close(shm_fd);
        shm_unlink(shm_name);
        return EXIT_FAILURE;
    }

    sem_t* sem_request = sem_open(sem_request_name, O_CREAT, 0600, 0);
    sem_t* sem_response = sem_open(sem_response_name, O_CREAT, 0600, 0);

    if (sem_request == SEM_FAILED || sem_response == SEM_FAILED) {
        printf("error: failed to create semaphore\n");
        fclose(file);
        munmap(shm, sizeof(SharedData));
        close(shm_fd);
        shm_unlink(shm_name);
        return EXIT_FAILURE;
    }

    shm->done = false;
    shm->error = 0;

    pid_t pid = fork();

    if (pid == 0) {
        execl("./children", "children",
              shm_name, sem_request_name, sem_response_name, NULL);

        const char msg[] = "error: failed to exec\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }
    else if (pid == -1) {
        printf("error: failed to fork\n");
        fclose(file);
        munmap(shm, sizeof(SharedData));
        close(shm_fd);
        shm_unlink(shm_name);
        sem_close(sem_request);
        sem_close(sem_response);
        sem_unlink(sem_request_name);
        sem_unlink(sem_response_name);
        return EXIT_FAILURE;
    }

    char buf[SHM_SIZE - 32];

    while (fgets(buf, sizeof(buf), file) != NULL) {
        size_t len = strlen(buf);

        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
            len--;
        }

        if (len == 0) {
            continue;
        }

        shm->done = false;
        shm->error = 0;
        shm->length = len;

        memcpy(shm->data, buf, len + 1);

        sem_post(sem_request);

        sem_wait(sem_response);

        printf("%s\n", shm->data);

        if (shm->error) {
            break;
        }
    }

    if (!shm->error) {
        shm->done = true;
        shm->length = 0;

        sem_post(sem_request);
        sem_wait(sem_response);
    }

    fclose(file);

    waitpid(pid, NULL, 0);

    munmap(shm, sizeof(SharedData));
    close(shm_fd);
    shm_unlink(shm_name);

    sem_close(sem_request);
    sem_close(sem_response);

    sem_unlink(sem_request_name);
    sem_unlink(sem_response_name);

    return EXIT_SUCCESS;
}
