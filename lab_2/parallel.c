#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

typedef struct {
    int* arrays;
    int* partial;
    int k, n;
    int start, end;
} ThreadArgs;

static int* result;
static int split_arrays = 0;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

static double get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static void* work(void* _args) {
    ThreadArgs* args = (ThreadArgs*)_args;

    if (!split_arrays) {
        for (int j = args->start; j < args->end; j++) {
            result[j] = 0;

            for (int i = 0; i < args->k; i++) {
                result[j] += args->arrays[i * args->n + j];
            }
        }
    }
    else {
        for (int j = 0; j < args->n; j++) {
            args->partial[j] = 0;

            for (int i = args->start; i < args->end; i++) {
                args->partial[j] += args->arrays[i * args->n + j];
            }
        }

        pthread_mutex_lock(&mutex);

        for (int j = 0; j < args->n; ++j) {
            result[j] += args->partial[j];
        }

        pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

int main(int argc, char** argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s test.txt thread_count\n", argv[0]);
        return 1;
    }

    int n_threads = atoi(argv[2]);
    if (n_threads < 1 || n_threads > 4096) {
        fprintf(stderr, "error: invalid thread count\n");
        return 1;
    }

    FILE* file = fopen(argv[1], "r");
    if (!file) {
        fprintf(stderr, "fopen failed\n");
        return 1;
    }

    int K, N;
    if (fscanf(file, "%d %d", &K, &N) != 2 || K < 1 || N < 1) {
        fprintf(stderr, "error: invalid size and number arrays\n");
        fclose(file);
        return 1;
    }

    int* arrays = malloc(K * N * sizeof(int));
    result = calloc(N, sizeof(int));

    if (!arrays || !result) {
        fclose(file);
        return 1;
    }

    for (int i = 0; i < K * N; ++i) {
        if (fscanf(file, "%d", &arrays[i]) != 1) {
            fprintf(stderr, "error: invalid array element\n");
            free(arrays);
            free(result);
            fclose(file);
            return 1;
        }
    }
    fclose(file);

    pthread_t* threads = malloc(n_threads * sizeof(pthread_t));
    ThreadArgs* thread_args = calloc(n_threads, sizeof(ThreadArgs));

    split_arrays = (N < n_threads);
    int tasks = split_arrays ? K : N;

    int start = 0;
    double t0 = get_time_ms();

    for (int i = 0; i < n_threads; ++i) {
        int chunk = tasks / n_threads
                  + (i < tasks % n_threads ? 1 : 0);
        thread_args[i] = (ThreadArgs){
			.arrays = arrays,
            .k = K,
			.n = N,
			.start = start,
			.end = start + chunk
		};

        if (split_arrays) {
            thread_args[i].partial =
                calloc(N, sizeof(int));
        }

        start += chunk;
        pthread_create(&threads[i], NULL, work, &thread_args[i]);
    }

    for (int i = 0; i < n_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    double t = get_time_ms() - t0;

    printf("K:\t%d\n", K);
    printf("N:\t%d\n", N);
    printf("threads:\t%d\n", n_threads);

    printf("strategy:\t%s\n",
           split_arrays ? "split arrays" : "split result");

    printf("Result:\n");

    for (int i = 0; i < N; i++) {
        printf("%d ", result[i]);
    }

    printf("\ntime:\t%.3f ms\n", t);

    for (int i = 0; i < n_threads; i++) {
        free(thread_args[i].partial);
    }
    free(arrays);
    free(result);
    free(threads);
    free(thread_args);

    pthread_mutex_destroy(&mutex);

    return 0;
}
