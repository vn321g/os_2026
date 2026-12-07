#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s test.txt\n", argv[0]);
        return 1;
    }

    FILE* file = fopen(argv[1], "r");
    if (!file) {
        fprintf(stderr, "fopen failed\n");
        return 1;
    }

    int k, n;
    if (fscanf(file, "%d %d", &k, &n) != 2 || k < 1 || n < 1) {
        fprintf(stderr, "error: invalid size and number arrays\n");
        fclose(file);
        return 1;
    }

    int* arrays = malloc(k * n * sizeof(int));
    int* result = malloc(n * sizeof(int));

    if (!arrays || !result) {
        fclose(file);
        return 1;
    }

    for (int i = 0; i < k * n; i++) {
        if (fscanf(file, "%d", &arrays[i]) != 1) {
            fprintf(stderr, "error: invalid array element\n");
            free(arrays);
            free(result);
            fclose(file);
            return 1;
        }
    }
    fclose(file);

    double t0 = get_time_ms();

    for (int j = 0; j < n; j++) {
        result[j] = 0;
        for (int i = 0; i < k; i++) {
            result[j] += arrays[i * n + j];
        }
    }

    double t = get_time_ms() - t0;

    printf("K:\t%d\n", k);
    printf("N:\t%d\n", n);

    printf("\ntime:\t%.3f ms\n", t);

    printf("\nResult:\n");
    for (int j = 0; j < n; ++j) {
        printf("%d ", result[j]);
    }
    printf("\n");

    free(arrays);
    free(result);

    return 0;
}
