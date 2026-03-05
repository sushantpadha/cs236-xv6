#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"


// syscall wrapper for kva_to_pa
uint64
sys_kva_to_pa(void)
{
  uint64 va;
  argaddr(0, (uint64*)&va);
  return kkva_to_pa(va);
}

// Added by add_syscall.py
uint64
sys_getlazyfaults(void)
{
  return myproc()->pfcount;
}

uint64
sys_getpasize(void)
{
  uint64 sz = myproc()->sz;
  pagetable_t pgtbl = myproc()->pagetable;
  int count = 0;
  for(int i = 0; i < sz; i+=PGSIZE) {
    if (ismapped(pgtbl, i)) count++;
  }
  return count * PGSIZE;
}

uint64
sys_getvasize(void)
{
    return myproc()->sz;
}

uint64
sys_get_pteflags(void)
{
  uint64 v; argaddr(0, &v);
  pte_t *pp = walk(myproc()->pagetable, v, 0);
  /// i am done with making k* functions for readability it is what itis
  if (pp==0) return -1;
  pte_t p = *pp;
  printf("VA: %p -> R:%d W:%d X:%d U:%d\n", (void*)p, (p&PTE_R)>0, (p&PTE_W)>0, (p&PTE_X)>0, (p&PTE_U)>0);
  return 0;
}

uint64
sys_pte_valid(void)
{
  uint64 p;
  argaddr(0, &p);
  return (uint64)kpte_valid(p);
}

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if(t == SBRK_EAGER || n < 0) {
    if(growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if(addr + n < addr)
      return -1;
    if(addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}
