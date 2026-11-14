#include "vector_table.h"
#include <stdio.h>
#include <stdlib.h>

void (*vector_table[VECTOR_COUNT])(void) = {0};

int set_vector(int vector_number, void (*vector)(void)) {
    if (vector_number < 0 || vector_number >= VECTOR_COUNT) {
        fprintf(stderr, "vector_number is invalid [%d]", vector_number);
        return -1;
    }

    return 0;
}

int call_vector(int vector_number) {
    if (vector_number < 0 || vector_number >= VECTOR_COUNT) {
        return -1;
    }

    
    //vector_table[vector_number]();

    return 0;
}