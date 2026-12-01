#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "shm.h"

// TODO: one must enforce in sbrk, growpages etc that SHMEM is limit for p->sz

uint64
sys_shm_init(void)
{
    uint64 p = (uint64)kalloc();
    if (p==0) return -1;
    memset((void*)p, 0, PGSIZE); // zero out

    acquire(&shm.lk);

    if (shm.valid == 1) {
        release(&shm.lk);
        kfree((void*)p);
        return -1;
    }
    shm.kva = p;
    shm.refcnt = 0;
    shm.valid = 1;

    release(&shm.lk);

    return 0;
}

uint64
sys_shm_attach(void)
{
    struct proc* p = myproc();

    acquire(&shm.lk);
    if(shm.valid == 0 || p->shared != 0) {
        release(&shm.lk);
        return -1;
    }
    
    if ( mappages(myproc()->pagetable, SHMEM, PGSIZE, (uint64)shm.kva, PTE_R | PTE_W | PTE_U) < 0 ) {
        release(&shm.lk);
        return -1;
    }

    shm.refcnt++;
    p->shared = 1; // dont need p->lock here coz shm.lk serializes access to this and scheduler, other procs etc dont view this
    release(&shm.lk);
    return SHMEM;
}

uint64
sys_shm_detach(void)
{
    struct proc* p = myproc();

    acquire(&shm.lk);
    if (shm.refcnt <= 0 || shm.valid == 0 || p->shared == 0) {
        release(&shm.lk);
        return -1;        
    }
    uvmunmap(p->pagetable, SHMEM, 1, 0);
    p->shared = 0;
    shm.refcnt--;
    release(&shm.lk);
    return 0;
}

uint64
sys_shm_destroy(void)
{
    acquire(&shm.lk);

    if (shm.valid == 0 || shm.refcnt != 0) {
        release(&shm.lk);
        return -1;
    }

    uint64 kva  = shm.kva;
    shm.valid   = 0;
    shm.refcnt  = -1;
    shm.kva     = 0;

    release(&shm.lk);

    // kfree after releasing the lock: no need to hold it during page free.
    kfree((void*)kva);
    return 0;
}

uint64
sys_shm_refcnt(void)
{
    acquire(&shm.lk);
    int r = shm.refcnt;
    release(&shm.lk);
    return r;
}

////////////////////////////////////

// ! task 3
uint64
sys_kmap(void) {
    uint64 p = (uint64)kalloc();
    if (p==0) return -1;
    
    // printf("kmap: %p\n", (void*)p);
    memset((void*)p, 0, PGSIZE); // zero out

    if ( mappages(myproc()->pagetable, TALK, PGSIZE, (uint64)p, PTE_R | PTE_W | PTE_U) < 0 )
        return -1;
    
    acquire(&myproc()->lock);
    myproc()->kmap_kva = p;
    release(&myproc()->lock);
    
    // printf("returned %p\n", (void*)TALK);
    return TALK;
}

void khandle_shm_cmd(struct proc * p)
{
    acquire(&p->lock);
    struct shm_channel* shm_ch = (struct shm_channel*)p->kmap_kva;
    release(&p->lock);
    
    // ! no need to "order" reads writes on this shm channel coz either K or U is accessing it
    
    if (shm_ch == 0 || shm_ch->u_ready == 0) return;
    // printf("khandle_shm_cmd\n");

    // invar: u_ready=k_ack=1

    shm_ch->k_ack = 0;
    shm_ch->k_ready = 0;

    switch (shm_ch->u_cmd)
    {
    case CMD_ECHO:
        shm_ch->k_res = 42;
        shm_ch->u_ack = 1;
        // printf("Echoed: %d\n", (int)shm_ch->k_res);
        break;
    
    case CMD_GETPID:
        acquire(&p->lock);
        shm_ch->k_res = p->pid;
        release(&p->lock);
        shm_ch->u_ack = 1;
        break;
    
    case CMD_GETPPID:
        shm_ch->k_res = kgetppid(p);
        shm_ch->u_ack = 1;
        break;
    
    case CMD_UPTIME:
        acquire(&tickslock);
        shm_ch->k_res = ticks;
        release(&tickslock);
        shm_ch->u_ack = 1;
        break;
    
    case CMD_PROC_COUNT:
        shm_ch->k_res = kunused_proc_count();
        shm_ch->u_ack = 1;
        break;
    
    default:
        break;
    }

    shm_ch->k_ready=1;
}