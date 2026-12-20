/* rdtest.c: CRAY port of Doom, test only. Reads doom1.wad's header the way W_ReadWhole does,
   built by ACK and run bare on the simulated CRAY-1. Words 020000+: magic, numlumps,
   infotableofs, size, and the pieces of RD32U for both fields. */
#include "../src/crayport.h"
static unsigned char hdr[12] = { 'I','W','A','D', 0xF0,0x04,0x00,0x00, 0xB4,0xB7,0x3F,0x00 };
int main (int argc, char **argv, char **envp)
{
    long *out = (long *)(020000L << 3);
    int n, o, size;
    out[0] = 0x52445445535400L;		/* "RDTEST" */
    n = RD32S (hdr + 4);
    o = RD32S (hdr + 8);
    size = RD32S (hdr + 8) + RD32S (hdr + 4) * 16;
    out[1] = n; out[2] = o; out[3] = size;
    out[4] = RD16U (hdr + 8); out[5] = RD16U (hdr + 10); out[6] = RD32U (hdr + 8);
    out[7] = n * 16; out[8] = o + n * 16;
    return 0x600D;
}
