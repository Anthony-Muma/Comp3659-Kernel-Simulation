#include <stdio.h>

#include "vector_table.h"


/* ------------------------------ VECTOR TABLE ------------------------------ */

void (*vector_table[VECTOR_COUNT])(void) = {0};

/* ----------------------------- VECTOR HELPERS ----------------------------- */

int vector_set(int vector_number, void (*vector)(void)) {
    if (vector_number < 0 || vector_number >= VECTOR_COUNT) {
        fprintf(stderr, "vector_number is invalid [%d]\n", vector_number);
        return -1;
    }

    vector_table[vector_number] = vector;

    return 0;
}

int vector_call(int vector_number) {
    if (vector_number < 0 || vector_number >= VECTOR_COUNT) {
        fprintf(stderr, "vector_number is invalid [%d]\n", vector_number);
        return -1;
    }

    void (*vector)(void) = vector_table[vector_number];
    if (vector == NULL) {
        fprintf(stderr, "vector not initalized [%d]\n", vector_number);
        return -1;
    }

    vector();

    return 0;
}