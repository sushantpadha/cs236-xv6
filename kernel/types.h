typedef unsigned int   uint;
typedef unsigned short ushort;
typedef unsigned char  uchar;

typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int  uint32;
typedef unsigned long uint64;

typedef uint64 pde_t;

enum {
    R_MODE,
    W_MODE,
};

#define R_BIT 1
#define W_BIT 2

#define CAN_RD(p) ((SUDO_MODE==1) || ((p) & R_BIT))
#define CAN_WR(p) ((SUDO_MODE==1) || ((p) & W_BIT))