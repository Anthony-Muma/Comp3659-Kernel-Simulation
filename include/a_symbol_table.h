#ifndef ASSEMBLER_SYMBOL_TABLE_H
#define ASSEMBLER_SYMBOL_TABLE_H

#include "config.h"
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

#include "basic_container.h"


enum symbol_type {
    SYMBOL_LOCAL,
    SYMBOL_SHARED,
    SYMBOL_LABEL
};

/**
 * name
 * type
 * value
 */
struct symbol_struct {
    char name[MAX_SYMBOL_SIZE + 1];
    enum symbol_type type;
    uint16_t value; 
};

struct symbol_table {

    struct basic_stack local_stack;

    struct basic_stack shared_stack;

    struct basic_stack label_stack;
};

static void symbol_table_init(struct symbol_table *symbol_table) {
    stack_init(&(symbol_table->local_stack));
    stack_init(&(symbol_table->shared_stack));
    stack_init(&(symbol_table->label_stack));
}

static void symbol_table_clear(struct symbol_table *symbol_table) {
    stack_clear(&(symbol_table->local_stack), NULL);
    stack_clear(&(symbol_table->shared_stack), NULL);
    stack_clear(&(symbol_table->label_stack), NULL);
}

static void symbol_push(struct symbol_struct *symbol, struct symbol_table *symbol_table) {

    switch (symbol->type) {
    
    case SYMBOL_LOCAL: stack_push(&(symbol_table->local_stack), symbol); return;
    case SYMBOL_SHARED: stack_push(&(symbol_table->shared_stack), symbol); return;
    case SYMBOL_LABEL: stack_push(&(symbol_table->label_stack), symbol); return;
    default: return;
    }
}

static struct symbol_struct *symbol_pop(enum symbol_type type, struct symbol_table *symbol_table) {
    struct symbol_struct *symbol = NULL;

    switch (type) {
    case SYMBOL_LOCAL: symbol = (struct symbol_struct *) stack_pop(&(symbol_table->local_stack)); break;
    case SYMBOL_SHARED: symbol = (struct symbol_struct *) stack_pop(&(symbol_table->shared_stack)); break;
    case SYMBOL_LABEL: symbol = (struct symbol_struct *) stack_pop(&(symbol_table->label_stack)); break;
    default: break;
    }

    return symbol;
}

static struct symbol_struct *symbol_match(const char *symbol_name, enum symbol_type type, struct symbol_table *symbol_table) {
    struct basic_stack *stack = NULL;

    switch (type) {
    case SYMBOL_LOCAL: stack = &(symbol_table->local_stack); break;
    case SYMBOL_SHARED: stack = &(symbol_table->shared_stack); break;
    case SYMBOL_LABEL: stack = &(symbol_table->label_stack); break;
    default: return NULL;
    }

    // 
    struct basic_node *node = stack->top;
    struct symbol_struct *symbol;
    while (node != NULL) {
        symbol = (struct symbol_struct *) node->item;
        
        if (strcmp(symbol->name, symbol_name) == 0) 
            return symbol;

        node = node->prev;
    }

    return NULL;
}

static struct symbol_struct *malloc_symbol_struct() {
    struct symbol_struct *symbol = malloc(sizeof(struct symbol_struct));
    if (symbol == NULL) { perror("symbol_struct malloc failed"); exit(1); } // Critical error
    return symbol;
}

#endif