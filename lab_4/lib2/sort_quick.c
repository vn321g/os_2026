#include <stddef.h>

static void quick_sort(int *array, int left, int right) {
    int i = left;
    int j = right;
    int pivot = array[left + (right - left) / 2];

    while (i <= j) {
        while (array[i] < pivot)
            i++;

        while (array[j] > pivot)
            j--;

        if (i <= j) {
            int temp = array[i];
            array[i] = array[j];
            array[j] = temp;

            i++;
            j--;
        }
    }

    if (left < j)
        quick_sort(array, left, j);

    if (i < right)
        quick_sort(array, i, right);
}

int *sort(int *array, size_t n) {
    if (n > 1)
        quick_sort(array, 0, (int)n - 1);

    return array;
}
