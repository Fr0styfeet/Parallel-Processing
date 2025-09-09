#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "mpi.h"

void swap(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

int partition(int arr[], int low, int high) {
    int pivot = arr[high];
    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (arr[j] < pivot) {
            i++;
            swap(&arr[i], &arr[j]);
        }
    }
    swap(&arr[i + 1], &arr[high]);
    return i + 1;
}

void quicksort(int arr[], int low, int high) {
    if (low < high) {
        int pi = partition(arr, low, high);
        quicksort(arr, low, pi - 1);
        quicksort(arr, pi + 1, high);
    }
}

// Merge
void merge(int *a, int size_a, int *b, int size_b, int *result) {
    int i = 0, j = 0, k = 0;
    while (i < size_a && j < size_b) {
        if (a[i] < b[j]) result[k++] = a[i++];
        else result[k++] = b[j++];
    }
    while (i < size_a) result[k++] = a[i++];
    while (j < size_b) result[k++] = b[j++];
}

int main(int argc, char *argv[]) {
    int rank, size;
    int data[100];
    int original[100];
    int local[25], temp[50], result[100];
    double start_time, end_time;
    double seq_start, seq_end;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != 4) {
        if (rank == 0) {
            printf("Please run with 4 processes.\n");
        }
        MPI_Finalize();
        return 0;
    }

    if (rank == 0) {
        srand(time(NULL));
        printf("Original array:\n");
        for (int i = 0; i < 100; i++) {
            data[i] = rand() % 1000;
            original[i] = data[i];
            printf("%d ", data[i]);
        }
        printf("\n");

        // Sequential
        seq_start = MPI_Wtime();
        quicksort(original, 0, 99);
        seq_end = MPI_Wtime();

        printf("\nSequentially sorted array:\n");
        for (int i = 0; i < 100; i++) printf("%d ", original[i]);
        printf("\nSequential time: %.6f seconds (%.3f ms)\n", seq_end - seq_start, (seq_end - seq_start) * 1000);
    }

    MPI_Barrier(MPI_COMM_WORLD);  // Sync

    // Scatter 25 elements
    MPI_Scatter(data, 25, MPI_INT, local, 25, MPI_INT, 0, MPI_COMM_WORLD);

    // Local quicksort
    quicksort(local, 0, 24);

    // Rank 0 collects and merges
    if (rank == 0) {
        int part1[25], part2[25], part3[25];
        memcpy(part1, local, sizeof(part1));
        start_time = MPI_Wtime();
        MPI_Recv(part2, 25, MPI_INT, 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(part3, 25, MPI_INT, 2, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(&result[75], 25, MPI_INT, 3, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        merge(part1, 25, part2, 25, temp);
        merge(part3, 25, &result[75], 25, &result[50]);
        merge(temp, 50, &result[50], 50, result);

        end_time = MPI_Wtime();

        printf("\nParallel sorted array:\n");
        for (int i = 0; i < 100; i++) printf("%d ", result[i]);
        printf("\nParallel time: %.6f seconds (%.3f ms)\n", end_time - start_time, (end_time - start_time) * 1000);
    } else {
        MPI_Send(local, 25, MPI_INT, 0, 0, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
