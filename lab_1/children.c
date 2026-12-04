#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char** argv) {
    char buff[4096];
    ssize_t bytes;

    (void)argc;
    (void)argv;

    char line[4096];
    size_t pos = 0;

    while ((bytes = read(STDIN_FILENO, buff, sizeof(buff))) > 0) {
        for (ssize_t k = 0; k < bytes; k++) {
            if (buff[k] == '\r')
                continue;

            if (buff[k] != '\n') {
                if (pos >= sizeof(line) - 1)
                    exit(EXIT_FAILURE);

                line[pos] = buff[k];
                pos++;
                continue;
            }
            if (pos == 0)
                continue;

            size_t i = 0;

            int first = 0, sign = 1;
            if (line[i] == '-') {
                sign = -1;
                i++;
            }

            while (i < pos && line[i] >= '0' && line[i] <= '9') {
                first = first * 10 + (line[i] - '0');
                i++;
            }
            first *= sign;

            int res = first;
            while (i < pos) {
                while (i < pos && line[i] == ' ')
                    i++;
                if (i >= pos)
                    break;

                int num = 0;
                sign = 1;
                if (line[i] == '-') {
                    sign = -1;
                    i++;
                }

                if (i >= pos || line[i] < '0' || line[i] > '9')
                    exit(EXIT_FAILURE);

                while (i < pos && line[i] >= '0' && line[i] <= '9') {
                    num = num * 10 + (line[i] - '0');
                    i++;
                }
                num *= sign;

                if (num == 0)
                    exit(EXIT_FAILURE);

                res /= num;
            }

            char output[32];
            char d[32];

            int len = 0, j = 0, t = res;
            if (t < 0) {
                output[len] = '-';
                len++;
                t = -t;
            }

            if (t == 0) {
                d[j] = '0';
                j++;
            }

            while (t > 0) {
                d[j] = '0' + t % 10;
                j++;
                t /= 10;
            }

            while (j > 0) {
                j--;
                output[len] = d[j];
                len++;
            }

            output[len] = '\n';
            len++;

            write(STDOUT_FILENO, output, len);

            pos = 0;
        }
    }

    if (bytes < 0) {
        const char msg[] = "error: failed to read from stdin\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        exit(EXIT_FAILURE);
    }

    return 0;
}
