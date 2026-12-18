#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>

typedef float (*sin_integral_fn)(float, float, float);
typedef int *(*sort_fn)(int *, size_t);

#define LIB1 "./libimpl1.so"
#define LIB2 "./libimpl2.so"

typedef struct {
    void *handle;
    sin_integral_fn integral;
    sort_fn sort;
    int current;
} Library;

int load_library(Library *lib, int idx) {
    const char *paths[2] = { LIB1, LIB2 };

    if (lib->current == idx) {
        printf("already using %s\n", paths[idx]);
        return 1;
    }

    void *h = dlopen(paths[idx], RTLD_LAZY);

    if (!h) {
        fprintf(stderr, "dlopen(%s): %s\n", paths[idx], dlerror());
        return 0;
    }

    sin_integral_fn f1 = (sin_integral_fn)dlsym(h, "sin_integral");

    const char *err = dlerror();

    if (err != NULL) {
        fprintf(stderr, "dlsym: %s\n", err);
        dlclose(h);
        return 0;
    }

    sort_fn f2 = (sort_fn)dlsym(h, "sort");

    err = dlerror();

    if (err != NULL) {
        fprintf(stderr, "dlsym: %s\n", err);
        dlclose(h);
        return 0;
    }

    if (lib->handle)
        dlclose(lib->handle);

    lib->handle = h;
    lib->integral = f1;
    lib->sort = f2;
    lib->current = idx;

    printf("switched to %s\n", paths[idx]);

    return 1;
}

int main(void) {
    Library lib = { NULL, NULL, NULL, -1 };
    load_library(&lib, 0);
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

        if (cmd == 0) {
            load_library(&lib, lib.current == 0 ? 1 : 0);
        }
        else if (cmd == 1) {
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

            float res = lib.integral(fa, fb, fe);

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

            lib.sort(array, (size_t)n);

            printf("отсортированный массив:");

            for (int i = 0; i < n; i++)
                printf(" %d", array[i]);

            printf("\n");

            free(array);
        }
    }

    if (lib.handle)
        dlclose(lib.handle);

    return 0;
}
