#ifndef VECTOR_TABLE_H
#define VECTOR_TABLE_H
// Pretend that lays inside MEMORY at the very start.

enum vectors {
    // Don't use
    VECTOR_UNUSED = 0,


    VECTOR_THREAD_CREATE,
    VECTOR_THREAD_WAIT,
    VECTOR_SEM_INIT,
    VECTOR_SEM_WAIT,
    VECTOR_SEM_POST,
    VECTOR_SLEEP,
    VECTOR_EXIT,
    VECTOR_TIMER,

    
    // privileged
    
    VECTOR_FAULT,
    VECTOR_INVALID,
    INVALID_TIMER,

    // Vector count
    VECTOR_COUNT
};

extern void (*vector_table[VECTOR_COUNT])(void);


// Helpers 

int set_vector(int vector_number, void (*vector)(void));

int call_vector(int vector_number);

#endif