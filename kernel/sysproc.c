#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

extern int SUDO_MODE;
uint64 sys_sudo(void)
{
    SUDO_MODE = 1;
    printf("entered sudo mode (SUDO_MODE=%d)\n", SUDO_MODE);
    return 0;
}
uint64 sys_unsudo(void)
{
    SUDO_MODE = 0;
    printf("left sudo mode (SUDO_MODE=%d)\n", SUDO_MODE);
    return 0;
}
uint64 sys_get_sudo_level(void)
{
    return SUDO_MODE;
}

// path, 1=R,2=W, 0/1
uint64 sys_chmod(void)
{
  uint64 path;
  int _mode;
  int val;
  argaddr(0, &path);
  argint(1, &_mode);
  uint mode = (uint)(_mode);
  argint(2, &val);

  // copyin path
  char buf[MAXPATH];
  if(copyinstr(myproc()->pagetable, buf, path, MAXPATH) < 0) {
    return -1;
  }

  return kchmod(buf, mode, val);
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
