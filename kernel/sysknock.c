#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_knockknock(void)
{
  return printf("[pid %d] Who's there?\n", myproc()->pid);
}

char * _get_string_status(enum procstate s) {
  switch (s) {
    case USED:
      return "USED";
    case SLEEPING:
      return "SLEEPING";
    case RUNNABLE:
      return "RUNNABLE";
    case RUNNING:
      return "RUNNING";
    case ZOMBIE:
      return "ZOMBIE";
    default:
      return "WTF!";
  }
  return "WTF!";
}

uint64
sys_getProcessStates(void)
{
  struct proc *p;

  for(p = _proc; p < &_proc[NPROC]; p++) {
    acquire(&p->lock);
    if(p->state != UNUSED) {
      printf("Process %d was found in %s state\n", p->pid, _get_string_status(p->state));
    }
    release(&p->lock);
  }

  return 0;
}

uint64
sys_areYouThere(void)
{
  int pid;
  argint(0, &pid);
  if (pid <0 || pid >= NPROC) {
    printf("No one exists with tha pid bro\n");
    return -1;
  }
  struct proc p = _proc[pid];
  acquire(&p.lock);
  if (p.state == UNUSED) {
    printf("He's not there anymore\n");
    release(&p.lock);
    return 1;
  }
  printf("He's there\n");
  release(&p.lock);
  return 0;
}