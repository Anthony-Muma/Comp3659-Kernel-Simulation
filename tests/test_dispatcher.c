#include <assert.h>
#include <stdio.h>

#include "task.h"
#include "vm_cpu.h"

void dispatcher_save_context(struct task_struct *task);
void dispatcher_restore_context(struct task_struct *task);

static void assert_context(const struct cpu_struct *actual,
                           const struct cpu_struct *expected)
{
    assert(actual->pc == expected->pc);
    assert(actual->sp == expected->sp);
    assert(actual->stat == expected->stat);
    assert(actual->base == expected->base);
    assert(actual->limit == expected->limit);
    for (int i = 0; i < GENERAL_REGISTERS; i++)
        assert(actual->r[i] == expected->r[i]);
}

int main(void)
{
    const struct cpu_struct a_context = {
        .pc = 6, .sp = 127, .r = {11, 12, 13},
        .stat = 1, .base = 0, .limit = 128,
    };
    const struct cpu_struct b_context = {
        .pc = 130, .sp = 254, .r = {90, 92, 93},
        .stat = 2, .base = 128, .limit = 256,
    };
    struct task_struct a = {0};
    struct task_struct b = {.thread_context = b_context};

    cpu = a_context;
    dispatcher_save_context(&a);
    assert_context(&a.thread_context, &a_context);

    dispatcher_restore_context(&b);
    assert_context(&cpu, &b_context);

    /* Simulate B changing a register and pushing onto its stack. */
    cpu.r[0]++;
    cpu.sp--;
    const struct cpu_struct b_after_run = cpu;
    dispatcher_save_context(&b);
    dispatcher_restore_context(&a);

    assert_context(&cpu, &a_context);
    assert_context(&b.thread_context, &b_after_run);
    puts("Dispatcher context test passed.");
    return 0;
}
