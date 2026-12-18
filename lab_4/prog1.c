#include <stdio.h>
#include <stdlib.h>
#include <string.h>

float sin_integral(float a, float b, float e);
int *sort(int *array, size_t n);

int main(void) {
    char line[256];

    while (1) {
        printf("> ");
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin))
            break;

        char *tok = strtok(line, " \n");

        if (!tok)
            continue;

        int cmd = atoi(tok);

        if (cmd == 1) {
            char *a = strtok(NULL, " \n");
            char *b = strtok(NULL, " \n");
            char *e = strtok(NULL, " \n");

            float fa = atof(a);
            float fb = atof(b);
            float fe = atof(e);

            if (fe <= 0) {
                printf("шаг должен быть положительным.\n");
                continue;
            }

            float res = sin_integral(fa, fb, fe);

            printf("sin_integral(%g, %g, %g) = %f\n",
                   fa, fb, fe, res);
        }
        else if (cmd == 2) {
            char *n_str = strtok(NULL, " \n");

            int n = atoi(n_str);
            int *array = malloc(n * sizeof(int));

            for (int i = 0; i < n; i++) {
                char *value = strtok(NULL, " \n");

                if (!value) {
                    break;
                }

                array[i] = atoi(value);
            }

            sort(array, (size_t)n);

            printf("отсортированный массив:");

            for (int i = 0; i < n; i++)
                printf(" %d", array[i]);

            printf("\n");

            free(array);
        }
    }

    return 0;
}
