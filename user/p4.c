#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int N = 1;
int lock = 0;
sem_t* sems;

void worker(int* arg) {
  int tid = *arg;
  free(arg);

  sem_t* mera = &sems[tid];
  sem_t* tera = &sems[(tid+1)%3];

  for (int i = 0; i < N; i++) {
    sem_down(mera);
    printf("[T-%d] in CS\n", tid);
    sem_up(tera);
  }

  exit(0);
}

int main(int argc, char** argv) {
  if (argc < 2) {
    printf("Usage %s N\n", argv[0]);
    exit(1);
  }
  N = atoi(argv[1]);

  sems = (sem_t*)malloc(sizeof(sem_t) * 3);

  sem_init(&sems[0], 1);
  sem_init(&sems[1], 0);
  sem_init(&sems[2], 0);

  for (int i = 0; i < 3; i++) {
    int* arg = malloc(sizeof(int));
    *arg = i;
    create_thread(worker, arg);
  }

  for (int i = 0; i < N; i++) join();
  pause(1);

  free(sems);
  printf("Done\n");
  exit(0);
}
