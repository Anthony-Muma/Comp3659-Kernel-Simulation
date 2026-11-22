#include "task.h"
#include "vm_cpu.h"
#include "scheduler.h"

void dispatcher_save_context(struct task_struct *task) {
  task->thread_context = cpu;
}

void dispatcher_restore_context(struct task_struct *task) {
  cpu = task->thread_context;
}

struct task_struct * kernel_swap(struct task_struct *outgoing) {
  if (outgoing != NULL) { // guard
    dispatcher_save_context(outgoing);
  }
  struct task_struct *incoming = scheduler_rr(outgoing);
  if (incoming == NULL) {
    return NULL;
  }
  dispatcher_restore_context(incoming);
  incoming->state = RUNNING_STATE;
  return incoming;
}