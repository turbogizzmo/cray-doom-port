#include <stdio.h>
#include <sys/time.h>
#include "crayport.h"
int main(void)
{
    struct timeval tv; long x = -5; unsigned long u = 0xffffffffUL;
#ifdef _CRAY
    printf("_CRAY defined\n");
#endif
    printf("SRA(-5,1)=%ld SRA(-65536,16)=%ld SRA(7,1)=%ld\n", SRA(x,1), SRA(-65536L,16), SRA(7L,1));
    printf("RD32S ffffffff=%d WRAP32(0xE0000000)=%d\n", RD32S((unsigned char*)&"\377\377\377\377"[0]), WRAP32(0xE0000000UL));
    gettimeofday(&tv, 0); printf("gettimeofday %ld %ld\n", (long)tv.tv_sec, (long)tv.tv_usec);
    return (int)(u & 0);
}
