#include "kernel/types.h"
#include "user/user.h"

#define PGSIZE 4096 // bytes per page
#define MAXVA (1L << (9 + 9 + 9 + 12 - 1))
#define TRAMPOLINE (MAXVA - PGSIZE)

int main(int argc, char *argv[])
{
    uint64 va = TRAMPOLINE;
    printf("Trampoline virtual address : %p\n", (void*)va);
    printf("Trampoline physical address (va_to_pa): %p\n", (void*)va_to_pa(va));

    exit(0);
}
