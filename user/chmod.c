// user/chmod.c
#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(2, "usage: chmod <path> <R|W> <0|1>\n");
        exit(1);
    }
    int mode = (argv[2][0] == 'R') ? R_MODE : W_MODE;
    int val  = argv[3][0] - '0';
    if (chmod(argv[1], mode, val) < 0) {
        fprintf(2, "chmod: failed\n");
        exit(1);
    }
    exit(0);
}