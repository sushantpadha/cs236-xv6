#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
  int x = 42; // magic

  if (fork() == 0) {
    printf("Child----\n");
    printf("User VA  : %p\n", (void *)(&x));
    printf("User PA  : %p\n", (void *)(va_to_pa((uint64)(&x))));
    exit(0);
  }
  else {
    int st;
    wait(&st);
    printf("Parent----\n");
    printf("User VA  : %p\n", (void *)(&x));
    printf("User PA  : %p\n", (void *)(va_to_pa((uint64)(&x))));
    exit(0);
  }

  exit(0);
}
