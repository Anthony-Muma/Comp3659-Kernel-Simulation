#include <string.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "a_symtab.h"
#include "basic_container.h"

void symbol_table_init(struct symbol_table *symbol_table) {
    stack_init(&(symbol_table->local_stack));
    stack_init(&(symbol_table->shared_stack));
    stack_init(&(symbol_table->label_stack));
}

void symbol_table_clear(struct symbol_table *symbol_table) {
    stack_clear(&(symbol_table->local_stack), NULL);
    stack_clear(&(symbol_table->shared_stack), NULL);
    stack_clear(&(symbol_table->label_stack), NULL);
}

/**
 * @return 0 on success, -1 if malloc failed
 */
int symbol_push(struct symbol_struct *symbol, struct symbol_table *symbol_table) {
    switch (symbol->type) {
    case SYMBOL_LOCAL: return stack_push(&(symbol_table->local_stack), symbol); 
    case SYMBOL_SHARED: return stack_push(&(symbol_table->shared_stack), symbol);
    case SYMBOL_LABEL: return stack_push(&(symbol_table->label_stack), symbol);
    }

    return -1;
}

struct symbol_struct *symbol_pop(enum symbol_type type, struct symbol_table *symbol_table) {
    struct symbol_struct *symbol = NULL;

    switch (type) {
    case SYMBOL_LOCAL: symbol = (struct symbol_struct *) stack_pop(&(symbol_table->local_stack)); break;
    case SYMBOL_SHARED: symbol = (struct symbol_struct *) stack_pop(&(symbol_table->shared_stack)); break;
    case SYMBOL_LABEL: symbol = (struct symbol_struct *) stack_pop(&(symbol_table->label_stack)); break;
    }

    return symbol;
}

struct symbol_struct *symbol_peek(enum symbol_type type, struct symbol_table *symbol_table) {
    switch (type) {
    case SYMBOL_LOCAL: return (struct symbol_struct *) stack_peek(&(symbol_table->local_stack)); 
    case SYMBOL_SHARED: return (struct symbol_struct *) stack_peek(&(symbol_table->shared_stack));
    case SYMBOL_LABEL: return (struct symbol_struct *) stack_peek(&(symbol_table->label_stack));
    }

    return NULL;
}

struct symbol_struct *symbol_match(const char *symbol_name, enum symbol_type type, struct symbol_table *symbol_table) {
    struct basic_stack *stack = NULL;

    switch (type) {
    case SYMBOL_LOCAL: stack = &(symbol_table->local_stack); break;
    case SYMBOL_SHARED: stack = &(symbol_table->shared_stack); break;
    case SYMBOL_LABEL: stack = &(symbol_table->label_stack); break;
    }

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

struct symbol_struct *symbol_create(enum symbol_type symbol_type, struct symbol_table *symbol_table) {
    struct symbol_struct *symbol = malloc(sizeof(struct symbol_struct));

    if (symbol == NULL)
        return NULL;

    symbol->type = symbol_type;

    if (symbol_push(symbol, symbol_table) < 0) {
        free(symbol);
        return NULL;
    }
    return symbol;
}

int symbol_set(struct symbol_struct *symbol, uint16_t value, const char *symbol_name) {
    if (symbol == NULL) return -1;
    if (symbol_name == NULL) return -2;

    symbol->value = value;

    strncpy(symbol->name, symbol_name, sizeof(symbol->name));
    return 0;
}