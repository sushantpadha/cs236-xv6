#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char* argv[]) {
    if (argc != 2)
        printf("Usage: p1 <filename>\n");
    else
        printf("%s\n", argv[1]);

    // Write your code here
    // fork1 panics
    int p = fork();
    if (p==0) {
        printf("[child]: my_pid = %d, content = ", getpid());
        
        char * arg[3];
        arg[0] = "cat";
        // arg[1] = argv[1];
        // arg[2] = 0;
        arg[1] = 0;

        close(0);
        open(argv[1], 0);

        exec("cat", arg);
        exit(1);
    } else {
        wait(0);
        printf("[parent]: my_pid = %d, child_pid = %d\n", getpid(), p);
    }

    exit(0);
}
