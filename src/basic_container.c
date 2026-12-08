#include "basic_container.h"

#include <stdlib.h>
#include <stdio.h>

/* --------------------------------- HELPER --------------------------------- */

static struct basic_node *node_new(void *item) {
    struct basic_node *n = malloc(sizeof *n);
    if (!n)
        return NULL;
    n->item = item;
    n->prev = NULL;
    n->next = NULL;
    return n;
}

/* ---------------------------------- QUEUE --------------------------------- */

void queue_init(struct basic_queue *q) {
    q->count = 0;
    q->head = NULL;
    q->tail = NULL;
}

bool queue_is_empty(const struct basic_queue *q) {
    return q->count == 0;
}

/* returns 0 on success, -1 on allocation failure or count overflow */
int queue_push(struct basic_queue *q, void *item) {
    if (q->count == UINT16_MAX)
        return -1;

    struct basic_node *n = node_new(item);
    if (!n)
        return -1;

    n->prev = q->tail;
    if (q->tail)
        q->tail->next = n;
    else
        q->head = n;
    q->tail = n;
    q->count++;
    return 0;
}

/* removes and returns the front item, or NULL if empty */
void *queue_pop(struct basic_queue *q) {
    struct basic_node *n = q->head;
    if (!n)
        return NULL;

    void *item = n->item;
    q->head = n->next;
    if (q->head)
        q->head->prev = NULL;
    else
        q->tail = NULL;
    q->count--;
    free(n);
    return item;
}

/* returns the front item without removing it, or NULL if empty */
void *queue_peek(const struct basic_queue *q) {
    return q->head ? q->head->item : NULL;
}

/* frees the nodes; if free_item is non-NULL, it is called on each item too */
void queue_clear(struct basic_queue *q, void (*free_item)(void *)) {
    struct basic_node *n = q->head;
    while (n) {
        struct basic_node *next = n->next;
        if (free_item)
            free_item(n->item);
        free(n);
        n = next;
    }
    queue_init(q);
}

/* prints front -> back */
void queue_print(const struct basic_queue *q, print_item_fn print_item, FILE *out) {
    fprintf(out, "queue (count=%u) front -> back: [", (unsigned)q->count);

    for (const struct basic_node *n = q->head; n; n = n->next) {
        if (print_item)
            print_item(n->item, out);
        else
            fprintf(out, "%p", n->item);

        if (n->next)
            fprintf(out, ", ");
    }

    fprintf(out, "]\n");
}

/* prints back -> front (possible because the queue is doubly linked) */
void queue_print_reverse(const struct basic_queue *q, print_item_fn print_item, FILE *out) {
    fprintf(out, "queue (count=%u) back -> front: [", (unsigned)q->count);

    for (const struct basic_node *n = q->tail; n; n = n->prev) {
        if (print_item)
            print_item(n->item, out);
        else
            fprintf(out, "%p", n->item);

        if (n->prev)
            fprintf(out, ", ");
    }

    fprintf(out, "]\n");
}

/* ---------------------------------- STACK --------------------------------- */

void stack_init(struct basic_stack *s) {
    s->count = 0;
    s->top = NULL;
}

bool stack_is_empty(const struct basic_stack *s) {
    return s->count == 0;
}

/* returns 0 on success, -1 on allocation failure or count overflow */
int stack_push(struct basic_stack *s, void *item) {
    if (s->count == UINT16_MAX)
        return -1;

    struct basic_node *n = node_new(item);
    if (!n)
        return -1;

    n->prev = s->top;
    s->top = n;
    s->count++;
    return 0;
}

/* removes and returns the top item, or NULL if empty */
void *stack_pop(struct basic_stack *s) {
    struct basic_node *n = s->top;
    if (!n)
        return NULL;

    void *item = n->item;
    s->top = n->prev;
    s->count--;
    free(n);
    return item;
}

/* returns the top item without removing it, or NULL if empty */
void *stack_peek(const struct basic_stack *s) {
    return s->top ? s->top->item : NULL;
}

/* frees the nodes; if free_item is non-NULL, it is called on each item too */
void stack_clear(struct basic_stack *s, void (*free_item)(void *)) {
    struct basic_node *n = s->top;
    while (n) {
        struct basic_node *prev = n->prev;
        if (free_item)
            free_item(n->item);
        free(n);
        n = prev;
    }
    stack_init(s);
}

/* prints top -> bottom */
void stack_print(const struct basic_stack *s, print_item_fn print_item, FILE *out) {
    fprintf(out, "stack (count=%u) top -> bottom: [", (unsigned)s->count);

    for (const struct basic_node *n = s->top; n; n = n->prev) {
        if (print_item)
            print_item(n->item, out);
        else
            fprintf(out, "%p", n->item);

        if (n->prev)
            fprintf(out, ", ");
    }

    fprintf(out, "]\n");
}

void *queue_node_remove(struct basic_queue *q, const struct basic_node *n) {
    if (!n) return NULL;

    struct basic_node *next = n->next;
    struct basic_node *prev = n->prev;

    if (next)
        next->prev = prev;

    if (prev)
        prev->next = next;

    if (n == q->head)
        q->head = next;

    if (n == q->tail)
        q->tail = prev;
    
    void *item = n->item;
    q->count--;

    free(n);
    return item;
}