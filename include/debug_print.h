#ifndef DEBUG_H
#define DEBUG_H

#include <stdio.h>
#include <stdint.h>

#include "basic_container.h"
#include "isa.h"
#include "a_symbol_table.h"
#include "a_program_context.h"

/* ---------- enum -> string helpers ---------- */

static inline const char *symbol_type_to_string(enum symbol_type type) {
    switch (type) {
    case SYMBOL_LOCAL:  return "LOCAL";
    case SYMBOL_SHARED: return "SHARED";
    case SYMBOL_LABEL:  return "LABEL";
    }
    return "UNKNOWN_SYMBOL";
}

/* ---------- item printers (match print_item_fn) ---------- */

static inline void print_symbol_item(const void *item, FILE *out) {
    const struct symbol_struct *s = item;
    fprintf(out, "%s(%s)=0x%04X",
            s->name, symbol_type_to_string(s->type), (unsigned)s->value);
}

static inline void print_code_block_item(const void *item, FILE *out) {
    const struct code_block *b = item;

    switch (b->type) {
    case CODE_BLOCK_OPCODE:
        fprintf(out, "OP(%s=%02X, bits=0x%01X%01X)",
                opcode_to_string((enum opcode_type) b->data.opcode.type),
                b->data.opcode.type,
                (unsigned)b->data.opcode.operand_count,
                (unsigned)b->data.opcode.additional_bits);
        break;
    case CODE_BLOCK_OPERAND:
        fprintf(out, "ARG(0x%04X)", (unsigned)b->data.operand.value);
        break;
    }
}

static inline void print_data_block_item(const void *item, FILE *out) {
    const struct data_block *d = item;
    fprintf(out, "0x%04X", (unsigned)d->value);
}

/* ---------- debug prints ---------- */

static inline void print_symbol_table(FILE *out, const struct symbol_table *table) {
    fprintf(out, "=== symbol table ===\n");

    fprintf(out, "local:  ");
    stack_print(&table->local_stack, print_symbol_item, out);

    fprintf(out, "shared: ");
    stack_print(&table->shared_stack, print_symbol_item, out);

    fprintf(out, "label:  ");
    stack_print(&table->label_stack, print_symbol_item, out);
}

static inline void print_program_context(FILE *out, const struct program_context *ctx) {
    fprintf(out, "=== program context ===\n");

    fprintf(out, "code: ");
    queue_print(&ctx->code_queue, print_code_block_item, out);

    fprintf(out, "data: ");
    queue_print(&ctx->data_queue, print_data_block_item, out);
}

#endif /* DEBUG_H */