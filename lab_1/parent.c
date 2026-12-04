#include <stdint.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>

static char child_prog_name[] = "children";

int main(int argc, char** argv) {
	(void)argc;
	(void)argv;
    
    char progpath[1024];
	ssize_t len = readlink("/proc/self/exe", progpath, sizeof(progpath) - 1);
	if (len == -1) {
		const char msg[] = "error: failed to read full program path\n";
		write(STDERR_FILENO, msg, sizeof(msg));
		exit(EXIT_FAILURE);
	}
	while (len > 0 && progpath[len] != '/')
		len--;
	progpath[len] = '\0';

    char path[1024];
	size_t i;
	for (i = 0; i < strlen(progpath) && i + 1 < sizeof(path); i++)
		path[i] = progpath[i];
	if (i + 1 < sizeof(path))
		path[i++] = '/';
	for (size_t j = 0; j < strlen(child_prog_name) && i + 1 < sizeof(path); j++)
		path[i++] = child_prog_name[j];
	path[i] = '\0';

    char filename[256];
	ssize_t x = read(STDIN_FILENO, filename, sizeof(filename) - 1);
	if (x <= 0) {
		const char msg[] = "error: failed to read file name\n";
		write(STDERR_FILENO, msg, sizeof(msg) - 1);
		exit(EXIT_FAILURE);
	}
	filename[x] = '\0';
	if (x > 0 && filename[x - 1] == '\n') 
		filename[x - 1] = '\0';

	int fd = open(filename, O_RDONLY);
	if (fd == -1) {
		const char msg[] = "error: failed to open file\n";
		write(STDERR_FILENO, msg, sizeof(msg) - 1);
		exit(EXIT_FAILURE);
	}

	int pipe1[2];
	if (pipe(pipe1) == -1) {
		const char msg[] = "error: failed to create pipe\n";
		write(STDERR_FILENO, msg, sizeof(msg) - 1);
		exit(EXIT_FAILURE);
	}

    const pid_t child = fork();

	switch (child) {
	case -1: {
		const char msg[] = "error: failed to spawn new process [child]\n";
		write(STDERR_FILENO, msg, sizeof(msg) - 1);
		exit(EXIT_FAILURE);
	} break;

	case 0: {
		close(pipe1[0]);

		dup2(fd, STDIN_FILENO);
		dup2(pipe1[1], STDOUT_FILENO);
		
		close(fd);
		close(pipe1[1]);

		char* const args[] = { child_prog_name, NULL };
		int32_t status = execv(path, args);
		if (status == -1) {
			const char msg[] = "error: failed to exec into new executable image [child]\n";
			write(STDERR_FILENO, msg, sizeof(msg) - 1);
			exit(EXIT_FAILURE);
		}
	} break;
    default:
		break;
	}

	close(pipe1[1]);
	close(fd);

	char buff[4096];
	ssize_t bytes;

	while ((bytes = read(pipe1[0], buff, sizeof(buff))) > 0) {
		write(STDOUT_FILENO, buff, bytes);
	}

	close(pipe1[0]);

	wait(NULL);

    return 0;
}