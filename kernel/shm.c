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
    shm.kva = p;

    memset((void*)p, 0, PGSIZE); // zero out

    if (shm.valid == 1 || shm.refcnt > 0) return -1;

    shm.refcnt = 0;
    shm.valid = 1;
    return 0;
}

uint64
sys_shm_attach(void)
{
    if(shm.refcnt == -1 || shm.valid == 0) return -1;
    acquire(&myproc()->lock);
    int sh = myproc()->shared;
    release(&myproc()->lock);

    if(sh != 0) return -1;
    
    if ( mappages(myproc()->pagetable, SHMEM, PGSIZE, (uint64)shm.kva, PTE_R | PTE_W | PTE_U) < 0 )
        return -1;
    else {
        shm.refcnt++;
        acquire(&myproc()->lock);
        myproc()->shared = 1;
        release(&myproc()->lock);
        return SHMEM;
    }

    return -1;
}

uint64
sys_shm_detach(void)
{
    if(shm.refcnt == -1 || shm.valid == 0) return -1;

    acquire(&myproc()->lock);
    int sh = myproc()->shared;
    release(&myproc()->lock);

    if (sh == 0) return -1;

    acquire(&myproc()->lock);
    myproc()->shared = 0;
    release(&myproc()->lock);
    
    uvmunmap(myproc()->pagetable, SHMEM, 1, 0);
    shm.refcnt--;
    return 0;
}

uint64
sys_shm_destroy(void)
{
    if(shm.refcnt != 0 || shm.valid == 0) return -1;
    // refcnt == 0 && valid == 1
    shm.valid = 0;
    shm.refcnt = -1;
    kfree((void*)shm.kva);
    return 0;
}

uint64
sys_shm_refcnt(void)
{
    return shm.refcnt;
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