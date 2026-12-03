#ifndef A_SYMTAB_H
#define A_SYMTAB_H

#include "config.h"
#include "basic_container.h"

enum symbol_type {
    SYMBOL_LOCAL,
    SYMBOL_SHARED,
    SYMBOL_LABEL
};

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

void symbol_table_init(struct symbol_table *symbol_table);

void symbol_table_clear(struct symbol_table *symbol_table);

/**
 * @return 0 on success, -1 if malloc failed
 */
int symbol_push(struct symbol_struct *symbol, struct symbol_table *symbol_table);

struct symbol_struct *symbol_pop(enum symbol_type type, struct symbol_table *symbol_table);

struct symbol_struct *symbol_peek(enum symbol_type type, struct symbol_table *symbol_table);

struct symbol_struct *symbol_match(const char *symbol_name, enum symbol_type type, struct symbol_table *symbol_table);

/** @return symbol_struct on success, NULL on malloc fail*/
struct symbol_struct *symbol_create(enum symbol_type symbol_type, struct symbol_table *symbol_table);

/** @return 0 on success, -1 if symbol is null*/
int symbol_set(struct symbol_struct *symbol, uint16_t value, const char *symbol_name);

#endif