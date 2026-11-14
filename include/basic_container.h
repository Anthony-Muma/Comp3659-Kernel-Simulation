#ifndef BASIC_CONTAINER_H
#define BASIC_CONTAINER_H
 
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
 
/*
 * Doubly linked node shared by the queue and stack.
 *
 * Queue: prev points toward the front, next points toward the back.
 * Stack: prev points to the node below; next is unused (always NULL).
 */
struct basic_node {
    void *item;
    struct basic_node *prev;
    struct basic_node *next;
};
 
struct basic_queue {
    uint16_t count;
    struct basic_node *head;    /* front: next to be popped */
    struct basic_node *tail;    /* back: most recently pushed */
};
 
struct basic_stack {
    uint16_t count;
    struct basic_node *top;
};
 
/* Callback that prints a single item to the given stream. */
typedef void (*print_item_fn)(const void *item, FILE *out);
 
/* ---------- queue (FIFO) ---------- */
 
void  queue_init(struct basic_queue *q);
bool  queue_is_empty(const struct basic_queue *q);
int   queue_push(struct basic_queue *q, void *item);
void *queue_pop(struct basic_queue *q);
void *queue_peek(const struct basic_queue *q);
void  queue_clear(struct basic_queue *q, void (*free_item)(void *));
void  queue_print(const struct basic_queue *q, print_item_fn print_item, FILE *out);
void  queue_print_reverse(const struct basic_queue *q, print_item_fn print_item, FILE *out);
 
/* ---------- stack (LIFO) ---------- */
 
void  stack_init(struct basic_stack *s);
bool  stack_is_empty(const struct basic_stack *s);
int   stack_push(struct basic_stack *s, void *item);
void *stack_pop(struct basic_stack *s);
void *stack_peek(const struct basic_stack *s);
void  stack_clear(struct basic_stack *s, void (*free_item)(void *));
void  stack_print(const struct basic_stack *s, print_item_fn print_item, FILE *out);
 
#endif /* BASIC_CONTAINER_H */